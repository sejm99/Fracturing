#include "fracturing/density.hpp"
#include "fracturing/gds_flattener.hpp"
#include "fracturing/gds_reader.hpp"
#include "fracturing/gui_server.hpp"
#include "fracturing/mebes_reader.hpp"
#include "fracturing/oasis_io.hpp"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

void print_usage(const char* prog) {
    std::cout
        << "Mask Studio — Viewer (mask_viewer) - Multi-Format CAD Viewer (GDS / OASIS / MEBES / Job Deck)\n"
        << "Copyright (c) DB HiTek Mask Team — Jung-Min Seo (DB HiTek Mask팀 서정민, jungmin.seo@dbhitek.com / sejm21@gmail.com)\n\n"
        << "Usage:\n"
        << "  Viewer GUI  : " << prog << " [file.gds|.oas|.00|.jb] [--port 8765] [--no-browser]\n"
        << "                (Launching with no arguments automatically opens the CAD Viewer!)\n"
        << "  Open File   : " << prog << " --view <file.gds|.oas|.00>\n"
        << "  Open JobDeck: " << prog << " --view-job <deck.jb>\n"
        << "  Density Rpt : " << prog << " --density <file.gds|.oas|.00> [--density-out rpt.txt] [--grid 16 | --window 100 | --window 50x100]\n\n"
        << "Options:\n"
        << "      --view <path>       Open a GDS, OASIS, or MEBES file in the CAD Viewer\n"
        << "      --view-job <path>   Open a Job Deck (.jb/.job) in the CAD Viewer\n"
        << "      --density <path>    Compute Chip Area & Pattern Density report (CLI)\n"
        << "      --density-out <txt> Save density report to a text file\n"
        << "      --grid <N>          Local density grid divisions NxN (default: 16)\n"
        << "      --window <um|WxH>   Fixed local density window in um (e.g. 100 or 50x100)\n"
        << "      --port <num>        GUI HTTP server port (default: 8765, auto-fallback if busy)\n"
        << "      --no-browser        Do not automatically open the app window\n"
        << "  -h, --help              Show this help message\n";
}

int run_density_cli(const std::string& file_path, const std::string& out_txt_path,
                    int grid_n, double win_w_um, double win_h_um) {
    std::string ext = std::filesystem::path(file_path).extension().string();
    for (char& c : ext) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));

    std::vector<fracturing::Polygon> polys;
    if (ext == ".gds" || ext == ".gds2" || ext == ".gdsii") {
        auto lib = fracturing::GdsReader::read_file(file_path);
        double dbu_um = lib.dbu_in_meters > 0.0 ? lib.dbu_in_meters * 1e6 : 0.001;
        fracturing::FlattenOptions fo;
        fo.coordinate_scale = dbu_um;
        polys = fracturing::GdsFlattener::flatten(lib, fo);
    } else if (ext == ".oas" || ext == ".oasis") {
        auto doc = fracturing::OasisIO::read_file(file_path);
        polys = std::move(doc.polygons);
    } else {
        auto doc = fracturing::MebesReader::read_file(file_path);
        double au = doc.header.address_unit_um() > 0.0 ? doc.header.address_unit_um() : 0.001;
        double ox = static_cast<double>(doc.header.origin_x) * au;
        double oy = static_cast<double>(doc.header.origin_y) * au;
        for (const auto& s : doc.stripes) {
            double sy = static_cast<double>(s.y_origin) * au;
            for (const auto& f : s.figures) {
                fracturing::Polygon p;
                p.layer = 1;
                p.datatype = 0;
                p.vertices = {
                    {ox + static_cast<double>(f.x_bl) * au, oy + sy + static_cast<double>(f.y_bot) * au},
                    {ox + static_cast<double>(f.x_br) * au, oy + sy + static_cast<double>(f.y_bot) * au},
                    {ox + static_cast<double>(f.x_tr) * au, oy + sy + static_cast<double>(f.y_top) * au},
                    {ox + static_cast<double>(f.x_tl) * au, oy + sy + static_cast<double>(f.y_top) * au}
                };
                polys.push_back(std::move(p));
            }
        }
    }

    auto rep = fracturing::DensityAnalyzer::analyze(file_path, polys, grid_n, win_w_um, win_h_um);
    std::string txt = fracturing::DensityAnalyzer::format_text_report(rep);

    if (!out_txt_path.empty()) {
        std::ofstream ofs(out_txt_path, std::ios::trunc);
        if (!ofs) throw std::runtime_error("Failed to write density report: " + out_txt_path);
        ofs << txt;
        std::cout << "Density report saved to: " << out_txt_path << "\n";
    } else {
        std::cout << txt;
    }
    return 0;
}

} // namespace

int main(int argc, char** argv) {
    try {
        fracturing::GuiServerOptions gui_opts;
        gui_opts.app_mode = fracturing::GuiAppMode::ViewerOnly;

        if (argc < 2) {
            return fracturing::GuiServer::run(gui_opts);
        }

        std::string density_path;
        std::string density_out_path;
        int density_grid = 16;
        double density_win_w = 0.0;
        double density_win_h = 0.0;

        for (int i = 1; i < argc; ++i) {
            std::string arg = argv[i];
            auto need_value = [&](const std::string& flag) -> std::string {
                if (i + 1 >= argc) {
                    throw std::invalid_argument("Missing value for option: " + flag);
                }
                return argv[++i];
            };

            if (arg == "-h" || arg == "--help") {
                print_usage(argv[0]);
                return 0;
            } else if (arg == "--view") {
                gui_opts.initial_mebes_path = need_value(arg);
            } else if (arg == "--view-job") {
                gui_opts.initial_job_deck_path = need_value(arg);
            } else if (arg == "--density") {
                density_path = need_value(arg);
            } else if (arg == "--density-out") {
                density_out_path = need_value(arg);
            } else if (arg == "--grid") {
                density_grid = std::stoi(need_value(arg));
            } else if (arg == "--window") {
                std::string ws = need_value(arg);
                auto xpos = ws.find_first_of("xX,");
                if (xpos != std::string::npos) {
                    density_win_w = std::stod(ws.substr(0, xpos));
                    density_win_h = std::stod(ws.substr(xpos + 1));
                } else {
                    density_win_w = std::stod(ws);
                    density_win_h = density_win_w;
                }
            } else if (arg == "--port") {
                gui_opts.port = static_cast<uint16_t>(std::stoul(need_value(arg)));
            } else if (arg == "--no-browser") {
                gui_opts.open_browser = false;
            } else if (!arg.empty() && arg[0] != '-') {
                // Allow dragging a file onto mask_viewer.exe or passing a positional file path
                gui_opts.initial_mebes_path = arg;
            } else {
                throw std::invalid_argument("Unknown option: " + arg);
            }
        }

        if (!density_path.empty()) {
            return run_density_cli(density_path, density_out_path, density_grid,
                                   density_win_w, density_win_h);
        }

        return fracturing::GuiServer::run(gui_opts);
    } catch (const std::exception& ex) {
        std::cerr << "Error: " << ex.what() << "\n";
        return 1;
    }
}

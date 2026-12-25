#include "fracturing/batch_runner.hpp"
#include "fracturing/density.hpp"
#include "fracturing/gds_flattener.hpp"
#include "fracturing/gds_reader.hpp"
#include "fracturing/gui_server.hpp"
#include "fracturing/mebes_reader.hpp"
#include "fracturing/oasis_io.hpp"
#include "fracturing/pipeline.hpp"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>

namespace {

void print_usage(const char* prog) {
    std::cout
        << "Mask Studio — Fracturing (mask_fracture) - GDSII to MEBES (Mode 4/5) Fracturing & Batch CLI\n"
        << "Copyright (c) DB HiTek Mask Team — Jung-Min Seo (DB HiTek Mask팀 서정민, jungmin.seo@dbhitek.com / sejm21@gmail.com)\n\n"
        << "Usage:\n"
        << "  GUI Mode    : " << prog << " [--gui] [--port 8765] [--no-browser]\n"
        << "                (Launching with no arguments automatically opens the GUI!)\n"
        << "  MEBES Viewer: " << prog << " --view <file.00> [--port 8765]\n"
        << "  Job Viewer  : " << prog << " --view-job <deck.jb> [--port 8765]\n"
        << "  Density Rpt : " << prog << " --density <file.gds|.oas|.00> [--density-out rpt.txt] [--grid 16 | --window 100 | --window 50x100]\n"
        << "  Batch Mode  : " << prog << " --batch <batch.txt> [-i <override.gds>] [--out-dir <dir>]\n"
        << "  Scan GDS    : " << prog << " --scan <input.gds> [--gen-batch <batch.txt>]\n"
        << "  Single Mode : " << prog << " -i <input.gds> -o <MASK_L01.00> [options]\n"
        << "  Inspect     : " << prog << " --inspect <file.00> [--dump-figures]\n\n"
        << "Options:\n"
        << "  -i, --input <path>      Input GDSII file path\n"
        << "  -o, --output <path>     Output MEBES file path (recommended 12.2 format, e.g. METAL1.00)\n"
        << "  -t, --top <cell>        Top cell name (default: auto-detect)\n"
        << "  -l, --layer <L[:DT]>    Layer filter, repeatable (e.g. -l 1:0 -l 2 or -l 1:0+2:0)\n"
        << "  -m, --mode <4|5>        MEBES format mode (default: 5)\n"
        << "  -a, --au <um>           Address unit in micrometers (default: 0.001 = 1 nm)\n"
        << "  -s, --stripe <au>       Stripe height in AU (default: 1024)\n"
        << "  -n, --name <pattern>    Pattern name stored in MEBES header\n"
        << "      --no-merge          Disable vertical trapezoid coalescing\n"
        << "  -b, --batch <path>      Run multi-layer fracturing from a batch text file\n"
        << "      --out-dir <dir>     Override output directory for batch mode\n"
        << "      --scan <path>       Scan GDS file to list cells and layers\n"
        << "      --gen-batch <path>  Generate a starter batch.txt from --scan\n"
        << "      --gui               Launch browser-based GUI studio\n"
        << "      --view <path>       Open a MEBES file directly in the interactive GUI viewer\n"
        << "      --port <num>        Port for GUI server (default: 8765)\n"
        << "      --no-browser        Do not auto-open browser when starting GUI\n"
        << "      --inspect <path>    Inspect an existing MEBES file\n"
        << "      --dump-figures      Print decoded figures when using --inspect\n"
        << "  -h, --help              Show this help message\n";
}

int run_inspect(const std::string& path, bool dump_figures) {
    auto doc = fracturing::MebesReader::read_file(path);
    const auto& h = doc.header;
    std::cout << "=== MEBES File Inspection ===\n"
              << "File            : " << path << "\n"
              << "Pattern Name    : " << h.pattern_name << "\n"
              << "Timestamp (UTC) : " << h.timestamp_utc << "\n"
              << "MEBES Mode      : Mode " << static_cast<int>(h.mode) << "\n"
              << "Address Unit    : " << h.address_unit_um() << " um ("
              << h.address_unit_nm() << " nm)\n"
              << "Stripe Height   : " << h.stripe_height << " AU\n"
              << "Stripes         : " << h.num_stripes << "\n"
              << "Sectors         : " << h.total_sectors << " ("
              << (static_cast<uint64_t>(h.total_sectors) * fracturing::kMebesSectorBytes)
              << " bytes)\n"
              << "Origin (AU)     : (" << h.origin_x << ", " << h.origin_y << ")\n"
              << "Extent (AU)     : " << h.width_au << " x " << h.height_au << "\n"
              << "Total Figures   : " << h.total_figures << "\n"
              << "  Rectangles    : " << doc.stats.rectangles << "\n"
              << "  Parallelograms: " << doc.stats.parallelograms << "\n"
              << "  Trapezoids    : " << doc.stats.trapezoids << "\n"
              << "Total Area (AU2): " << std::fixed << std::setprecision(2)
              << doc.total_area_au2() << "\n";

    if (dump_figures) {
        std::cout << "\n--- Decoded Stripes ---\n";
        for (const auto& s : doc.stripes) {
            std::cout << "Stripe " << s.stripe_index << " (y_origin=" << s.y_origin
                      << ", figures=" << s.figures.size() << "):\n";
            for (const auto& f : s.figures) {
                const char* kind = f.is_rectangle()
                                       ? "RECT"
                                       : (f.is_parallelogram() ? "PARA" : "TRAP");
                std::cout << "  [" << kind << "] y=[" << f.y_bot << "," << f.y_top
                          << "] bot=[" << f.x_bl << "," << f.x_br
                          << "] top=[" << f.x_tl << "," << f.x_tr << "]\n";
            }
        }
    }
    return 0;
}

int run_scan(const std::string& gds_path, const std::string& gen_batch_path,
             const std::string& out_dir) {
    auto scan = fracturing::BatchRunner::scan_gds(gds_path);
    std::cout << "=== GDSII File Scan ===\n"
              << "File         : " << gds_path << "\n"
              << "Library      : " << scan.library_name << "\n"
              << "DBU          : " << scan.dbu_um << " um\n"
              << "Top Cells    : ";
    for (size_t i = 0; i < scan.top_cells.size(); ++i) {
        if (i) std::cout << ", ";
        std::cout << scan.top_cells[i];
    }
    std::cout << "\nAll Cells    : " << scan.all_cells.size() << "\n"
              << "Layers Found : " << scan.layers.size() << "\n";
    for (const auto& l : scan.layers) {
        std::cout << "  - Layer " << l.layer << ":" << l.datatype
                  << " (elements=" << l.total_elements()
                  << ": boundary=" << l.boundary_count
                  << ", path=" << l.path_count
                  << ", box=" << l.box_count << ")\n";
    }

    if (!gen_batch_path.empty()) {
        auto cfg = fracturing::BatchRunner::generate_default_batch(
            gds_path, scan, out_dir.empty() ? "./mebes_out" : out_dir);
        std::ofstream ofs(gen_batch_path, std::ios::trunc);
        if (!ofs) {
            throw std::runtime_error("Failed to write batch file: " + gen_batch_path);
        }
        ofs << fracturing::BatchRunner::to_batch_text(cfg);
        std::cout << "\nGenerated batch file: " << gen_batch_path << "\n";
    }
    return 0;
}

int run_batch(const std::string& batch_path,
              const std::string& override_gds,
              const std::string& override_out_dir) {
    auto cfg = fracturing::BatchRunner::parse_batch_file(batch_path);
    if (!override_gds.empty()) cfg.input_gds_path = override_gds;
    if (!override_out_dir.empty()) cfg.output_dir = override_out_dir;

    std::cout << "=== Batch Fracturing Start ===\n"
              << "Batch File : " << batch_path << "\n"
              << "Input GDS  : " << cfg.input_gds_path << "\n"
              << "Output Dir : " << cfg.output_dir << "\n"
              << "Total Jobs : " << cfg.jobs.size() << "\n\n";

    auto results = fracturing::BatchRunner::run(cfg);
    size_t ok_count = 0;
    for (size_t i = 0; i < results.size(); ++i) {
        const auto& r = results[i];
        std::cout << "[" << (i + 1) << "/" << results.size() << "] Layer " << r.job.layer_spec
                  << " -> " << r.resolved_output_path << " : ";
        if (r.success) {
            ++ok_count;
            const auto& h = r.report.mebes.header;
            const auto& st = r.report.mebes.stats;
            std::cout << "OK (figures=" << h.total_figures
                      << " [R:" << st.rectangles << "/P:" << st.parallelograms
                      << "/T:" << st.trapezoids << "], stripes=" << h.num_stripes
                      << ", bytes=" << (static_cast<uint64_t>(h.total_sectors) *
                                        fracturing::kMebesSectorBytes)
                      << ")\n";
        } else {
            std::cout << "FAILED (" << r.error_message << ")\n";
        }
    }

    std::cout << "\n=== Batch Complete: " << ok_count << "/" << results.size()
              << " succeeded ===\n";
    return (ok_count == results.size()) ? 0 : 1;
}

int run_density_cli(const std::string& file_path, const std::string& out_txt_path,
                    int grid_n, double win_w_um = 0.0, double win_h_um = 0.0) {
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
        // Launching with no arguments opens the Fracturing GUI automatically!
        if (argc < 2) {
            fracturing::GuiServerOptions gui_opts;
            gui_opts.app_mode = fracturing::GuiAppMode::FractureOnly;
            return fracturing::GuiServer::run(gui_opts);
        }

        fracturing::ConversionConfig cfg;
        fracturing::GuiServerOptions gui_opts;
        gui_opts.app_mode = fracturing::GuiAppMode::FractureOnly;
        bool launch_gui = false;
        std::string inspect_path;
        bool dump_figures = false;
        std::string batch_path;
        std::string override_out_dir;
        std::string scan_path;
        std::string gen_batch_path;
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
            } else if (arg == "--gui") {
                launch_gui = true;
            } else if (arg == "--view") {
                gui_opts.initial_mebes_path = need_value(arg);
                gui_opts.app_mode = fracturing::GuiAppMode::ViewerOnly;
                launch_gui = true;
            } else if (arg == "--view-job") {
                gui_opts.initial_job_deck_path = need_value(arg);
                gui_opts.app_mode = fracturing::GuiAppMode::ViewerOnly;
                launch_gui = true;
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
                launch_gui = true;
            } else if (arg == "--no-browser") {
                gui_opts.open_browser = false;
                launch_gui = true;
            } else if (arg == "-b" || arg == "--batch") {
                batch_path = need_value(arg);
            } else if (arg == "--out-dir") {
                override_out_dir = need_value(arg);
            } else if (arg == "--scan") {
                scan_path = need_value(arg);
            } else if (arg == "--gen-batch") {
                gen_batch_path = need_value(arg);
            } else if (arg == "-i" || arg == "--input") {
                cfg.input_gds_path = need_value(arg);
            } else if (arg == "-o" || arg == "--output") {
                cfg.output_mebes_path = need_value(arg);
            } else if (arg == "-t" || arg == "--top") {
                cfg.top_cell = need_value(arg);
            } else if (arg == "-l" || arg == "--layer") {
                auto parsed = fracturing::BatchRunner::parse_layer_list(need_value(arg));
                cfg.layers.insert(cfg.layers.end(), parsed.begin(), parsed.end());
            } else if (arg == "-m" || arg == "--mode") {
                int m = std::stoi(need_value(arg));
                if (m == 4) cfg.mode = fracturing::MebesMode::Mode4;
                else if (m == 5) cfg.mode = fracturing::MebesMode::Mode5;
                else throw std::invalid_argument("MEBES mode must be 4 or 5");
            } else if (arg == "-a" || arg == "--au") {
                cfg.address_unit_um = std::stod(need_value(arg));
            } else if (arg == "--scale") {
                cfg.scale = std::stod(need_value(arg));
            } else if (arg == "--bias") {
                cfg.bias_um = std::stod(need_value(arg));
            } else if (arg == "--mirror-x") {
                cfg.mirror_x = true;
            } else if (arg == "--mirror-y") {
                cfg.mirror_y = true;
            } else if (arg == "-s" || arg == "--stripe") {
                cfg.stripe_height = static_cast<uint32_t>(std::stoul(need_value(arg)));
            } else if (arg == "-n" || arg == "--name") {
                cfg.pattern_name = need_value(arg);
            } else if (arg == "--no-merge") {
                cfg.merge_adjacent = false;
            } else if (arg == "--inspect") {
                inspect_path = need_value(arg);
            } else if (arg == "--dump-figures") {
                dump_figures = true;
            } else {
                throw std::invalid_argument("Unknown option: " + arg);
            }
        }

        if (launch_gui) {
            return fracturing::GuiServer::run(gui_opts);
        }
        if (!density_path.empty()) {
            return run_density_cli(density_path, density_out_path, density_grid,
                                   density_win_w, density_win_h);
        }
        if (!inspect_path.empty()) {
            return run_inspect(inspect_path, dump_figures);
        }
        if (!scan_path.empty()) {
            return run_scan(scan_path, gen_batch_path, override_out_dir);
        }
        if (!batch_path.empty()) {
            return run_batch(batch_path, cfg.input_gds_path, override_out_dir);
        }

        if (cfg.input_gds_path.empty() || cfg.output_mebes_path.empty()) {
            std::cerr << "Error: Both -i/--input and -o/--output are required for single mode.\n\n";
            print_usage(argv[0]);
            return 1;
        }

        auto report = fracturing::GdsToMebesPipeline::convert(cfg);
        const auto& h = report.mebes.header;
        const auto& st = report.mebes.stats;

        std::cout << "=== GDS -> MEBES Conversion Summary ===\n"
                  << "Library         : " << report.library_name << "\n"
                  << "Top Cell        : " << report.top_cell << "\n"
                  << "GDS DBU         : " << report.gds_dbu_um << " um\n"
                  << "MEBES Mode      : Mode " << static_cast<int>(h.mode) << "\n"
                  << "Address Unit    : " << h.address_unit_um() << " um (scale="
                  << report.coordinate_scale << ")\n"
                  << "Flattened Polys : " << report.polygon_count << "\n"
                  << "Fractured Traps : " << report.fractured_trapezoids << "\n"
                  << "Stripes         : " << h.num_stripes
                  << " (height=" << h.stripe_height << " AU)\n"
                  << "Output Figures  : " << h.total_figures
                  << " (Rect=" << st.rectangles
                  << ", Para=" << st.parallelograms
                  << ", Trap=" << st.trapezoids << ")\n"
                  << "Area (AU^2)     : input=" << std::fixed << std::setprecision(2)
                  << report.input_area_au2 << ", output=" << report.output_area_au2 << "\n"
                  << "Output File     : " << cfg.output_mebes_path
                  << " (" << h.total_sectors << " sectors / "
                  << (static_cast<uint64_t>(h.total_sectors) * fracturing::kMebesSectorBytes)
                  << " bytes)\n";
        return 0;
    } catch (const std::exception& ex) {
        std::cerr << "Error: " << ex.what() << "\n";
        return 1;
    }
}

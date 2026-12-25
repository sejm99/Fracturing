#include "fracturing/mebes_reader.hpp"
#include "fracturing/pipeline.hpp"

#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <string>

namespace {

void print_usage(const char* prog) {
    std::cout
        << "gds2mebes - GDSII to MEBES (Mode 4/5) Fracturing Tool\n\n"
        << "Usage:\n"
        << "  Convert: " << prog << " -i <input.gds> -o <output.mebes> [options]\n"
        << "  Inspect: " << prog << " --inspect <file.mebes> [--dump-figures]\n\n"
        << "Options:\n"
        << "  -i, --input <path>      Input GDSII file path\n"
        << "  -o, --output <path>     Output MEBES file path\n"
        << "  -t, --top <cell>        Top cell name (default: auto-detect)\n"
        << "  -l, --layer <L[:DT]>    Layer filter, repeatable (e.g. -l 1:0 -l 2)\n"
        << "  -m, --mode <4|5>        MEBES format mode (default: 5)\n"
        << "  -a, --au <um>           Address unit in micrometers (default: 0.001 = 1 nm)\n"
        << "  -s, --stripe <au>       Stripe height in AU (default: 1024)\n"
        << "  -n, --name <pattern>    Pattern name stored in MEBES header\n"
        << "      --no-merge          Disable vertical trapezoid coalescing\n"
        << "      --inspect <path>    Inspect an existing MEBES file\n"
        << "      --dump-figures      Print decoded figures when using --inspect\n"
        << "  -h, --help              Show this help message\n";
}

fracturing::LayerFilter parse_layer_spec(const std::string& spec) {
    fracturing::LayerFilter f;
    auto colon = spec.find(':');
    if (colon == std::string::npos) {
        f.layer = static_cast<int16_t>(std::stoi(spec));
    } else {
        f.layer = static_cast<int16_t>(std::stoi(spec.substr(0, colon)));
        std::string dt_str = spec.substr(colon + 1);
        if (!dt_str.empty() && dt_str != "*") {
            f.datatype = static_cast<int16_t>(std::stoi(dt_str));
        }
    }
    return f;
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

} // namespace

int main(int argc, char** argv) {
    try {
        if (argc < 2) {
            print_usage(argv[0]);
            return 1;
        }

        fracturing::ConversionConfig cfg;
        std::string inspect_path;
        bool dump_figures = false;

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
            } else if (arg == "-i" || arg == "--input") {
                cfg.input_gds_path = need_value(arg);
            } else if (arg == "-o" || arg == "--output") {
                cfg.output_mebes_path = need_value(arg);
            } else if (arg == "-t" || arg == "--top") {
                cfg.top_cell = need_value(arg);
            } else if (arg == "-l" || arg == "--layer") {
                cfg.layers.push_back(parse_layer_spec(need_value(arg)));
            } else if (arg == "-m" || arg == "--mode") {
                int m = std::stoi(need_value(arg));
                if (m == 4) cfg.mode = fracturing::MebesMode::Mode4;
                else if (m == 5) cfg.mode = fracturing::MebesMode::Mode5;
                else throw std::invalid_argument("MEBES mode must be 4 or 5");
            } else if (arg == "-a" || arg == "--au") {
                cfg.address_unit_um = std::stod(need_value(arg));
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

        if (!inspect_path.empty()) {
            return run_inspect(inspect_path, dump_figures);
        }

        if (cfg.input_gds_path.empty() || cfg.output_mebes_path.empty()) {
            std::cerr << "Error: Both -i/--input and -o/--output are required.\n\n";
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

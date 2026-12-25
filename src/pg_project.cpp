#include "fracturing/pg_project.hpp"

#include "fracturing/batch_runner.hpp"
#include "fracturing/gds_flattener.hpp"
#include "fracturing/gds_reader.hpp"
#include "fracturing/oasis_io.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <limits>
#include <map>
#include <sstream>
#include <stdexcept>

namespace fracturing {

namespace {

// Standard FIPS 180-4 SHA-256 (zero external dependencies)
class Sha256 {
public:
    Sha256() { reset(); }

    void reset() {
        h_ = {0x6a09e667u, 0xbb67ae85u, 0x3c6ef372u, 0xa54ff53au,
              0x510e527fu, 0x9b05688cu, 0x1f83d9abu, 0x5be0cd19u};
        buf_len_ = 0;
        total_bits_ = 0;
    }

    void update(const uint8_t* data, size_t len) {
        for (size_t i = 0; i < len; ++i) {
            buf_[buf_len_++] = data[i];
            if (buf_len_ == 64) {
                compress(buf_.data());
                total_bits_ += 512;
                buf_len_ = 0;
            }
        }
    }

    std::string final_hex() {
        total_bits_ += static_cast<uint64_t>(buf_len_) * 8;
        buf_[buf_len_++] = 0x80;
        if (buf_len_ > 56) {
            while (buf_len_ < 64) buf_[buf_len_++] = 0;
            compress(buf_.data());
            buf_len_ = 0;
        }
        while (buf_len_ < 56) buf_[buf_len_++] = 0;
        for (int i = 7; i >= 0; --i) {
            buf_[buf_len_++] = static_cast<uint8_t>((total_bits_ >> (i * 8)) & 0xFFu);
        }
        compress(buf_.data());

        std::ostringstream oss;
        oss << std::hex << std::setfill('0');
        for (uint32_t w : h_) {
            oss << std::setw(8) << w;
        }
        return oss.str();
    }

private:
    static inline uint32_t rotr(uint32_t x, uint32_t n) { return (x >> n) | (x << (32 - n)); }

    void compress(const uint8_t block[64]) {
        static constexpr uint32_t k[64] = {
            0x428a2f98u, 0x71374491u, 0xb5c0fbcfu, 0xe9b5dba5u, 0x3956c25bu, 0x59f111f1u, 0x923f82a4u, 0xab1c5ed5u,
            0xd807aa98u, 0x12835b01u, 0x243185beu, 0x550c7dc3u, 0x72be5d74u, 0x80deb1feu, 0x9bdc06a7u, 0xc19bf174u,
            0xe49b69c1u, 0xefbe4786u, 0x0fc19dc6u, 0x240ca1ccu, 0x2de92c6fu, 0x4a7484aau, 0x5cb0a9dcu, 0x76f988dau,
            0x983e5152u, 0xa831c66du, 0xb00327c8u, 0xbf597fc7u, 0xc6e00bf3u, 0xd5a79147u, 0x06ca6351u, 0x14292967u,
            0x27b70a85u, 0x2e1b2138u, 0x4d2c6dfcu, 0x53380d13u, 0x650a7354u, 0x766a0abbu, 0x81c2c92eu, 0x92722c85u,
            0xa2bfe8a1u, 0xa81a664bu, 0xc24b8b70u, 0xc76c51a3u, 0xd192e819u, 0xd6990624u, 0xf40e3585u, 0x106aa070u,
            0x19a4c116u, 0x1e376c08u, 0x2748774cu, 0x34b0bcb5u, 0x391c0cb3u, 0x4ed8aa4au, 0x5b9cca4fu, 0x682e6ff3u,
            0x748f82eeu, 0x78a5636fu, 0x84c87814u, 0x8cc70208u, 0x90befffau, 0xa4506cebu, 0xbef9a3f7u, 0xc67178f2u
        };

        uint32_t w[64];
        for (int i = 0; i < 16; ++i) {
            w[i] = (static_cast<uint32_t>(block[i * 4]) << 24) |
                   (static_cast<uint32_t>(block[i * 4 + 1]) << 16) |
                   (static_cast<uint32_t>(block[i * 4 + 2]) << 8) |
                   static_cast<uint32_t>(block[i * 4 + 3]);
        }
        for (int i = 16; i < 64; ++i) {
            uint32_t s0 = rotr(w[i - 15], 7) ^ rotr(w[i - 15], 18) ^ (w[i - 15] >> 3);
            uint32_t s1 = rotr(w[i - 2], 17) ^ rotr(w[i - 2], 19) ^ (w[i - 2] >> 10);
            w[i] = w[i - 16] + s0 + w[i - 7] + s1;
        }

        uint32_t a = h_[0], b = h_[1], c = h_[2], d = h_[3];
        uint32_t e = h_[4], f = h_[5], g = h_[6], hh = h_[7];

        for (int i = 0; i < 64; ++i) {
            uint32_t S1 = rotr(e, 6) ^ rotr(e, 11) ^ rotr(e, 25);
            uint32_t ch = (e & f) ^ ((~e) & g);
            uint32_t temp1 = hh + S1 + ch + k[i] + w[i];
            uint32_t S0 = rotr(a, 2) ^ rotr(a, 13) ^ rotr(a, 22);
            uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
            uint32_t temp2 = S0 + maj;

            hh = g;
            g = f;
            f = e;
            e = d + temp1;
            d = c;
            c = b;
            b = a;
            a = temp1 + temp2;
        }

        h_[0] += a; h_[1] += b; h_[2] += c; h_[3] += d;
        h_[4] += e; h_[5] += f; h_[6] += g; h_[7] += hh;
    }

    std::array<uint32_t, 8> h_{};
    std::array<uint8_t, 64> buf_{};
    size_t buf_len_ = 0;
    uint64_t total_bits_ = 0;
};

std::string json_esc(const std::string& s) {
    std::string out;
    out.reserve(s.size() + 8);
    for (unsigned char c : s) {
        switch (c) {
            case '"':  out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\b': out += "\\b"; break;
            case '\f': out += "\\f"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (c < 0x20) {
                    char buf[8];
                    std::snprintf(buf, sizeof(buf), "\\u%04x", c);
                    out += buf;
                } else {
                    out.push_back(static_cast<char>(c));
                }
        }
    }
    return out;
}

std::string html_esc(const std::string& s) {
    std::string out;
    out.reserve(s.size() + 8);
    for (char c : s) {
        switch (c) {
            case '&': out += "&amp;"; break;
            case '<': out += "&lt;"; break;
            case '>': out += "&gt;"; break;
            case '"': out += "&quot;"; break;
            default:  out.push_back(c); break;
        }
    }
    return out;
}

std::string lower_ext(const std::string& path) {
    std::string ext = std::filesystem::path(path).extension().string();
    for (char& c : ext) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return ext;
}

} // namespace

std::string PgWorkEngine::sha256_bytes(const uint8_t* data, size_t len) {
    Sha256 h;
    if (data && len > 0) h.update(data, len);
    return h.final_hex();
}

std::string PgWorkEngine::sha256_file(const std::string& path) {
    std::ifstream ifs(path, std::ios::binary);
    if (!ifs) {
        throw std::runtime_error("Cannot open file for SHA-256: " + path);
    }
    Sha256 h;
    std::array<uint8_t, 65536> buf{};
    while (ifs) {
        ifs.read(reinterpret_cast<char*>(buf.data()), static_cast<std::streamsize>(buf.size()));
        std::streamsize n = ifs.gcount();
        if (n > 0) h.update(buf.data(), static_cast<size_t>(n));
    }
    return h.final_hex();
}

TapeInQaReport PgWorkEngine::inspect_db(const std::string& path,
                                        double check_grid_um,
                                        const std::string& top_cell) {
    if (!std::filesystem::exists(path)) {
        throw std::runtime_error("DB file not found: " + path);
    }
    if (check_grid_um <= 0.0) check_grid_um = 0.001;

    TapeInQaReport rep;
    rep.file_path = path;
    rep.file_name = std::filesystem::path(path).filename().string();
    rep.file_size_bytes = static_cast<uint64_t>(std::filesystem::file_size(path));
    rep.sha256_hex = sha256_file(path);
    rep.check_grid_um = check_grid_um;

    std::vector<Polygon> polys;
    const std::string ext = lower_ext(path);
    if (ext == ".oas" || ext == ".oasis") {
        rep.format = "OASIS";
        OasisDocument doc = OasisIO::read_file(path);
        rep.top_cell = doc.top_cell;
        rep.all_cells.push_back(doc.top_cell);
        rep.db_unit_um = (doc.unit_per_um > 0.0) ? (1.0 / doc.unit_per_um) : 0.001;
        polys = std::move(doc.polygons);
    } else {
        rep.format = "GDSII";
        GdsLibrary lib = GdsReader::read_file(path);
        rep.db_unit_um = lib.dbu_in_meters * 1e6;
        if (rep.db_unit_um <= 0.0) rep.db_unit_um = 0.001;
        for (const auto& cell : lib.structures) {
            rep.all_cells.push_back(cell.name);
        }
        FlattenOptions fopts;
        fopts.top_cell = top_cell;
        fopts.coordinate_scale = rep.db_unit_um; // convert DBU -> um
        polys = GdsFlattener::flatten(lib, fopts);
        if (!top_cell.empty()) {
            rep.top_cell = top_cell;
        } else if (!lib.structures.empty()) {
            auto scan = BatchRunner::scan_gds(path);
            rep.top_cell = scan.top_cells.empty() ? lib.structures.front().name : scan.top_cells.front();
        }
    }

    std::map<std::pair<int16_t, int16_t>, TapeInLayerInfo> lmap;
    double g_min_x = std::numeric_limits<double>::infinity();
    double g_min_y = std::numeric_limits<double>::infinity();
    double g_max_x = -std::numeric_limits<double>::infinity();
    double g_max_y = -std::numeric_limits<double>::infinity();

    for (const auto& p : polys) {
        if (p.vertices.size() < 3) continue;
        auto key = std::make_pair(p.layer, p.datatype);
        auto& info = lmap[key];
        if (info.empty) {
            info.layer = p.layer;
            info.datatype = p.datatype;
            info.min_x_um = std::numeric_limits<double>::infinity();
            info.min_y_um = std::numeric_limits<double>::infinity();
            info.max_x_um = -std::numeric_limits<double>::infinity();
            info.max_y_um = -std::numeric_limits<double>::infinity();
            info.empty = false;
        }
        info.polygon_count++;
        rep.total_polygons++;

        for (const auto& v : p.vertices) {
            info.vertex_count++;
            info.min_x_um = std::min(info.min_x_um, v.x);
            info.min_y_um = std::min(info.min_y_um, v.y);
            info.max_x_um = std::max(info.max_x_um, v.x);
            info.max_y_um = std::max(info.max_y_um, v.y);
            g_min_x = std::min(g_min_x, v.x);
            g_min_y = std::min(g_min_y, v.y);
            g_max_x = std::max(g_max_x, v.x);
            g_max_y = std::max(g_max_y, v.y);

            const double gx = v.x / check_grid_um;
            const double gy = v.y / check_grid_um;
            const double ex = std::abs(gx - std::round(gx));
            const double ey = std::abs(gy - std::round(gy));
            const double err_grid = std::max(ex, ey);
            if (err_grid > 1e-4) {
                info.offgrid_vertices++;
                rep.total_offgrid_vertices++;
                const double err_nm = err_grid * check_grid_um * 1000.0;
                info.max_offgrid_nm = std::max(info.max_offgrid_nm, err_nm);
                rep.max_offgrid_nm = std::max(rep.max_offgrid_nm, err_nm);
            }
        }
    }

    if (std::isfinite(g_min_x)) {
        rep.chip_min_x_um = g_min_x;
        rep.chip_min_y_um = g_min_y;
        rep.chip_max_x_um = g_max_x;
        rep.chip_max_y_um = g_max_y;
        rep.chip_width_um = std::max(0.0, g_max_x - g_min_x);
        rep.chip_height_um = std::max(0.0, g_max_y - g_min_y);
    }

    for (auto& [k, v] : lmap) {
        rep.layers.push_back(v);
    }

    if (rep.total_polygons == 0) {
        rep.warnings.push_back("Empty DB: no valid polygons found.");
    }
    if (rep.total_offgrid_vertices > 0) {
        std::ostringstream ws;
        ws << std::fixed << std::setprecision(3)
           << "Off-grid vertices detected: " << rep.total_offgrid_vertices
           << " pts (max error " << rep.max_offgrid_nm << " nm on "
           << check_grid_um << " um grid).";
        rep.warnings.push_back(ws.str());
    }

    rep.passed = (rep.total_polygons > 0 && rep.total_offgrid_vertices == 0);
    return rep;
}

std::string PgWorkEngine::format_tapein_text_report(const TapeInQaReport& rep) {
    std::ostringstream oss;
    oss << "====================================================================\n";
    oss << "  Mask Studio — Stage 1: Incoming DB Tape-in QA Report\n";
    oss << "  DB HiTek Mask Team — Jung-Min Seo (jungmin.seo@dbhitek.com / sejm21@gmail.com)\n";
    oss << "====================================================================\n";
    oss << "File Name        : " << rep.file_name << "\n";
    oss << "File Path        : " << rep.file_path << "\n";
    oss << "Format           : " << rep.format << "\n";
    oss << "File Size        : " << rep.file_size_bytes << " bytes\n";
    oss << "SHA-256 Checksum : " << rep.sha256_hex << "\n";
    oss << "Top Cell         : " << rep.top_cell << " (Total Cells: " << rep.all_cells.size() << ")\n";
    oss << std::fixed << std::setprecision(6);
    oss << "DB Unit          : " << rep.db_unit_um << " um\n";
    oss << "QA Check Grid    : " << rep.check_grid_um << " um\n";
    oss << std::fixed << std::setprecision(4);
    oss << "Chip BBox (1X)   : (" << rep.chip_min_x_um << ", " << rep.chip_min_y_um << ") ~ ("
        << rep.chip_max_x_um << ", " << rep.chip_max_y_um << ") um\n";
    oss << "Chip Size (1X)   : " << rep.chip_width_um << " x " << rep.chip_height_um << " um\n";
    oss << "Total Polygons   : " << rep.total_polygons << "\n";
    oss << "Off-grid Check   : " << (rep.total_offgrid_vertices == 0 ? "PASS (0 pts)" : "WARN")
        << " (off-grid vertices=" << rep.total_offgrid_vertices
        << ", max=" << std::setprecision(3) << rep.max_offgrid_nm << " nm)\n";
    oss << "Overall Status   : " << (rep.passed ? "PASS" : "CHECK REQUIRED") << "\n";
    oss << "--------------------------------------------------------------------\n";
    oss << "Layer:DT   | Polygons   | Vertices   | Off-grid | MaxErr(nm) | Size (W x H um)\n";
    oss << "--------------------------------------------------------------------\n";
    for (const auto& L : rep.layers) {
        std::ostringstream ldt;
        ldt << L.layer << ":" << L.datatype;
        oss << std::left << std::setw(10) << ldt.str() << " | "
            << std::right << std::setw(10) << L.polygon_count << " | "
            << std::setw(10) << L.vertex_count << " | "
            << std::setw(8) << L.offgrid_vertices << " | "
            << std::setw(10) << std::fixed << std::setprecision(3) << L.max_offgrid_nm << " | "
            << std::setprecision(3) << (L.max_x_um - L.min_x_um) << " x " << (L.max_y_um - L.min_y_um) << "\n";
    }
    if (!rep.warnings.empty()) {
        oss << "--------------------------------------------------------------------\n";
        oss << "Warnings:\n";
        for (const auto& w : rep.warnings) {
            oss << "  - " << w << "\n";
        }
    }
    oss << "====================================================================\n";
    return oss.str();
}

std::string PgWorkEngine::tapein_to_json(const TapeInQaReport& rep) {
    std::ostringstream oss;
    oss << "{"
        << "\"file_path\":\"" << json_esc(rep.file_path) << "\","
        << "\"file_name\":\"" << json_esc(rep.file_name) << "\","
        << "\"format\":\"" << json_esc(rep.format) << "\","
        << "\"file_size_bytes\":" << rep.file_size_bytes << ","
        << "\"sha256\":\"" << json_esc(rep.sha256_hex) << "\","
        << "\"top_cell\":\"" << json_esc(rep.top_cell) << "\","
        << "\"cell_count\":" << rep.all_cells.size() << ","
        << "\"db_unit_um\":" << rep.db_unit_um << ","
        << "\"check_grid_um\":" << rep.check_grid_um << ","
        << "\"chip_bbox_um\":[" << rep.chip_min_x_um << "," << rep.chip_min_y_um << ","
        << rep.chip_max_x_um << "," << rep.chip_max_y_um << "],"
        << "\"chip_width_um\":" << rep.chip_width_um << ","
        << "\"chip_height_um\":" << rep.chip_height_um << ","
        << "\"total_polygons\":" << rep.total_polygons << ","
        << "\"total_offgrid_vertices\":" << rep.total_offgrid_vertices << ","
        << "\"max_offgrid_nm\":" << rep.max_offgrid_nm << ","
        << "\"passed\":" << (rep.passed ? "true" : "false") << ","
        << "\"layers\":[";
    for (size_t i = 0; i < rep.layers.size(); ++i) {
        if (i) oss << ",";
        const auto& L = rep.layers[i];
        oss << "{\"layer\":" << L.layer
            << ",\"datatype\":" << L.datatype
            << ",\"polygons\":" << L.polygon_count
            << ",\"vertices\":" << L.vertex_count
            << ",\"offgrid_vertices\":" << L.offgrid_vertices
            << ",\"max_offgrid_nm\":" << L.max_offgrid_nm
            << ",\"width_um\":" << (L.max_x_um - L.min_x_um)
            << ",\"height_um\":" << (L.max_y_um - L.min_y_um)
            << "}";
    }
    oss << "],\"warnings\":[";
    for (size_t i = 0; i < rep.warnings.size(); ++i) {
        if (i) oss << ",";
        oss << "\"" << json_esc(rep.warnings[i]) << "\"";
    }
    oss << "],\"report_text\":\"" << json_esc(format_tapein_text_report(rep)) << "\"}";
    return oss.str();
}

ReticleMapResult PgWorkEngine::compute_reticle_map(const ReticleMapConfig& cfg) {
    ReticleMapResult res;
    const double scale = (cfg.scale > 0.0) ? cfg.scale : 4.0;
    const double field_w = (cfg.field_w_um > 0.0) ? cfg.field_w_um : ((cfg.preset == "step5x") ? 100000.0 : 104000.0);
    const double field_h = (cfg.field_h_um > 0.0) ? cfg.field_h_um : ((cfg.preset == "step5x") ? 100000.0 : 132000.0);
    const double pell_w = (cfg.pellicle_w_um > 0.0) ? cfg.pellicle_w_um : 110000.0;
    const double pell_h = (cfg.pellicle_h_um > 0.0) ? cfg.pellicle_h_um : 138000.0;

    res.reticle_chip_w_um = std::max(1.0, cfg.chip_w_um * scale);
    res.reticle_chip_h_um = std::max(1.0, cfg.chip_h_um * scale);
    res.pitch_x_um = std::max(1.0, (cfg.chip_w_um + std::max(0.0, cfg.scribe_x_um)) * scale);
    res.pitch_y_um = std::max(1.0, (cfg.chip_h_um + std::max(0.0, cfg.scribe_y_um)) * scale);

    if (cfg.cols > 0) {
        res.cols = cfg.cols;
    } else {
        res.cols = std::max(1, static_cast<int>(std::floor(field_w / res.pitch_x_um)));
    }
    if (cfg.rows > 0) {
        res.rows = cfg.rows;
    } else {
        res.rows = std::max(1, static_cast<int>(std::floor(field_h / res.pitch_y_um)));
    }

    res.total_dies = res.cols * res.rows;
    res.array_w_um = res.cols * res.pitch_x_um;
    res.array_h_um = res.rows * res.pitch_y_um;
    res.start_x_um = cfg.offset_x_um - res.array_w_um * 0.5;
    res.start_y_um = cfg.offset_y_um - res.array_h_um * 0.5;

    const double max_abs_x = std::max(std::abs(res.start_x_um), std::abs(res.start_x_um + res.array_w_um));
    const double max_abs_y = std::max(std::abs(res.start_y_um), std::abs(res.start_y_um + res.array_h_um));

    res.field_margin_x_um = field_w * 0.5 - max_abs_x;
    res.field_margin_y_um = field_h * 0.5 - max_abs_y;
    res.pellicle_margin_x_um = pell_w * 0.5 - max_abs_x;
    res.pellicle_margin_y_um = pell_h * 0.5 - max_abs_y;

    res.fits_exposure_field = (res.field_margin_x_um >= -1e-6 && res.field_margin_y_um >= -1e-6);
    res.fits_pellicle_zone = (res.pellicle_margin_x_um >= -1e-6 && res.pellicle_margin_y_um >= -1e-6);

    if (!res.fits_exposure_field) {
        res.warnings.push_back("Array exceeds scanner exposure field! Reduce Cols/Rows or Offset.");
    }
    if (!res.fits_pellicle_zone) {
        res.warnings.push_back("Array violates Pellicle Keep-Out Zone (110x138 mm)!");
    }

    for (int r = 0; r < res.rows; ++r) {
        for (int c = 0; c < res.cols; ++c) {
            res.die_origins.emplace_back(res.start_x_um + c * res.pitch_x_um,
                                         res.start_y_um + r * res.pitch_y_um);
        }
    }
    return res;
}

std::string PgWorkEngine::generate_job_deck_text(const ReticleMapConfig& cfg,
                                                 const ReticleMapResult& res) {
    std::string pat = cfg.pattern_file.empty() ? "MASK_CHIP_01.01" : cfg.pattern_file;
    if (!BatchRunner::is_valid_mebes_filename(pat)) {
        pat = BatchRunner::format_mebes_filename(pat, "01");
    }
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(3);
    oss << "# Generated by Mask Studio — Stage 2 Reticle Map\n";
    oss << "# Product: " << cfg.product_name << " (" << cfg.revision << "), Scale: " << cfg.scale << "X\n";
    oss << "TITLE " << cfg.product_name << "_" << cfg.revision << "\n";
    oss << "PLATESIZE 6\n";
    oss << "MODE 5\n";
    oss << "ADDRESS 0.001\n";
    oss << "ROW 1\n";
    oss << "  ARRAY " << pat << " " << res.start_x_um << " " << res.start_y_um << " "
        << res.cols << " " << res.rows << " " << res.pitch_x_um << " " << res.pitch_y_um << "\n";
    oss << "ENDROW\n";
    return oss.str();
}

std::string PgWorkEngine::generate_map_sheet_html(const ReticleMapConfig& cfg,
                                                  const ReticleMapResult& res) {
    const double plate = (cfg.plate_size_um > 0.0) ? cfg.plate_size_um : 152400.0;
    const double field_w = (cfg.field_w_um > 0.0) ? cfg.field_w_um : ((cfg.preset == "step5x") ? 100000.0 : 104000.0);
    const double field_h = (cfg.field_h_um > 0.0) ? cfg.field_h_um : ((cfg.preset == "step5x") ? 100000.0 : 132000.0);
    const double pell_w = (cfg.pellicle_w_um > 0.0) ? cfg.pellicle_w_um : 110000.0;
    const double pell_h = (cfg.pellicle_h_um > 0.0) ? cfg.pellicle_h_um : 138000.0;

    // SVG coordinate mapping: plate [-76200, +76200] -> SVG [40, 560] (520x520 px)
    const double svg_size = 600.0;
    const double margin = 40.0;
    const double s = (svg_size - 2.0 * margin) / plate;
    auto sx = [&](double um) { return svg_size * 0.5 + um * s; };
    auto sy = [&](double um) { return svg_size * 0.5 - um * s; };

    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2);
    oss << "<!DOCTYPE html><html lang=\"ko\"><head><meta charset=\"utf-8\">"
        << "<title>Reticle Map Sheet — " << html_esc(cfg.product_name) << "</title>"
        << "<style>body{font-family:system-ui,sans-serif;background:#0b1120;color:#e2e8f0;margin:24px;}"
        << ".wrap{max-width:980px;margin:0 auto;background:#111827;border:1px solid #263248;border-radius:10px;padding:20px;}"
        << ".grid{display:grid;grid-template-columns:1.2fr 1fr;gap:20px;align-items:start;}"
        << "table{width:100%;border-collapse:collapse;font-size:12.5px;}"
        << "th,td{border-bottom:1px solid #263248;padding:6px 8px;text-align:left;}"
        << "th{color:#94a3b8;font-weight:600;}"
        << ".ok{color:#4ade80;font-weight:700;}.bad{color:#f87171;font-weight:700;}"
        << "@media print{body{background:#fff;color:#000;}.wrap{background:#fff;border-color:#ccc;}}</style></head><body>"
        << "<div class=\"wrap\">"
        << "<h2 style=\"margin:0 0 4px;color:#38bdf8;\">Mask Studio — 6\" Reticle Shot Map Sheet</h2>"
        << "<div style=\"color:#94a3b8;font-size:12px;margin-bottom:16px;\">Product: <b>" << html_esc(cfg.product_name)
        << "</b> · Rev: <b>" << html_esc(cfg.revision) << "</b> · Scale: <b>" << cfg.scale << "X</b> · Preset: <b>"
        << html_esc(cfg.preset) << "</b></div>"
        << "<div class=\"grid\"><div>"
        << "<svg viewBox=\"0 0 600 600\" style=\"width:100%;background:#060a12;border:1px solid #263248;border-radius:8px;\">"
        // 6" Plate
        << "<rect x=\"" << sx(-plate * 0.5) << "\" y=\"" << sy(plate * 0.5) << "\" width=\"" << (plate * s)
        << "\" height=\"" << (plate * s) << "\" fill=\"none\" stroke=\"#94a3b8\" stroke-width=\"1.8\" stroke-dasharray=\"6 4\"/>"
        << "<text x=\"" << (sx(-plate * 0.5) + 6) << "\" y=\"" << (sy(plate * 0.5) + 14) << "\" fill=\"#cbd5e1\" font-size=\"11\">6\" Plate (152.4×152.4 mm)</text>"
        // Pellicle
        << "<rect x=\"" << sx(-pell_w * 0.5) << "\" y=\"" << sy(pell_h * 0.5) << "\" width=\"" << (pell_w * s)
        << "\" height=\"" << (pell_h * s) << "\" fill=\"none\" stroke=\"#fbbf24\" stroke-width=\"1.4\" stroke-dasharray=\"5 3\"/>"
        << "<text x=\"" << (sx(-pell_w * 0.5) + 6) << "\" y=\"" << (sy(pell_h * 0.5) + 14) << "\" fill=\"#fde68a\" font-size=\"10.5\">Pellicle (110×138 mm)</text>"
        // Exposure Field
        << "<rect x=\"" << sx(-field_w * 0.5) << "\" y=\"" << sy(field_h * 0.5) << "\" width=\"" << (field_w * s)
        << "\" height=\"" << (field_h * s) << "\" fill=\"rgba(56,189,248,0.05)\" stroke=\"#38bdf8\" stroke-width=\"1.6\"/>"
        << "<text x=\"" << (sx(-field_w * 0.5) + 6) << "\" y=\"" << (sy(field_h * 0.5) + 14) << "\" fill=\"#7dd3fc\" font-size=\"10.5\">Exposure Field ("
        << (field_w / 1000.0) << "×" << (field_h / 1000.0) << " mm)</text>";

    // Alignment Crosses
    for (auto [ax, ay] : std::array<std::pair<double, double>, 4>{{{-68000, 0}, {68000, 0}, {0, -68000}, {0, 68000}}}) {
        oss << "<line x1=\"" << (sx(ax) - 6) << "\" y1=\"" << sy(ay) << "\" x2=\"" << (sx(ax) + 6) << "\" y2=\"" << sy(ay) << "\" stroke=\"#4ade80\" stroke-width=\"1.5\"/>"
            << "<line x1=\"" << sx(ax) << "\" y1=\"" << (sy(ay) - 6) << "\" x2=\"" << sx(ax) << "\" y2=\"" << (sy(ay) + 6) << "\" stroke=\"#4ade80\" stroke-width=\"1.5\"/>";
    }

    // Dies
    for (int r = 0; r < res.rows; ++r) {
        for (int c = 0; c < res.cols; ++c) {
            const double dx = res.start_x_um + c * res.pitch_x_um;
            const double dy = res.start_y_um + r * res.pitch_y_um;
            const double rx = sx(dx);
            const double ry = sy(dy + res.pitch_y_um);
            const double rw = res.pitch_x_um * s;
            const double rh = res.pitch_y_um * s;
            oss << "<rect x=\"" << rx << "\" y=\"" << ry << "\" width=\"" << rw << "\" height=\"" << rh
                << "\" fill=\"rgba(167,139,250,0.20)\" stroke=\"#a78bfa\" stroke-width=\"1.2\"/>";
            if (rw > 26 && rh > 14) {
                oss << "<text x=\"" << (rx + rw * 0.5) << "\" y=\"" << (ry + rh * 0.5 + 4)
                    << "\" text-anchor=\"middle\" fill=\"#e9d5ff\" font-size=\"10\">"
                    << (c + 1) << "," << (r + 1) << "</text>";
            }
        }
    }

    oss << "</svg></div><div><table>"
        << "<tr><th>Chip Size (1X)</th><td>" << cfg.chip_w_um << " × " << cfg.chip_h_um << " µm</td></tr>"
        << "<tr><th>Scribe Lane (1X)</th><td>" << cfg.scribe_x_um << " × " << cfg.scribe_y_um << " µm</td></tr>"
        << "<tr><th>Reticle Pitch (" << cfg.scale << "X)</th><td>" << res.pitch_x_um << " × " << res.pitch_y_um << " µm</td></tr>"
        << "<tr><th>Die Array (Cols × Rows)</th><td><b>" << res.cols << " × " << res.rows << " (" << res.total_dies << " dies)</b></td></tr>"
        << "<tr><th>Total Array Size</th><td>" << (res.array_w_um / 1000.0) << " × " << (res.array_h_um / 1000.0) << " mm</td></tr>"
        << "<tr><th>Array Origin (BL)</th><td>(" << res.start_x_um << ", " << res.start_y_um << ") µm</td></tr>"
        << "<tr><th>Exposure Field Check</th><td class=\"" << (res.fits_exposure_field ? "ok" : "bad") << "\">"
        << (res.fits_exposure_field ? "PASS" : "OUT-OF-FIELD")
        << " (margin " << (res.field_margin_x_um / 1000.0) << " / " << (res.field_margin_y_um / 1000.0) << " mm)</td></tr>"
        << "<tr><th>Pellicle Keep-Out</th><td class=\"" << (res.fits_pellicle_zone ? "ok" : "bad") << "\">"
        << (res.fits_pellicle_zone ? "PASS" : "VIOLATION")
        << " (margin " << (res.pellicle_margin_x_um / 1000.0) << " / " << (res.pellicle_margin_y_um / 1000.0) << " mm)</td></tr>"
        << "</table>"
        << "<div style=\"margin-top:14px;font-size:11px;color:#64748b;\">© 2026 DB HiTek Mask Team — Jung-Min Seo (jungmin.seo@dbhitek.com / sejm21@gmail.com)</div>"
        << "</div></div></div></body></html>\n";
    return oss.str();
}

std::string PgWorkEngine::reticle_map_to_json(const ReticleMapConfig& cfg,
                                              const ReticleMapResult& res) {
    std::ostringstream oss;
    oss << "{"
        << "\"reticle_chip_w_um\":" << res.reticle_chip_w_um << ","
        << "\"reticle_chip_h_um\":" << res.reticle_chip_h_um << ","
        << "\"pitch_x_um\":" << res.pitch_x_um << ","
        << "\"pitch_y_um\":" << res.pitch_y_um << ","
        << "\"cols\":" << res.cols << ","
        << "\"rows\":" << res.rows << ","
        << "\"total_dies\":" << res.total_dies << ","
        << "\"array_w_um\":" << res.array_w_um << ","
        << "\"array_h_um\":" << res.array_h_um << ","
        << "\"start_x_um\":" << res.start_x_um << ","
        << "\"start_y_um\":" << res.start_y_um << ","
        << "\"fits_exposure_field\":" << (res.fits_exposure_field ? "true" : "false") << ","
        << "\"fits_pellicle_zone\":" << (res.fits_pellicle_zone ? "true" : "false") << ","
        << "\"field_margin_x_um\":" << res.field_margin_x_um << ","
        << "\"field_margin_y_um\":" << res.field_margin_y_um << ","
        << "\"pellicle_margin_x_um\":" << res.pellicle_margin_x_um << ","
        << "\"pellicle_margin_y_um\":" << res.pellicle_margin_y_um << ","
        << "\"warnings\":[";
    for (size_t i = 0; i < res.warnings.size(); ++i) {
        if (i) oss << ",";
        oss << "\"" << json_esc(res.warnings[i]) << "\"";
    }
    oss << "],\"job_deck_text\":\"" << json_esc(generate_job_deck_text(cfg, res)) << "\","
        << "\"map_sheet_html\":\"" << json_esc(generate_map_sheet_html(cfg, res)) << "\"}";
    return oss.str();
}

} // namespace fracturing

#include "fracturing/gui_server.hpp"

#include "fracturing/batch_runner.hpp"
#include "fracturing/density.hpp"
#include "fracturing/gds_flattener.hpp"
#include "fracturing/gds_reader.hpp"
#include "fracturing/job_deck.hpp"
#include "fracturing/mebes_reader.hpp"
#include "fracturing/boolean_ops.hpp"
#include "fracturing/gds_writer.hpp"
#include "fracturing/oasis_io.hpp"
#include "fracturing/pg_project.hpp"
#include "gui_html.hpp"

#include <algorithm>
#include <array>
#include <atomic>
#include <cctype>
#include <chrono>
#include <cmath>
#include <csignal>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iomanip>
#include <iostream>
#include <map>
#include <memory>
#include <mutex>
#include <sstream>
#include <stdexcept>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

#ifdef _WIN32
  #ifndef NOMINMAX
    #define NOMINMAX
  #endif
  #include <winsock2.h>
  #include <ws2tcpip.h>
  #include <windows.h>
  using SocketHandle = SOCKET;
  constexpr SocketHandle kInvalidSocket = INVALID_SOCKET;
  static void close_socket(SocketHandle s) { closesocket(s); }
#else
  #include <arpa/inet.h>
  #include <fcntl.h>
  #include <netinet/in.h>
  #include <sys/socket.h>
  #include <sys/wait.h>
  #include <unistd.h>
  using SocketHandle = int;
  constexpr SocketHandle kInvalidSocket = -1;
  static void close_socket(SocketHandle s) { close(s); }
#endif

namespace fracturing {

namespace {

std::string json_escape(const std::string& s) {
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

std::string url_decode(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '%' && i + 2 < s.size()) {
            char hex[3] = {s[i + 1], s[i + 2], '\0'};
            out.push_back(static_cast<char>(std::strtol(hex, nullptr, 16)));
            i += 2;
        } else if (s[i] == '+') {
            out.push_back(' ');
        } else {
            out.push_back(s[i]);
        }
    }
    return out;
}

std::string sanitize_filename(const std::string& name) {
    std::string base = std::filesystem::path(name).filename().string();
    if (base.empty()) base = "uploaded.gds";
    for (char& c : base) {
        if (c == '/' || c == '\\' || c == ':' || c == '*' || c == '?' || c == '"' ||
            c == '<' || c == '>' || c == '|') {
            c = '_';
        }
    }
    return base;
}

struct HttpRequest {
    std::string method;
    std::string path;
    std::string query;
    std::unordered_map<std::string, std::string> headers;
    std::string body;
};

bool read_http_request(SocketHandle client, HttpRequest& req) {
    std::string raw;
    char buf[8192];
    size_t header_end = std::string::npos;

    while (header_end == std::string::npos) {
        int n = recv(client, buf, sizeof(buf), 0);
        if (n <= 0) return false;
        raw.append(buf, static_cast<size_t>(n));
        header_end = raw.find("\r\n\r\n");
        if (raw.size() > 64 * 1024 && header_end == std::string::npos) return false;
    }

    std::string header_part = raw.substr(0, header_end);
    std::string body_part = raw.substr(header_end + 4);

    std::istringstream iss(header_part);
    std::string req_line;
    if (!std::getline(iss, req_line)) return false;
    if (!req_line.empty() && req_line.back() == '\r') req_line.pop_back();

    {
        std::istringstream rls(req_line);
        std::string target;
        rls >> req.method >> target;
        auto qpos = target.find('?');
        if (qpos == std::string::npos) {
            req.path = target;
        } else {
            req.path = target.substr(0, qpos);
            req.query = target.substr(qpos + 1);
        }
    }

    size_t content_length = 0;
    std::string hline;
    while (std::getline(iss, hline)) {
        if (!hline.empty() && hline.back() == '\r') hline.pop_back();
        auto colon = hline.find(':');
        if (colon == std::string::npos) continue;
        std::string k = hline.substr(0, colon);
        for (char& c : k) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        std::string v = hline.substr(colon + 1);
        size_t s = 0;
        while (s < v.size() && v[s] == ' ') ++s;
        v = v.substr(s);
        req.headers[k] = v;
        if (k == "content-length") {
            content_length = static_cast<size_t>(std::stoull(v));
        }
    }

    // Read remaining body bytes (cap at 512 MB for safety)
    if (content_length > 512ULL * 1024 * 1024) return false;
    req.body.reserve(content_length);
    req.body = std::move(body_part);
    while (req.body.size() < content_length) {
        int n = recv(client, buf, sizeof(buf), 0);
        if (n <= 0) break;
        req.body.append(buf, static_cast<size_t>(n));
    }
    if (req.body.size() > content_length) {
        req.body.resize(content_length);
    }
    return true;
}

void send_all(SocketHandle client, const char* data, size_t len) {
    size_t sent = 0;
    while (sent < len) {
        int n = send(client, data + sent, static_cast<int>(std::min<size_t>(len - sent, 65536)), 0);
        if (n <= 0) break;
        sent += static_cast<size_t>(n);
    }
}

void send_response(SocketHandle client,
                   int status,
                   const std::string& status_text,
                   const std::string& content_type,
                   const std::string& body,
                   const std::string& extra_headers = "") {
    std::ostringstream oss;
    oss << "HTTP/1.1 " << status << " " << status_text << "\r\n"
        << "Content-Type: " << content_type << "\r\n"
        << "Content-Length: " << body.size() << "\r\n"
        << "Connection: close\r\n"
        << extra_headers << "\r\n";
    std::string hdr = oss.str();
    send_all(client, hdr.data(), hdr.size());
    if (!body.empty()) {
        send_all(client, body.data(), body.size());
    }
}

std::string get_query_param(const std::string& query, const std::string& key) {
    std::istringstream iss(query);
    std::string pair;
    while (std::getline(iss, pair, '&')) {
        auto eq = pair.find('=');
        if (eq == std::string::npos) continue;
        if (pair.substr(0, eq) == key) {
            return url_decode(pair.substr(eq + 1));
        }
    }
    return "";
}

std::string scan_to_json(const std::string& gds_path,
                         const std::string& display_name,
                         const GdsScanResult& scan) {
    std::ostringstream oss;
    oss << "{"
        << "\"gds_path\":\"" << json_escape(gds_path) << "\","
        << "\"display_name\":\"" << json_escape(display_name) << "\","
        << "\"library_name\":\"" << json_escape(scan.library_name) << "\","
        << "\"dbu_um\":" << scan.dbu_um << ","
        << "\"top_cells\":[";
    for (size_t i = 0; i < scan.top_cells.size(); ++i) {
        if (i) oss << ",";
        oss << "\"" << json_escape(scan.top_cells[i]) << "\"";
    }
    oss << "],\"all_cells\":[";
    for (size_t i = 0; i < scan.all_cells.size(); ++i) {
        if (i) oss << ",";
        oss << "\"" << json_escape(scan.all_cells[i]) << "\"";
    }
    oss << "],\"layers\":[";
    for (size_t i = 0; i < scan.layers.size(); ++i) {
        if (i) oss << ",";
        const auto& l = scan.layers[i];
        oss << "{\"layer\":" << l.layer
            << ",\"datatype\":" << l.datatype
            << ",\"elements\":" << l.total_elements() << "}";
    }
    oss << "]}";
    return oss.str();
}

std::string mebes_doc_to_json(const MebesDocument& doc) {
    const auto& h = doc.header;
    std::ostringstream oss;
    oss << "{"
        << "\"pattern_name\":\"" << json_escape(h.pattern_name) << "\","
        << "\"timestamp_utc\":\"" << json_escape(h.timestamp_utc) << "\","
        << "\"mode\":" << static_cast<int>(h.mode) << ","
        << "\"address_unit_um\":" << h.address_unit_um() << ","
        << "\"address_unit_nm\":" << h.address_unit_nm() << ","
        << "\"stripe_height_au\":" << h.stripe_height << ","
        << "\"num_stripes\":" << h.num_stripes << ","
        << "\"total_sectors\":" << h.total_sectors << ","
        << "\"file_bytes\":" << (static_cast<uint64_t>(h.total_sectors) * kMebesSectorBytes) << ","
        << "\"origin_au\":[" << h.origin_x << "," << h.origin_y << "],"
        << "\"extent_au\":[" << h.width_au << "," << h.height_au << "],"
        << "\"total_figures\":" << h.total_figures << ","
        << "\"rectangles\":" << doc.stats.rectangles << ","
        << "\"parallelograms\":" << doc.stats.parallelograms << ","
        << "\"trapezoids\":" << doc.stats.trapezoids << ","
        << "\"total_area_au2\":" << doc.total_area_au2()
        << "}";
    return oss.str();
}

// Unified overlay layer stored in session for lossless OASIS export + fast viewer rendering
struct SessionLayer {
    size_t id = 0;
    std::string name;
    std::string source_file;   // Original filename for grouping in sidebar
    std::string source_format; // "gds", "oasis", "mebes", "job"
    int16_t layer = 0;
    int16_t datatype = 0;
    double address_unit_um = 0.001;
    double stripe_height_um = 0.0;
    uint32_t num_stripes = 0;
    double origin_x_um = 0.0;
    double origin_y_um = 0.0;
    double plate_size_um = 0.0;
    uint64_t rect_count = 0;
    uint64_t para_count = 0;
    uint64_t trap_count = 0;
    std::string raw_text; // Optional (for Job Deck)
    std::vector<Polygon> polygons_um; // Full-precision polygons in micrometers
    std::vector<int> shape_kinds;     // 0=Rect, 1=Para, 2=Trap, 3=Poly
};

std::string session_layers_to_json(const std::vector<SessionLayer*>& layers) {
    std::ostringstream oss;
    oss << "{\"layers\":[";
    for (size_t li = 0; li < layers.size(); ++li) {
        if (li) oss << ",";
        const auto& L = *layers[li];
        BBox2D bb;
        double total_area = 0.0;
        for (const auto& p : L.polygons_um) {
            bb.expand(p.bbox());
            total_area += p.area();
        }
        if (!bb.valid()) {
            bb.min_x = 0.0; bb.min_y = 0.0; bb.max_x = 0.0; bb.max_y = 0.0;
        }

        oss << "{"
            << "\"id\":" << L.id << ","
            << "\"name\":\"" << json_escape(L.name) << "\","
            << "\"source_file\":\"" << json_escape(L.source_file) << "\","
            << "\"source_format\":\"" << json_escape(L.source_format) << "\","
            << "\"layer\":" << L.layer << ","
            << "\"datatype\":" << L.datatype << ","
            << "\"address_unit_um\":" << L.address_unit_um << ","
            << "\"stripe_height_um\":" << L.stripe_height_um << ","
            << "\"num_stripes\":" << L.num_stripes << ","
            << "\"origin_um\":[" << L.origin_x_um << "," << L.origin_y_um << "],"
            << "\"plate_size_um\":" << L.plate_size_um << ","
            << "\"bbox_um\":[" << bb.min_x << "," << bb.min_y << "," << bb.max_x << "," << bb.max_y << "],"
            << "\"pattern_area_um2\":" << total_area << ","
            << "\"total_shapes\":" << L.polygons_um.size() << ","
            << "\"rectangles\":" << L.rect_count << ","
            << "\"parallelograms\":" << L.para_count << ","
            << "\"trapezoids\":" << L.trap_count << ","
            << "\"raw_text\":\"" << json_escape(L.raw_text) << "\","
            << "\"shapes\":[";

        constexpr size_t kMaxShapesPerLayer = 120000;
        size_t limit = std::min(L.polygons_um.size(), kMaxShapesPerLayer);
        for (size_t i = 0; i < limit; ++i) {
            if (i) oss << ",";
            int kind = (i < L.shape_kinds.size()) ? L.shape_kinds[i] : 3;
            oss << "[" << kind;
            for (const auto& v : L.polygons_um[i].vertices) {
                oss << "," << v.x << "," << v.y;
            }
            oss << "]";
        }
        oss << "],\"depths\":[";
        for (size_t i = 0; i < limit; ++i) {
            if (i) oss << ",";
            oss << L.polygons_um[i].hierarchy_depth;
        }
        oss << "],\"truncated\":" << (L.polygons_um.size() > kMaxShapesPerLayer ? "true" : "false") << "}";
    }
    oss << "]}";
    return oss.str();
}

std::vector<SessionLayer*> append_mebes_layers(std::vector<SessionLayer>& store,
                                               const MebesDocument& doc,
                                               const std::string& label,
                                               double extra_ox_um = 0.0,
                                               double extra_oy_um = 0.0,
                                               bool use_header_origin = true,
                                               int16_t override_layer = 1) {
    SessionLayer L;
    L.id = store.size();
    L.name = label;
    L.source_file = label;
    L.source_format = "mebes";
    L.layer = override_layer;
    L.datatype = 0;
    const double au = doc.header.address_unit_um() > 0.0 ? doc.header.address_unit_um() : 0.001;
    L.address_unit_um = au;
    L.stripe_height_um = static_cast<double>(doc.header.stripe_height) * au;
    L.num_stripes = doc.header.num_stripes;
    L.origin_x_um = (use_header_origin ? static_cast<double>(doc.header.origin_x) * au : 0.0) + extra_ox_um;
    L.origin_y_um = (use_header_origin ? static_cast<double>(doc.header.origin_y) * au : 0.0) + extra_oy_um;
    L.rect_count = doc.stats.rectangles;
    L.para_count = doc.stats.parallelograms;
    L.trap_count = doc.stats.trapezoids;

    for (const auto& s : doc.stripes) {
        double sy_um = static_cast<double>(s.y_origin) * au;
        for (const auto& f : s.figures) {
            double yb = L.origin_y_um + sy_um + static_cast<double>(f.y_bot) * au;
            double yt = L.origin_y_um + sy_um + static_cast<double>(f.y_top) * au;
            double xbl = L.origin_x_um + static_cast<double>(f.x_bl) * au;
            double xbr = L.origin_x_um + static_cast<double>(f.x_br) * au;
            double xtl = L.origin_x_um + static_cast<double>(f.x_tl) * au;
            double xtr = L.origin_x_um + static_cast<double>(f.x_tr) * au;

            Polygon poly;
            poly.layer = L.layer;
            poly.datatype = L.datatype;
            poly.vertices = {{xbl, yb}, {xbr, yb}, {xtr, yt}, {xtl, yt}};
            L.polygons_um.push_back(std::move(poly));
            int kind = f.is_rectangle() ? 0 : (f.is_parallelogram() ? 1 : 2);
            L.shape_kinds.push_back(kind);
        }
    }
    store.push_back(std::move(L));
    return {&store.back()};
}

std::vector<SessionLayer*> append_polygons_by_layer(std::vector<SessionLayer>& store,
                                                    const std::vector<Polygon>& polys,
                                                    const std::string& label,
                                                    const std::string& format_tag,
                                                    double dbu_um) {
    std::map<std::pair<int16_t, int16_t>, std::vector<Polygon>> grouped;
    for (const auto& p : polys) {
        grouped[{p.layer, p.datatype}].push_back(p);
    }

    size_t start_idx = store.size();
    for (auto& [key, plist] : grouped) {
        SessionLayer L;
        L.id = store.size();
        L.name = "L" + std::to_string(key.first) + ":" + std::to_string(key.second);
        L.source_file = label;
        L.source_format = format_tag;
        L.layer = key.first;
        L.datatype = key.second;
        L.address_unit_um = dbu_um;
        L.polygons_um = std::move(plist);
        L.shape_kinds.assign(L.polygons_um.size(), 3);
        store.push_back(std::move(L));
    }
    std::vector<SessionLayer*> out;
    for (size_t i = start_idx; i < store.size(); ++i) out.push_back(&store[i]);
    return out;
}

std::vector<SessionLayer*> append_job_deck_layers(std::vector<SessionLayer>& store,
                                                  const JobDeck& deck,
                                                  const std::string& deck_filename = "") {
    size_t start_idx = store.size();
    std::string group_name = deck_filename.empty() ? deck.title : deck_filename;
    for (size_t idx = 0; idx < deck.placements.size(); ++idx) {
        const auto& pl = deck.placements[idx];
        SessionLayer L;
        L.id = store.size();
        L.name = pl.label.empty() ? pl.pattern_file : (pl.label + " (" + pl.pattern_file + ")");
        L.source_file = group_name;
        L.source_format = "job";
        L.layer = static_cast<int16_t>(idx + 1);
        L.datatype = 0;
        L.address_unit_um = deck.address_unit_um;
        L.plate_size_um = deck.plate_size_um;
        if (idx == 0) L.raw_text = deck.raw_text;

        if (!pl.resolved_path.empty()) {
            try {
                auto doc = MebesReader::read_file(pl.resolved_path);
                const double au = doc.header.address_unit_um() > 0.0 ? doc.header.address_unit_um() : 0.001;
                L.address_unit_um = au;
                L.stripe_height_um = static_cast<double>(doc.header.stripe_height) * au;
                L.num_stripes = doc.header.num_stripes;
                L.origin_x_um = pl.x_um;
                L.origin_y_um = pl.y_um;
                for (int r = 0; r < std::max(1, pl.rows); ++r) {
                    for (int c = 0; c < std::max(1, pl.cols); ++c) {
                        double ox = pl.x_um + c * pl.pitch_x_um;
                        double oy = pl.y_um + r * pl.pitch_y_um;
                        for (const auto& s : doc.stripes) {
                            double sy_um = static_cast<double>(s.y_origin) * au;
                            for (const auto& f : s.figures) {
                                double yb = oy + sy_um + static_cast<double>(f.y_bot) * au;
                                double yt = oy + sy_um + static_cast<double>(f.y_top) * au;
                                double xbl = ox + static_cast<double>(f.x_bl) * au;
                                double xbr = ox + static_cast<double>(f.x_br) * au;
                                double xtl = ox + static_cast<double>(f.x_tl) * au;
                                double xtr = ox + static_cast<double>(f.x_tr) * au;
                                Polygon poly;
                                poly.layer = L.layer;
                                poly.datatype = L.datatype;
                                poly.vertices = {{xbl, yb}, {xbr, yb}, {xtr, yt}, {xtl, yt}};
                                L.polygons_um.push_back(std::move(poly));
                                int kind = f.is_rectangle() ? 0 : (f.is_parallelogram() ? 1 : 2);
                                L.shape_kinds.push_back(kind);
                                if (kind == 0) L.rect_count++;
                                else if (kind == 1) L.para_count++;
                                else L.trap_count++;
                            }
                        }
                    }
                }
            } catch (...) {
                // Keep empty placeholder layer if file cannot be read
            }
        }
        store.push_back(std::move(L));
    }
    std::vector<SessionLayer*> out;
    for (size_t i = start_idx; i < store.size(); ++i) out.push_back(&store[i]);
    return out;
}

std::string detect_format_by_name(const std::string& filename) {
    std::string ext = std::filesystem::path(filename).extension().string();
    for (char& c : ext) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    if (ext == ".gds" || ext == ".gds2" || ext == ".gdsii") return "gds";
    if (ext == ".oas" || ext == ".oasis") return "oasis";
    if (ext == ".jb" || ext == ".job" || ext == ".jdb") return "job";
    return "";
}

std::string detect_format_by_content(const std::string& path, const std::string& display_name) {
    std::ifstream ifs(path, std::ios::binary);
    if (!ifs) return detect_format_by_name(display_name);

    char head[256]{};
    ifs.read(head, sizeof(head));
    std::streamsize n = ifs.gcount();
    if (n == 0) {
        throw std::runtime_error("File is empty (0 bytes): " + display_name);
    }

    // 1. OASIS magic: "%SEMI-OASIS\r\n"
    if (n >= 13 && std::memcmp(head, "%SEMI-OASIS\r\n", 13) == 0) return "oasis";

    // 2. GDSII HEADER record: length=6 (0x00,0x06), rec_type=0x00, data_type=0x02
    if (n >= 4 && static_cast<uint8_t>(head[0]) == 0x00 &&
        static_cast<uint8_t>(head[1]) == 0x06 &&
        static_cast<uint8_t>(head[2]) == 0x00 &&
        static_cast<uint8_t>(head[3]) == 0x02) {
        return "gds";
    }

    // 3. Our MEBES header magic at offset 0x88 ("MEBES   ")
    if (n >= 0x90 && std::memcmp(head + 0x88, "MEBES   ", 8) == 0) return "mebes";

    // 4. Extension hint if explicit
    std::string by_ext = detect_format_by_name(display_name);
    if (!by_ext.empty()) return by_ext;

    // 5. Check if file is plain ASCII text (e.g. Job Deck with custom extension like .ASML_02_x)
    bool is_ascii_text = true;
    for (std::streamsize i = 0; i < n; ++i) {
        unsigned char c = static_cast<unsigned char>(head[i]);
        if (c == 0 || (c < 0x20 && c != '\t' && c != '\r' && c != '\n')) {
            is_ascii_text = false;
            break;
        }
    }
    if (is_ascii_text) return "job";

    return "mebes";
}

struct CellBBox2D {
    double min_x = 1e30, min_y = 1e30, max_x = -1e30, max_y = -1e30;
    bool valid = false;
    void expand(double x, double y) {
        if (!valid) { min_x = max_x = x; min_y = max_y = y; valid = true; }
        else {
            if (x < min_x) min_x = x;
            if (x > max_x) max_x = x;
            if (y < min_y) min_y = y;
            if (y > max_y) max_y = y;
        }
    }
    void expand_box(const CellBBox2D& o) {
        if (!o.valid) return;
        expand(o.min_x, o.min_y);
        expand(o.max_x, o.max_y);
    }
};

struct Affine2D {
    double a = 1, b = 0, tx = 0;
    double c = 0, d = 1, ty = 0;
    std::pair<double, double> apply(double x, double y) const {
        return {a * x + b * y + tx, c * x + d * y + ty};
    }
    Affine2D compose(const Affine2D& child) const {
        return {
            a * child.a + b * child.c,
            a * child.b + b * child.d,
            a * child.tx + b * child.ty + tx,
            c * child.a + d * child.c,
            c * child.b + d * child.d,
            c * child.tx + d * child.ty + ty
        };
    }
};

Affine2D make_gds_affine(const GdsTransform& tr, double ox, double oy) {
    const double rad = tr.angle_deg * 3.14159265358979323846 / 180.0;
    const double cs = std::cos(rad), sn = std::sin(rad);
    const double m = (tr.magnification > 0.0) ? tr.magnification : 1.0;
    const double sy = tr.reflect_x ? -m : m;
    return {m * cs, -sy * sn, ox, m * sn, sy * cs, oy};
}

std::string build_gds_hierarchy_json(const GdsLibrary& lib, const std::string& display_name, double dbu_um) {
    // 1. Compute local bbox (in um) for each structure recursively (memoized)
    std::unordered_map<std::string, CellBBox2D> local_bb;
    std::unordered_map<std::string, int> visiting;
    std::function<CellBBox2D(const std::string&, int)> compute_local = [&](const std::string& name, int depth) -> CellBBox2D {
        auto it = local_bb.find(name);
        if (it != local_bb.end()) return it->second;
        if (depth > 64 || visiting[name]) return {};
        const GdsStructure* st = lib.find_structure(name);
        if (!st) return {};
        visiting[name] = 1;
        CellBBox2D bb;
        for (const auto& bnd : st->boundaries) {
            for (const auto& pt : bnd.points) bb.expand(pt.x * dbu_um, pt.y * dbu_um);
        }
        for (const auto& pth : st->paths) {
            for (const auto& pt : pth.points) bb.expand(pt.x * dbu_um, pt.y * dbu_um);
        }
        for (const auto& bx : st->boxes) {
            for (const auto& pt : bx.points) bb.expand(pt.x * dbu_um, pt.y * dbu_um);
        }
        for (const auto& sr : st->srefs) {
            CellBBox2D cb = compute_local(sr.sname, depth + 1);
            if (!cb.valid) continue;
            Affine2D tf = make_gds_affine(sr.transform, sr.origin.x * dbu_um, sr.origin.y * dbu_um);
            for (auto [cx, cy] : std::array<std::pair<double, double>, 4>{{
                    {cb.min_x, cb.min_y}, {cb.max_x, cb.min_y},
                    {cb.max_x, cb.max_y}, {cb.min_x, cb.max_y}}}) {
                auto [wx, wy] = tf.apply(cx, cy);
                bb.expand(wx, wy);
            }
        }
        for (const auto& ar : st->arefs) {
            CellBBox2D cb = compute_local(ar.sname, depth + 1);
            if (!cb.valid) continue;
            int cols = std::max<int>(1, ar.cols);
            int rows = std::max<int>(1, ar.rows);
            double ox = ar.origin.x * dbu_um, oy = ar.origin.y * dbu_um;
            double col_dx = (ar.col_end.x * dbu_um - ox) / cols;
            double col_dy = (ar.col_end.y * dbu_um - oy) / cols;
            double row_dx = (ar.row_end.x * dbu_um - ox) / rows;
            double row_dy = (ar.row_end.y * dbu_um - oy) / rows;
            // Check 4 array corners for fast exact overall bbox
            for (int c : {0, cols - 1}) {
                for (int r : {0, rows - 1}) {
                    Affine2D tf = make_gds_affine(ar.transform,
                        ox + c * col_dx + r * row_dx,
                        oy + c * col_dy + r * row_dy);
                    for (auto [cx, cy] : std::array<std::pair<double, double>, 4>{{
                            {cb.min_x, cb.min_y}, {cb.max_x, cb.min_y},
                            {cb.max_x, cb.max_y}, {cb.min_x, cb.max_y}}}) {
                        auto [wx, wy] = tf.apply(cx, cy);
                        bb.expand(wx, wy);
                    }
                }
            }
        }
        visiting[name] = 0;
        local_bb[name] = bb;
        return bb;
    };

    for (const auto& st : lib.structures) compute_local(st.name, 0);

    // 2. Collect world placement bboxes per cell starting from top cells
    std::vector<std::string> roots = lib.top_cell_names();
    if (roots.empty() && !lib.structures.empty()) roots.push_back(lib.structures.front().name);

    struct CellPlacementBox {
        CellBBox2D bb;
        int depth = 0;
    };
    struct CellStats {
        size_t instances = 0;
        std::vector<CellPlacementBox> bboxes;
    };
    std::unordered_map<std::string, CellStats> stats;
    int max_depth_seen = 0;

    std::function<void(const std::string&, const Affine2D&, int)> walk = [&](const std::string& name, const Affine2D& tf, int depth) {
        if (depth > 32) return;
        const GdsStructure* st = lib.find_structure(name);
        if (!st) return;
        if (depth > max_depth_seen) max_depth_seen = depth;
        auto& cs = stats[name];
        cs.instances++;
        const auto& lbb = local_bb[name];
        if (lbb.valid && cs.bboxes.size() < 400) {
            CellBBox2D wbb;
            for (auto [cx, cy] : std::array<std::pair<double, double>, 4>{{
                    {lbb.min_x, lbb.min_y}, {lbb.max_x, lbb.min_y},
                    {lbb.max_x, lbb.max_y}, {lbb.min_x, lbb.max_y}}}) {
                auto [wx, wy] = tf.apply(cx, cy);
                wbb.expand(wx, wy);
            }
            cs.bboxes.push_back(CellPlacementBox{wbb, depth});
        }
        for (const auto& sr : st->srefs) {
            Affine2D ctf = tf.compose(make_gds_affine(sr.transform, sr.origin.x * dbu_um, sr.origin.y * dbu_um));
            walk(sr.sname, ctf, depth + 1);
        }
        for (const auto& ar : st->arefs) {
            int cols = std::max<int>(1, ar.cols);
            int rows = std::max<int>(1, ar.rows);
            double ox = ar.origin.x * dbu_um, oy = ar.origin.y * dbu_um;
            double col_dx = (ar.col_end.x * dbu_um - ox) / cols;
            double col_dy = (ar.col_end.y * dbu_um - oy) / cols;
            double row_dx = (ar.row_end.x * dbu_um - ox) / rows;
            double row_dy = (ar.row_end.y * dbu_um - oy) / rows;
            // Cap individual array traversal if huge, still record accurate count
            if (static_cast<int64_t>(cols) * rows <= 400) {
                for (int r = 0; r < rows; ++r) {
                    for (int c = 0; c < cols; ++c) {
                        Affine2D ctf = tf.compose(make_gds_affine(ar.transform,
                            ox + c * col_dx + r * row_dx,
                            oy + c * col_dy + r * row_dy));
                        walk(ar.sname, ctf, depth + 1);
                    }
                }
            } else {
                Affine2D ctf = tf.compose(make_gds_affine(ar.transform, ox, oy));
                walk(ar.sname, ctf, depth + 1);
            }
        }
    };

    for (const auto& r : roots) walk(r, Affine2D{}, 0);

    std::ostringstream oss;
    oss << "{\"source_file\":\"" << json_escape(display_name) << "\",\"source_format\":\"gds\",\"max_depth\":" << max_depth_seen << ",\"roots\":[";
    for (size_t i = 0; i < roots.size(); ++i) {
        if (i) oss << ",";
        oss << "\"" << json_escape(roots[i]) << "\"";
    }
    oss << "],\"cells\":{";
    for (size_t i = 0; i < lib.structures.size(); ++i) {
        if (i) oss << ",";
        const auto& st = lib.structures[i];
        std::map<std::string, size_t> child_counts;
        for (const auto& sr : st.srefs) child_counts[sr.sname] += 1;
        for (const auto& ar : st.arefs) child_counts[ar.sname] += static_cast<size_t>(std::max<int>(1, ar.cols)) * std::max<int>(1, ar.rows);
        const auto& cs = stats[st.name];
        const size_t own_shapes = st.boundaries.size() + st.paths.size() + st.boxes.size();
        oss << "\"" << json_escape(st.name) << "\":{"
            << "\"name\":\"" << json_escape(st.name) << "\","
            << "\"shapes\":" << own_shapes << ","
            << "\"instances\":" << cs.instances << ","
            << "\"children\":[";
        bool first_c = true;
        for (const auto& [cn, cnt] : child_counts) {
            if (!first_c) oss << ",";
            first_c = false;
            oss << "{\"name\":\"" << json_escape(cn) << "\",\"count\":" << cnt << "}";
        }
        oss << "],\"bboxes\":[";
        for (size_t bi = 0; bi < cs.bboxes.size(); ++bi) {
            if (bi) oss << ",";
            const auto& pb = cs.bboxes[bi];
            oss << "[" << pb.bb.min_x << "," << pb.bb.min_y << "," << pb.bb.max_x << "," << pb.bb.max_y << "," << pb.depth << "]";
        }
        oss << "]}";
    }
    oss << "}}";
    return oss.str();
}

std::string build_oasis_hierarchy_json(const OasisDocument& doc, const std::string& display_name) {
    CellBBox2D bb;
    for (const auto& p : doc.polygons) {
        for (const auto& v : p.vertices) bb.expand(v.x, v.y);
    }
    std::string top = doc.top_cell.empty() ? "TOP" : doc.top_cell;
    std::ostringstream oss;
    oss << "{\"source_file\":\"" << json_escape(display_name) << "\",\"source_format\":\"oasis\",\"max_depth\":0,"
        << "\"roots\":[\"" << json_escape(top) << "\"],"
        << "\"cells\":{\"" << json_escape(top) << "\":{"
        << "\"name\":\"" << json_escape(top) << "\","
        << "\"shapes\":" << doc.polygons.size() << ","
        << "\"instances\":1,\"children\":[],\"bboxes\":[";
    if (bb.valid) {
        oss << "[" << bb.min_x << "," << bb.min_y << "," << bb.max_x << "," << bb.max_y << ",0]";
    }
    oss << "]}}}";
    return oss.str();
}

std::vector<SessionLayer*> load_any_file_to_session(std::vector<SessionLayer>& store,
                                                    const std::string& path,
                                                    const std::string& display_name,
                                                    const std::string& format_hint,
                                                    std::string* out_hierarchy_json = nullptr,
                                                    std::unordered_map<std::string, GdsLibrary>* gds_lib_cache = nullptr) {
    if (out_hierarchy_json) *out_hierarchy_json = "null";
    std::string fmt = format_hint.empty() ? detect_format_by_content(path, display_name) : format_hint;
    if (fmt == "gds") {
        GdsLibrary lib = GdsReader::read_file(path);
        double dbu_um = lib.dbu_in_meters > 0.0 ? lib.dbu_in_meters * 1e6 : 0.001;
        if (out_hierarchy_json) *out_hierarchy_json = build_gds_hierarchy_json(lib, display_name, dbu_um);
        FlattenOptions fo;
        fo.coordinate_scale = dbu_um; // Flatten directly to micrometers
        auto polys = GdsFlattener::flatten(lib, fo);
        if (gds_lib_cache) (*gds_lib_cache)[display_name] = std::move(lib);
        return append_polygons_by_layer(store, polys, display_name, "gds", dbu_um);
    }
    if (fmt == "oasis") {
        auto doc = OasisIO::read_file(path);
        double dbu_um = doc.unit_per_um > 0.0 ? (1.0 / doc.unit_per_um) : 0.001;
        if (out_hierarchy_json) *out_hierarchy_json = build_oasis_hierarchy_json(doc, display_name);
        return append_polygons_by_layer(store, doc.polygons, display_name, "oasis", dbu_um);
    }
    if (fmt == "job") {
        auto deck = JobDeckParser::parse_file(path);
        return append_job_deck_layers(store, deck, display_name);
    }
    auto fsize = std::filesystem::file_size(path);
    if (fsize < kMebesSectorBytes) {
        throw std::runtime_error("MEBES file is smaller than 2048 bytes (size=" +
                                 std::to_string(fsize) + " bytes)");
    }
    auto doc = MebesReader::read_file(path);
    return append_mebes_layers(store, doc, display_name);
}

void send_local_shutdown(uint16_t port) {
    SocketHandle s = socket(AF_INET, SOCK_STREAM, 0);
    if (s == kInvalidSocket) return;
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    addr.sin_port = htons(port);
    if (connect(s, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == 0) {
        const char* req = "POST /api/shutdown HTTP/1.1\r\nHost: 127.0.0.1\r\nContent-Length: 0\r\nConnection: close\r\n\r\n";
        send(s, req, static_cast<int>(std::strlen(req)), 0);
    }
    close_socket(s);
}

std::atomic<int64_t> g_app_pid{0};

void terminate_dedicated_app_window() {
    int64_t pid = g_app_pid.exchange(0);
    if (pid <= 0) return;
    // Brief grace period so JS window.close() can close the window first
    std::this_thread::sleep_for(std::chrono::milliseconds(200));
#ifdef _WIN32
    HANDLE h = OpenProcess(PROCESS_TERMINATE, FALSE, static_cast<DWORD>(pid));
    if (h) {
        TerminateProcess(h, 0);
        CloseHandle(h);
    }
#else
    ::kill(static_cast<pid_t>(pid), SIGTERM);
#endif
}

void launch_dedicated_app_window(const std::string& url, uint16_t port,
                                 const std::filesystem::path& profile_dir) {
    std::filesystem::create_directories(profile_dir);
    std::string profile_str = profile_dir.string();

#ifdef _WIN32
    std::vector<std::string> candidates = {
        "C:\\Program Files (x86)\\Microsoft\\Edge\\Application\\msedge.exe",
        "C:\\Program Files\\Microsoft\\Edge\\Application\\msedge.exe",
        "C:\\Program Files\\Google\\Chrome\\Application\\chrome.exe",
        "C:\\Program Files (x86)\\Google\\Chrome\\Application\\chrome.exe"
    };
    char local_app[MAX_PATH]{};
    DWORD len = GetEnvironmentVariableA("LOCALAPPDATA", local_app, MAX_PATH);
    if (len > 0 && len < MAX_PATH) {
        candidates.push_back(std::string(local_app) + "\\Microsoft\\Edge\\Application\\msedge.exe");
        candidates.push_back(std::string(local_app) + "\\Google\\Chrome\\Application\\chrome.exe");
    }

    std::string browser_exe;
    for (const auto& c : candidates) {
        if (std::filesystem::exists(c)) {
            browser_exe = c;
            break;
        }
    }

    if (!browser_exe.empty()) {
        std::string cmdline = "\"" + browser_exe + "\" "
                              "--app=\"" + url + "\" "
                              "--user-data-dir=\"" + profile_str + "\" "
                              "--window-size=1440,920 "
                              "--no-first-run --no-default-browser-check";
        std::vector<char> cmd_buf(cmdline.begin(), cmdline.end());
        cmd_buf.push_back('\0');

        STARTUPINFOA si{};
        si.cb = sizeof(si);
        PROCESS_INFORMATION pi{};
        if (CreateProcessA(nullptr, cmd_buf.data(), nullptr, nullptr, FALSE, 0,
                           nullptr, nullptr, &si, &pi)) {
            CloseHandle(pi.hThread);
            HANDLE proc = pi.hProcess;
            g_app_pid.store(static_cast<int64_t>(pi.dwProcessId));
            std::cout << " Dedicated App Window launched (" << browser_exe << ")\n";
            std::thread([proc, port]() {
                ULONGLONG t0 = GetTickCount64();
                WaitForSingleObject(proc, INFINITE);
                CloseHandle(proc);
                g_app_pid.store(0);
                // Only auto-shutdown if the dedicated window actually ran (> 2s)
                if (GetTickCount64() - t0 > 2000) {
                    send_local_shutdown(port);
                }
            }).detach();
            return;
        }
    }

    // Fallback: default system browser
    std::string cmd = "start \"\" \"" + url + "\"";
    std::system(cmd.c_str());

#else
  #ifdef __APPLE__
    std::vector<std::string> candidates = {
        "/Applications/Google Chrome.app/Contents/MacOS/Google Chrome",
        "/Applications/Microsoft Edge.app/Contents/MacOS/Microsoft Edge",
        "/Applications/Brave Browser.app/Contents/MacOS/Brave Browser",
        "/Applications/Chromium.app/Contents/MacOS/Chromium"
    };
  #else
    const char* disp = std::getenv("DISPLAY");
    const char* wayland = std::getenv("WAYLAND_DISPLAY");
    if ((!disp || disp[0] == '\0') && (!wayland || wayland[0] == '\0')) {
        std::cout << " Headless/SSH session detected (no DISPLAY).\n"
                  << " Open " << url << " in your browser (or use SSH port forwarding: ssh -L "
                  << port << ":127.0.0.1:" << port << " <server>).\n";
        return;
    }

    std::vector<std::string> candidates = {
        "/usr/bin/google-chrome",
        "/usr/bin/google-chrome-stable",
        "/opt/google/chrome/chrome",
        "/usr/bin/chromium",
        "/usr/bin/chromium-browser",
        "/usr/local/bin/chromium",
        "/usr/bin/microsoft-edge",
        "/usr/bin/microsoft-edge-stable",
        "/usr/bin/brave-browser",
        "/snap/bin/chromium"
    };
  #endif

    std::string browser_exe;
    for (const auto& c : candidates) {
        if (std::filesystem::exists(c)) {
            browser_exe = c;
            break;
        }
    }

    if (!browser_exe.empty()) {
        std::string app_arg = "--app=" + url;
        std::string data_arg = "--user-data-dir=" + profile_str;
        pid_t pid = fork();
        if (pid == 0) {
            int devnull = open("/dev/null", O_WRONLY);
            if (devnull >= 0) {
                dup2(devnull, STDOUT_FILENO);
                dup2(devnull, STDERR_FILENO);
                close(devnull);
            }
            execl(browser_exe.c_str(), browser_exe.c_str(),
                  app_arg.c_str(),
                  data_arg.c_str(),
                  "--window-size=1440,920",
                  "--no-first-run",
                  "--no-default-browser-check",
                  static_cast<char*>(nullptr));
            _exit(127);
        } else if (pid > 0) {
            g_app_pid.store(static_cast<int64_t>(pid));
            std::cout << " Dedicated App Window launched (" << browser_exe << ")\n";
            std::thread([pid, port]() {
                auto t0 = std::time(nullptr);
                int status = 0;
                waitpid(pid, &status, 0);
                g_app_pid.store(0);
                if (std::time(nullptr) - t0 > 2) {
                    send_local_shutdown(port);
                }
            }).detach();
            return;
        }
    }

  #ifdef __APPLE__
    std::string cmd = "open \"" + url + "\" >/dev/null 2>&1 &";
    int rc = std::system(cmd.c_str());
    (void)rc;
  #else
    // Fallback for RHEL 8 / enterprise Linux where Firefox is the default browser
    if (std::filesystem::exists("/usr/bin/firefox")) {
        pid_t pid = fork();
        if (pid == 0) {
            int devnull = open("/dev/null", O_WRONLY);
            if (devnull >= 0) {
                dup2(devnull, STDOUT_FILENO);
                dup2(devnull, STDERR_FILENO);
                close(devnull);
            }
            execl("/usr/bin/firefox", "/usr/bin/firefox",
                  "--new-window", url.c_str(),
                  static_cast<char*>(nullptr));
            _exit(127);
        } else if (pid > 0) {
            std::cout << " Browser launched (/usr/bin/firefox)\n";
            return;
        }
    }
    std::string cmd = "xdg-open \"" + url + "\" >/dev/null 2>&1 &";
    int rc = std::system(cmd.c_str());
    (void)rc;
  #endif
#endif
}

std::filesystem::path get_user_prefs_path() {
    std::filesystem::path base;
#ifdef _WIN32
    char buf[MAX_PATH]{};
    DWORD len = GetEnvironmentVariableA("APPDATA", buf, MAX_PATH);
    if (len > 0 && len < MAX_PATH) {
        base = std::filesystem::path(buf) / "MaskStudio";
    } else {
        len = GetEnvironmentVariableA("USERPROFILE", buf, MAX_PATH);
        if (len > 0 && len < MAX_PATH) {
            base = std::filesystem::path(buf) / ".mask_studio";
        } else {
            base = std::filesystem::temp_directory_path() / "MaskStudio";
        }
    }
#else
    const char* home = std::getenv("HOME");
    if (home && home[0] != '\0') {
        base = std::filesystem::path(home) / ".config" / "mask_studio";
    } else {
        base = std::filesystem::temp_directory_path() / "mask_studio";
    }
#endif
    return base / "workspace_prefs.json";
}

} // namespace

int GuiServer::run(const GuiServerOptions& opts) {
#ifdef _WIN32
    WSADATA wsa{};
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        throw std::runtime_error("WSAStartup failed");
    }
#endif

    SocketHandle server = socket(AF_INET, SOCK_STREAM, 0);
    if (server == kInvalidSocket) {
        throw std::runtime_error("Failed to create TCP socket");
    }

#ifdef _WIN32
    int excl = 1;
    setsockopt(server, SOL_SOCKET, SO_EXCLUSIVEADDRUSE,
               reinterpret_cast<const char*>(&excl), sizeof(excl));
#else
    int opt = 1;
    setsockopt(server, SOL_SOCKET, SO_REUSEADDR,
               reinterpret_cast<const char*>(&opt), sizeof(opt));
#endif

    uint16_t bound_port = opts.port;
    bool bound = false;
    // Try up to 100 consecutive ports starting from opts.port
    for (int attempt = 0; attempt < 100; ++attempt) {
        sockaddr_in addr{};
        addr.sin_family = AF_INET;
        addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        addr.sin_port = htons(bound_port);
        if (bind(server, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == 0) {
            bound = true;
            break;
        }
        ++bound_port;
    }
    // Fallback to OS kernel ephemeral port (port = 0) so unlimited concurrent users never collide
    if (!bound) {
        sockaddr_in addr{};
        addr.sin_family = AF_INET;
        addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        addr.sin_port = 0;
        if (bind(server, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == 0) {
            sockaddr_in assigned{};
#ifdef _WIN32
            int alen = sizeof(assigned);
#else
            socklen_t alen = sizeof(assigned);
#endif
            if (getsockname(server, reinterpret_cast<sockaddr*>(&assigned), &alen) == 0) {
                bound_port = ntohs(assigned.sin_port);
                bound = true;
            }
        }
    }
    if (!bound || listen(server, 16) != 0) {
        close_socket(server);
        throw std::runtime_error("Failed to bind/listen local GUI server");
    }

    // Per-user, per-process, per-port isolated temp directory (multi-user Linux server safe)
#ifdef _WIN32
    std::string user_tag = "u" + std::to_string(static_cast<unsigned long>(GetCurrentProcessId()));
#else
    std::string user_tag = "u" + std::to_string(static_cast<unsigned long>(getuid())) +
                           "_p" + std::to_string(static_cast<unsigned long>(getpid()));
#endif
    const auto root_tmp = std::filesystem::temp_directory_path() /
                          ("gds2mebes_" + user_tag + "_" + std::to_string(bound_port));
    const auto session_dir = root_tmp / "session";
    const auto profile_dir = root_tmp / "profile";
    std::filesystem::create_directories(session_dir);
    std::filesystem::create_directories(profile_dir);
#ifndef _WIN32
    std::error_code perm_ec;
    std::filesystem::permissions(root_tmp,
                                 std::filesystem::perms::owner_all,
                                 std::filesystem::perm_options::replace, perm_ec);
#endif

    // RAII cleanup of isolated temp directory on exit
    struct TempDirGuard {
        std::filesystem::path dir;
        ~TempDirGuard() {
            std::error_code ec;
            std::filesystem::remove_all(dir, ec);
        }
    } tmp_guard{root_tmp};

    std::vector<std::string> download_files;
    std::vector<SessionLayer> session_layers;
    std::unordered_map<std::string, GdsLibrary> session_gds_libs;
    std::vector<GdsCellDef> session_custom_cells;
    std::vector<GdsSRefPlacement> session_custom_srefs;

    struct AsyncBoolJob {
        std::string id;
        std::string kind; // "xor" or "boolean"
        std::atomic<bool> cancel_flag{false};
        std::mutex mtx;
        std::string state = "running"; // "running", "done", "cancelled", "error"
        double percent = 0.0;
        size_t done_strips = 0;
        size_t total_strips = 0;
        size_t output_polygons = 0;
        unsigned int threads_used = 1;
        std::string stage = "init";
        std::string error_msg;
        std::vector<std::string> logs;
        std::chrono::steady_clock::time_point start_time = std::chrono::steady_clock::now();
        double elapsed_ms = 0.0;

        bool committed = false;
        std::string committed_result_json;

        bool xor_split = false;
        int16_t out_layer = 999;
        int16_t out_dt = 0;
        std::string name_a;
        std::string name_b;
        std::string orig_file;
        std::string bool_op_str;
        XorSplitResult xor_res;
        BooleanResult bool_res;

        std::thread worker;
    };
    std::unordered_map<std::string, std::shared_ptr<AsyncBoolJob>> async_jobs;
    uint64_t next_job_seq = 1;
    struct AsyncJobsGuard {
        std::unordered_map<std::string, std::shared_ptr<AsyncBoolJob>>& jobs;
        ~AsyncJobsGuard() {
            for (auto& kv : jobs) {
                if (kv.second) {
                    kv.second->cancel_flag.store(true, std::memory_order_relaxed);
                    if (kv.second->worker.joinable()) kv.second->worker.join();
                }
            }
        }
    } async_jobs_guard{async_jobs};

    auto format_job_log_line = [](const std::chrono::steady_clock::time_point& t0, const std::string& msg) {
        const double sec = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
        const int mins = static_cast<int>(sec) / 60;
        const double rem = sec - mins * 60;
        std::ostringstream oss;
        oss << "[" << std::setw(2) << std::setfill('0') << mins << ":"
            << std::fixed << std::setprecision(2) << std::setw(5) << std::setfill('0') << rem << "] " << msg;
        return oss.str();
    };

    auto commit_xor_to_session = [&](XorSplitResult& xres,
                                     const std::string& name_a,
                                     const std::string& name_b,
                                     int16_t out_layer,
                                     int16_t out_dt,
                                     bool split) -> std::string {
        auto& res_a_only = xres.a_only;
        auto& res_b_only = xres.b_only;
        std::vector<size_t> created_ids;
        auto push_xor_layer = [&](const std::string& lname, int16_t lnum, int16_t ldt, std::vector<Polygon>&& polys) {
            SessionLayer sl;
            sl.id = session_layers.size();
            sl.name = lname;
            sl.source_file = "XOR_RESULT";
            sl.source_format = "xor";
            sl.layer = lnum;
            sl.datatype = ldt;
            sl.address_unit_um = 0.001;
            sl.shape_kinds.assign(polys.size(), 3);
            sl.polygons_um = std::move(polys);
            session_layers.push_back(std::move(sl));
            created_ids.push_back(session_layers.back().id);
        };

        struct DiffMark { double x; double y; double min_x; double min_y; double max_x; double max_y; std::string kind; };
        std::vector<DiffMark> marks;
        auto add_marks = [&](const std::vector<Polygon>& ps, const std::string& kind) {
            for (const auto& p : ps) {
                if (marks.size() >= 100) break;
                auto bb = p.bbox();
                marks.push_back({0.5 * (bb.min_x + bb.max_x), 0.5 * (bb.min_y + bb.max_y),
                                 bb.min_x, bb.min_y, bb.max_x, bb.max_y, kind});
            }
        };
        add_marks(res_a_only.polygons, "A-only");
        add_marks(res_b_only.polygons, "B-only");

        const size_t a_cnt = res_a_only.polygons.size();
        const size_t b_cnt = res_b_only.polygons.size();
        const double a_area = res_a_only.total_area_um2;
        const double b_area = res_b_only.total_area_um2;

        if (split) {
            if (!res_a_only.polygons.empty()) {
                push_xor_layer("XOR A-only (" + name_a + ")", out_layer, out_dt, std::move(res_a_only.polygons));
            }
            if (!res_b_only.polygons.empty()) {
                push_xor_layer("XOR B-only (" + name_b + ")", static_cast<int16_t>(out_layer + 1), out_dt, std::move(res_b_only.polygons));
            }
        } else {
            std::vector<Polygon> combined;
            combined.reserve(a_cnt + b_cnt);
            for (auto& p : res_a_only.polygons) combined.push_back(std::move(p));
            for (auto& p : res_b_only.polygons) combined.push_back(std::move(p));
            if (!combined.empty()) {
                push_xor_layer("XOR (" + name_a + " ^ " + name_b + ")", out_layer, out_dt, std::move(combined));
            }
        }

        std::vector<SessionLayer*> ptrs;
        for (size_t cid : created_ids) ptrs.push_back(&session_layers[cid]);

        std::ostringstream oss;
        oss << "{"
            << "\"a_only_count\":" << a_cnt << ","
            << "\"a_only_area_um2\":" << a_area << ","
            << "\"b_only_count\":" << b_cnt << ","
            << "\"b_only_area_um2\":" << b_area << ","
            << "\"total_diff_count\":" << (a_cnt + b_cnt) << ","
            << "\"total_diff_area_um2\":" << (a_area + b_area) << ","
            << "\"threads_used\":" << xres.threads_used << ","
            << "\"elapsed_ms\":" << xres.elapsed_ms << ","
            << "\"created_ids\":[";
        for (size_t i = 0; i < created_ids.size(); ++i) {
            if (i) oss << ",";
            oss << created_ids[i];
        }
        oss << "],\"markers\":[";
        for (size_t i = 0; i < marks.size(); ++i) {
            if (i) oss << ",";
            oss << "{\"x\":" << marks[i].x << ",\"y\":" << marks[i].y
                << ",\"bbox\":[" << marks[i].min_x << "," << marks[i].min_y << ","
                << marks[i].max_x << "," << marks[i].max_y << "]"
                << ",\"kind\":\"" << json_escape(marks[i].kind) << "\"}";
        }
        oss << "],\"overlay\":" << session_layers_to_json(ptrs) << "}";
        return oss.str();
    };

    std::string url = "http://127.0.0.1:" + std::to_string(bound_port);

    std::string app_mode_str = "all";
    std::string app_title = "Mask Studio";
    if (opts.app_mode == GuiAppMode::ViewerOnly) {
        app_mode_str = "viewer";
        app_title = "Mask Studio — Viewer";
    } else if (opts.app_mode == GuiAppMode::FractureOnly) {
        app_mode_str = "fracture";
        app_title = "Mask Studio — Fracturing";
    }

    std::string index_html(kGuiIndexHtml);
    {
        std::string inject = "<script>window.MASK_APP_MODE=\"" + app_mode_str + "\";</script>\n</head>";
        auto pos = index_html.find("</head>");
        if (pos != std::string::npos) {
            index_html.replace(pos, 7, inject);
        }
    }

    std::cout << "==============================================\n"
              << " " << app_title << " running at: " << url << "\n"
              << " Dedicated App Window mode enabled.\n"
              << " Isolated session dir: " << root_tmp.string() << "\n"
              << "==============================================\n";

    if (opts.open_browser) {
        launch_dedicated_app_window(url, bound_port, profile_dir);
    }

    bool running = true;
    while (running) {
        SocketHandle client = accept(server, nullptr, nullptr);
        if (client == kInvalidSocket) continue;

        try {
            HttpRequest req;
            if (!read_http_request(client, req)) {
                close_socket(client);
                continue;
            }

            if (req.method == "GET" && req.path == "/") {
                send_response(client, 200, "OK", "text/html; charset=utf-8", index_html);
            } else if (req.method == "POST" && req.path == "/api/upload-gds") {
                std::string fname = sanitize_filename(get_query_param(req.query, "name"));
                auto dest = session_dir / fname;
                {
                    std::ofstream ofs(dest, std::ios::binary | std::ios::trunc);
                    ofs.write(req.body.data(), static_cast<std::streamsize>(req.body.size()));
                }
                auto scan = BatchRunner::scan_gds(dest.string());
                send_response(client, 200, "OK", "application/json",
                              scan_to_json(dest.string(), fname, scan));
            } else if (req.method == "POST" && req.path == "/api/scan-path") {
                std::string gds_path = req.body;
                while (!gds_path.empty() &&
                       (gds_path.back() == '\r' || gds_path.back() == '\n' || gds_path.back() == ' ')) {
                    gds_path.pop_back();
                }
                auto scan = BatchRunner::scan_gds(gds_path);
                std::string dname = std::filesystem::path(gds_path).filename().string();
                send_response(client, 200, "OK", "application/json",
                              scan_to_json(gds_path, dname, scan));
            } else if (req.method == "POST" && req.path == "/api/parse-batch") {
                auto cfg = BatchRunner::parse_batch_text(req.body);
                std::ostringstream oss;
                oss << "{"
                    << "\"input_gds_path\":\"" << json_escape(cfg.input_gds_path) << "\","
                    << "\"output_dir\":\"" << json_escape(cfg.output_dir) << "\","
                    << "\"top_cell\":\"" << json_escape(cfg.top_cell) << "\","
                    << "\"default_mode\":" << static_cast<int>(cfg.default_mode) << ","
                    << "\"default_au\":" << cfg.default_address_unit_um << ","
                    << "\"default_scale\":" << cfg.default_scale << ","
                    << "\"default_bias_um\":" << cfg.default_bias_um << ","
                    << "\"mirror_x\":" << (cfg.mirror_x ? "true" : "false") << ","
                    << "\"mirror_y\":" << (cfg.mirror_y ? "true" : "false") << ","
                    << "\"default_stripe\":" << cfg.default_stripe_height << ","
                    << "\"merge_adjacent\":" << (cfg.merge_adjacent ? "true" : "false") << ","
                    << "\"jobs\":[";
                for (size_t i = 0; i < cfg.jobs.size(); ++i) {
                    if (i) oss << ",";
                    const auto& j = cfg.jobs[i];
                    oss << "{\"layer_spec\":\"" << json_escape(j.layer_spec) << "\","
                        << "\"output_filename\":\"" << json_escape(j.output_filename) << "\","
                        << "\"pattern_name\":\"" << json_escape(j.pattern_name) << "\","
                        << "\"mode\":" << (j.mode.has_value() ? std::to_string(static_cast<int>(*j.mode)) : "null") << ","
                        << "\"au\":" << (j.address_unit_um.has_value() ? std::to_string(*j.address_unit_um) : "null") << ","
                        << "\"stripe\":" << (j.stripe_height.has_value() ? std::to_string(*j.stripe_height) : "null")
                        << "}";
                }
                oss << "]}";
                send_response(client, 200, "OK", "application/json", oss.str());
            } else if (req.method == "POST" && req.path == "/api/run-batch") {
                auto cfg = BatchRunner::parse_batch_text(req.body);
                auto results = BatchRunner::run(cfg);

                std::ostringstream oss;
                oss << "{\"results\":[";
                for (size_t i = 0; i < results.size(); ++i) {
                    if (i) oss << ",";
                    const auto& r = results[i];
                    size_t dl_id = 0;
                    if (r.success) {
                        dl_id = download_files.size();
                        download_files.push_back(r.resolved_output_path);
                    }
                    const auto& h = r.report.mebes.header;
                    const auto& st = r.report.mebes.stats;
                    oss << "{"
                        << "\"success\":" << (r.success ? "true" : "false") << ","
                        << "\"layer_spec\":\"" << json_escape(r.job.layer_spec) << "\","
                        << "\"output_path\":\"" << json_escape(r.resolved_output_path) << "\","
                        << "\"error\":\"" << json_escape(r.error_message) << "\","
                        << "\"download_id\":" << dl_id << ","
                        << "\"total_figures\":" << h.total_figures << ","
                        << "\"rectangles\":" << st.rectangles << ","
                        << "\"parallelograms\":" << st.parallelograms << ","
                        << "\"trapezoids\":" << st.trapezoids << ","
                        << "\"stripes\":" << h.num_stripes << ","
                        << "\"offgrid_vertices\":" << r.report.offgrid_vertex_count << ","
                        << "\"max_offgrid_nm\":" << r.report.max_offgrid_nm << ","
                        << "\"bytes\":" << (static_cast<uint64_t>(h.total_sectors) * kMebesSectorBytes) << ","
                        << "\"valid_mebes_name\":" << (BatchRunner::is_valid_mebes_filename(r.job.output_filename) ? "true" : "false")
                        << "}";
                }
                std::string jb_text = JobDeckParser::generate_from_batch(
                    cfg.top_cell.empty() ? "MASK_JOB" : cfg.top_cell, results, cfg.output_dir);
                std::filesystem::path jb_path =
                    std::filesystem::path(cfg.output_dir.empty() ? "." : cfg.output_dir) / "mask_job.jb";
                {
                    std::ofstream jfs(jb_path, std::ios::trunc);
                    jfs << jb_text;
                }
                oss << "],\"job_deck_path\":\"" << json_escape(jb_path.string()) << "\","
                    << "\"job_deck_text\":\"" << json_escape(jb_text) << "\"}";
                send_response(client, 200, "OK", "application/json", oss.str());
            } else if (req.method == "POST" && req.path == "/api/overlay-upload") {
                std::string fname = sanitize_filename(get_query_param(req.query, "name"));
                std::string fmt = get_query_param(req.query, "fmt");
                std::string dir = get_query_param(req.query, "dir");
                auto dest = session_dir / ("ov_" + std::to_string(session_layers.size()) + "_" + fname);
                {
                    std::ofstream ofs(dest, std::ios::binary | std::ios::trunc);
                    ofs.write(req.body.data(), static_cast<std::streamsize>(req.body.size()));
                }
                std::string resolved_fmt = fmt.empty() ? detect_format_by_content(dest.string(), fname) : fmt;
                std::vector<SessionLayer*> added;
                std::string hier_json = "null";
                if (resolved_fmt == "job") {
                    auto deck = JobDeckParser::parse_text(req.body, dir.empty() ? "." : dir);
                    added = append_job_deck_layers(session_layers, deck, fname);
                } else {
                    added = load_any_file_to_session(session_layers, dest.string(), fname, resolved_fmt, &hier_json, &session_gds_libs);
                }
                std::string payload = session_layers_to_json(added);
                if (!payload.empty() && payload.back() == '}' && hier_json != "null") {
                    payload.pop_back();
                    payload += ",\"hierarchy\":" + hier_json + "}";
                }
                send_response(client, 200, "OK", "application/json", payload);
            } else if (req.method == "POST" && req.path == "/api/overlay-path") {
                std::string fmt = get_query_param(req.query, "fmt");
                std::string fpath = req.body;
                while (!fpath.empty() &&
                       (fpath.back() == '\r' || fpath.back() == '\n' || fpath.back() == ' ')) {
                    fpath.pop_back();
                }
                std::string fname = std::filesystem::path(fpath).filename().string();
                std::string hier_json = "null";
                auto added = load_any_file_to_session(session_layers, fpath, fname, fmt, &hier_json, &session_gds_libs);
                std::string payload = session_layers_to_json(added);
                if (!payload.empty() && payload.back() == '}' && hier_json != "null") {
                    payload.pop_back();
                    payload += ",\"hierarchy\":" + hier_json + "}";
                }
                send_response(client, 200, "OK", "application/json", payload);
            } else if (req.method == "GET" && req.path == "/api/overlay-result") {
                size_t id = static_cast<size_t>(std::stoull(get_query_param(req.query, "id")));
                if (id >= download_files.size()) {
                    send_response(client, 404, "Not Found", "application/json", "{\"error\":\"Not found\"}");
                } else {
                    std::string fpath = download_files[id];
                    std::string fname = std::filesystem::path(fpath).filename().string();
                    auto added = load_any_file_to_session(session_layers, fpath, fname, "mebes");
                    send_response(client, 200, "OK", "application/json", session_layers_to_json(added));
                }
            } else if (req.method == "POST" && req.path == "/api/export-oas") {
                // Query: ids=0,1,2 & name=output.oas & cell=TOP & save_path=(optional) & shifts=id:dx:dy,...
                std::string ids_str = get_query_param(req.query, "ids");
                std::string out_name = sanitize_filename(get_query_param(req.query, "name"));
                if (out_name.empty() || out_name == "uploaded.gds") out_name = "exported.oas";
                if (std::filesystem::path(out_name).extension() != ".oas") out_name += ".oas";
                std::string cell_name = get_query_param(req.query, "cell");
                if (cell_name.empty()) cell_name = "TOP";
                std::string save_path = get_query_param(req.query, "save_path");
                double export_scale = 1.0;
                std::string es_str = get_query_param(req.query, "export_scale");
                if (!es_str.empty()) {
                    try {
                        double v = std::stod(es_str);
                        if (v > 0.0) export_scale = v;
                    } catch (...) {}
                }

                // Parse optional per-layer transforms in um: "id:dx:dy[:scale],..."
                struct LayerXform { double dx = 0.0, dy = 0.0, sc = 1.0; };
                std::unordered_map<size_t, LayerXform> shift_map;
                std::string shifts_str = get_query_param(req.query, "shifts");
                if (!shifts_str.empty()) {
                    std::istringstream sss(shifts_str);
                    std::string item;
                    while (std::getline(sss, item, ',')) {
                        std::vector<std::string> parts;
                        std::istringstream pss(item);
                        std::string p;
                        while (std::getline(pss, p, ':')) parts.push_back(p);
                        if (parts.size() < 3) continue;
                        try {
                            size_t lid = static_cast<size_t>(std::stoull(parts[0]));
                            LayerXform xf;
                            xf.dx = std::stod(parts[1]);
                            xf.dy = std::stod(parts[2]);
                            if (parts.size() >= 4) xf.sc = std::stod(parts[3]);
                            shift_map[lid] = xf;
                        } catch (...) {}
                    }
                }

                OasisDocument oas;
                oas.top_cell = cell_name;
                oas.unit_per_um = 1000.0; // 1 nm resolution

                std::istringstream iss(ids_str);
                std::string tok;
                int16_t fallback_layer = 1;
                while (std::getline(iss, tok, ',')) {
                    if (tok.empty()) continue;
                    size_t lid = static_cast<size_t>(std::stoull(tok));
                    if (lid >= session_layers.size()) continue;
                    const auto& L = session_layers[lid];
                    LayerXform xf;
                    auto sit = shift_map.find(lid);
                    if (sit != shift_map.end()) xf = sit->second;
                    int16_t use_layer = (L.layer > 0) ? L.layer : fallback_layer++;
                    for (auto p : L.polygons_um) {
                        p.layer = use_layer;
                        p.datatype = L.datatype;
                        if (xf.sc != 1.0 || xf.dx != 0.0 || xf.dy != 0.0 || export_scale != 1.0) {
                            for (auto& v : p.vertices) {
                                v.x = (v.x * xf.sc + xf.dx) * export_scale;
                                v.y = (v.y * xf.sc + xf.dy) * export_scale;
                            }
                        }
                        oas.polygons.push_back(std::move(p));
                    }
                }

                std::ostringstream oas_stream(std::ios::binary);
                OasisIO::write_stream(oas_stream, oas);
                std::string bytes = oas_stream.str();

                if (!save_path.empty()) {
                    std::filesystem::path sp(save_path);
                    if (sp.has_parent_path()) std::filesystem::create_directories(sp.parent_path());
                    std::ofstream ofs(sp, std::ios::binary | std::ios::trunc);
                    ofs.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
                    send_response(client, 200, "OK", "application/json",
                                  "{\"saved\":true,\"path\":\"" + json_escape(sp.string()) +
                                  "\",\"bytes\":" + std::to_string(bytes.size()) +
                                  ",\"polygons\":" + std::to_string(oas.polygons.size()) + "}");
                } else {
                    send_response(client, 200, "OK", "application/octet-stream", bytes,
                                  "Content-Disposition: attachment; filename=\"" + out_name + "\"\r\n");
                }
            } else if (req.method == "POST" && req.path == "/api/export-gds") {
                std::string ids_str = get_query_param(req.query, "ids");
                std::string cell_name = get_query_param(req.query, "cell");
                if (cell_name.empty()) cell_name = "XOR_TOP";
                std::string out_name = sanitize_filename(get_query_param(req.query, "name"));
                if (out_name.empty() || out_name == "uploaded.gds") out_name = "xor_result.gds";
                std::string save_path = get_query_param(req.query, "save_path");
                double export_scale = 1.0;
                std::string scale_s = get_query_param(req.query, "scale");
                if (!scale_s.empty()) {
                    export_scale = std::stod(scale_s);
                    if (export_scale <= 0.0) export_scale = 1.0;
                }
                std::string shifts_str = get_query_param(req.query, "shifts");
                struct GdsXform { double dx = 0.0; double dy = 0.0; double sc = 1.0; };
                std::unordered_map<size_t, GdsXform> shift_map;
                if (!shifts_str.empty()) {
                    std::istringstream sss(shifts_str);
                    std::string item;
                    while (std::getline(sss, item, ';')) {
                        auto c1 = item.find(':');
                        if (c1 == std::string::npos) continue;
                        auto c2 = item.find(',', c1 + 1);
                        if (c2 == std::string::npos) continue;
                        auto c3 = item.find(',', c2 + 1);
                        try {
                            size_t lid = static_cast<size_t>(std::stoull(item.substr(0, c1)));
                            double dx = std::stod(item.substr(c1 + 1, c2 - c1 - 1));
                            double dy = (c3 == std::string::npos)
                                            ? std::stod(item.substr(c2 + 1))
                                            : std::stod(item.substr(c2 + 1, c3 - c2 - 1));
                            double sc = (c3 == std::string::npos) ? 1.0 : std::stod(item.substr(c3 + 1));
                            if (sc <= 0.0) sc = 1.0;
                            shift_map[lid] = {dx, dy, sc};
                        } catch (...) {}
                    }
                }

                std::vector<Polygon> out_polys;
                std::istringstream iss(ids_str);
                std::string tok;
                int16_t fallback_layer = 1;
                while (std::getline(iss, tok, ',')) {
                    if (tok.empty()) continue;
                    size_t lid = static_cast<size_t>(std::stoull(tok));
                    if (lid >= session_layers.size()) continue;
                    const auto& L = session_layers[lid];
                    GdsXform xf;
                    auto sit = shift_map.find(lid);
                    if (sit != shift_map.end()) xf = sit->second;
                    int16_t use_layer = (L.layer > 0) ? L.layer : fallback_layer++;
                    for (auto p : L.polygons_um) {
                        p.layer = use_layer;
                        p.datatype = L.datatype;
                        if (xf.sc != 1.0 || xf.dx != 0.0 || xf.dy != 0.0 || export_scale != 1.0) {
                            for (auto& v : p.vertices) {
                                v.x = (v.x * xf.sc + xf.dx) * export_scale;
                                v.y = (v.y * xf.sc + xf.dy) * export_scale;
                            }
                        }
                        out_polys.push_back(std::move(p));
                    }
                }

                std::ostringstream gds_stream(std::ios::binary);
                if (!session_custom_cells.empty()) {
                    std::vector<GdsCellDef> all_cells;
                    GdsCellDef top_def;
                    top_def.name = cell_name;
                    top_def.polygons = std::move(out_polys);
                    for (auto sr : session_custom_srefs) {
                        sr.x_um *= export_scale;
                        sr.y_um *= export_scale;
                        top_def.srefs.push_back(std::move(sr));
                    }
                    all_cells.push_back(std::move(top_def));
                    for (auto cd : session_custom_cells) {
                        if (export_scale != 1.0) {
                            for (auto& p : cd.polygons) {
                                for (auto& v : p.vertices) {
                                    v.x *= export_scale;
                                    v.y *= export_scale;
                                }
                            }
                        }
                        all_cells.push_back(std::move(cd));
                    }
                    GdsWriter::write_hierarchy_stream(gds_stream, all_cells, 0.001);
                } else {
                    GdsWriter::write_stream(gds_stream, out_polys, cell_name, 0.001);
                }
                std::string bytes = gds_stream.str();

                if (!save_path.empty()) {
                    std::filesystem::path sp(save_path);
                    if (sp.has_parent_path()) std::filesystem::create_directories(sp.parent_path());
                    std::ofstream ofs(sp, std::ios::binary | std::ios::trunc);
                    ofs.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
                    send_response(client, 200, "OK", "application/json",
                                  "{\"saved\":true,\"path\":\"" + json_escape(sp.string()) +
                                  "\",\"bytes\":" + std::to_string(bytes.size()) +
                                  ",\"polygons\":" + std::to_string(out_polys.size()) + "}");
                } else {
                    send_response(client, 200, "OK", "application/octet-stream", bytes,
                                  "Content-Disposition: attachment; filename=\"" + out_name + "\"\r\n");
                }
            } else if (req.method == "GET" && req.path == "/api/system-info") {
                const auto cpu = BooleanEngine::detect_cpu_info();
#ifdef __linux__
                const char* plat = "linux";
#elif defined(_WIN32)
                const char* plat = "windows";
#elif defined(__APPLE__)
                const char* plat = "macos";
#else
                const char* plat = "unix";
#endif
                std::ostringstream oss;
                oss << "{\"logical_cores\":" << cpu.logical_cores
                    << ",\"available_cores\":" << cpu.available_cores
                    << ",\"recommended_cores\":" << cpu.recommended_cores
                    << ",\"platform\":\"" << plat << "\"}";
                send_response(client, 200, "OK", "application/json", oss.str());
            } else if (req.method == "GET" && req.path == "/api/jobs/status") {
                auto qp = [&](const std::string& k) { return get_query_param(req.query, k); };
                std::string jid = qp("id");
                auto it = async_jobs.find(jid);
                if (it == async_jobs.end() || !it->second) {
                    send_response(client, 404, "Not Found", "application/json", "{\"error\":\"Job not found\"}");
                } else {
                    auto job = it->second;
                    size_t log_from = qp("log_from").empty() ? 0 : static_cast<size_t>(std::stoull(qp("log_from")));
                    std::string state_copy, stage_copy, err_copy, result_json;
                    double pct = 0.0, elapsed_ms = 0.0;
                    size_t done_s = 0, total_s = 0, out_polys = 0, log_total = 0;
                    unsigned int t_used = 1;
                    std::vector<std::string> new_logs;
                    bool need_commit = false;
                    {
                        std::lock_guard<std::mutex> lk(job->mtx);
                        state_copy = job->state;
                        stage_copy = job->stage;
                        err_copy = job->error_msg;
                        pct = job->percent;
                        done_s = job->done_strips;
                        total_s = job->total_strips;
                        out_polys = job->output_polygons;
                        t_used = job->threads_used;
                        elapsed_ms = (job->state == "running")
                            ? std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - job->start_time).count()
                            : job->elapsed_ms;
                        log_total = job->logs.size();
                        for (size_t i = log_from; i < job->logs.size(); ++i) {
                            new_logs.push_back(job->logs[i]);
                        }
                        if (job->state == "done" && !job->committed) {
                            need_commit = true;
                        } else if (job->committed) {
                            result_json = job->committed_result_json;
                        }
                    }

                    // Commit finished worker results to session_layers safely on the main HTTP thread
                    if (need_commit) {
                        if (job->worker.joinable()) job->worker.join();
                        std::string built;
                        if (job->kind == "xor") {
                            built = commit_xor_to_session(job->xor_res, job->name_a, job->name_b,
                                                          job->out_layer, job->out_dt, job->xor_split);
                        } else if (job->kind == "boolean") {
                            SessionLayer sl;
                            sl.id = session_layers.size();
                            sl.name = "BOOL_" + job->bool_op_str + " (L" + std::to_string(job->out_layer) + ":" + std::to_string(job->out_dt) + ")";
                            sl.source_file = job->orig_file.empty() ? "EDITED_DB" : job->orig_file;
                            sl.source_format = "gds";
                            sl.layer = job->out_layer;
                            sl.datatype = job->out_dt;
                            sl.address_unit_um = 0.001;
                            sl.shape_kinds.assign(job->bool_res.polygons.size(), 3);
                            sl.polygons_um = std::move(job->bool_res.polygons);
                            session_layers.push_back(std::move(sl));
                            std::vector<SessionLayer*> ptrs = {&session_layers.back()};
                            built = session_layers_to_json(ptrs);
                        }
                        std::lock_guard<std::mutex> lk(job->mtx);
                        job->committed = true;
                        job->committed_result_json = built;
                        result_json = built;
                    } else if ((state_copy == "cancelled" || state_copy == "error") && job->worker.joinable()) {
                        job->worker.join();
                    }

                    std::ostringstream oss;
                    oss << "{\"job_id\":\"" << json_escape(job->id) << "\""
                        << ",\"kind\":\"" << json_escape(job->kind) << "\""
                        << ",\"state\":\"" << json_escape(state_copy) << "\""
                        << ",\"stage\":\"" << json_escape(stage_copy) << "\""
                        << ",\"percent\":" << pct
                        << ",\"done_strips\":" << done_s
                        << ",\"total_strips\":" << total_s
                        << ",\"output_polygons\":" << out_polys
                        << ",\"threads_used\":" << t_used
                        << ",\"elapsed_ms\":" << elapsed_ms
                        << ",\"error\":\"" << json_escape(err_copy) << "\""
                        << ",\"log_total\":" << log_total
                        << ",\"logs\":[";
                    for (size_t i = 0; i < new_logs.size(); ++i) {
                        if (i) oss << ",";
                        oss << "\"" << json_escape(new_logs[i]) << "\"";
                    }
                    oss << "]";
                    if (!result_json.empty()) {
                        oss << ",\"result\":" << result_json;
                    }
                    oss << "}";
                    send_response(client, 200, "OK", "application/json", oss.str());
                }
            } else if (req.method == "POST" && req.path == "/api/jobs/cancel") {
                std::string jid = get_query_param(req.query, "id");
                auto it = async_jobs.find(jid);
                if (it == async_jobs.end() || !it->second) {
                    send_response(client, 404, "Not Found", "application/json", "{\"error\":\"Job not found\"}");
                } else {
                    it->second->cancel_flag.store(true, std::memory_order_relaxed);
                    {
                        std::lock_guard<std::mutex> lk(it->second->mtx);
                        it->second->logs.push_back(format_job_log_line(it->second->start_time, "취소 요청 수신 — 현재 스트립 완료 후 중단합니다..."));
                    }
                    send_response(client, 200, "OK", "application/json", "{\"ok\":true}");
                }
            } else if (req.method == "POST" && req.path == "/api/xor-layers/start") {
                auto qp = [&](const std::string& k) { return get_query_param(req.query, k); };
                if (qp("a").empty() || qp("b").empty()) {
                    throw std::runtime_error("Missing layer IDs (a, b) for geometric XOR.");
                }
                size_t id_a = static_cast<size_t>(std::stoull(qp("a")));
                size_t id_b = static_cast<size_t>(std::stoull(qp("b")));
                if (id_a >= session_layers.size() || id_b >= session_layers.size()) {
                    throw std::runtime_error("Invalid layer ID for geometric XOR.");
                }
                int16_t out_layer = qp("layer").empty() ? static_cast<int16_t>(999) : static_cast<int16_t>(std::stoi(qp("layer")));
                int16_t out_dt = qp("dt").empty() ? static_cast<int16_t>(0) : static_cast<int16_t>(std::stoi(qp("dt")));
                bool split = (qp("split") == "1" || qp("split") == "true");
                unsigned int req_threads = qp("threads").empty() ? 0u : static_cast<unsigned int>(std::max(0, std::stoi(qp("threads"))));
                double dx_a = qp("dx_a").empty() ? 0.0 : std::stod(qp("dx_a"));
                double dy_a = qp("dy_a").empty() ? 0.0 : std::stod(qp("dy_a"));
                double sc_a = qp("sc_a").empty() ? 1.0 : std::stod(qp("sc_a"));
                double dx_b = qp("dx_b").empty() ? 0.0 : std::stod(qp("dx_b"));
                double dy_b = qp("dy_b").empty() ? 0.0 : std::stod(qp("dy_b"));
                double sc_b = qp("sc_b").empty() ? 1.0 : std::stod(qp("sc_b"));

                auto xform_polys = [](const std::vector<Polygon>& src, double dx, double dy, double sc) {
                    std::vector<Polygon> out = src;
                    if (sc != 1.0 || dx != 0.0 || dy != 0.0) {
                        for (auto& p : out) {
                            for (auto& v : p.vertices) {
                                v.x = v.x * sc + dx;
                                v.y = v.y * sc + dy;
                            }
                        }
                    }
                    return out;
                };

                auto job = std::make_shared<AsyncBoolJob>();
                job->id = "xor_" + std::to_string(next_job_seq++);
                job->kind = "xor";
                job->xor_split = split;
                job->out_layer = out_layer;
                job->out_dt = out_dt;
                job->name_a = session_layers[id_a].name;
                job->name_b = session_layers[id_b].name;
                job->start_time = std::chrono::steady_clock::now();

                auto pa = std::make_shared<std::vector<Polygon>>(xform_polys(session_layers[id_a].polygons_um, dx_a, dy_a, sc_a));
                auto pb = std::make_shared<std::vector<Polygon>>(xform_polys(session_layers[id_b].polygons_um, dx_b, dy_b, sc_b));
                const auto cpu = BooleanEngine::detect_cpu_info();
                const unsigned int used_t = req_threads == 0 ? cpu.recommended_cores : std::clamp(req_threads, 1u, std::max(1u, cpu.available_cores));
                job->threads_used = used_t;
                job->logs.push_back(format_job_log_line(job->start_time,
                    "XOR 작업 시작: [" + job->name_a + "] (" + std::to_string(pa->size()) + "도형) ⊕ [" +
                    job->name_b + "] (" + std::to_string(pb->size()) + "도형) · 요청 CPU " +
                    std::to_string(used_t) + "/" + std::to_string(cpu.available_cores)));

                async_jobs[job->id] = job;
                job->worker = std::thread([job, pa, pb, out_layer, out_dt, split, used_t, format_job_log_line]() {
                    try {
                        BooleanOptions bopts;
                        bopts.num_threads = used_t;
                        bopts.cancel_flag = &job->cancel_flag;
                        bopts.on_progress = [job, format_job_log_line](const BooleanProgress& pr) {
                            std::lock_guard<std::mutex> lk(job->mtx);
                            job->percent = pr.percent;
                            job->done_strips = pr.done_strips;
                            job->total_strips = pr.total_strips;
                            job->output_polygons = pr.output_polygons;
                            job->stage = pr.stage;
                            if (!pr.message.empty()) {
                                job->logs.push_back(format_job_log_line(job->start_time, pr.message));
                            }
                        };
                        auto res = BooleanEngine::compute_xor_split(
                            *pa, *pb, out_layer,
                            split ? static_cast<int16_t>(out_layer + 1) : out_layer,
                            out_dt, bopts);
                        std::lock_guard<std::mutex> lk(job->mtx);
                        job->elapsed_ms = res.elapsed_ms;
                        job->threads_used = res.threads_used;
                        if (res.cancelled) {
                            job->state = "cancelled";
                            job->stage = "cancelled";
                        } else {
                            job->xor_res = std::move(res);
                            job->percent = 100.0;
                            job->state = "done";
                            job->stage = "done";
                        }
                    } catch (const std::exception& ex) {
                        std::lock_guard<std::mutex> lk(job->mtx);
                        job->state = "error";
                        job->stage = "error";
                        job->error_msg = ex.what();
                        job->elapsed_ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - job->start_time).count();
                        job->logs.push_back(format_job_log_line(job->start_time, std::string("오류: ") + ex.what()));
                    }
                });

                send_response(client, 200, "OK", "application/json",
                              "{\"job_id\":\"" + json_escape(job->id) + "\",\"threads\":" + std::to_string(used_t) + "}");
            } else if (req.method == "POST" && req.path == "/api/layer-op/boolean/start") {
                auto qp = [&](const std::string& k) { return get_query_param(req.query, k); };
                if (qp("id").empty() || qp("b").empty()) {
                    throw std::runtime_error("Missing layer IDs (id, b) for boolean operation.");
                }
                size_t id_a = static_cast<size_t>(std::stoull(qp("id")));
                size_t id_b = static_cast<size_t>(std::stoull(qp("b")));
                if (id_a >= session_layers.size() || id_b >= session_layers.size()) {
                    throw std::runtime_error("Invalid layer ID for boolean operation.");
                }
                int16_t out_l = qp("out_layer").empty() ? session_layers[id_a].layer : static_cast<int16_t>(std::stoi(qp("out_layer")));
                int16_t out_dt = qp("out_dt").empty() ? session_layers[id_a].datatype : static_cast<int16_t>(std::stoi(qp("out_dt")));
                unsigned int req_threads = qp("threads").empty() ? 0u : static_cast<unsigned int>(std::max(0, std::stoi(qp("threads"))));
                double dx_a = qp("dx").empty() ? 0.0 : std::stod(qp("dx"));
                double dy_a = qp("dy").empty() ? 0.0 : std::stod(qp("dy"));
                double sc_a = qp("sc").empty() ? 1.0 : std::stod(qp("sc"));
                double dx_b = qp("dx_b").empty() ? 0.0 : std::stod(qp("dx_b"));
                double dy_b = qp("dy_b").empty() ? 0.0 : std::stod(qp("dy_b"));
                double sc_b = qp("sc_b").empty() ? 1.0 : std::stod(qp("sc_b"));
                std::string bop_s = qp("bool_op");
                BoolOp bop = BoolOp::Union;
                if (bop_s == "diff" || bop_s == "a-b") bop = BoolOp::AMinusB;
                else if (bop_s == "b-a") bop = BoolOp::BMinusA;
                else if (bop_s == "intersect") bop = BoolOp::Intersect;
                else if (bop_s == "xor") bop = BoolOp::Xor;

                auto xform_polys = [](const std::vector<Polygon>& src, double dx, double dy, double sc) {
                    std::vector<Polygon> out = src;
                    if (sc != 1.0 || dx != 0.0 || dy != 0.0) {
                        for (auto& p : out) {
                            for (auto& v : p.vertices) {
                                v.x = v.x * sc + dx;
                                v.y = v.y * sc + dy;
                            }
                        }
                    }
                    return out;
                };

                auto job = std::make_shared<AsyncBoolJob>();
                job->id = "bool_" + std::to_string(next_job_seq++);
                job->kind = "boolean";
                job->out_layer = out_l;
                job->out_dt = out_dt;
                job->orig_file = session_layers[id_a].source_file;
                job->bool_op_str = bop_s.empty() ? "union" : bop_s;
                job->name_a = session_layers[id_a].name;
                job->name_b = session_layers[id_b].name;
                job->start_time = std::chrono::steady_clock::now();

                auto pa = std::make_shared<std::vector<Polygon>>(xform_polys(session_layers[id_a].polygons_um, dx_a, dy_a, sc_a));
                auto pb = std::make_shared<std::vector<Polygon>>(xform_polys(session_layers[id_b].polygons_um, dx_b, dy_b, sc_b));
                const auto cpu = BooleanEngine::detect_cpu_info();
                const unsigned int used_t = req_threads == 0 ? cpu.recommended_cores : std::clamp(req_threads, 1u, std::max(1u, cpu.available_cores));
                job->threads_used = used_t;
                job->logs.push_back(format_job_log_line(job->start_time,
                    "Boolean(" + job->bool_op_str + ") 시작: [" + job->name_a + "] (" + std::to_string(pa->size()) +
                    "도형) vs [" + job->name_b + "] (" + std::to_string(pb->size()) + "도형) · 요청 CPU " +
                    std::to_string(used_t) + "/" + std::to_string(cpu.available_cores)));

                async_jobs[job->id] = job;
                job->worker = std::thread([job, pa, pb, bop, out_l, out_dt, used_t, format_job_log_line]() {
                    try {
                        BooleanOptions bopts;
                        bopts.num_threads = used_t;
                        bopts.cancel_flag = &job->cancel_flag;
                        bopts.on_progress = [job, format_job_log_line](const BooleanProgress& pr) {
                            std::lock_guard<std::mutex> lk(job->mtx);
                            job->percent = pr.percent;
                            job->done_strips = pr.done_strips;
                            job->total_strips = pr.total_strips;
                            job->output_polygons = pr.output_polygons;
                            job->stage = pr.stage;
                            if (!pr.message.empty()) {
                                job->logs.push_back(format_job_log_line(job->start_time, pr.message));
                            }
                        };
                        auto res = BooleanEngine::compute(*pa, *pb, bop, out_l, out_dt, bopts);
                        std::lock_guard<std::mutex> lk(job->mtx);
                        job->elapsed_ms = res.elapsed_ms;
                        job->threads_used = res.threads_used;
                        if (res.cancelled) {
                            job->state = "cancelled";
                            job->stage = "cancelled";
                        } else {
                            job->bool_res = std::move(res);
                            job->percent = 100.0;
                            job->state = "done";
                            job->stage = "done";
                        }
                    } catch (const std::exception& ex) {
                        std::lock_guard<std::mutex> lk(job->mtx);
                        job->state = "error";
                        job->stage = "error";
                        job->error_msg = ex.what();
                        job->elapsed_ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - job->start_time).count();
                        job->logs.push_back(format_job_log_line(job->start_time, std::string("오류: ") + ex.what()));
                    }
                });

                send_response(client, 200, "OK", "application/json",
                              "{\"job_id\":\"" + json_escape(job->id) + "\",\"threads\":" + std::to_string(used_t) + "}");
            } else if (req.method == "POST" && req.path == "/api/xor-layers") {
                auto qp = [&](const std::string& k) { return get_query_param(req.query, k); };
                if (qp("a").empty() || qp("b").empty()) {
                    throw std::runtime_error("Missing layer IDs (a, b) for geometric XOR.");
                }
                size_t id_a = static_cast<size_t>(std::stoull(qp("a")));
                size_t id_b = static_cast<size_t>(std::stoull(qp("b")));
                if (id_a >= session_layers.size() || id_b >= session_layers.size()) {
                    throw std::runtime_error("Invalid layer ID for geometric XOR.");
                }
                int16_t out_layer = qp("layer").empty() ? static_cast<int16_t>(999) : static_cast<int16_t>(std::stoi(qp("layer")));
                int16_t out_dt = qp("dt").empty() ? static_cast<int16_t>(0) : static_cast<int16_t>(std::stoi(qp("dt")));
                bool split = (qp("split") == "1" || qp("split") == "true");
                unsigned int req_threads = qp("threads").empty() ? 0u : static_cast<unsigned int>(std::max(0, std::stoi(qp("threads"))));
                double dx_a = qp("dx_a").empty() ? 0.0 : std::stod(qp("dx_a"));
                double dy_a = qp("dy_a").empty() ? 0.0 : std::stod(qp("dy_a"));
                double sc_a = qp("sc_a").empty() ? 1.0 : std::stod(qp("sc_a"));
                double dx_b = qp("dx_b").empty() ? 0.0 : std::stod(qp("dx_b"));
                double dy_b = qp("dy_b").empty() ? 0.0 : std::stod(qp("dy_b"));
                double sc_b = qp("sc_b").empty() ? 1.0 : std::stod(qp("sc_b"));

                auto xform_polys = [](const std::vector<Polygon>& src, double dx, double dy, double sc) {
                    std::vector<Polygon> out = src;
                    if (sc != 1.0 || dx != 0.0 || dy != 0.0) {
                        for (auto& p : out) {
                            for (auto& v : p.vertices) {
                                v.x = v.x * sc + dx;
                                v.y = v.y * sc + dy;
                            }
                        }
                    }
                    return out;
                };

                const std::string name_a = session_layers[id_a].name;
                const std::string name_b = session_layers[id_b].name;
                auto pa = xform_polys(session_layers[id_a].polygons_um, dx_a, dy_a, sc_a);
                auto pb = xform_polys(session_layers[id_b].polygons_um, dx_b, dy_b, sc_b);

                BooleanOptions bopts;
                bopts.num_threads = req_threads;
                auto xres = BooleanEngine::compute_xor_split(
                    pa, pb, out_layer,
                    split ? static_cast<int16_t>(out_layer + 1) : out_layer,
                    out_dt, bopts);
                send_response(client, 200, "OK", "application/json",
                              commit_xor_to_session(xres, name_a, name_b, out_layer, out_dt, split));
            } else if (req.method == "POST" && req.path == "/api/edit/sync-layer") {
                auto qp = [&](const std::string& k) { return get_query_param(req.query, k); };
                std::string id_s = qp("id");
                int16_t lnum = qp("layer").empty() ? static_cast<int16_t>(1) : static_cast<int16_t>(std::stoi(qp("layer")));
                int16_t ldt = qp("dt").empty() ? static_cast<int16_t>(0) : static_cast<int16_t>(std::stoi(qp("dt")));
                std::string lname = qp("name");

                std::vector<Polygon> polys;
                std::istringstream bss(req.body);
                std::string line;
                while (std::getline(bss, line)) {
                    if (!line.empty() && line.back() == '\r') line.pop_back();
                    if (line.empty()) continue;
                    std::istringstream lss(line);
                    std::string tok;
                    std::vector<double> vals;
                    while (std::getline(lss, tok, ',')) {
                        if (!tok.empty()) vals.push_back(std::stod(tok));
                    }
                    if (vals.size() >= 6) {
                        Polygon p;
                        p.layer = lnum;
                        p.datatype = ldt;
                        for (size_t i = 0; i + 1 < vals.size(); i += 2) {
                            p.vertices.push_back({vals[i], vals[i + 1]});
                        }
                        polys.push_back(std::move(p));
                    }
                }

                SessionLayer* target = nullptr;
                if (id_s == "new" || id_s.empty()) {
                    SessionLayer sl;
                    sl.id = session_layers.size();
                    sl.name = lname.empty() ? ("EDIT_L" + std::to_string(lnum) + ":" + std::to_string(ldt)) : lname;
                    sl.source_file = qp("source_file").empty() ? "EDITED_DB" : qp("source_file");
                    sl.source_format = qp("source_format").empty() ? "gds" : qp("source_format");
                    sl.layer = lnum;
                    sl.datatype = ldt;
                    sl.address_unit_um = 0.001;
                    sl.shape_kinds.assign(polys.size(), 3);
                    sl.polygons_um = std::move(polys);
                    session_layers.push_back(std::move(sl));
                    target = &session_layers.back();
                } else {
                    size_t lid = static_cast<size_t>(std::stoull(id_s));
                    if (lid >= session_layers.size()) {
                        throw std::runtime_error("Invalid layer id for sync-layer");
                    }
                    auto& L = session_layers[lid];
                    L.layer = lnum;
                    L.datatype = ldt;
                    if (!lname.empty()) L.name = lname;
                    L.polygons_um = std::move(polys);
                    L.shape_kinds.assign(L.polygons_um.size(), 3);
                    target = &L;
                }
                std::vector<SessionLayer*> ptrs = {target};
                send_response(client, 200, "OK", "application/json", session_layers_to_json(ptrs));
            } else if (req.method == "POST" && req.path == "/api/edit/layer-op") {
                auto qp = [&](const std::string& k) { return get_query_param(req.query, k); };
                std::string op = qp("op");
                if (qp("a").empty()) throw std::runtime_error("Missing layer id 'a'");
                size_t id_a = static_cast<size_t>(std::stoull(qp("a")));
                if (id_a >= session_layers.size()) throw std::runtime_error("Invalid layer id 'a'");

                double dx_a = qp("dx_a").empty() ? 0.0 : std::stod(qp("dx_a"));
                double dy_a = qp("dy_a").empty() ? 0.0 : std::stod(qp("dy_a"));
                double sc_a = qp("sc_a").empty() ? 1.0 : std::stod(qp("sc_a"));
                auto xform = [](const std::vector<Polygon>& src, double dx, double dy, double sc) {
                    std::vector<Polygon> out = src;
                    if (sc != 1.0 || dx != 0.0 || dy != 0.0) {
                        for (auto& p : out) {
                            for (auto& v : p.vertices) { v.x = v.x * sc + dx; v.y = v.y * sc + dy; }
                        }
                    }
                    return out;
                };

                const int16_t orig_l = session_layers[id_a].layer;
                const int16_t orig_dt = session_layers[id_a].datatype;
                const std::string orig_name = session_layers[id_a].name;
                const std::string orig_file = session_layers[id_a].source_file;
                int16_t out_l = qp("layer").empty() ? orig_l : static_cast<int16_t>(std::stoi(qp("layer")));
                int16_t out_dt = qp("dt").empty() ? orig_dt : static_cast<int16_t>(std::stoi(qp("dt")));
                auto pa = xform(session_layers[id_a].polygons_um, dx_a, dy_a, sc_a);

                std::vector<Polygon> out_polys;
                std::string new_name = orig_name;

                if (op == "bias") {
                    double bias_um = qp("val").empty() ? 0.0 : std::stod(qp("val"));
                    out_polys = BooleanEngine::bias_polygons(pa, bias_um);
                    for (auto& p : out_polys) { p.layer = out_l; p.datatype = out_dt; }
                    new_name = orig_name + " [Bias " + qp("val") + "um]";
                } else if (op == "invert") {
                    double margin = qp("val").empty() ? 0.0 : std::stod(qp("val"));
                    double min_x = 1e30, min_y = 1e30, max_x = -1e30, max_y = -1e30;
                    for (const auto& p : pa) {
                        for (const auto& v : p.vertices) {
                            if (v.x < min_x) min_x = v.x;
                            if (v.x > max_x) max_x = v.x;
                            if (v.y < min_y) min_y = v.y;
                            if (v.y > max_y) max_y = v.y;
                        }
                    }
                    if (min_x > max_x) throw std::runtime_error("Cannot invert an empty layer");
                    Polygon frame;
                    frame.layer = out_l;
                    frame.datatype = out_dt;
                    frame.vertices = {
                        {min_x - margin, min_y - margin},
                        {max_x + margin, min_y - margin},
                        {max_x + margin, max_y + margin},
                        {min_x - margin, max_y + margin}
                    };
                    auto res = BooleanEngine::compute({frame}, pa, BoolOp::AMinusB, out_l, out_dt);
                    out_polys = std::move(res.polygons);
                    new_name = orig_name + " [Inverted]";
                } else if (op == "clip") {
                    double x0 = std::stod(qp("x0"));
                    double y0 = std::stod(qp("y0"));
                    double x1 = std::stod(qp("x1"));
                    double y1 = std::stod(qp("y1"));
                    if (x0 > x1) std::swap(x0, x1);
                    if (y0 > y1) std::swap(y0, y1);
                    Polygon clip_box;
                    clip_box.layer = out_l;
                    clip_box.datatype = out_dt;
                    clip_box.vertices = {{x0, y0}, {x1, y0}, {x1, y1}, {x0, y1}};
                    auto res = BooleanEngine::compute(pa, {clip_box}, BoolOp::Intersect, out_l, out_dt);
                    out_polys = std::move(res.polygons);
                    new_name = orig_name + " [Clip]";
                } else if (op == "boolean") {
                    if (qp("b").empty()) throw std::runtime_error("Missing layer id 'b'");
                    size_t id_b = static_cast<size_t>(std::stoull(qp("b")));
                    if (id_b >= session_layers.size()) throw std::runtime_error("Invalid layer id 'b'");
                    double dx_b = qp("dx_b").empty() ? 0.0 : std::stod(qp("dx_b"));
                    double dy_b = qp("dy_b").empty() ? 0.0 : std::stod(qp("dy_b"));
                    double sc_b = qp("sc_b").empty() ? 1.0 : std::stod(qp("sc_b"));
                    auto pb = xform(session_layers[id_b].polygons_um, dx_b, dy_b, sc_b);
                    std::string bop_s = qp("bool_op");
                    BoolOp bop = BoolOp::Union;
                    if (bop_s == "diff" || bop_s == "a-b") bop = BoolOp::AMinusB;
                    else if (bop_s == "b-a") bop = BoolOp::BMinusA;
                    else if (bop_s == "intersect") bop = BoolOp::Intersect;
                    else if (bop_s == "xor") bop = BoolOp::Xor;
                    auto res = BooleanEngine::compute(pa, pb, bop, out_l, out_dt);
                    out_polys = std::move(res.polygons);
                    new_name = "BOOL_" + bop_s + " (L" + std::to_string(out_l) + ":" + std::to_string(out_dt) + ")";
                } else {
                    throw std::runtime_error("Unknown layer op: " + op);
                }

                SessionLayer sl;
                sl.id = session_layers.size();
                sl.name = new_name;
                sl.source_file = orig_file.empty() ? "EDITED_DB" : orig_file;
                sl.source_format = "gds";
                sl.layer = out_l;
                sl.datatype = out_dt;
                sl.address_unit_um = 0.001;
                sl.shape_kinds.assign(out_polys.size(), 3);
                sl.polygons_um = std::move(out_polys);
                session_layers.push_back(std::move(sl));
                std::vector<SessionLayer*> ptrs = {&session_layers.back()};
                send_response(client, 200, "OK", "application/json", session_layers_to_json(ptrs));
            } else if (req.method == "POST" && req.path == "/api/cell-view") {
                // Descend into a single cell (from loaded GDS library or custom added cells)
                std::string fname = get_query_param(req.query, "file");
                std::string cname = get_query_param(req.query, "cell");
                if (cname.empty()) throw std::runtime_error("Missing cell name");
                std::vector<SessionLayer> tmp_store;
                bool found = false;
                auto lit = session_gds_libs.find(fname);
                if (lit == session_gds_libs.end()) {
                    // Fallback: search any loaded GDS library containing this cell
                    for (auto& kv : session_gds_libs) {
                        if (kv.second.find_structure(cname)) { lit = session_gds_libs.find(kv.first); break; }
                    }
                }
                if (lit != session_gds_libs.end() && lit->second.find_structure(cname)) {
                    const auto& lib = lit->second;
                    double dbu_um = lib.dbu_in_meters > 0.0 ? lib.dbu_in_meters * 1e6 : 0.001;
                    FlattenOptions fo;
                    fo.top_cell = cname;
                    fo.coordinate_scale = dbu_um;
                    auto polys = GdsFlattener::flatten(lib, fo);
                    auto ptrs = append_polygons_by_layer(tmp_store, polys, cname, "gds", dbu_um);
                    send_response(client, 200, "OK", "application/json", session_layers_to_json(ptrs));
                    found = true;
                }
                if (!found) {
                    for (const auto& cc : session_custom_cells) {
                        if (cc.name == cname) {
                            auto ptrs = append_polygons_by_layer(tmp_store, cc.polygons, cname, "gds", 0.001);
                            send_response(client, 200, "OK", "application/json", session_layers_to_json(ptrs));
                            found = true;
                            break;
                        }
                    }
                }
                if (!found) {
                    send_response(client, 404, "Not Found", "application/json",
                                  "{\"error\":\"Cell not found in loaded GDS libraries: " + json_escape(cname) + "\"}");
                }
            } else if (req.method == "POST" && req.path == "/api/cell-edit-save") {
                // Save edited polygons of a descended cell back into session_gds_libs or session_custom_cells
                // Body format: one polygon per line: layer:dt:x1,y1,x2,y2,...
                std::string fname = get_query_param(req.query, "file");
                std::string cname = get_query_param(req.query, "cell");
                if (cname.empty()) throw std::runtime_error("Missing cell name");

                std::vector<Polygon> new_polys;
                std::istringstream bss(req.body);
                std::string line;
                while (std::getline(bss, line)) {
                    if (!line.empty() && line.back() == '\r') line.pop_back();
                    if (line.empty()) continue;
                    auto c1 = line.find(':');
                    if (c1 == std::string::npos) continue;
                    auto c2 = line.find(':', c1 + 1);
                    if (c2 == std::string::npos) continue;
                    int16_t lay = static_cast<int16_t>(std::stoi(line.substr(0, c1)));
                    int16_t dt = static_cast<int16_t>(std::stoi(line.substr(c1 + 1, c2 - c1 - 1)));
                    std::istringstream lss(line.substr(c2 + 1));
                    std::string tok;
                    std::vector<double> vals;
                    while (std::getline(lss, tok, ',')) {
                        if (!tok.empty()) vals.push_back(std::stod(tok));
                    }
                    if (vals.size() >= 6) {
                        Polygon p;
                        p.layer = lay; p.datatype = dt; p.hierarchy_depth = 0;
                        for (size_t i = 0; i + 1 < vals.size(); i += 2) {
                            p.vertices.push_back({vals[i], vals[i + 1]});
                        }
                        p.normalize();
                        if (p.vertices.size() >= 3) new_polys.push_back(std::move(p));
                    }
                }

                // 1. Try updating inside cached GdsLibrary
                auto lit = session_gds_libs.find(fname);
                std::string matched_key = fname;
                if (lit == session_gds_libs.end()) {
                    for (auto& kv : session_gds_libs) {
                        if (kv.second.find_structure(cname)) {
                            lit = session_gds_libs.find(kv.first);
                            matched_key = kv.first;
                            break;
                        }
                    }
                }
                bool handled_cell_save = false;
                if (lit != session_gds_libs.end()) {
                    GdsLibrary& lib = lit->second;
                    GdsStructure* st_mut = nullptr;
                    for (auto& s : lib.structures) {
                        if (s.name == cname) { st_mut = &s; break; }
                    }
                    if (st_mut) {
                        double dbu_um = lib.dbu_in_meters > 0.0 ? lib.dbu_in_meters * 1e6 : 0.001;
                        double inv_dbu = 1.0 / dbu_um;
                        st_mut->boundaries.clear();
                        st_mut->boxes.clear();
                        st_mut->paths.clear();
                        for (const auto& p : new_polys) {
                            GdsBoundary bnd;
                            bnd.layer = p.layer;
                            bnd.datatype = p.datatype;
                            for (const auto& v : p.vertices) {
                                bnd.points.push_back({static_cast<int32_t>(std::llround(v.x * inv_dbu)),
                                                      static_cast<int32_t>(std::llround(v.y * inv_dbu))});
                            }
                            if (!bnd.points.empty()) bnd.points.push_back(bnd.points.front());
                            st_mut->boundaries.push_back(std::move(bnd));
                        }
                        std::string hier_json = build_gds_hierarchy_json(lib, matched_key, dbu_um);
                        FlattenOptions fo;
                        fo.coordinate_scale = dbu_um;
                        auto flat_polys = GdsFlattener::flatten(lib, fo);
                        auto added = append_polygons_by_layer(session_layers, flat_polys, matched_key, "gds", dbu_um);
                        std::string payload = session_layers_to_json(added);
                        if (!payload.empty() && payload.back() == '}') {
                            payload.pop_back();
                            payload += ",\"source_file\":\"" + json_escape(matched_key) + "\",\"hierarchy\":" + hier_json + "}";
                        }
                        send_response(client, 200, "OK", "application/json", payload);
                        handled_cell_save = true;
                    }
                }

                // 2. Try updating inside session_custom_cells
                if (!handled_cell_save) {
                    bool found_custom = false;
                    for (auto& cc : session_custom_cells) {
                        if (cc.name == cname) {
                            cc.polygons = new_polys;
                            found_custom = true;
                            break;
                        }
                    }
                    if (found_custom) {
                        std::vector<Polygon> placed;
                        BBox2D lbb;
                        for (const auto& p : new_polys) lbb.expand(p.bbox());
                        std::ostringstream bbox_json;
                        bbox_json << "[";
                        bool fb = true;
                        size_t inst_cnt = 0;
                        for (const auto& sr : session_custom_srefs) {
                            if (sr.child_name != cname) continue;
                            ++inst_cnt;
                            if (lbb.valid()) {
                                if (!fb) bbox_json << ",";
                                fb = false;
                                bbox_json << "[" << (lbb.min_x + sr.x_um) << "," << (lbb.min_y + sr.y_um) << ","
                                          << (lbb.max_x + sr.x_um) << "," << (lbb.max_y + sr.y_um) << ",1]";
                            }
                            for (auto p : new_polys) {
                                p.hierarchy_depth = 1;
                                for (auto& v : p.vertices) { v.x += sr.x_um; v.y += sr.y_um; }
                                placed.push_back(std::move(p));
                            }
                        }
                        bbox_json << "]";
                        auto added = append_polygons_by_layer(session_layers, placed, "CUSTOM_CELLS", "gds", 0.001);
                        std::string payload = session_layers_to_json(added);
                        if (!payload.empty() && payload.back() == '}') {
                            payload.pop_back();
                            payload += ",\"source_file\":\"CUSTOM_CELLS\",\"cell_info\":{\"name\":\"" + json_escape(cname) +
                                       "\",\"shapes\":" + std::to_string(new_polys.size()) +
                                       ",\"instances\":" + std::to_string(inst_cnt) +
                                       ",\"bboxes\":" + bbox_json.str() + "}}";
                        }
                        send_response(client, 200, "OK", "application/json", payload);
                    } else {
                        send_response(client, 404, "Not Found", "application/json",
                                      "{\"error\":\"Editable cell not found: " + json_escape(cname) + "\"}");
                    }
                }
            } else if (req.method == "POST" && req.path == "/api/edit/add-cell") {
                // Create a custom Cell from local polygons (body: one polygon per line x1,y1,x2,y2,...)
                // and place cols x rows instances at (x, y) with pitch (px, py)
                auto qp = [&](const char* k) { return get_query_param(req.query, k); };
                std::string cname = qp("name");
                if (cname.empty()) cname = "CUSTOM_CELL_" + std::to_string(session_custom_cells.size() + 1);
                int16_t lay = qp("layer").empty() ? 1 : static_cast<int16_t>(std::stoi(qp("layer")));
                int16_t dt = qp("dt").empty() ? 0 : static_cast<int16_t>(std::stoi(qp("dt")));
                double ox = qp("x").empty() ? 0.0 : std::stod(qp("x"));
                double oy = qp("y").empty() ? 0.0 : std::stod(qp("y"));
                int cols = qp("cols").empty() ? 1 : std::max(1, std::min(50, std::stoi(qp("cols"))));
                int rows = qp("rows").empty() ? 1 : std::max(1, std::min(50, std::stoi(qp("rows"))));
                double px = qp("px").empty() ? 10.0 : std::stod(qp("px"));
                double py = qp("py").empty() ? 10.0 : std::stod(qp("py"));

                std::vector<Polygon> local_polys;
                std::istringstream iss(req.body);
                std::string line;
                while (std::getline(iss, line)) {
                    if (line.empty()) continue;
                    std::vector<double> vals;
                    std::istringstream lss(line);
                    std::string tok;
                    while (std::getline(lss, tok, ',')) {
                        if (!tok.empty()) vals.push_back(std::stod(tok));
                    }
                    if (vals.size() >= 6) {
                        Polygon p;
                        p.layer = lay; p.datatype = dt; p.hierarchy_depth = 0;
                        for (size_t i = 0; i + 1 < vals.size(); i += 2) {
                            p.vertices.push_back({vals[i], vals[i + 1]});
                        }
                        p.normalize();
                        if (p.vertices.size() >= 3) local_polys.push_back(std::move(p));
                    }
                }
                if (local_polys.empty()) throw std::runtime_error("Cell has no valid polygons");

                // Save/update custom cell definition
                bool updated_cell = false;
                for (auto& cc : session_custom_cells) {
                    if (cc.name == cname) { cc.polygons = local_polys; updated_cell = true; break; }
                }
                if (!updated_cell) {
                    GdsCellDef def;
                    def.name = cname;
                    def.polygons = local_polys;
                    session_custom_cells.push_back(std::move(def));
                }

                // Compute local bbox & create placed instances at hierarchy_depth = 1
                BBox2D lbb;
                for (const auto& p : local_polys) lbb.expand(p.bbox());
                std::vector<Polygon> placed_polys;
                std::ostringstream bbox_json;
                bbox_json << "[";
                bool first_b = true;
                for (int r = 0; r < rows; ++r) {
                    for (int c = 0; c < cols; ++c) {
                        double tx = ox + c * px;
                        double ty = oy + r * py;
                        session_custom_srefs.push_back(GdsSRefPlacement{cname, tx, ty});
                        if (!first_b) bbox_json << ",";
                        first_b = false;
                        bbox_json << "[" << (lbb.min_x + tx) << "," << (lbb.min_y + ty) << ","
                                  << (lbb.max_x + tx) << "," << (lbb.max_y + ty) << ",1]";
                        for (auto p : local_polys) {
                            p.hierarchy_depth = 1;
                            for (auto& v : p.vertices) { v.x += tx; v.y += ty; }
                            placed_polys.push_back(std::move(p));
                        }
                    }
                }
                bbox_json << "]";

                SessionLayer sl;
                sl.id = session_layers.size();
                sl.name = "CELL_" + cname + " (L" + std::to_string(lay) + ":" + std::to_string(dt) + ")";
                sl.source_file = "CUSTOM_CELLS";
                sl.source_format = "gds";
                sl.layer = lay;
                sl.datatype = dt;
                sl.address_unit_um = 0.001;
                sl.shape_kinds.assign(placed_polys.size(), 3);
                sl.polygons_um = std::move(placed_polys);
                session_layers.push_back(std::move(sl));
                std::vector<SessionLayer*> ptrs = {&session_layers.back()};
                std::string payload = session_layers_to_json(ptrs);
                if (!payload.empty() && payload.back() == '}') {
                    payload.pop_back();
                    payload += ",\"cell_info\":{\"name\":\"" + json_escape(cname) + "\",\"shapes\":" +
                               std::to_string(local_polys.size()) + ",\"instances\":" +
                               std::to_string(cols * rows) + ",\"bboxes\":" + bbox_json.str() + "}}";
                }
                send_response(client, 200, "OK", "application/json", payload);
            } else if (req.method == "POST" && req.path == "/api/export-density") {
                std::string ids_str = get_query_param(req.query, "ids");
                int grid_n = 16;
                std::string grid_s = get_query_param(req.query, "grid");
                if (!grid_s.empty()) grid_n = std::stoi(grid_s);
                double win_w = 0.0;
                double win_h = 0.0;
                std::string win_w_s = get_query_param(req.query, "win_w");
                std::string win_h_s = get_query_param(req.query, "win_h");
                if (!win_w_s.empty()) win_w = std::stod(win_w_s);
                if (!win_h_s.empty()) win_h = std::stod(win_h_s);
                std::string out_name = sanitize_filename(get_query_param(req.query, "name"));
                if (out_name.empty() || out_name == "uploaded.gds") out_name = "density_report.txt";

                std::vector<Polygon> combined;
                std::string src_label;
                std::istringstream iss(ids_str);
                std::string tok;
                while (std::getline(iss, tok, ',')) {
                    if (tok.empty()) continue;
                    size_t lid = static_cast<size_t>(std::stoull(tok));
                    if (lid >= session_layers.size()) continue;
                    const auto& L = session_layers[lid];
                    if (!src_label.empty()) src_label += ", ";
                    src_label += L.name;
                    for (auto p : L.polygons_um) {
                        p.layer = L.layer;
                        p.datatype = L.datatype;
                        combined.push_back(std::move(p));
                    }
                }
                auto rep = DensityAnalyzer::analyze(src_label.empty() ? "Overlay" : src_label,
                                                    combined, grid_n, win_w, win_h);
                std::string txt = DensityAnalyzer::format_text_report(rep);
                send_response(client, 200, "OK", "text/plain; charset=utf-8", txt,
                              "Content-Disposition: attachment; filename=\"" + out_name + "\"\r\n");
            } else if (req.method == "GET" && req.path == "/api/download") {
                size_t id = static_cast<size_t>(std::stoull(get_query_param(req.query, "id")));
                if (id >= download_files.size()) {
                    send_response(client, 404, "Not Found", "application/json", "{\"error\":\"Not found\"}");
                } else {
                    const std::string& fpath = download_files[id];
                    std::ifstream ifs(fpath, std::ios::binary);
                    std::string bytes((std::istreambuf_iterator<char>(ifs)),
                                      std::istreambuf_iterator<char>());
                    std::string fname = std::filesystem::path(fpath).filename().string();
                    send_response(client, 200, "OK", "application/octet-stream", bytes,
                                  "Content-Disposition: attachment; filename=\"" + fname + "\"\r\n");
                }
            } else if (req.method == "GET" && req.path == "/api/inspect") {
                size_t id = static_cast<size_t>(std::stoull(get_query_param(req.query, "id")));
                if (id >= download_files.size()) {
                    send_response(client, 404, "Not Found", "application/json", "{\"error\":\"Not found\"}");
                } else {
                    auto doc = MebesReader::read_file(download_files[id]);
                    send_response(client, 200, "OK", "application/json", mebes_doc_to_json(doc));
                }
            } else if (req.method == "GET" && req.path == "/api/initial-state") {
                if (!opts.initial_job_deck_path.empty()) {
                    std::string fname = std::filesystem::path(opts.initial_job_deck_path).filename().string();
                    auto added = load_any_file_to_session(session_layers, opts.initial_job_deck_path, fname, "job");
                    send_response(client, 200, "OK", "application/json",
                                  "{\"mode\":\"overlay\",\"data\":" + session_layers_to_json(added) + "}");
                } else if (!opts.initial_mebes_path.empty()) {
                    std::string fname = std::filesystem::path(opts.initial_mebes_path).filename().string();
                    auto added = load_any_file_to_session(session_layers, opts.initial_mebes_path, fname, "");
                    send_response(client, 200, "OK", "application/json",
                                  "{\"mode\":\"overlay\",\"data\":" + session_layers_to_json(added) + "}");
                } else {
                    send_response(client, 200, "OK", "application/json", "{\"mode\":\"none\"}");
                }
            } else if (req.method == "GET" && req.path == "/api/prefs") {
                auto ppath = get_user_prefs_path();
                std::string raw = "null";
                if (std::filesystem::exists(ppath)) {
                    std::ifstream ifs(ppath, std::ios::binary);
                    std::string content((std::istreambuf_iterator<char>(ifs)),
                                        std::istreambuf_iterator<char>());
                    // Basic sanity check that it looks like a JSON object
                    auto first_nz = content.find_first_not_of(" \t\r\n");
                    if (first_nz != std::string::npos && content[first_nz] == '{') {
                        raw = std::move(content);
                    }
                }
                std::string body = "{\"path\":\"" + json_escape(ppath.string()) + "\",\"prefs\":" + raw + "}";
                send_response(client, 200, "OK", "application/json", body);
            } else if (req.method == "POST" && req.path == "/api/prefs") {
                auto ppath = get_user_prefs_path();
                std::error_code ec;
                std::filesystem::create_directories(ppath.parent_path(), ec);
                auto tmp_path = ppath;
                tmp_path += ".tmp";
                {
                    std::ofstream ofs(tmp_path, std::ios::binary | std::ios::trunc);
                    if (!ofs) {
                        throw std::runtime_error("Failed to open workspace prefs file for writing: " + ppath.string());
                    }
                    ofs.write(req.body.data(), static_cast<std::streamsize>(req.body.size()));
                }
                std::filesystem::rename(tmp_path, ppath, ec);
                if (ec) {
                    // Fallback if rename across existing file fails on Windows
                    std::filesystem::remove(ppath, ec);
                    std::filesystem::rename(tmp_path, ppath, ec);
                }
                send_response(client, 200, "OK", "application/json",
                              "{\"ok\":true,\"path\":\"" + json_escape(ppath.string()) + "\"}");
            } else if (req.method == "POST" && req.path == "/api/pg/upload-db") {
                std::string fname = sanitize_filename(get_query_param(req.query, "name"));
                if (fname.empty()) fname = "incoming.gds";
                auto dest = session_dir / fname;
                {
                    std::ofstream ofs(dest, std::ios::binary | std::ios::trunc);
                    ofs.write(req.body.data(), static_cast<std::streamsize>(req.body.size()));
                }
                double grid_um = 0.001;
                std::string gs = get_query_param(req.query, "grid");
                if (!gs.empty()) grid_um = std::stod(gs);
                std::string tc = get_query_param(req.query, "top_cell");
                auto rep = PgWorkEngine::inspect_db(dest.string(), grid_um, tc);
                send_response(client, 200, "OK", "application/json", PgWorkEngine::tapein_to_json(rep));
            } else if (req.method == "POST" && req.path == "/api/pg/tapein-qa") {
                std::string db_path = req.body;
                while (!db_path.empty() &&
                       (db_path.back() == '\r' || db_path.back() == '\n' || db_path.back() == ' ')) {
                    db_path.pop_back();
                }
                double grid_um = 0.001;
                std::string gs = get_query_param(req.query, "grid");
                if (!gs.empty()) grid_um = std::stod(gs);
                std::string tc = get_query_param(req.query, "top_cell");
                auto rep = PgWorkEngine::inspect_db(db_path, grid_um, tc);
                send_response(client, 200, "OK", "application/json", PgWorkEngine::tapein_to_json(rep));
            } else if (req.method == "POST" && req.path == "/api/pg/reticle-map") {
                ReticleMapConfig cfg;
                auto qp = [&](const std::string& k) { return get_query_param(req.query, k); };
                if (!qp("product").empty()) cfg.product_name = qp("product");
                if (!qp("rev").empty()) cfg.revision = qp("rev");
                if (!qp("preset").empty()) cfg.preset = qp("preset");
                if (cfg.preset == "step5x") {
                    cfg.scale = 5.0;
                    cfg.field_w_um = 100000.0;
                    cfg.field_h_um = 100000.0;
                } else {
                    cfg.scale = 4.0;
                    cfg.field_w_um = 104000.0;
                    cfg.field_h_um = 132000.0;
                }
                if (!qp("scale").empty()) cfg.scale = std::stod(qp("scale"));
                if (!qp("chip_w").empty()) cfg.chip_w_um = std::stod(qp("chip_w"));
                if (!qp("chip_h").empty()) cfg.chip_h_um = std::stod(qp("chip_h"));
                if (!qp("scribe_x").empty()) cfg.scribe_x_um = std::stod(qp("scribe_x"));
                if (!qp("scribe_y").empty()) cfg.scribe_y_um = std::stod(qp("scribe_y"));
                if (!qp("cols").empty()) cfg.cols = std::stoi(qp("cols"));
                if (!qp("rows").empty()) cfg.rows = std::stoi(qp("rows"));
                if (!qp("off_x").empty()) cfg.offset_x_um = std::stod(qp("off_x"));
                if (!qp("off_y").empty()) cfg.offset_y_um = std::stod(qp("off_y"));
                if (!qp("pattern").empty()) cfg.pattern_file = qp("pattern");
                auto res = PgWorkEngine::compute_reticle_map(cfg);
                send_response(client, 200, "OK", "application/json", PgWorkEngine::reticle_map_to_json(cfg, res));
            } else if (req.method == "GET" && req.path == "/api/pg/project") {
                auto ppath = get_user_prefs_path().parent_path() / "pg_project.json";
                std::string raw = "null";
                if (std::filesystem::exists(ppath)) {
                    std::ifstream ifs(ppath, std::ios::binary);
                    std::string content((std::istreambuf_iterator<char>(ifs)),
                                        std::istreambuf_iterator<char>());
                    auto first_nz = content.find_first_not_of(" \t\r\n");
                    if (first_nz != std::string::npos && content[first_nz] == '{') {
                        raw = std::move(content);
                    }
                }
                send_response(client, 200, "OK", "application/json",
                              "{\"path\":\"" + json_escape(ppath.string()) + "\",\"project\":" + raw + "}");
            } else if (req.method == "POST" && req.path == "/api/pg/project") {
                auto ppath = get_user_prefs_path().parent_path() / "pg_project.json";
                std::error_code ec;
                std::filesystem::create_directories(ppath.parent_path(), ec);
                auto tmp_path = ppath;
                tmp_path += ".tmp";
                {
                    std::ofstream ofs(tmp_path, std::ios::binary | std::ios::trunc);
                    if (!ofs) {
                        throw std::runtime_error("Failed to write pg_project.json: " + ppath.string());
                    }
                    ofs.write(req.body.data(), static_cast<std::streamsize>(req.body.size()));
                }
                std::filesystem::rename(tmp_path, ppath, ec);
                if (ec) {
                    std::filesystem::remove(ppath, ec);
                    std::filesystem::rename(tmp_path, ppath, ec);
                }
                send_response(client, 200, "OK", "application/json",
                              "{\"ok\":true,\"path\":\"" + json_escape(ppath.string()) + "\"}");
            } else if (req.method == "POST" && req.path == "/api/shutdown") {
                send_response(client, 200, "OK", "application/json", "{\"ok\":true}");
                running = false;
            } else {
                send_response(client, 404, "Not Found", "application/json", "{\"error\":\"Unknown endpoint\"}");
            }
        } catch (const std::exception& ex) {
            std::string err = "{\"error\":\"" + json_escape(ex.what()) + "\"}";
            send_response(client, 400, "Bad Request", "application/json", err);
        }

        close_socket(client);
    }

    close_socket(server);
    terminate_dedicated_app_window();
#ifdef _WIN32
    WSACleanup();
#endif
    return 0;
}

} // namespace fracturing

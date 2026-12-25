#include "fracturing/gui_server.hpp"

#include "fracturing/batch_runner.hpp"
#include "fracturing/job_deck.hpp"
#include "fracturing/mebes_reader.hpp"
#include "gui_html.hpp"

#include <algorithm>
#include <atomic>
#include <cctype>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

#ifdef _WIN32
  #ifndef NOMINMAX
    #define NOMINMAX
  #endif
  #include <winsock2.h>
  #include <ws2tcpip.h>
  using SocketHandle = SOCKET;
  constexpr SocketHandle kInvalidSocket = INVALID_SOCKET;
  static void close_socket(SocketHandle s) { closesocket(s); }
#else
  #include <arpa/inet.h>
  #include <netinet/in.h>
  #include <sys/socket.h>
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

// Compact viewer payload: header info + flat array of figures
// Each figure: [type(0=Rect,1=Para,2=Trap), stripe_idx, y_bot, y_top, x_bl, x_br, x_tl, x_tr]
// Coordinates are pattern-global (stripe y_origin already added to y_bot/y_top).
std::string mebes_doc_to_viewer_json(const MebesDocument& doc, const std::string& label) {
    std::ostringstream oss;
    oss << "{\"label\":\"" << json_escape(label) << "\","
        << "\"header\":" << mebes_doc_to_json(doc) << ","
        << "\"figures\":[";
    bool first = true;
    constexpr size_t kMaxRenderFigures = 200000;
    size_t count = 0;
    bool truncated = false;

    for (const auto& s : doc.stripes) {
        const int64_t y0 = s.y_origin;
        for (const auto& f : s.figures) {
            if (count >= kMaxRenderFigures) {
                truncated = true;
                break;
            }
            if (!first) oss << ",";
            first = false;
            int kind = f.is_rectangle() ? 0 : (f.is_parallelogram() ? 1 : 2);
            oss << "[" << kind << "," << s.stripe_index << ","
                << (f.y_bot + y0) << "," << (f.y_top + y0) << ","
                << f.x_bl << "," << f.x_br << "," << f.x_tl << "," << f.x_tr << "]";
            ++count;
        }
        if (truncated) break;
    }
    oss << "],\"truncated\":" << (truncated ? "true" : "false") << "}";
    return oss.str();
}

std::string job_deck_to_viewer_json(const JobDeck& deck) {
    // Load each unique referenced MEBES file once
    std::unordered_map<std::string, size_t> pattern_index;
    std::vector<std::string> pattern_jsons;

    auto ensure_pattern = [&](const std::string& resolved_path, const std::string& name) -> int {
        if (resolved_path.empty()) return -1;
        auto it = pattern_index.find(resolved_path);
        if (it != pattern_index.end()) return static_cast<int>(it->second);
        try {
            auto doc = MebesReader::read_file(resolved_path);
            size_t idx = pattern_jsons.size();
            pattern_index[resolved_path] = idx;
            pattern_jsons.push_back(mebes_doc_to_viewer_json(doc, name));
            return static_cast<int>(idx);
        } catch (...) {
            return -1;
        }
    };

    std::ostringstream placements_oss;
    placements_oss << "[";
    for (size_t i = 0; i < deck.placements.size(); ++i) {
        if (i) placements_oss << ",";
        const auto& p = deck.placements[i];
        int pat_idx = ensure_pattern(p.resolved_path, p.pattern_file);
        placements_oss << "{"
                       << "\"pattern_file\":\"" << json_escape(p.pattern_file) << "\","
                       << "\"resolved_path\":\"" << json_escape(p.resolved_path) << "\","
                       << "\"loaded\":" << (pat_idx >= 0 ? "true" : "false") << ","
                       << "\"pattern_index\":" << pat_idx << ","
                       << "\"x_um\":" << p.x_um << ","
                       << "\"y_um\":" << p.y_um << ","
                       << "\"cols\":" << p.cols << ","
                       << "\"rows\":" << p.rows << ","
                       << "\"pitch_x_um\":" << p.pitch_x_um << ","
                       << "\"pitch_y_um\":" << p.pitch_y_um << ","
                       << "\"angle_deg\":" << p.angle_deg << ","
                       << "\"mirror_x\":" << (p.mirror_x ? "true" : "false") << ","
                       << "\"mirror_y\":" << (p.mirror_y ? "true" : "false") << ","
                       << "\"label\":\"" << json_escape(p.label) << "\","
                       << "\"valid_mebes_name\":" << (BatchRunner::is_valid_mebes_filename(p.pattern_file) ? "true" : "false")
                       << "}";
    }
    placements_oss << "]";

    std::ostringstream oss;
    oss << "{"
        << "\"title\":\"" << json_escape(deck.title) << "\","
        << "\"directory\":\"" << json_escape(deck.directory) << "\","
        << "\"plate_size_um\":" << deck.plate_size_um << ","
        << "\"mode\":" << deck.mode << ","
        << "\"address_unit_um\":" << deck.address_unit_um << ","
        << "\"stripe_height\":" << deck.stripe_height << ","
        << "\"raw_text\":\"" << json_escape(deck.raw_text) << "\","
        << "\"placements\":" << placements_oss.str() << ","
        << "\"patterns\":[";
    for (size_t i = 0; i < pattern_jsons.size(); ++i) {
        if (i) oss << ",";
        oss << pattern_jsons[i];
    }
    oss << "]}";
    return oss.str();
}

void open_url_in_browser(const std::string& url) {
#ifdef _WIN32
    std::string cmd = "start \"\" \"" + url + "\"";
    std::system(cmd.c_str());
#elif defined(__APPLE__)
    std::string cmd = "open \"" + url + "\" >/dev/null 2>&1 &";
    std::system(cmd.c_str());
#else
    std::string cmd = "xdg-open \"" + url + "\" >/dev/null 2>&1 &";
    int rc = std::system(cmd.c_str());
    (void)rc;
#endif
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

    int opt = 1;
    setsockopt(server, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&opt), sizeof(opt));

    uint16_t bound_port = opts.port;
    bool bound = false;
    for (int attempt = 0; attempt < 20; ++attempt) {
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
    if (!bound || listen(server, 16) != 0) {
        close_socket(server);
        throw std::runtime_error("Failed to bind/listen local GUI server");
    }

    const auto session_dir = std::filesystem::temp_directory_path() / "gds2mebes_gui_session";
    std::filesystem::create_directories(session_dir);

    std::vector<std::string> download_files;
    std::string url = "http://127.0.0.1:" + std::to_string(bound_port);

    std::cout << "==============================================\n"
              << " GDS2MEBES GUI Server running at: " << url << "\n"
              << " Press Ctrl+C or click '종료' in the browser to stop.\n"
              << "==============================================\n";

    if (opts.open_browser) {
        open_url_in_browser(url);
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
                send_response(client, 200, "OK", "text/html; charset=utf-8", kGuiIndexHtml);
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
            } else if (req.method == "GET" && req.path == "/api/view") {
                size_t id = static_cast<size_t>(std::stoull(get_query_param(req.query, "id")));
                if (id >= download_files.size()) {
                    send_response(client, 404, "Not Found", "application/json", "{\"error\":\"Not found\"}");
                } else {
                    auto doc = MebesReader::read_file(download_files[id]);
                    std::string fname = std::filesystem::path(download_files[id]).filename().string();
                    send_response(client, 200, "OK", "application/json",
                                  mebes_doc_to_viewer_json(doc, fname));
                }
            } else if (req.method == "POST" && req.path == "/api/view-mebes") {
                std::string fname = sanitize_filename(get_query_param(req.query, "name"));
                std::istringstream iss(req.body, std::ios::binary);
                auto doc = MebesReader::read_stream(iss);
                send_response(client, 200, "OK", "application/json",
                              mebes_doc_to_viewer_json(doc, fname));
            } else if (req.method == "POST" && req.path == "/api/view-path") {
                std::string mpath = req.body;
                while (!mpath.empty() &&
                       (mpath.back() == '\r' || mpath.back() == '\n' || mpath.back() == ' ')) {
                    mpath.pop_back();
                }
                auto doc = MebesReader::read_file(mpath);
                std::string fname = std::filesystem::path(mpath).filename().string();
                send_response(client, 200, "OK", "application/json",
                              mebes_doc_to_viewer_json(doc, fname));
            } else if (req.method == "POST" && req.path == "/api/view-job") {
                std::string base_dir = get_query_param(req.query, "dir");
                auto deck = JobDeckParser::parse_text(req.body, base_dir.empty() ? "." : base_dir);
                send_response(client, 200, "OK", "application/json", job_deck_to_viewer_json(deck));
            } else if (req.method == "POST" && req.path == "/api/view-job-path") {
                std::string jpath = req.body;
                while (!jpath.empty() &&
                       (jpath.back() == '\r' || jpath.back() == '\n' || jpath.back() == ' ')) {
                    jpath.pop_back();
                }
                auto deck = JobDeckParser::parse_file(jpath);
                send_response(client, 200, "OK", "application/json", job_deck_to_viewer_json(deck));
            } else if (req.method == "GET" && req.path == "/api/initial-state") {
                if (!opts.initial_job_deck_path.empty()) {
                    auto deck = JobDeckParser::parse_file(opts.initial_job_deck_path);
                    send_response(client, 200, "OK", "application/json",
                                  "{\"mode\":\"job\",\"data\":" + job_deck_to_viewer_json(deck) + "}");
                } else if (!opts.initial_mebes_path.empty()) {
                    auto doc = MebesReader::read_file(opts.initial_mebes_path);
                    std::string fname = std::filesystem::path(opts.initial_mebes_path).filename().string();
                    send_response(client, 200, "OK", "application/json",
                                  "{\"mode\":\"mebes\",\"data\":" + mebes_doc_to_viewer_json(doc, fname) + "}");
                } else {
                    send_response(client, 200, "OK", "application/json", "{\"mode\":\"none\"}");
                }
            } else if (req.method == "POST" && req.path == "/api/inspect-mebes") {
                std::istringstream iss(req.body, std::ios::binary);
                auto doc = MebesReader::read_stream(iss);
                send_response(client, 200, "OK", "application/json", mebes_doc_to_json(doc));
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
#ifdef _WIN32
    WSACleanup();
#endif
    return 0;
}

} // namespace fracturing

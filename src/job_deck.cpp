#include "fracturing/job_deck.hpp"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <unordered_map>

namespace fracturing {

namespace {

std::string trim(const std::string& s) {
    size_t a = 0;
    while (a < s.size() && std::isspace(static_cast<unsigned char>(s[a]))) ++a;
    size_t b = s.size();
    while (b > a && std::isspace(static_cast<unsigned char>(s[b - 1]))) --b;
    return s.substr(a, b - a);
}

std::string to_upper(std::string s) {
    for (char& c : s) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    return s;
}

std::vector<std::string> tokenize(const std::string& line) {
    std::vector<std::string> tokens;
    std::string cur;
    bool in_quotes = false;
    for (char c : line) {
        if (c == '"') {
            in_quotes = !in_quotes;
            continue;
        }
        if (!in_quotes && (std::isspace(static_cast<unsigned char>(c)) ||
                           c == ',' || c == '(' || c == ')')) {
            if (!cur.empty()) {
                tokens.push_back(cur);
                cur.clear();
            }
        } else {
            cur.push_back(c);
        }
    }
    if (!cur.empty()) tokens.push_back(cur);
    return tokens;
}

bool try_parse_double(const std::string& s, double& out) {
    try {
        size_t pos = 0;
        out = std::stod(s, &pos);
        return pos == s.size();
    } catch (...) {
        return false;
    }
}

bool try_parse_int(const std::string& s, int& out) {
    try {
        size_t pos = 0;
        out = std::stoi(s, &pos);
        return pos == s.size();
    } catch (...) {
        return false;
    }
}

std::string resolve_pattern_path(const std::string& fname,
                                 const std::string& deck_dir,
                                 const std::string& base_dir) {
    std::filesystem::path p(fname);
    if (p.is_absolute() && std::filesystem::exists(p)) return p.string();

    if (!deck_dir.empty()) {
        std::filesystem::path d(deck_dir);
        if (!d.is_absolute() && !base_dir.empty()) {
            d = std::filesystem::path(base_dir) / d;
        }
        auto cand = d / p;
        if (std::filesystem::exists(cand)) return cand.string();
    }
    if (!base_dir.empty()) {
        auto cand = std::filesystem::path(base_dir) / p;
        if (std::filesystem::exists(cand)) return cand.string();
    }
    if (std::filesystem::exists(p)) return p.string();
    return "";
}

} // namespace

JobDeck JobDeckParser::parse_file(const std::string& path) {
    std::ifstream ifs(path);
    if (!ifs) {
        throw std::runtime_error("Failed to open Job Deck file: " + path);
    }
    std::stringstream ss;
    ss << ifs.rdbuf();
    std::string base_dir = std::filesystem::path(path).parent_path().string();
    if (base_dir.empty()) base_dir = ".";
    return parse_text(ss.str(), base_dir);
}

JobDeck JobDeckParser::parse_text(const std::string& text, const std::string& base_dir) {
    JobDeck deck;
    deck.raw_text = text;
    deck.directory = base_dir.empty() ? "." : base_dir;

    std::unordered_map<std::string, std::string> pattern_aliases; // alias -> filename
    std::string current_row_label;

    std::istringstream iss(text);
    std::string raw_line;
    while (std::getline(iss, raw_line)) {
        // Strip comments starting with '#', ';', or '!'
        size_t cpos = raw_line.find_first_of("#;!");
        std::string line = trim(cpos == std::string::npos ? raw_line : raw_line.substr(0, cpos));
        if (line.empty()) continue;

        // Also support key=value headers
        auto tokens = tokenize(line);
        if (tokens.empty()) continue;

        std::string cmd = to_upper(tokens[0]);
        // Normalize "KEY=VALUE" single token
        auto eq_pos = cmd.find('=');
        if (eq_pos != std::string::npos) {
            std::string k = cmd.substr(0, eq_pos);
            std::string v = tokens[0].substr(eq_pos + 1);
            tokens.erase(tokens.begin());
            tokens.insert(tokens.begin(), v);
            tokens.insert(tokens.begin(), k);
            cmd = k;
        } else if (tokens.size() >= 2 && tokens[1] == "=") {
            tokens.erase(tokens.begin() + 1);
        }

        if (cmd == "TITLE" || cmd == "JOB" || cmd == "JOBNAME") {
            if (tokens.size() >= 2) {
                std::string t;
                for (size_t i = 1; i < tokens.size(); ++i) {
                    if (i > 1) t += " ";
                    t += tokens[i];
                }
                deck.title = t;
            }
        } else if (cmd == "DIR" || cmd == "DIRECTORY" || cmd == "DISK" || cmd == "PATH") {
            if (tokens.size() >= 2) {
                deck.directory = tokens[1];
            }
        } else if (cmd == "PLATESIZE" || cmd == "SUBSTRATE" || cmd == "PLATE") {
            double v = 0.0;
            if (tokens.size() >= 2 && try_parse_double(tokens[1], v)) {
                // If <= 20 assume inches (e.g. 6 -> 152400 um), <= 500 assume mm, else um
                if (v <= 20.0) deck.plate_size_um = v * 25400.0;
                else if (v <= 500.0) deck.plate_size_um = v * 1000.0;
                else deck.plate_size_um = v;
            }
        } else if (cmd == "MODE") {
            int m = 5;
            if (tokens.size() >= 2 && try_parse_int(tokens[1], m)) {
                deck.mode = m;
            }
        } else if (cmd == "ADDRESS" || cmd == "AU") {
            double au = 0.001;
            if (tokens.size() >= 2 && try_parse_double(tokens[1], au)) {
                deck.address_unit_um = au;
            }
        } else if (cmd == "STRIPE") {
            int sh = 1024;
            if (tokens.size() >= 2 && try_parse_int(tokens[1], sh) && sh > 0) {
                deck.stripe_height = static_cast<uint32_t>(sh);
            }
        } else if (cmd == "ROW") {
            current_row_label = (tokens.size() >= 2) ? ("ROW " + tokens[1]) : "ROW";
        } else if (cmd == "ENDROW" || cmd == "END") {
            current_row_label.clear();
        } else if (cmd == "DEFINE" || cmd == "DEF" || cmd == "PATTERN_DEF") {
            // DEFINE <alias> <filename.00>
            if (tokens.size() >= 3) {
                pattern_aliases[to_upper(tokens[1])] = tokens[2];
            }
        } else if (cmd == "PATTERN" || cmd == "PAT" || cmd == "CHIP" ||
                   cmd == "PLACE" || cmd == "ARRAY") {
            // Supported forms:
            //   PATTERN <file.01> <x_um> <y_um> [COLS c] [ROWS r] [PITCH px py] [ROT a] [MIRROR X|Y]
            //   ARRAY   <file.01> <x_um> <y_um> <cols> <rows> <pitch_x> <pitch_y>
            //   PATTERN <alias> <file.01> (2 args without coords -> alias definition)
            if (tokens.size() < 2) continue;

            if (cmd == "PATTERN" && tokens.size() == 3) {
                double dummy = 0.0;
                if (!try_parse_double(tokens[2], dummy)) {
                    pattern_aliases[to_upper(tokens[1])] = tokens[2];
                    continue;
                }
            }

            JobDeckPlacement p;
            std::string target = tokens[1];
            auto it = pattern_aliases.find(to_upper(target));
            p.pattern_file = (it != pattern_aliases.end()) ? it->second : target;
            p.label = current_row_label;

            // Parse positional numeric args and named options
            std::vector<double> nums;
            for (size_t i = 2; i < tokens.size(); ++i) {
                std::string tk = to_upper(tokens[i]);
                double val = 0.0;
                if (tk == "X" && i + 1 < tokens.size() && try_parse_double(tokens[i + 1], val)) {
                    p.x_um = val;
                    ++i;
                } else if (tk == "Y" && i + 1 < tokens.size() && try_parse_double(tokens[i + 1], val)) {
                    p.y_um = val;
                    ++i;
                } else if ((tk == "COLS" || tk == "NX") && i + 1 < tokens.size()) {
                    try_parse_int(tokens[++i], p.cols);
                } else if ((tk == "ROWS" || tk == "NY") && i + 1 < tokens.size()) {
                    try_parse_int(tokens[++i], p.rows);
                } else if (tk == "PITCH" && i + 2 < tokens.size()) {
                    try_parse_double(tokens[++i], p.pitch_x_um);
                    try_parse_double(tokens[++i], p.pitch_y_um);
                } else if ((tk == "ROT" || tk == "ROTATE" || tk == "ANGLE") && i + 1 < tokens.size()) {
                    try_parse_double(tokens[++i], p.angle_deg);
                } else if (tk == "MIRROR" && i + 1 < tokens.size()) {
                    std::string m = to_upper(tokens[++i]);
                    if (m == "X") p.mirror_x = true;
                    else if (m == "Y") p.mirror_y = true;
                    else if (m == "XY") { p.mirror_x = true; p.mirror_y = true; }
                } else if (tk == "LABEL" && i + 1 < tokens.size()) {
                    p.label = tokens[++i];
                } else if (tk.rfind("X=", 0) == 0 && try_parse_double(tk.substr(2), val)) {
                    p.x_um = val;
                } else if (tk.rfind("Y=", 0) == 0 && try_parse_double(tk.substr(2), val)) {
                    p.y_um = val;
                } else if (try_parse_double(tokens[i], val)) {
                    nums.push_back(val);
                }
            }

            if (nums.size() >= 2) {
                p.x_um = nums[0];
                p.y_um = nums[1];
            }
            if (nums.size() >= 4) {
                p.cols = std::max(1, static_cast<int>(nums[2]));
                p.rows = std::max(1, static_cast<int>(nums[3]));
            }
            if (nums.size() >= 6) {
                p.pitch_x_um = nums[4];
                p.pitch_y_um = nums[5];
            }

            p.resolved_path = resolve_pattern_path(p.pattern_file, deck.directory, base_dir);
            deck.placements.push_back(std::move(p));
        }
    }

    return deck;
}

std::string JobDeckParser::generate_from_batch(const std::string& title,
                                               const std::vector<BatchJobResult>& results,
                                               const std::string& output_dir,
                                               double plate_size_um) {
    std::ostringstream oss;
    oss << "# MEBES Job Deck (.jb) generated by GDS2MEBES Studio\n"
        << "TITLE " << (title.empty() ? "MASK_JOB" : title) << "\n"
        << "DIRECTORY " << (output_dir.empty() ? "." : output_dir) << "\n"
        << "PLATESIZE " << (plate_size_um / 1000.0) << " # mm\n";

    if (!results.empty() && results[0].success) {
        const auto& h = results[0].report.mebes.header;
        oss << "MODE " << static_cast<int>(h.mode) << "\n"
            << "ADDRESS " << h.address_unit_um() << "\n"
            << "STRIPE " << h.stripe_height << "\n";
    }
    oss << "\nROW 1\n";
    for (const auto& r : results) {
        if (!r.success) continue;
        std::string fname = std::filesystem::path(r.resolved_output_path).filename().string();
        double ox_um = static_cast<double>(r.report.mebes.header.origin_x) *
                       r.report.mebes.header.address_unit_um();
        double oy_um = static_cast<double>(r.report.mebes.header.origin_y) *
                       r.report.mebes.header.address_unit_um();
        oss << "  PATTERN " << fname << " (" << ox_um << ", " << oy_um << ")"
            << " LABEL " << r.job.layer_spec << "\n";
    }
    oss << "ENDROW\n";
    return oss.str();
}

} // namespace fracturing

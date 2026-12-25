#include "fracturing/batch_runner.hpp"

#include "fracturing/gds_reader.hpp"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace fracturing {

namespace {

std::string trim(const std::string& s) {
    size_t start = 0;
    while (start < s.size() && std::isspace(static_cast<unsigned char>(s[start]))) ++start;
    size_t end = s.size();
    while (end > start && std::isspace(static_cast<unsigned char>(s[end - 1]))) --end;
    return s.substr(start, end - start);
}

std::string to_lower(std::string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

std::vector<std::string> split_fields(const std::string& line) {
    // Support comma or tab separation
    char delim = (line.find(',') != std::string::npos) ? ',' : '\t';
    std::vector<std::string> out;
    std::stringstream ss(line);
    std::string item;
    while (std::getline(ss, item, delim)) {
        out.push_back(trim(item));
    }
    return out;
}

LayerFilter parse_single_layer(const std::string& token) {
    std::string t = trim(token);
    if (t.empty()) {
        throw std::invalid_argument("Empty layer token");
    }
    LayerFilter f;
    auto colon = t.find(':');
    if (colon == std::string::npos) {
        f.layer = static_cast<int16_t>(std::stoi(t));
    } else {
        f.layer = static_cast<int16_t>(std::stoi(t.substr(0, colon)));
        std::string dt = trim(t.substr(colon + 1));
        if (!dt.empty() && dt != "*") {
            f.datatype = static_cast<int16_t>(std::stoi(dt));
        }
    }
    return f;
}

} // namespace

std::vector<LayerFilter> BatchRunner::parse_layer_list(const std::string& spec) {
    std::string s = trim(spec);
    if (s.empty() || s == "*" || to_lower(s) == "all") {
        return {};
    }

    std::vector<LayerFilter> filters;
    std::string cur;
    for (char c : s) {
        if (c == '+' || c == ';' || c == ' ') {
            if (!trim(cur).empty()) {
                filters.push_back(parse_single_layer(cur));
                cur.clear();
            }
        } else {
            cur.push_back(c);
        }
    }
    if (!trim(cur).empty()) {
        filters.push_back(parse_single_layer(cur));
    }
    return filters;
}

GdsScanResult BatchRunner::scan_gds(const std::string& gds_path) {
    GdsLibrary lib = GdsReader::read_file(gds_path);

    GdsScanResult res;
    res.library_name = lib.name;
    res.dbu_um = lib.dbu_in_meters > 0.0 ? lib.dbu_in_meters * 1e6 : 0.001;
    res.top_cells = lib.top_cell_names();

    std::map<std::pair<int16_t, int16_t>, GdsLayerSummary> layer_map;
    for (const auto& s : lib.structures) {
        res.all_cells.push_back(s.name);
        for (const auto& b : s.boundaries) {
            auto& entry = layer_map[{b.layer, b.datatype}];
            entry.layer = b.layer;
            entry.datatype = b.datatype;
            entry.boundary_count++;
        }
        for (const auto& p : s.paths) {
            auto& entry = layer_map[{p.layer, p.datatype}];
            entry.layer = p.layer;
            entry.datatype = p.datatype;
            entry.path_count++;
        }
        for (const auto& bx : s.boxes) {
            auto& entry = layer_map[{bx.layer, bx.boxtype}];
            entry.layer = bx.layer;
            entry.datatype = bx.boxtype;
            entry.box_count++;
        }
    }

    res.layers.reserve(layer_map.size());
    for (auto& [k, v] : layer_map) {
        res.layers.push_back(v);
    }
    return res;
}

BatchConfig BatchRunner::parse_batch_file(const std::string& batch_path) {
    std::ifstream ifs(batch_path);
    if (!ifs) {
        throw std::runtime_error("Failed to open batch file: " + batch_path);
    }
    std::stringstream ss;
    ss << ifs.rdbuf();
    return parse_batch_text(ss.str());
}

BatchConfig BatchRunner::parse_batch_text(const std::string& text) {
    BatchConfig cfg;
    std::istringstream iss(text);
    std::string raw_line;
    int line_no = 0;

    while (std::getline(iss, raw_line)) {
        ++line_no;
        // Strip inline comments starting with '#'
        auto hash = raw_line.find('#');
        std::string line = trim(hash == std::string::npos ? raw_line : raw_line.substr(0, hash));
        if (line.empty()) continue;

        // Check for key = value setting (only when there is no comma before '=')
        auto eq = line.find('=');
        auto comma = line.find(',');
        if (eq != std::string::npos && (comma == std::string::npos || eq < comma)) {
            std::string key = to_lower(trim(line.substr(0, eq)));
            std::string val = trim(line.substr(eq + 1));
            if (key == "input" || key == "gds" || key == "input_gds") {
                cfg.input_gds_path = val;
            } else if (key == "output_dir" || key == "outdir") {
                cfg.output_dir = val.empty() ? "." : val;
            } else if (key == "top" || key == "top_cell") {
                cfg.top_cell = val;
            } else if (key == "mode") {
                int m = std::stoi(val);
                if (m != 4 && m != 5) {
                    throw std::invalid_argument("Line " + std::to_string(line_no) +
                                                ": mode must be 4 or 5");
                }
                cfg.default_mode = static_cast<MebesMode>(m);
            } else if (key == "au" || key == "address_unit") {
                cfg.default_address_unit_um = std::stod(val);
            } else if (key == "scale" || key == "mag" || key == "magnification") {
                cfg.default_scale = std::stod(val);
            } else if (key == "bias" || key == "bias_um" || key == "sizing") {
                cfg.default_bias_um = std::stod(val);
            } else if (key == "mirror_x" || key == "flip_x") {
                std::string lv = to_lower(val);
                cfg.mirror_x = (lv == "true" || lv == "1" || lv == "yes" || lv == "on");
            } else if (key == "mirror_y" || key == "flip_y") {
                std::string lv = to_lower(val);
                cfg.mirror_y = (lv == "true" || lv == "1" || lv == "yes" || lv == "on");
            } else if (key == "stripe" || key == "stripe_height") {
                cfg.default_stripe_height = static_cast<uint32_t>(std::stoul(val));
            } else if (key == "merge" || key == "merge_adjacent") {
                std::string lv = to_lower(val);
                cfg.merge_adjacent = (lv == "true" || lv == "1" || lv == "yes" || lv == "on");
            } else {
                throw std::invalid_argument("Line " + std::to_string(line_no) +
                                            ": unknown batch setting '" + key + "'");
            }
            continue;
        }

        // Otherwise parse as a job row:
        // layers, output_filename [, pattern_name] [, mode] [, au] [, stripe]
        auto fields = split_fields(line);
        if (fields.size() < 2) {
            throw std::invalid_argument("Line " + std::to_string(line_no) +
                                        ": expected at least 'layer, output_filename'");
        }

        BatchJob job;
        job.layer_spec = fields[0];
        job.layers = parse_layer_list(fields[0]);
        job.output_filename = fields[1];
        if (job.output_filename.empty()) {
            throw std::invalid_argument("Line " + std::to_string(line_no) +
                                        ": output_filename cannot be empty");
        }
        if (fields.size() >= 3 && !fields[2].empty()) {
            job.pattern_name = fields[2];
        }
        if (fields.size() >= 4 && !fields[3].empty()) {
            int m = std::stoi(fields[3]);
            if (m != 4 && m != 5) {
                throw std::invalid_argument("Line " + std::to_string(line_no) +
                                            ": mode must be 4 or 5");
            }
            job.mode = static_cast<MebesMode>(m);
        }
        if (fields.size() >= 5 && !fields[4].empty()) {
            job.address_unit_um = std::stod(fields[4]);
        }
        if (fields.size() >= 6 && !fields[5].empty()) {
            job.stripe_height = static_cast<uint32_t>(std::stoul(fields[5]));
        }

        cfg.jobs.push_back(std::move(job));
    }

    return cfg;
}

std::string BatchRunner::to_batch_text(const BatchConfig& cfg) {
    std::ostringstream oss;
    oss << "# GDSII to MEBES Batch Configuration\n"
        << "# Format: layer[:datatype][+layer2:dt2], output_filename [, pattern_name] [, mode] [, au] [, stripe]\n\n"
        << "input = " << cfg.input_gds_path << "\n"
        << "output_dir = " << cfg.output_dir << "\n";
    if (!cfg.top_cell.empty()) {
        oss << "top = " << cfg.top_cell << "\n";
    }
    oss << "mode = " << static_cast<int>(cfg.default_mode) << "\n"
        << "au = " << cfg.default_address_unit_um << "\n"
        << "scale = " << cfg.default_scale << "\n"
        << "bias_um = " << cfg.default_bias_um << "\n"
        << "mirror_x = " << (cfg.mirror_x ? "true" : "false") << "\n"
        << "mirror_y = " << (cfg.mirror_y ? "true" : "false") << "\n"
        << "stripe = " << cfg.default_stripe_height << "\n"
        << "merge = " << (cfg.merge_adjacent ? "true" : "false") << "\n\n"
        << "# Jobs (Layer, Output MEBES Name, Pattern Name)\n";

    for (const auto& j : cfg.jobs) {
        oss << j.layer_spec << ", " << j.output_filename;
        bool has_tail = !j.pattern_name.empty() || j.mode.has_value() ||
                        j.address_unit_um.has_value() || j.stripe_height.has_value();
        if (has_tail) {
            oss << ", " << j.pattern_name;
        }
        if (j.mode.has_value() || j.address_unit_um.has_value() || j.stripe_height.has_value()) {
            oss << ", " << (j.mode.has_value() ? std::to_string(static_cast<int>(*j.mode)) : "");
        }
        if (j.address_unit_um.has_value() || j.stripe_height.has_value()) {
            oss << ", " << (j.address_unit_um.has_value() ? std::to_string(*j.address_unit_um) : "");
        }
        if (j.stripe_height.has_value()) {
            oss << ", " << *j.stripe_height;
        }
        oss << "\n";
    }
    return oss.str();
}

bool BatchRunner::is_valid_mebes_filename(const std::string& filename) {
    std::string fname = std::filesystem::path(filename).filename().string();
    auto dot = fname.rfind('.');
    if (dot == std::string::npos) return false;
    std::string stem = fname.substr(0, dot);
    std::string ext = fname.substr(dot + 1);
    if (stem.empty() || stem.size() > 12) return false;
    if (ext.size() != 2) return false;

    auto is_ok_char = [](unsigned char c) {
        return std::isalnum(c) || c == '_' || c == '-';
    };
    for (unsigned char c : stem) {
        if (!is_ok_char(c)) return false;
    }
    for (unsigned char c : ext) {
        if (!std::isalnum(c)) return false;
    }
    return true;
}

std::string BatchRunner::format_mebes_filename(const std::string& base_name,
                                               const std::string& ext2) {
    std::string clean;
    clean.reserve(12);
    for (unsigned char c : base_name) {
        if (std::isalnum(c) || c == '_' || c == '-') {
            clean.push_back(static_cast<char>(std::toupper(c)));
            if (clean.size() == 12) break;
        }
    }
    if (clean.empty()) clean = "PATTERN";

    std::string ext;
    for (unsigned char c : ext2) {
        if (std::isalnum(c)) {
            ext.push_back(static_cast<char>(std::toupper(c)));
            if (ext.size() == 2) break;
        }
    }
    while (ext.size() < 2) ext.insert(ext.begin(), '0');
    return clean + "." + ext;
}

BatchConfig BatchRunner::generate_default_batch(const std::string& gds_path,
                                                const GdsScanResult& scan,
                                                const std::string& output_dir) {
    BatchConfig cfg;
    cfg.input_gds_path = gds_path;
    cfg.output_dir = output_dir;
    if (!scan.top_cells.empty()) {
        cfg.top_cell = scan.top_cells.front();
    } else if (!scan.all_cells.empty()) {
        cfg.top_cell = scan.all_cells.front();
    }
    cfg.default_address_unit_um = scan.dbu_um;

    std::string raw_stem = std::filesystem::path(gds_path).stem().string();
    std::string prefix;
    for (unsigned char c : raw_stem) {
        if (std::isalnum(c)) {
            prefix.push_back(static_cast<char>(std::toupper(c)));
            if (prefix.size() == 5) break;
        }
    }
    if (prefix.empty()) prefix = "MASK";

    for (size_t i = 0; i < scan.layers.size(); ++i) {
        const auto& ls = scan.layers[i];
        BatchJob job;
        job.layer_spec = std::to_string(ls.layer) + ":" + std::to_string(ls.datatype);
        job.layers = {LayerFilter{ls.layer, ls.datatype}};

        // MEBES 12.2 format: up to 12-char name + 2-char extension (e.g. "MASK_L01_00.01")
        char ext_buf[8];
        std::snprintf(ext_buf, sizeof(ext_buf), "%02zu", (i + 1) % 100);
        std::string base = prefix + "_L" + std::to_string(ls.layer) + "_" + std::to_string(ls.datatype);
        if (base.size() > 12) {
            base = "L" + std::to_string(ls.layer) + "_D" + std::to_string(ls.datatype);
        }
        job.output_filename = format_mebes_filename(base, ext_buf);
        job.pattern_name = job.output_filename.substr(0, job.output_filename.rfind('.'));
        cfg.jobs.push_back(std::move(job));
    }
    return cfg;
}

std::vector<BatchJobResult> BatchRunner::run(const BatchConfig& cfg) {
    if (cfg.input_gds_path.empty()) {
        throw std::invalid_argument("BatchConfig requires input_gds_path");
    }

    std::filesystem::path out_dir(cfg.output_dir.empty() ? "." : cfg.output_dir);
    std::filesystem::create_directories(out_dir);

    std::vector<BatchJobResult> results;
    results.reserve(cfg.jobs.size());

    for (const auto& job : cfg.jobs) {
        BatchJobResult res;
        res.job = job;

        std::filesystem::path out_path(job.output_filename);
        if (!out_path.is_absolute()) {
            out_path = out_dir / out_path;
        }
        if (out_path.has_parent_path()) {
            std::filesystem::create_directories(out_path.parent_path());
        }
        res.resolved_output_path = out_path.string();

        try {
            ConversionConfig conv;
            conv.input_gds_path = cfg.input_gds_path;
            conv.output_mebes_path = res.resolved_output_path;
            conv.top_cell = cfg.top_cell;
            conv.layers = job.layers;
            conv.mode = job.mode.value_or(cfg.default_mode);
            conv.address_unit_um = job.address_unit_um.value_or(cfg.default_address_unit_um);
            conv.scale = cfg.default_scale;
            conv.bias_um = cfg.default_bias_um;
            conv.mirror_x = cfg.mirror_x;
            conv.mirror_y = cfg.mirror_y;
            conv.stripe_height = job.stripe_height.value_or(cfg.default_stripe_height);
            conv.merge_adjacent = cfg.merge_adjacent;
            conv.pattern_name = job.pattern_name.empty()
                                    ? out_path.stem().string()
                                    : job.pattern_name;

            res.report = GdsToMebesPipeline::convert(conv);
            res.success = true;
        } catch (const std::exception& ex) {
            res.success = false;
            res.error_message = ex.what();
        }
        results.push_back(std::move(res));
    }

    return results;
}

} // namespace fracturing

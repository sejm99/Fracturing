#pragma once

#include "fracturing/mebes_types.hpp"
#include "fracturing/pipeline.hpp"

#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace fracturing {

struct GdsLayerSummary {
    int16_t layer = 0;
    int16_t datatype = 0;
    size_t boundary_count = 0;
    size_t path_count = 0;
    size_t box_count = 0;

    size_t total_elements() const { return boundary_count + path_count + box_count; }
};

struct GdsScanResult {
    std::string library_name;
    double dbu_um = 0.001;
    std::vector<std::string> all_cells;
    std::vector<std::string> top_cells;
    std::vector<GdsLayerSummary> layers;
};

struct BatchJob {
    std::string layer_spec;              // e.g. "1:0", "2", "1:0+1:1"
    std::vector<LayerFilter> layers;     // Parsed layer filters
    std::string output_filename;         // User-defined MEBES output file name or path
    std::string pattern_name;            // Optional MEBES header pattern name
    std::optional<MebesMode> mode;       // Optional per-job override
    std::optional<double> address_unit_um;
    std::optional<uint32_t> stripe_height;
};

struct BatchConfig {
    std::string input_gds_path;
    std::string output_dir = ".";
    std::string top_cell;
    MebesMode default_mode = MebesMode::Mode5;
    double default_address_unit_um = 0.001;
    double default_scale = 1.0;          // 1.0 = Wafer 1X, 4.0 = ASML 4X Reticle
    double default_bias_um = 0.0;        // Per-edge sizing/bias in um
    bool mirror_x = false;               // Horizontal flip (x -> -x)
    bool mirror_y = false;               // Vertical flip (y -> -y)
    uint32_t default_stripe_height = 1024;
    bool merge_adjacent = true;
    std::vector<BatchJob> jobs;
};

struct BatchJobResult {
    BatchJob job;
    std::string resolved_output_path;
    bool success = false;
    std::string error_message;
    ConversionReport report;
};

class BatchRunner {
public:
    // Scans a GDS file for cells and all (layer, datatype) pairs present.
    static GdsScanResult scan_gds(const std::string& gds_path);

    // Parses layer specification string like "1:0", "2", "1:0+2:0", "1:0;2:*"
    static std::vector<LayerFilter> parse_layer_list(const std::string& spec);

    // Parses a batch text file (key=value defaults + comma/tab-separated job lines)
    static BatchConfig parse_batch_file(const std::string& batch_path);
    static BatchConfig parse_batch_text(const std::string& text);

    // Serializes a BatchConfig back to human-readable batch text
    static std::string to_batch_text(const BatchConfig& cfg);

    // Generates a starter batch config from a scanned GDS file (using 12.2 MEBES filenames)
    static BatchConfig generate_default_batch(const std::string& gds_path,
                                              const GdsScanResult& scan,
                                              const std::string& output_dir = "./mebes_out");

    // Validates MEBES 12.2 naming rule: base name 1..12 chars, extension exactly 2 chars
    static bool is_valid_mebes_filename(const std::string& filename);

    // Formats any base name + 2-char extension into a valid MEBES 12.2 filename (e.g. "MASK_L01_00.01")
    static std::string format_mebes_filename(const std::string& base_name,
                                             const std::string& ext2 = "00");

    // Executes all jobs in a BatchConfig sequentially
    static std::vector<BatchJobResult> run(const BatchConfig& cfg);
};

} // namespace fracturing

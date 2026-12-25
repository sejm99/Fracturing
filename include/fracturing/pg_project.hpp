#pragma once

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace fracturing {

struct TapeInLayerInfo {
    int16_t layer = 0;
    int16_t datatype = 0;
    size_t polygon_count = 0;
    size_t vertex_count = 0;
    size_t offgrid_vertices = 0;
    double max_offgrid_nm = 0.0;
    double min_x_um = 0.0;
    double min_y_um = 0.0;
    double max_x_um = 0.0;
    double max_y_um = 0.0;
    bool empty = true;
};

struct TapeInQaReport {
    std::string file_path;
    std::string file_name;
    std::string format; // "GDSII" or "OASIS"
    uint64_t file_size_bytes = 0;
    std::string sha256_hex;

    std::string top_cell;
    std::vector<std::string> all_cells;
    double db_unit_um = 0.001;
    double check_grid_um = 0.001;

    double chip_min_x_um = 0.0;
    double chip_min_y_um = 0.0;
    double chip_max_x_um = 0.0;
    double chip_max_y_um = 0.0;
    double chip_width_um = 0.0;
    double chip_height_um = 0.0;

    size_t total_polygons = 0;
    size_t total_offgrid_vertices = 0;
    double max_offgrid_nm = 0.0;
    bool passed = false;

    std::vector<TapeInLayerInfo> layers;
    std::vector<std::string> warnings;
};

struct ReticleMapConfig {
    std::string product_name = "PRODUCT_A";
    std::string revision = "R01";
    std::string preset = "asml4x"; // "asml4x" or "step5x"
    double scale = 4.0;            // 4.0 (4X) or 5.0 (5X)
    double plate_size_um = 152400.0;
    double pellicle_w_um = 110000.0;
    double pellicle_h_um = 138000.0;
    double field_w_um = 104000.0;
    double field_h_um = 132000.0;

    // 1X Wafer chip & scribe dimensions (um)
    double chip_w_um = 5000.0;
    double chip_h_um = 6000.0;
    double scribe_x_um = 80.0;
    double scribe_y_um = 80.0;

    // 0 = auto-fit maximum dies inside exposure field
    int cols = 0;
    int rows = 0;
    double offset_x_um = 0.0;
    double offset_y_um = 0.0;
    std::string pattern_file = "MASK_CHIP_01.01";
};

struct ReticleMapResult {
    double reticle_chip_w_um = 0.0;
    double reticle_chip_h_um = 0.0;
    double pitch_x_um = 0.0;
    double pitch_y_um = 0.0;

    int cols = 0;
    int rows = 0;
    int total_dies = 0;

    double array_w_um = 0.0;
    double array_h_um = 0.0;
    double start_x_um = 0.0;
    double start_y_um = 0.0;

    bool fits_exposure_field = false;
    bool fits_pellicle_zone = false;
    double field_margin_x_um = 0.0;
    double field_margin_y_um = 0.0;
    double pellicle_margin_x_um = 0.0;
    double pellicle_margin_y_um = 0.0;

    std::vector<std::pair<double, double>> die_origins; // bottom-left (x, y) on reticle (um)
    std::vector<std::string> warnings;
};

class PgWorkEngine {
public:
    /// Compute standard FIPS 180-4 SHA-256 hex digest of a file (zero external deps).
    static std::string sha256_file(const std::string& path);

    /// Compute SHA-256 hex digest of an in-memory buffer.
    static std::string sha256_bytes(const uint8_t* data, size_t len);

    /// Stage 1: Inspect incoming GDSII or OASIS DB for Tape-in QA.
    static TapeInQaReport inspect_db(const std::string& path,
                                     double check_grid_um = 0.001,
                                     const std::string& top_cell = "");

    /// Format Stage 1 Tape-in QA report as plain text (01_tapein_qa.txt).
    static std::string format_tapein_text_report(const TapeInQaReport& rep);

    /// Serialize Stage 1 Tape-in QA report to JSON.
    static std::string tapein_to_json(const TapeInQaReport& rep);

    /// Stage 2: Compute 6-inch Reticle Shot Map (auto-fit or fixed NxM array) and check field/pellicle clearances.
    static ReticleMapResult compute_reticle_map(const ReticleMapConfig& cfg);

    /// Generate printable standalone HTML/SVG Reticle Map Sheet (02_reticle_map.html).
    static std::string generate_map_sheet_html(const ReticleMapConfig& cfg,
                                               const ReticleMapResult& res);

    /// Generate MEBES Job Deck (.jb) text from Reticle Map.
    static std::string generate_job_deck_text(const ReticleMapConfig& cfg,
                                              const ReticleMapResult& res);

    /// Serialize Stage 2 Reticle Map result + sheet + job deck to JSON.
    static std::string reticle_map_to_json(const ReticleMapConfig& cfg,
                                           const ReticleMapResult& res);
};

} // namespace fracturing

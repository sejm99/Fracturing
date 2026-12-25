#pragma once

#include "fracturing/geometry.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace fracturing {

struct LayerDensityInfo {
    std::string name;
    int16_t layer = 0;
    int16_t datatype = 0;
    size_t shape_count = 0;
    double pattern_area_um2 = 0.0;
    double density_pct = 0.0;
};

struct DensityReport {
    std::string source_name;
    BBox2D chip_bbox_um;
    double chip_width_um = 0.0;
    double chip_height_um = 0.0;
    double chip_area_um2 = 0.0;
    double total_pattern_area_um2 = 0.0;
    double global_density_pct = 0.0;
    int grid_cols = 16;
    int grid_rows = 16;
    double cell_width_um = 0.0;
    double cell_height_um = 0.0;
    bool fixed_window_mode = false;
    bool grid_capped = false;
    double local_min_pct = 0.0;
    double local_max_pct = 0.0;
    double local_avg_pct = 0.0;
    double local_stddev_pct = 0.0;
    int max_tile_col = 0;
    int max_tile_row = 0;
    int min_tile_col = 0;
    int min_tile_row = 0;
    std::vector<double> grid_pct; // row-major [row * grid_cols + col]
    std::vector<LayerDensityInfo> layers;
};

class DensityAnalyzer {
public:
    // Computes global and local pattern density from polygons (coordinates in micrometers).
    // If window_w_um > 0, uses fixed µm window size (window_h_um defaults to window_w_um if <= 0);
    // otherwise divides the chip into grid_n x grid_n tiles.
    static DensityReport analyze(const std::string& source_name,
                                 const std::vector<Polygon>& polygons_um,
                                 int grid_n = 16,
                                 double window_w_um = 0.0,
                                 double window_h_um = 0.0);

    // Formats a DensityReport into a human-readable structured text report.
    static std::string format_text_report(const DensityReport& rep);
};

} // namespace fracturing

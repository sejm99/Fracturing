#pragma once

#include "fracturing/fracturer.hpp"
#include "fracturing/gds_flattener.hpp"
#include "fracturing/mebes_writer.hpp"
#include "fracturing/stripe_slicer.hpp"

#include <string>
#include <vector>

namespace fracturing {

struct ConversionConfig {
    std::string input_gds_path;
    std::string output_mebes_path;
    std::string top_cell;               // Optional: auto-detect if empty
    std::vector<LayerFilter> layers;    // Optional: include all layers if empty
    MebesMode mode = MebesMode::Mode5;
    double address_unit_um = 0.001;     // Target MEBES address unit in micrometers (default 1 nm)
    double scale = 1.0;                 // Mask magnification (e.g. 1.0 = Wafer 1X, 4.0 = ASML 4X Reticle)
    double bias_um = 0.0;               // Per-edge sizing/bias in target micrometers (+ = grow, - = shrink)
    bool mirror_x = false;              // Horizontal flip (x -> -x)
    bool mirror_y = false;              // Vertical flip (y -> -y)
    uint32_t stripe_height = 1024;      // Stripe height in AU
    bool merge_adjacent = true;
    std::string pattern_name;           // Optional: defaults to top cell name
};

struct ConversionReport {
    std::string library_name;
    std::string top_cell;
    double gds_dbu_um = 0.0;
    double coordinate_scale = 1.0;
    size_t polygon_count = 0;
    size_t fractured_trapezoids = 0;
    size_t offgrid_vertex_count = 0;
    double max_offgrid_nm = 0.0;
    double input_area_au2 = 0.0;
    double output_area_au2 = 0.0;
    MebesWriteResult mebes;
};

class GdsToMebesPipeline {
public:
    static ConversionReport convert(const ConversionConfig& cfg);
};

} // namespace fracturing

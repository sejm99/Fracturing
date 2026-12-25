#pragma once

#include "fracturing/gds_types.hpp"

#include <optional>
#include <string>
#include <vector>

namespace fracturing {

struct LayerFilter {
    int16_t layer = 0;
    std::optional<int16_t> datatype; // If empty, matches all datatypes on this layer

    bool matches(int16_t l, int16_t dt) const {
        if (l != layer) return false;
        if (datatype.has_value() && *datatype != dt) return false;
        return true;
    }
};

struct FlattenOptions {
    std::string top_cell;               // If empty, auto-detect single top cell
    std::vector<LayerFilter> layers;    // If empty, include all layers
    double coordinate_scale = 1.0;      // Multiplier applied to GDS DBU -> target units (e.g. AU * mask_scale)
    bool mirror_x = false;              // Horizontal flip (x -> -x) for mask chrome-side mirroring
    bool mirror_y = false;              // Vertical flip (y -> -y)
    int max_hierarchy_depth = 128;
};

class GdsFlattener {
public:
    static std::vector<Polygon> flatten(const GdsLibrary& lib, const FlattenOptions& opts);

    // Converts a GDS PATH element (in local coordinates) to a closed Polygon
    static Polygon path_to_polygon(const GdsPath& path);
};

} // namespace fracturing

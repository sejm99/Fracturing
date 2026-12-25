#pragma once

#include "fracturing/geometry.hpp"

#include <cstdint>
#include <vector>

namespace fracturing {

struct Stripe {
    uint32_t stripe_index = 0;   // 0-based Y stripe index from pattern origin
    int64_t y_origin = 0;        // Global pattern-relative Y coordinate of stripe bottom (AU)
    // Trapezoids clipped to this stripe, with Y coordinates in stripe-local [0, stripe_height]
    // and X coordinates shifted by pattern origin (x >= 0).
    std::vector<TrapezoidI> figures;
};

struct StripedPattern {
    int64_t origin_x = 0;        // Original GDS/AU min_x used to shift coordinates to >= 0
    int64_t origin_y = 0;        // Original GDS/AU min_y used to shift coordinates to >= 0
    uint32_t stripe_height = 1024;
    BBox2I global_bbox;          // Original global bounding box before origin shift
    BBox2I local_bbox;           // Shifted bounding box [0..W, 0..H]
    std::vector<Stripe> stripes;

    size_t total_figures() const {
        size_t n = 0;
        for (const auto& s : stripes) n += s.figures.size();
        return n;
    }
};

struct StripeSliceOptions {
    uint32_t stripe_height = 1024; // Standard MEBES stripe heights: 256, 512, 1024, 2048 AU
    bool shift_to_origin = true;   // Shift pattern min_x/min_y to (0, 0)
};

class StripeSlicer {
public:
    static StripedPattern slice(const std::vector<TrapezoidI>& trapezoids,
                                const StripeSliceOptions& opts = {});
};

} // namespace fracturing

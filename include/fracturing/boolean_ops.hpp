#pragma once

#include "fracturing/geometry.hpp"

#include <cstdint>
#include <vector>

namespace fracturing {

enum class BoolOp {
    Xor,       // (A \ B) U (B \ A)
    AMinusB,   // A \ B
    BMinusA,   // B \ A
    Union,     // A U B
    Intersect  // A n B
};

struct BooleanResult {
    std::vector<Polygon> polygons;
    double total_area_um2 = 0.0;
};

class BooleanEngine {
public:
    /// Exact 2D scanline polygon boolean operation (orthogonal, 45-deg, and arbitrary slanted polygons).
    static BooleanResult compute(const std::vector<Polygon>& a,
                                 const std::vector<Polygon>& b,
                                 BoolOp op,
                                 int16_t out_layer = 999,
                                 int16_t out_datatype = 0);
};

} // namespace fracturing

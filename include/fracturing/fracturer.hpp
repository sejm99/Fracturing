#pragma once

#include "fracturing/geometry.hpp"

#include <vector>

namespace fracturing {

struct FractureOptions {
    bool merge_adjacent = true;   // Vertically coalesce contiguous trapezoids with matching slopes
    double y_epsilon = 1e-7;      // Tolerance for merging nearby scanline Y events
};

class Fracturer {
public:
    // Fractures a single polygon (in AU double coordinates) into non-overlapping
    // horizontal trapezoids (double precision).
    static std::vector<TrapezoidD> fracture_polygon(const Polygon& poly,
                                                    const FractureOptions& opts = {});

    // Fractures a list of polygons into integer AU trapezoids.
    static std::vector<TrapezoidI> fracture_polygons_to_int(const std::vector<Polygon>& polygons,
                                                            const FractureOptions& opts = {});

    // Snaps a double-precision trapezoid to integer AU grid and validates non-zero area.
    static bool snap_to_int(const TrapezoidD& src, TrapezoidI& dst);
};

} // namespace fracturing

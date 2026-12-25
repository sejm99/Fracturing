#pragma once

#include "fracturing/geometry.hpp"

#include <ostream>
#include <string>
#include <vector>

namespace fracturing {

class GdsWriter {
public:
    /// Write polygons (in micrometers) into a standard GDSII Stream Format v600 file.
    static void write_file(const std::string& path,
                           const std::vector<Polygon>& polygons,
                           const std::string& top_cell = "MASK_STUDIO_TOP",
                           double dbu_um = 0.001);

    /// Write polygons (in micrometers) into a GDSII binary output stream.
    static void write_stream(std::ostream& out,
                             const std::vector<Polygon>& polygons,
                             const std::string& top_cell = "MASK_STUDIO_TOP",
                             double dbu_um = 0.001);
};

} // namespace fracturing

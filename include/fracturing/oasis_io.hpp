#pragma once

#include "fracturing/geometry.hpp"

#include <cstdint>
#include <istream>
#include <ostream>
#include <string>
#include <vector>

namespace fracturing {

struct OasisDocument {
    std::string version = "1.0";
    double unit_per_um = 1000.0; // Default: 1000 DBU per um (1 nm)
    std::string top_cell = "TOP";
    // Polygons stored in micrometers (um) with layer & datatype
    std::vector<Polygon> polygons;
};

class OasisIO {
public:
    // Reads a SEMI P39 OASIS (.oas) file/stream and flattens shapes into polygons (in um).
    static OasisDocument read_file(const std::string& path);
    static OasisDocument read_stream(std::istream& in);

    // Writes polygons (in um) into a valid SEMI P39 OASIS (.oas) binary file/stream.
    static void write_file(const std::string& path, const OasisDocument& doc);
    static void write_stream(std::ostream& out, const OasisDocument& doc);
};

} // namespace fracturing

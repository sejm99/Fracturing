#pragma once

#include "fracturing/gds_types.hpp"

#include <istream>
#include <string>

namespace fracturing {

class GdsReader {
public:
    static GdsLibrary read_file(const std::string& path);
    static GdsLibrary read_stream(std::istream& in);

    // Converts 8-byte IBM System/360 floating point (GDSII Real8) to IEEE 754 double
    static double decode_ibm_real8(const uint8_t bytes[8]);
};

} // namespace fracturing

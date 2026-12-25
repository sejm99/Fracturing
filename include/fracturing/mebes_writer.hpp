#pragma once

#include "fracturing/mebes_types.hpp"
#include "fracturing/stripe_slicer.hpp"

#include <ostream>
#include <string>

namespace fracturing {

struct MebesWriteOptions {
    MebesMode mode = MebesMode::Mode5;
    double address_unit_um = 0.001; // Default: 0.001 um (1 nm)
    std::string pattern_name = "PATTERN";
};

struct MebesWriteResult {
    MebesHeader header;
    MebesFigureStats stats;
};

class MebesWriter {
public:
    static MebesWriteResult write_file(const std::string& path,
                                       const StripedPattern& pattern,
                                       const MebesWriteOptions& opts = {});

    static MebesWriteResult write_stream(std::ostream& out,
                                         const StripedPattern& pattern,
                                         const MebesWriteOptions& opts = {});
};

} // namespace fracturing

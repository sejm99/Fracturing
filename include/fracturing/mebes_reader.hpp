#pragma once

#include "fracturing/geometry.hpp"
#include "fracturing/mebes_types.hpp"
#include "fracturing/stripe_slicer.hpp"

#include <istream>
#include <string>
#include <vector>

namespace fracturing {

struct MebesDocument {
    MebesHeader header;
    std::vector<MebesStripeDirEntry> directory;
    std::vector<Stripe> stripes;
    MebesFigureStats stats;

    // Computes total area of all decoded figures in AU^2
    double total_area_au2() const {
        double sum = 0.0;
        for (const auto& s : stripes) {
            for (const auto& f : s.figures) {
                sum += f.area();
            }
        }
        return sum;
    }
};

class MebesReader {
public:
    static MebesDocument read_file(const std::string& path);
    static MebesDocument read_stream(std::istream& in);
};

} // namespace fracturing

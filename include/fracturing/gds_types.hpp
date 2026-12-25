#pragma once

#include "fracturing/geometry.hpp"

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace fracturing {

struct GdsTransform {
    bool reflect_x = false; // STRANS bit 15 (0x8000): reflection across X-axis (y -> -y)
    double magnification = 1.0;
    double angle_deg = 0.0; // Counter-clockwise rotation in degrees
};

struct GdsBoundary {
    int16_t layer = 0;
    int16_t datatype = 0;
    std::vector<Point2I> points;
};

struct GdsPath {
    int16_t layer = 0;
    int16_t datatype = 0;
    int16_t pathtype = 0; // 0: flush, 1: round/octagonal, 2: half-width ext, 4: custom ext
    int32_t width = 0;
    int32_t bgnextn = 0;
    int32_t endextn = 0;
    std::vector<Point2I> points;
};

struct GdsBox {
    int16_t layer = 0;
    int16_t boxtype = 0;
    std::vector<Point2I> points;
};

struct GdsSRef {
    std::string sname;
    GdsTransform transform;
    Point2I origin;
};

struct GdsARef {
    std::string sname;
    GdsTransform transform;
    int16_t cols = 1;
    int16_t rows = 1;
    Point2I origin;   // xy[0]: array origin
    Point2I col_end;  // xy[1]: end of column displacement vector (origin + cols * col_step)
    Point2I row_end;  // xy[2]: end of row displacement vector (origin + rows * row_step)
};

struct GdsStructure {
    std::string name;
    std::vector<GdsBoundary> boundaries;
    std::vector<GdsPath> paths;
    std::vector<GdsBox> boxes;
    std::vector<GdsSRef> srefs;
    std::vector<GdsARef> arefs;
};

struct GdsLibrary {
    int16_t version = 600;
    std::string name;
    double user_unit_in_dbu = 1e-3;   // e.g., 0.001 user units per DBU (1 nm if user unit = 1 um)
    double dbu_in_meters = 1e-9;      // e.g., 1e-9 meters per DBU (1 nm)
    std::vector<GdsStructure> structures;
    std::unordered_map<std::string, size_t> structure_index;

    const GdsStructure* find_structure(const std::string& sname) const {
        auto it = structure_index.find(sname);
        if (it == structure_index.end()) return nullptr;
        return &structures[it->second];
    }

    // Returns top-level structures (those not referenced by any SREF or AREF)
    std::vector<std::string> top_cell_names() const;
};

} // namespace fracturing

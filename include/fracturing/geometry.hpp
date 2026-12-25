#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <vector>

namespace fracturing {

struct Point2D {
    double x = 0.0;
    double y = 0.0;

    bool operator==(const Point2D& other) const {
        return x == other.x && y == other.y;
    }
};

struct Point2I {
    int64_t x = 0;
    int64_t y = 0;

    bool operator==(const Point2I& other) const {
        return x == other.x && y == other.y;
    }
};

struct BBox2D {
    double min_x = std::numeric_limits<double>::infinity();
    double min_y = std::numeric_limits<double>::infinity();
    double max_x = -std::numeric_limits<double>::infinity();
    double max_y = -std::numeric_limits<double>::infinity();

    bool valid() const { return min_x <= max_x && min_y <= max_y; }

    void expand(double x, double y) {
        min_x = std::min(min_x, x);
        min_y = std::min(min_y, y);
        max_x = std::max(max_x, x);
        max_y = std::max(max_y, y);
    }

    void expand(const Point2D& p) { expand(p.x, p.y); }

    void expand(const BBox2D& other) {
        if (!other.valid()) return;
        expand(other.min_x, other.min_y);
        expand(other.max_x, other.max_y);
    }
};

struct BBox2I {
    int64_t min_x = std::numeric_limits<int64_t>::max();
    int64_t min_y = std::numeric_limits<int64_t>::max();
    int64_t max_x = std::numeric_limits<int64_t>::min();
    int64_t max_y = std::numeric_limits<int64_t>::min();

    bool valid() const { return min_x <= max_x && min_y <= max_y; }

    void expand(int64_t x, int64_t y) {
        min_x = std::min(min_x, x);
        min_y = std::min(min_y, y);
        max_x = std::max(max_x, x);
        max_y = std::max(max_y, y);
    }

    void expand(const BBox2I& other) {
        if (!other.valid()) return;
        expand(other.min_x, other.min_y);
        expand(other.max_x, other.max_y);
    }
};

struct Polygon {
    int16_t layer = 0;
    int16_t datatype = 0;
    int hierarchy_depth = 0;       // 0 = top cell, 1+ = subcell depth
    std::vector<Point2D> vertices; // Open vertex list (last != first)

    double signed_area() const;
    double area() const { return std::abs(signed_area()); }
    BBox2D bbox() const;
    void normalize(); // Remove duplicate consecutive & collinear vertices
};

// Horizontal trapezoid in Address Units (double precision before snapping, or integer AU)
// Bottom edge: (x_bl, y_bot) -> (x_br, y_bot) with x_bl <= x_br
// Top edge:    (x_tl, y_top) -> (x_tr, y_top) with x_tl <= x_tr
// Height:      y_top > y_bot
struct TrapezoidD {
    double y_bot = 0.0;
    double y_top = 0.0;
    double x_bl = 0.0;
    double x_br = 0.0;
    double x_tl = 0.0;
    double x_tr = 0.0;

    double height() const { return y_top - y_bot; }
    double bottom_width() const { return x_br - x_bl; }
    double top_width() const { return x_tr - x_tl; }
    double area() const { return 0.5 * (bottom_width() + top_width()) * height(); }
};

struct TrapezoidI {
    int64_t y_bot = 0;
    int64_t y_top = 0;
    int64_t x_bl = 0;
    int64_t x_br = 0;
    int64_t x_tl = 0;
    int64_t x_tr = 0;

    int64_t height() const { return y_top - y_bot; }
    int64_t bottom_width() const { return x_br - x_bl; }
    int64_t top_width() const { return x_tr - x_tl; }
    int64_t dx_left() const { return x_tl - x_bl; }
    int64_t dx_right() const { return x_tr - x_br; }
    double area() const {
        return 0.5 * static_cast<double>(bottom_width() + top_width()) *
               static_cast<double>(height());
    }

    bool is_rectangle() const { return dx_left() == 0 && dx_right() == 0; }
    bool is_parallelogram() const { return dx_left() == dx_right() && dx_left() != 0; }
    bool is_valid() const {
        return y_top > y_bot && bottom_width() >= 0 && top_width() >= 0 &&
               (bottom_width() > 0 || top_width() > 0);
    }

    BBox2I bbox() const {
        BBox2I b;
        b.expand(std::min(x_bl, x_tl), y_bot);
        b.expand(std::max(x_br, x_tr), y_top);
        return b;
    }
};

} // namespace fracturing

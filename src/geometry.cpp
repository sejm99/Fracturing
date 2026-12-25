#include "fracturing/geometry.hpp"

#include <cmath>

namespace fracturing {

double Polygon::signed_area() const {
    const size_t n = vertices.size();
    if (n < 3) return 0.0;
    double sum = 0.0;
    for (size_t i = 0; i < n; ++i) {
        const auto& a = vertices[i];
        const auto& b = vertices[(i + 1) % n];
        sum += (a.x * b.y - b.x * a.y);
    }
    return 0.5 * sum;
}

BBox2D Polygon::bbox() const {
    BBox2D b;
    for (const auto& p : vertices) {
        b.expand(p);
    }
    return b;
}

void Polygon::normalize() {
    constexpr double kEps = 1e-9;

    // 1. Remove consecutive duplicate points
    std::vector<Point2D> dedup;
    dedup.reserve(vertices.size());
    for (const auto& p : vertices) {
        if (dedup.empty() ||
            std::abs(p.x - dedup.back().x) > kEps ||
            std::abs(p.y - dedup.back().y) > kEps) {
            dedup.push_back(p);
        }
    }
    // Remove closing vertex if it duplicates the first vertex
    while (dedup.size() > 1 &&
           std::abs(dedup.back().x - dedup.front().x) <= kEps &&
           std::abs(dedup.back().y - dedup.front().y) <= kEps) {
        dedup.pop_back();
    }

    if (dedup.size() < 3) {
        vertices = std::move(dedup);
        return;
    }

    // 2. Remove strictly collinear intermediate vertices
    std::vector<Point2D> cleaned;
    cleaned.reserve(dedup.size());
    const size_t n = dedup.size();
    for (size_t i = 0; i < n; ++i) {
        const auto& prev = dedup[(i + n - 1) % n];
        const auto& curr = dedup[i];
        const auto& next = dedup[(i + 1) % n];

        double ux = curr.x - prev.x;
        double uy = curr.y - prev.y;
        double vx = next.x - curr.x;
        double vy = next.y - curr.y;

        double cross = ux * vy - uy * vx;
        double dot = ux * vx + uy * vy;
        // Skip only if collinear and continuing in the same direction
        if (std::abs(cross) <= kEps * (std::hypot(ux, uy) * std::hypot(vx, vy) + 1.0) &&
            dot >= 0.0) {
            continue;
        }
        cleaned.push_back(curr);
    }

    vertices = std::move(cleaned);
}

} // namespace fracturing

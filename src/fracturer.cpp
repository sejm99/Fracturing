#include "fracturing/fracturer.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace fracturing {

namespace {

struct Edge {
    double x0, y0; // bottom endpoint (y0 < y1)
    double x1, y1; // top endpoint

    double x_at(double y) const {
        if (y <= y0) return x0;
        if (y >= y1) return x1;
        double t = (y - y0) / (y1 - y0);
        return x0 + t * (x1 - x0);
    }

    double inv_slope() const { return (x1 - x0) / (y1 - y0); }
};

// Computes strict interior intersection Y of two non-horizontal segments, if any.
bool segment_intersection_y(const Edge& a, const Edge& b, double eps, double& out_y) {
    if (a.y1 <= b.y0 + eps || b.y1 <= a.y0 + eps) return false;

    double ax = a.x1 - a.x0;
    double ay = a.y1 - a.y0;
    double bx = b.x1 - b.x0;
    double by = b.y1 - b.y0;

    double denom = ax * by - ay * bx;
    if (std::abs(denom) <= 1e-12) return false; // parallel or collinear

    double dx = b.x0 - a.x0;
    double dy = b.y0 - a.y0;
    double t = (dx * by - dy * bx) / denom;
    double u = (dx * ay - dy * ax) / denom;

    if (t > eps && t < 1.0 - eps && u > eps && u < 1.0 - eps) {
        out_y = a.y0 + t * ay;
        return true;
    }
    return false;
}

bool can_coalesce_vertically(const TrapezoidD& bot, const TrapezoidD& top, double eps) {
    if (std::abs(bot.y_top - top.y_bot) > eps) return false;
    if (std::abs(bot.x_tl - top.x_bl) > eps) return false;
    if (std::abs(bot.x_tr - top.x_br) > eps) return false;

    double h_bot = bot.height();
    double h_top = top.height();
    if (h_bot <= eps || h_top <= eps) return false;

    double left_slope_bot = (bot.x_tl - bot.x_bl) / h_bot;
    double left_slope_top = (top.x_tl - top.x_bl) / h_top;
    double right_slope_bot = (bot.x_tr - bot.x_br) / h_bot;
    double right_slope_top = (top.x_tr - top.x_br) / h_top;

    return std::abs(left_slope_bot - left_slope_top) <= 1e-6 &&
           std::abs(right_slope_bot - right_slope_top) <= 1e-6;
}

} // namespace

std::vector<TrapezoidD> Fracturer::fracture_polygon(const Polygon& poly,
                                                    const FractureOptions& opts) {
    const size_t n = poly.vertices.size();
    if (n < 3) return {};

    const double eps = opts.y_epsilon;

    // 1. Collect all non-horizontal edges normalized with y0 < y1
    std::vector<Edge> edges;
    edges.reserve(n);
    std::vector<double> y_events;
    y_events.reserve(n * 2);

    for (size_t i = 0; i < n; ++i) {
        const auto& p0 = poly.vertices[i];
        const auto& p1 = poly.vertices[(i + 1) % n];
        y_events.push_back(p0.y);

        if (std::abs(p1.y - p0.y) <= eps) {
            continue; // Horizontal edge does not bound left/right of a slab
        }
        if (p0.y < p1.y) {
            edges.push_back(Edge{p0.x, p0.y, p1.x, p1.y});
        } else {
            edges.push_back(Edge{p1.x, p1.y, p0.x, p0.y});
        }
    }

    if (edges.size() < 2) return {};

    // 2. Add intersection Y coordinates between non-horizontal edges (handles self-crossings)
    for (size_t i = 0; i < edges.size(); ++i) {
        for (size_t j = i + 1; j < edges.size(); ++j) {
            double iy = 0.0;
            if (segment_intersection_y(edges[i], edges[j], eps, iy)) {
                y_events.push_back(iy);
            }
        }
    }

    // 3. Sort and deduplicate Y events
    std::sort(y_events.begin(), y_events.end());
    std::vector<double> unique_y;
    unique_y.reserve(y_events.size());
    for (double y : y_events) {
        if (unique_y.empty() || y - unique_y.back() > eps) {
            unique_y.push_back(y);
        }
    }
    if (unique_y.size() < 2) return {};

    // 4. Sweep across each horizontal slab [y_bot, y_top]
    std::vector<TrapezoidD> result;
    std::vector<size_t> active;
    active.reserve(edges.size());

    for (size_t s = 0; s + 1 < unique_y.size(); ++s) {
        const double y_bot = unique_y[s];
        const double y_top = unique_y[s + 1];
        if (y_top - y_bot <= eps) continue;
        const double y_mid = 0.5 * (y_bot + y_top);

        active.clear();
        for (size_t i = 0; i < edges.size(); ++i) {
            if (edges[i].y0 <= y_bot + eps && edges[i].y1 >= y_top - eps) {
                active.push_back(i);
            }
        }
        if (active.size() < 2) continue;

        std::sort(active.begin(), active.end(), [&](size_t a, size_t b) {
            double xa = edges[a].x_at(y_mid);
            double xb = edges[b].x_at(y_mid);
            if (std::abs(xa - xb) > eps) return xa < xb;
            double xta = edges[a].x_at(y_top);
            double xtb = edges[b].x_at(y_top);
            if (std::abs(xta - xtb) > eps) return xta < xtb;
            return edges[a].inv_slope() < edges[b].inv_slope();
        });

        // Pair active edges using even-odd parity rule
        for (size_t k = 0; k + 1 < active.size(); k += 2) {
            const Edge& left_e = edges[active[k]];
            const Edge& right_e = edges[active[k + 1]];

            TrapezoidD trap;
            trap.y_bot = y_bot;
            trap.y_top = y_top;
            trap.x_bl = left_e.x_at(y_bot);
            trap.x_br = right_e.x_at(y_bot);
            trap.x_tl = left_e.x_at(y_top);
            trap.x_tr = right_e.x_at(y_top);

            if (trap.x_br < trap.x_bl) std::swap(trap.x_bl, trap.x_br);
            if (trap.x_tr < trap.x_tl) std::swap(trap.x_tl, trap.x_tr);

            if (trap.area() > eps * eps) {
                result.push_back(trap);
            }
        }
    }

    // 5. Optional vertical coalescing of contiguous trapezoids with identical slopes
    if (opts.merge_adjacent && result.size() > 1) {
        std::vector<TrapezoidD> merged;
        merged.reserve(result.size());
        for (const auto& t : result) {
            bool coalesced = false;
            for (auto it = merged.rbegin(); it != merged.rend(); ++it) {
                if (it->y_top < t.y_bot - eps) break;
                if (can_coalesce_vertically(*it, t, eps)) {
                    it->y_top = t.y_top;
                    it->x_tl = t.x_tl;
                    it->x_tr = t.x_tr;
                    coalesced = true;
                    break;
                }
            }
            if (!coalesced) {
                merged.push_back(t);
            }
        }
        result = std::move(merged);
    }

    return result;
}

bool Fracturer::snap_to_int(const TrapezoidD& src, TrapezoidI& dst) {
    dst.y_bot = static_cast<int64_t>(std::llround(src.y_bot));
    dst.y_top = static_cast<int64_t>(std::llround(src.y_top));
    dst.x_bl  = static_cast<int64_t>(std::llround(src.x_bl));
    dst.x_br  = static_cast<int64_t>(std::llround(src.x_br));
    dst.x_tl  = static_cast<int64_t>(std::llround(src.x_tl));
    dst.x_tr  = static_cast<int64_t>(std::llround(src.x_tr));

    if (dst.x_br < dst.x_bl) std::swap(dst.x_bl, dst.x_br);
    if (dst.x_tr < dst.x_tl) std::swap(dst.x_tl, dst.x_tr);

    return dst.is_valid();
}

std::vector<TrapezoidI> Fracturer::fracture_polygons_to_int(const std::vector<Polygon>& polygons,
                                                            const FractureOptions& opts) {
    std::vector<TrapezoidI> out;
    for (const auto& poly : polygons) {
        auto traps = fracture_polygon(poly, opts);
        for (const auto& td : traps) {
            TrapezoidI ti;
            if (snap_to_int(td, ti)) {
                out.push_back(ti);
            }
        }
    }
    return out;
}

} // namespace fracturing

#include "fracturing/boolean_ops.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>

namespace fracturing {

namespace {

constexpr double kEps = 1e-8;

struct Edge {
    double x0 = 0.0, y0 = 0.0; // bottom (y0 < y1)
    double x1 = 0.0, y1 = 0.0; // top
    double min_x = 0.0, max_x = 0.0;
    int src = 0; // 0 = A, 1 = B

    double x_at(double y) const {
        const double dy = y1 - y0;
        if (std::abs(dy) < 1e-15) return x0;
        return x0 + (x1 - x0) * ((y - y0) / dy);
    }
};

struct SlabTrap {
    double y_bot = 0.0;
    double y_top = 0.0;
    double xl_bot = 0.0;
    double xr_bot = 0.0;
    double xl_top = 0.0;
    double xr_top = 0.0;
};

void collect_edges(const std::vector<Polygon>& polys, int src, std::vector<Edge>& out, std::vector<double>& ys) {
    for (const auto& p : polys) {
        const size_t n = p.vertices.size();
        if (n < 3) continue;
        for (size_t i = 0; i < n; ++i) {
            const auto& a = p.vertices[i];
            const auto& b = p.vertices[(i + 1) % n];
            if (std::abs(a.y - b.y) <= kEps) {
                ys.push_back(a.y);
                continue;
            }
            Edge e;
            if (a.y < b.y) {
                e.x0 = a.x; e.y0 = a.y;
                e.x1 = b.x; e.y1 = b.y;
            } else {
                e.x0 = b.x; e.y0 = b.y;
                e.x1 = a.x; e.y1 = a.y;
            }
            e.min_x = std::min(e.x0, e.x1);
            e.max_x = std::max(e.x0, e.x1);
            e.src = src;
            out.push_back(e);
            ys.push_back(e.y0);
            ys.push_back(e.y1);
        }
    }
}

bool eval_op(bool in_a, bool in_b, BoolOp op) {
    switch (op) {
        case BoolOp::Xor:       return in_a != in_b;
        case BoolOp::AMinusB:   return in_a && !in_b;
        case BoolOp::BMinusA:   return !in_a && in_b;
        case BoolOp::Union:     return in_a || in_b;
        case BoolOp::Intersect: return in_a && in_b;
    }
    return false;
}

bool can_merge_vertical(const SlabTrap& bot, const SlabTrap& top) {
    if (std::abs(bot.y_top - top.y_bot) > 1e-6) return false;
    if (std::abs(bot.xl_top - top.xl_bot) > 1e-6) return false;
    if (std::abs(bot.xr_top - top.xr_bot) > 1e-6) return false;
    const double h1 = bot.y_top - bot.y_bot;
    const double h2 = top.y_top - top.y_bot;
    if (h1 <= kEps || h2 <= kEps) return false;
    const double sl1 = (bot.xl_top - bot.xl_bot) / h1;
    const double sl2 = (top.xl_top - top.xl_bot) / h2;
    const double sr1 = (bot.xr_top - bot.xr_bot) / h1;
    const double sr2 = (top.xr_top - top.xr_bot) / h2;
    return (std::abs(sl1 - sl2) <= 1e-6) && (std::abs(sr1 - sr2) <= 1e-6);
}

} // namespace

BooleanResult BooleanEngine::compute(const std::vector<Polygon>& a,
                                     const std::vector<Polygon>& b,
                                     BoolOp op,
                                     int16_t out_layer,
                                     int16_t out_datatype) {
    BooleanResult res;
    std::vector<Edge> edges;
    std::vector<double> ys;
    collect_edges(a, 0, edges, ys);
    collect_edges(b, 1, edges, ys);
    if (edges.empty()) return res;

    // Sort edges by y0 so we only test Y-overlapping edge pairs for intersections
    std::sort(edges.begin(), edges.end(), [](const Edge& e1, const Edge& e2) {
        return e1.y0 < e2.y0;
    });

    // Find interior edge-edge intersection Y-coordinates
    const size_t ne = edges.size();
    for (size_t i = 0; i < ne; ++i) {
        const Edge& e1 = edges[i];
        const double dx1 = e1.x1 - e1.x0;
        const double dy1 = e1.y1 - e1.y0;
        for (size_t j = i + 1; j < ne; ++j) {
            const Edge& e2 = edges[j];
            if (e2.y0 >= e1.y1 - kEps) break; // No more Y overlap
            if (e2.max_x < e1.min_x - kEps || e2.min_x > e1.max_x + kEps) continue;
            const double dx2 = e2.x1 - e2.x0;
            const double dy2 = e2.y1 - e2.y0;
            const double denom = dx1 * dy2 - dy1 * dx2;
            if (std::abs(denom) <= 1e-12) continue;
            const double rx = e2.x0 - e1.x0;
            const double ry = e2.y0 - e1.y0;
            const double t = (rx * dy2 - ry * dx2) / denom;
            const double u = (rx * dy1 - ry * dx1) / denom;
            if (t > 1e-7 && t < 1.0 - 1e-7 && u > 1e-7 && u < 1.0 - 1e-7) {
                ys.push_back(e1.y0 + t * dy1);
            }
        }
    }

    // Deduplicate critical Y levels
    std::sort(ys.begin(), ys.end());
    std::vector<double> uniq_y;
    uniq_y.reserve(ys.size());
    for (double y : ys) {
        if (uniq_y.empty() || (y - uniq_y.back()) > 1e-7) {
            uniq_y.push_back(y);
        }
    }
    if (uniq_y.size() < 2) return res;

    struct Crossing {
        double x_mid;
        double x_bot;
        double x_top;
        int src;
    };

    std::vector<SlabTrap> raw_traps;
    std::vector<Crossing> crossings;

    for (size_t s = 0; s + 1 < uniq_y.size(); ++s) {
        const double yb = uniq_y[s];
        const double yt = uniq_y[s + 1];
        if (yt - yb <= 1e-7) continue;
        const double ym = 0.5 * (yb + yt);

        crossings.clear();
        for (const auto& e : edges) {
            if (e.y0 > ym) break;
            if (e.y1 <= ym) continue;
            crossings.push_back({e.x_at(ym), e.x_at(yb), e.x_at(yt), e.src});
        }
        if (crossings.size() < 2) continue;

        std::sort(crossings.begin(), crossings.end(), [](const Crossing& c1, const Crossing& c2) {
            if (std::abs(c1.x_mid - c2.x_mid) > 1e-9) return c1.x_mid < c2.x_mid;
            if (std::abs(c1.x_bot - c2.x_bot) > 1e-9) return c1.x_bot < c2.x_bot;
            return c1.x_top < c2.x_top;
        });

        bool in_a = false;
        bool in_b = false;
        bool open_seg = false;
        double seg_xl_b = 0.0, seg_xl_t = 0.0;

        for (size_t k = 0; k < crossings.size(); ++k) {
            const auto& c = crossings[k];
            if (c.src == 0) in_a = !in_a;
            else in_b = !in_b;

            // If next crossing has the exact same x_mid, process all coincident crossings before checking state
            if (k + 1 < crossings.size() &&
                std::abs(crossings[k + 1].x_mid - c.x_mid) <= 1e-9 &&
                std::abs(crossings[k + 1].x_bot - c.x_bot) <= 1e-9 &&
                std::abs(crossings[k + 1].x_top - c.x_top) <= 1e-9) {
                continue;
            }

            const bool inside = eval_op(in_a, in_b, op);
            if (!open_seg && inside) {
                open_seg = true;
                seg_xl_b = c.x_bot;
                seg_xl_t = c.x_top;
            } else if (open_seg && !inside) {
                open_seg = false;
                const double wb = c.x_bot - seg_xl_b;
                const double wt = c.x_top - seg_xl_t;
                if (wb > 1e-7 || wt > 1e-7) {
                    raw_traps.push_back({yb, yt, seg_xl_b, c.x_bot, seg_xl_t, c.x_top});
                }
            }
        }
    }

    // Merge vertically adjacent trapezoids with identical slopes to keep output clean and compact
    std::vector<SlabTrap> merged;
    merged.reserve(raw_traps.size());
    for (const auto& t : raw_traps) {
        bool did_merge = false;
        for (size_t i = merged.size(); i > 0; --i) {
            auto& prev = merged[i - 1];
            if (prev.y_top < t.y_bot - 1e-5) break;
            if (can_merge_vertical(prev, t)) {
                prev.y_top = t.y_top;
                prev.xl_top = t.xl_top;
                prev.xr_top = t.xr_top;
                did_merge = true;
                break;
            }
        }
        if (!did_merge) merged.push_back(t);
    }

    res.polygons.reserve(merged.size());
    for (const auto& t : merged) {
        Polygon poly;
        poly.layer = out_layer;
        poly.datatype = out_datatype;
        // Build CCW polygon, collapsing degenerate zero-width top/bottom edge into a triangle
        poly.vertices.push_back({t.xl_bot, t.y_bot});
        if (std::abs(t.xr_bot - t.xl_bot) > 1e-7) {
            poly.vertices.push_back({t.xr_bot, t.y_bot});
        }
        poly.vertices.push_back({t.xr_top, t.y_top});
        if (std::abs(t.xr_top - t.xl_top) > 1e-7) {
            poly.vertices.push_back({t.xl_top, t.y_top});
        }
        if (poly.vertices.size() >= 3) {
            const double area = poly.area();
            if (area > 1e-10) {
                res.total_area_um2 += area;
                res.polygons.push_back(std::move(poly));
            }
        }
    }

    return res;
}

std::vector<Polygon> BooleanEngine::bias_polygons(const std::vector<Polygon>& src, double bias_um) {
    if (std::abs(bias_um) <= 1e-9) return src;
    std::vector<Polygon> result;
    result.reserve(src.size());
    for (const auto& orig : src) {
        if (orig.vertices.size() < 3) continue;
        std::vector<Point2D> clean;
        clean.reserve(orig.vertices.size());
        for (const auto& v : orig.vertices) {
            if (clean.empty() || std::hypot(v.x - clean.back().x, v.y - clean.back().y) > 1e-9) {
                clean.push_back(v);
            }
        }
        if (clean.size() >= 2 && std::hypot(clean.front().x - clean.back().x, clean.front().y - clean.back().y) < 1e-9) {
            clean.pop_back();
        }
        if (clean.size() < 3) continue;

        double sarea = 0.0;
        for (size_t i = 0; i < clean.size(); ++i) {
            const auto& a = clean[i];
            const auto& b = clean[(i + 1) % clean.size()];
            sarea += (a.x * b.y - b.x * a.y);
        }
        if (sarea < 0.0) std::reverse(clean.begin(), clean.end());

        struct OffEdge { Point2D p; Point2D dir; };
        std::vector<OffEdge> edges;
        edges.reserve(clean.size());
        for (size_t i = 0; i < clean.size(); ++i) {
            const auto& a = clean[i];
            const auto& b = clean[(i + 1) % clean.size()];
            double dx = b.x - a.x, dy = b.y - a.y;
            double len = std::hypot(dx, dy);
            if (len < 1e-9) continue;
            double ux = dx / len, uy = dy / len;
            edges.push_back({{a.x + uy * bias_um, a.y - ux * bias_um}, {ux, uy}});
        }
        if (edges.size() < 3) continue;

        std::vector<Point2D> out;
        out.reserve(edges.size());
        const size_t m = edges.size();
        for (size_t i = 0; i < m; ++i) {
            const auto& e1 = edges[(i + m - 1) % m];
            const auto& e2 = edges[i];
            double denom = e1.dir.x * e2.dir.y - e1.dir.y * e2.dir.x;
            if (std::abs(denom) < 1e-9) {
                out.push_back(e2.p);
            } else {
                double rx = e2.p.x - e1.p.x, ry = e2.p.y - e1.p.y;
                double t = (rx * e2.dir.y - ry * e2.dir.x) / denom;
                out.push_back({e1.p.x + t * e1.dir.x, e1.p.y + t * e1.dir.y});
            }
        }
        double new_sarea = 0.0;
        for (size_t i = 0; i < out.size(); ++i) {
            const auto& a = out[i];
            const auto& b = out[(i + 1) % out.size()];
            new_sarea += (a.x * b.y - b.x * a.y);
        }
        if (new_sarea <= 1e-8) continue;

        Polygon p;
        p.layer = orig.layer;
        p.datatype = orig.datatype;
        p.vertices = std::move(out);
        result.push_back(std::move(p));
    }
    return result;
}

} // namespace fracturing

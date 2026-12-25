#include "fracturing/gds_flattener.hpp"

#include <cmath>
#include <stdexcept>

namespace fracturing {

namespace {

constexpr double kPi = 3.14159265358979323846;

// 2D affine matrix:
// [ a  b  tx ] [ x ]
// [ c  d  ty ] [ y ]
// [ 0  0   1 ] [ 1 ]
struct Affine2D {
    double a = 1.0, b = 0.0, tx = 0.0;
    double c = 0.0, d = 1.0, ty = 0.0;

    static Affine2D identity() { return Affine2D{}; }

    static Affine2D from_gds(const GdsTransform& t, double ox, double oy) {
        // GDS order: reflect_x -> scale(mag) -> rotate(angle) -> translate(ox, oy)
        double rad = t.angle_deg * (kPi / 180.0);
        double cs = std::cos(rad);
        double sn = std::sin(rad);
        double m = t.magnification;
        double sy = t.reflect_x ? -m : m;

        Affine2D mat;
        mat.a = cs * m;
        mat.b = -sn * sy;
        mat.tx = ox;
        mat.c = sn * m;
        mat.d = cs * sy;
        mat.ty = oy;
        return mat;
    }

    Affine2D compose(const Affine2D& child) const {
        Affine2D r;
        r.a  = a * child.a  + b * child.c;
        r.b  = a * child.b  + b * child.d;
        r.tx = a * child.tx + b * child.ty + tx;
        r.c  = c * child.a  + d * child.c;
        r.d  = c * child.b  + d * child.d;
        r.ty = c * child.tx + d * child.ty + ty;
        return r;
    }

    Point2D apply(double x, double y) const {
        return Point2D{a * x + b * y + tx, c * x + d * y + ty};
    }
};

bool matches_filters(const std::vector<LayerFilter>& filters, int16_t layer, int16_t dt) {
    if (filters.empty()) return true;
    for (const auto& f : filters) {
        if (f.matches(layer, dt)) return true;
    }
    return false;
}

void flatten_cell(const GdsLibrary& lib,
                  const GdsStructure& cell,
                  const Affine2D& xform,
                  const FlattenOptions& opts,
                  int depth,
                  std::vector<Polygon>& out) {
    if (depth > opts.max_hierarchy_depth) {
        throw std::runtime_error("Maximum GDS hierarchy depth exceeded (possible cyclic reference)");
    }

    const double sx = opts.mirror_x ? -opts.coordinate_scale : opts.coordinate_scale;
    const double sy = opts.mirror_y ? -opts.coordinate_scale : opts.coordinate_scale;

    for (const auto& bnd : cell.boundaries) {
        if (!matches_filters(opts.layers, bnd.layer, bnd.datatype)) continue;
        if (bnd.points.size() < 3) continue;

        Polygon poly;
        poly.layer = bnd.layer;
        poly.datatype = bnd.datatype;
        poly.hierarchy_depth = depth;
        poly.vertices.reserve(bnd.points.size());
        for (const auto& p : bnd.points) {
            Point2D tp = xform.apply(static_cast<double>(p.x), static_cast<double>(p.y));
            poly.vertices.push_back(Point2D{tp.x * sx, tp.y * sy});
        }
        poly.normalize();
        if (poly.vertices.size() >= 3 && poly.area() > 1e-12) {
            out.push_back(std::move(poly));
        }
    }

    for (const auto& box : cell.boxes) {
        if (!matches_filters(opts.layers, box.layer, box.boxtype)) continue;
        if (box.points.size() < 4) continue;

        Polygon poly;
        poly.layer = box.layer;
        poly.datatype = box.boxtype;
        poly.hierarchy_depth = depth;
        poly.vertices.reserve(box.points.size());
        for (const auto& p : box.points) {
            Point2D tp = xform.apply(static_cast<double>(p.x), static_cast<double>(p.y));
            poly.vertices.push_back(Point2D{tp.x * sx, tp.y * sy});
        }
        poly.normalize();
        if (poly.vertices.size() >= 3 && poly.area() > 1e-12) {
            out.push_back(std::move(poly));
        }
    }

    for (const auto& path : cell.paths) {
        if (!matches_filters(opts.layers, path.layer, path.datatype)) continue;
        Polygon local_poly = GdsFlattener::path_to_polygon(path);
        if (local_poly.vertices.size() < 3) continue;
        local_poly.hierarchy_depth = depth;

        for (auto& v : local_poly.vertices) {
            Point2D tp = xform.apply(v.x, v.y);
            v.x = tp.x * sx;
            v.y = tp.y * sy;
        }
        local_poly.normalize();
        if (local_poly.vertices.size() >= 3 && local_poly.area() > 1e-12) {
            out.push_back(std::move(local_poly));
        }
    }

    for (const auto& sref : cell.srefs) {
        const GdsStructure* child = lib.find_structure(sref.sname);
        if (!child) {
            throw std::runtime_error("SREF references unknown structure: " + sref.sname);
        }
        Affine2D local = Affine2D::from_gds(
            sref.transform, static_cast<double>(sref.origin.x), static_cast<double>(sref.origin.y));
        flatten_cell(lib, *child, xform.compose(local), opts, depth + 1, out);
    }

    for (const auto& aref : cell.arefs) {
        const GdsStructure* child = lib.find_structure(aref.sname);
        if (!child) {
            throw std::runtime_error("AREF references unknown structure: " + aref.sname);
        }
        if (aref.cols <= 0 || aref.rows <= 0) continue;

        double col_dx = static_cast<double>(aref.col_end.x - aref.origin.x) / aref.cols;
        double col_dy = static_cast<double>(aref.col_end.y - aref.origin.y) / aref.cols;
        double row_dx = static_cast<double>(aref.row_end.x - aref.origin.x) / aref.rows;
        double row_dy = static_cast<double>(aref.row_end.y - aref.origin.y) / aref.rows;

        for (int r = 0; r < aref.rows; ++r) {
            for (int c = 0; c < aref.cols; ++c) {
                double ox = static_cast<double>(aref.origin.x) + c * col_dx + r * row_dx;
                double oy = static_cast<double>(aref.origin.y) + c * col_dy + r * row_dy;
                Affine2D local = Affine2D::from_gds(aref.transform, ox, oy);
                flatten_cell(lib, *child, xform.compose(local), opts, depth + 1, out);
            }
        }
    }
}

} // namespace

Polygon GdsFlattener::path_to_polygon(const GdsPath& path) {
    Polygon poly;
    poly.layer = path.layer;
    poly.datatype = path.datatype;

    if (path.points.size() < 2 || path.width <= 0) {
        return poly;
    }

    // Remove consecutive duplicate points in centerline
    std::vector<Point2D> spine;
    spine.reserve(path.points.size());
    for (const auto& p : path.points) {
        Point2D dp{static_cast<double>(p.x), static_cast<double>(p.y)};
        if (spine.empty() ||
            std::hypot(dp.x - spine.back().x, dp.y - spine.back().y) > 1e-9) {
            spine.push_back(dp);
        }
    }
    if (spine.size() < 2) return poly;

    const double hw = 0.5 * static_cast<double>(std::abs(path.width));
    double bgn_ext = 0.0;
    double end_ext = 0.0;
    if (path.pathtype == 1 || path.pathtype == 2) {
        bgn_ext = hw;
        end_ext = hw;
    } else if (path.pathtype == 4) {
        bgn_ext = static_cast<double>(path.bgnextn);
        end_ext = static_cast<double>(path.endextn);
    }

    const size_t n = spine.size();
    std::vector<Point2D> dirs(n - 1);
    std::vector<Point2D> normals(n - 1);
    for (size_t i = 0; i + 1 < n; ++i) {
        double dx = spine[i + 1].x - spine[i].x;
        double dy = spine[i + 1].y - spine[i].y;
        double len = std::hypot(dx, dy);
        dirs[i] = Point2D{dx / len, dy / len};
        // Left-hand normal
        normals[i] = Point2D{-dy / len, dx / len};
    }

    // Apply end extensions to first and last spine points
    spine.front().x -= dirs.front().x * bgn_ext;
    spine.front().y -= dirs.front().y * bgn_ext;
    spine.back().x += dirs.back().x * end_ext;
    spine.back().y += dirs.back().y * end_ext;

    std::vector<Point2D> left_side;
    std::vector<Point2D> right_side;
    left_side.reserve(n);
    right_side.reserve(n);

    // Start cap
    left_side.push_back(Point2D{spine[0].x + normals[0].x * hw, spine[0].y + normals[0].y * hw});
    right_side.push_back(Point2D{spine[0].x - normals[0].x * hw, spine[0].y - normals[0].y * hw});

    // Interior joints (miter with safety clamp for sharp angles)
    for (size_t i = 1; i + 1 < n; ++i) {
        const auto& n0 = normals[i - 1];
        const auto& n1 = normals[i];
        double mx = n0.x + n1.x;
        double my = n0.y + n1.y;
        double denom = mx * n0.x + my * n0.y; // = 1 + dot(n0, n1)
        if (std::abs(denom) > 0.25) {
            double scale = hw / denom;
            left_side.push_back(Point2D{spine[i].x + mx * scale, spine[i].y + my * scale});
            right_side.push_back(Point2D{spine[i].x - mx * scale, spine[i].y - my * scale});
        } else {
            // Bevel fallback for near-180-degree reversal
            left_side.push_back(Point2D{spine[i].x + n0.x * hw, spine[i].y + n0.y * hw});
            left_side.push_back(Point2D{spine[i].x + n1.x * hw, spine[i].y + n1.y * hw});
            right_side.push_back(Point2D{spine[i].x - n0.x * hw, spine[i].y - n0.y * hw});
            right_side.push_back(Point2D{spine[i].x - n1.x * hw, spine[i].y - n1.y * hw});
        }
    }

    // End cap
    left_side.push_back(Point2D{spine.back().x + normals.back().x * hw,
                                spine.back().y + normals.back().y * hw});
    right_side.push_back(Point2D{spine.back().x - normals.back().x * hw,
                                 spine.back().y - normals.back().y * hw});

    poly.vertices.reserve(left_side.size() + right_side.size());
    for (const auto& p : left_side) poly.vertices.push_back(p);
    for (auto it = right_side.rbegin(); it != right_side.rend(); ++it) {
        poly.vertices.push_back(*it);
    }
    poly.normalize();
    return poly;
}

std::vector<Polygon> GdsFlattener::flatten(const GdsLibrary& lib, const FlattenOptions& opts) {
    if (lib.structures.empty()) {
        return {};
    }

    std::string top_name = opts.top_cell;
    if (top_name.empty()) {
        auto tops = lib.top_cell_names();
        if (tops.empty()) {
            top_name = lib.structures.front().name;
        } else {
            top_name = tops.front();
        }
    }

    const GdsStructure* top = lib.find_structure(top_name);
    if (!top) {
        throw std::runtime_error("Top cell not found in GDS library: " + top_name);
    }

    std::vector<Polygon> result;
    flatten_cell(lib, *top, Affine2D::identity(), opts, 0, result);
    return result;
}

} // namespace fracturing

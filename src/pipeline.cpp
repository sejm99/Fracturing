#include "fracturing/pipeline.hpp"

#include "fracturing/gds_reader.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace fracturing {

namespace {

double signed_area_poly(const std::vector<Point2D>& pts) {
    if (pts.size() < 3) return 0.0;
    double a2 = 0.0;
    for (size_t i = 0; i < pts.size(); ++i) {
        const auto& p0 = pts[i];
        const auto& p1 = pts[(i + 1) % pts.size()];
        a2 += (p0.x * p1.y - p1.x * p0.y);
    }
    return 0.5 * a2;
}

bool apply_polygon_bias(Polygon& poly, double bias_au) {
    if (std::abs(bias_au) < 1e-12) return true;
    auto pts = poly.vertices;
    // Remove consecutive duplicate vertices
    std::vector<Point2D> clean;
    clean.reserve(pts.size());
    for (const auto& p : pts) {
        if (clean.empty() || std::hypot(p.x - clean.back().x, p.y - clean.back().y) > 1e-9) {
            clean.push_back(p);
        }
    }
    if (clean.size() >= 2 && std::hypot(clean.front().x - clean.back().x, clean.front().y - clean.back().y) <= 1e-9) {
        clean.pop_back();
    }
    if (clean.size() < 3) return false;

    double orig_sa = signed_area_poly(clean);
    if (std::abs(orig_sa) < 1e-9) return false;
    if (orig_sa < 0.0) {
        std::reverse(clean.begin(), clean.end());
    }

    const size_t n = clean.size();
    struct OffsetEdge {
        Point2D p;
        Point2D dir;
    };
    std::vector<OffsetEdge> edges;
    edges.reserve(n);
    for (size_t i = 0; i < n; ++i) {
        const auto& a = clean[i];
        const auto& b = clean[(i + 1) % n];
        double dx = b.x - a.x;
        double dy = b.y - a.y;
        double len = std::hypot(dx, dy);
        if (len < 1e-9) continue;
        double ux = dx / len;
        double uy = dy / len;
        // Outward normal for CCW polygon is (uy, -ux)
        double nx = uy;
        double ny = -ux;
        edges.push_back({{a.x + nx * bias_au, a.y + ny * bias_au}, {ux, uy}});
    }
    if (edges.size() < 3) return false;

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
            double rx = e2.p.x - e1.p.x;
            double ry = e2.p.y - e1.p.y;
            double t = (rx * e2.dir.y - ry * e2.dir.x) / denom;
            out.push_back({e1.p.x + t * e1.dir.x, e1.p.y + t * e1.dir.y});
        }
    }

    if (signed_area_poly(out) <= 1e-6) {
        return false; // Shrunk away completely
    }
    poly.vertices = std::move(out);
    return true;
}

} // namespace

ConversionReport GdsToMebesPipeline::convert(const ConversionConfig& cfg) {
    if (cfg.address_unit_um <= 0.0) {
        throw std::invalid_argument("address_unit_um must be > 0");
    }
    if (cfg.scale <= 0.0) {
        throw std::invalid_argument("scale must be > 0");
    }

    // 1. Read GDSII binary file
    GdsLibrary lib = GdsReader::read_file(cfg.input_gds_path);

    ConversionReport report;
    report.library_name = lib.name;
    report.gds_dbu_um = lib.dbu_in_meters * 1e6; // meters -> micrometers
    if (report.gds_dbu_um <= 0.0) {
        report.gds_dbu_um = 0.001; // fallback 1 nm
    }
    report.coordinate_scale = (report.gds_dbu_um / cfg.address_unit_um) * cfg.scale;

    // Resolve top cell name for reporting and pattern header
    std::string resolved_top = cfg.top_cell;
    if (resolved_top.empty()) {
        auto tops = lib.top_cell_names();
        if (!tops.empty()) {
            resolved_top = tops.front();
        } else if (!lib.structures.empty()) {
            resolved_top = lib.structures.front().name;
        }
    }
    report.top_cell = resolved_top;

    // 2. Flatten hierarchy & filter layers
    FlattenOptions flat_opts;
    flat_opts.top_cell = resolved_top;
    flat_opts.layers = cfg.layers;
    flat_opts.coordinate_scale = report.coordinate_scale;
    flat_opts.mirror_x = cfg.mirror_x;
    flat_opts.mirror_y = cfg.mirror_y;

    std::vector<Polygon> polygons = GdsFlattener::flatten(lib, flat_opts);

    // 2.5 Optional per-edge Sizing / Bias (in target AU)
    if (std::abs(cfg.bias_um) > 1e-12) {
        const double bias_au = cfg.bias_um / cfg.address_unit_um;
        std::vector<Polygon> biased;
        biased.reserve(polygons.size());
        for (auto& p : polygons) {
            if (apply_polygon_bias(p, bias_au)) {
                biased.push_back(std::move(p));
            }
        }
        polygons = std::move(biased);
    }

    // 2.6 Off-grid QA pre-check (before integer AU snapping)
    report.polygon_count = polygons.size();
    for (const auto& p : polygons) {
        report.input_area_au2 += p.area();
        for (const auto& v : p.vertices) {
            double dx = std::abs(v.x - std::round(v.x));
            double dy = std::abs(v.y - std::round(v.y));
            double err_au = std::max(dx, dy);
            if (err_au > 1e-4) {
                report.offgrid_vertex_count++;
                double err_nm = err_au * cfg.address_unit_um * 1000.0;
                if (err_nm > report.max_offgrid_nm) {
                    report.max_offgrid_nm = err_nm;
                }
            }
        }
    }

    // 3. Fracture polygons into horizontal trapezoids (integer AU)
    FractureOptions frac_opts;
    frac_opts.merge_adjacent = cfg.merge_adjacent;

    std::vector<TrapezoidI> traps = Fracturer::fracture_polygons_to_int(polygons, frac_opts);
    report.fractured_trapezoids = traps.size();

    // 4. Slice trapezoids into MEBES stripes
    StripeSliceOptions slice_opts;
    slice_opts.stripe_height = cfg.stripe_height;
    slice_opts.shift_to_origin = true;

    StripedPattern striped = StripeSlicer::slice(traps, slice_opts);
    for (const auto& s : striped.stripes) {
        for (const auto& f : s.figures) {
            report.output_area_au2 += f.area();
        }
    }

    // 5. Write MEBES Mode 4/5 binary file
    MebesWriteOptions write_opts;
    write_opts.mode = cfg.mode;
    write_opts.address_unit_um = cfg.address_unit_um;
    write_opts.pattern_name = cfg.pattern_name.empty()
                                  ? (resolved_top.empty() ? "PATTERN" : resolved_top)
                                  : cfg.pattern_name;

    report.mebes = MebesWriter::write_file(cfg.output_mebes_path, striped, write_opts);
    return report;
}

} // namespace fracturing

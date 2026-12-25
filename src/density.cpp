#include "fracturing/density.hpp"

#include <algorithm>
#include <cmath>
#include <ctime>
#include <iomanip>
#include <map>
#include <sstream>

namespace fracturing {

namespace {

std::string now_utc_str() {
    std::time_t now = std::time(nullptr);
    std::tm utc{};
#ifdef _WIN32
    gmtime_s(&utc, &now);
#else
    gmtime_r(&now, &utc);
#endif
    char buf[32]{};
    std::strftime(buf, sizeof(buf), "%Y-%m-%dT%H:%M:%SZ", &utc);
    return std::string(buf);
}

} // namespace

DensityReport DensityAnalyzer::analyze(const std::string& source_name,
                                       const std::vector<Polygon>& polygons_um,
                                       int grid_n) {
    DensityReport rep;
    rep.source_name = source_name;
    rep.grid_cols = std::max(1, std::min(128, grid_n));
    rep.grid_rows = rep.grid_cols;

    if (polygons_um.empty()) {
        return rep;
    }

    std::map<std::pair<int16_t, int16_t>, LayerDensityInfo> layer_map;
    for (const auto& p : polygons_um) {
        BBox2D b = p.bbox();
        if (!b.valid()) continue;
        rep.chip_bbox_um.expand(b);
        double a = p.area();
        rep.total_pattern_area_um2 += a;

        auto& li = layer_map[{p.layer, p.datatype}];
        li.layer = p.layer;
        li.datatype = p.datatype;
        li.name = "L" + std::to_string(p.layer) + ":" + std::to_string(p.datatype);
        li.shape_count++;
        li.pattern_area_um2 += a;
    }

    if (!rep.chip_bbox_um.valid()) {
        return rep;
    }

    rep.chip_width_um = rep.chip_bbox_um.max_x - rep.chip_bbox_um.min_x;
    rep.chip_height_um = rep.chip_bbox_um.max_y - rep.chip_bbox_um.min_y;
    rep.chip_area_um2 = rep.chip_width_um * rep.chip_height_um;
    if (rep.chip_area_um2 > 0.0) {
        rep.global_density_pct =
            std::min(100.0, (rep.total_pattern_area_um2 / rep.chip_area_um2) * 100.0);
    }

    for (auto& [k, li] : layer_map) {
        if (rep.chip_area_um2 > 0.0) {
            li.density_pct = std::min(100.0, (li.pattern_area_um2 / rep.chip_area_um2) * 100.0);
        }
        rep.layers.push_back(li);
    }

    // Local NxN grid density
    const int N = rep.grid_cols;
    const double cell_w = std::max(1e-9, rep.chip_width_um / N);
    const double cell_h = std::max(1e-9, rep.chip_height_um / N);
    const double cell_area = cell_w * cell_h;

    std::vector<double> cell_fill(static_cast<size_t>(N * N), 0.0);
    for (const auto& p : polygons_um) {
        BBox2D b = p.bbox();
        if (!b.valid()) continue;
        int c0 = std::max(0, static_cast<int>(std::floor((b.min_x - rep.chip_bbox_um.min_x) / cell_w)));
        int c1 = std::min(N - 1, static_cast<int>(std::floor((b.max_x - rep.chip_bbox_um.min_x) / cell_w)));
        int r0 = std::max(0, static_cast<int>(std::floor((b.min_y - rep.chip_bbox_um.min_y) / cell_h)));
        int r1 = std::min(N - 1, static_cast<int>(std::floor((b.max_y - rep.chip_bbox_um.min_y) / cell_h)));
        double poly_area = p.area();
        double bb_area = std::max(1e-12, (b.max_x - b.min_x) * (b.max_y - b.min_y));
        double fill_ratio = std::min(1.0, poly_area / bb_area);

        for (int r = r0; r <= r1; ++r) {
            double cy0 = rep.chip_bbox_um.min_y + r * cell_h;
            double cy1 = cy0 + cell_h;
            double oy = std::max(0.0, std::min(b.max_y, cy1) - std::max(b.min_y, cy0));
            if (oy <= 0.0) continue;
            for (int c = c0; c <= c1; ++c) {
                double cx0 = rep.chip_bbox_um.min_x + c * cell_w;
                double cx1 = cx0 + cell_w;
                double ox = std::max(0.0, std::min(b.max_x, cx1) - std::max(b.min_x, cx0));
                if (ox > 0.0) {
                    cell_fill[static_cast<size_t>(r * N + c)] += ox * oy * fill_ratio;
                }
            }
        }
    }

    rep.grid_pct.resize(static_cast<size_t>(N * N), 0.0);
    rep.local_min_pct = 100.0;
    rep.local_max_pct = 0.0;
    double sum = 0.0;

    for (int r = 0; r < N; ++r) {
        for (int c = 0; c < N; ++c) {
            size_t idx = static_cast<size_t>(r * N + c);
            double pct = std::min(100.0, (cell_fill[idx] / cell_area) * 100.0);
            rep.grid_pct[idx] = pct;
            sum += pct;
            if (pct < rep.local_min_pct) {
                rep.local_min_pct = pct;
                rep.min_tile_col = c;
                rep.min_tile_row = r;
            }
            if (pct > rep.local_max_pct) {
                rep.local_max_pct = pct;
                rep.max_tile_col = c;
                rep.max_tile_row = r;
            }
        }
    }

    const double count = static_cast<double>(N * N);
    rep.local_avg_pct = sum / count;
    double var_sum = 0.0;
    for (double pct : rep.grid_pct) {
        double d = pct - rep.local_avg_pct;
        var_sum += d * d;
    }
    rep.local_stddev_pct = std::sqrt(var_sum / count);

    return rep;
}

std::string DensityAnalyzer::format_text_report(const DensityReport& rep) {
    std::ostringstream oss;
    oss << std::fixed;
    oss << "====================================================================\n"
        << "  GDS2MEBES Studio — Chip Area & Pattern Density Report\n"
        << "====================================================================\n"
        << "Generated (UTC)  : " << now_utc_str() << "\n"
        << "Source           : " << rep.source_name << "\n"
        << "\n"
        << "[1] Chip & Global Density Summary\n"
        << "--------------------------------------------------------------------\n"
        << std::setprecision(4)
        << "Chip BBox (um)   : (" << rep.chip_bbox_um.min_x << ", " << rep.chip_bbox_um.min_y
        << ") ~ (" << rep.chip_bbox_um.max_x << ", " << rep.chip_bbox_um.max_y << ")\n"
        << "Chip Size (um)   : " << rep.chip_width_um << " x " << rep.chip_height_um << " um\n"
        << std::setprecision(2)
        << "Chip Area        : " << rep.chip_area_um2 << " um^2 ("
        << std::setprecision(6) << (rep.chip_area_um2 * 1e-6) << " mm^2)\n"
        << std::setprecision(2)
        << "Pattern Area     : " << rep.total_pattern_area_um2 << " um^2 ("
        << std::setprecision(6) << (rep.total_pattern_area_um2 * 1e-6) << " mm^2)\n"
        << std::setprecision(2)
        << "Global Density   : " << rep.global_density_pct << " %\n"
        << "\n"
        << "[2] Per-Layer Breakdown\n"
        << "--------------------------------------------------------------------\n"
        << "Layer        Shapes       Pattern Area (um^2)    Density (%)\n";

    for (const auto& l : rep.layers) {
        oss << std::left << std::setw(13) << l.name
            << std::right << std::setw(10) << l.shape_count
            << std::setw(22) << std::setprecision(2) << l.pattern_area_um2
            << std::setw(15) << std::setprecision(2) << l.density_pct << " %\n";
    }

    const int N = rep.grid_cols;
    const double cell_w = (N > 0) ? (rep.chip_width_um / N) : 0.0;
    const double cell_h = (N > 0) ? (rep.chip_height_um / N) : 0.0;

    oss << "\n"
        << "[3] Local Density Grid Summary (" << N << " x " << N << " tiles, tile="
        << std::setprecision(3) << cell_w << " x " << cell_h << " um)\n"
        << "--------------------------------------------------------------------\n"
        << std::setprecision(2)
        << "Min Local Density: " << rep.local_min_pct << " %  at Tile (col="
        << rep.min_tile_col << ", row=" << rep.min_tile_row << ")\n"
        << "Max Local Density: " << rep.local_max_pct << " %  at Tile (col="
        << rep.max_tile_col << ", row=" << rep.max_tile_row << ")\n"
        << "Avg Local Density: " << rep.local_avg_pct << " %\n"
        << "Std Deviation    : " << rep.local_stddev_pct << " %\n"
        << "\n"
        << "[4] Local Density Matrix (%) — Top Row (Y max) to Bottom Row (Y min)\n"
        << "--------------------------------------------------------------------\n";

    if (!rep.grid_pct.empty()) {
        for (int r = N - 1; r >= 0; --r) {
            oss << "R" << std::setw(2) << std::setfill('0') << r << std::setfill(' ') << " |";
            for (int c = 0; c < N; ++c) {
                oss << std::setw(6) << std::setprecision(1)
                    << rep.grid_pct[static_cast<size_t>(r * N + c)];
            }
            oss << "\n";
        }
    }

    return oss.str();
}

} // namespace fracturing

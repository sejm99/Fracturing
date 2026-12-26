#include "fracturing/boolean_ops.hpp"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <iomanip>
#include <limits>
#include <mutex>
#include <sstream>
#include <thread>
#include <vector>

#ifdef __linux__
#include <sched.h>
#endif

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

struct Crossing {
    double x_mid;
    double x_bot;
    double x_top;
    int src;
};

void collect_edges(const std::vector<Polygon>& polys, int src, std::vector<Edge>& out) {
    for (const auto& p : polys) {
        const size_t n = p.vertices.size();
        if (n < 3) continue;
        for (size_t i = 0; i < n; ++i) {
            const auto& a = p.vertices[i];
            const auto& b = p.vertices[(i + 1) % n];
            if (std::abs(a.y - b.y) <= kEps) {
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

std::vector<SlabTrap> merge_traps_vertical(const std::vector<SlabTrap>& raw_traps) {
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
    return merged;
}

BooleanResult traps_to_result(const std::vector<SlabTrap>& merged,
                              int16_t out_layer,
                              int16_t out_datatype) {
    BooleanResult res;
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

unsigned int resolve_thread_count(unsigned int requested, const HostCpuInfo& cpu) {
    const unsigned int max_c = std::max(1u, cpu.available_cores);
    if (requested == 0) {
        return std::clamp(cpu.recommended_cores, 1u, max_c);
    }
    return std::clamp(requested, 1u, max_c);
}

std::vector<double> build_y_strip_bounds(const std::vector<Edge>& edges, unsigned int threads) {
    double min_y = std::numeric_limits<double>::infinity();
    double max_y = -std::numeric_limits<double>::infinity();
    for (const auto& e : edges) {
        if (e.y0 < min_y) min_y = e.y0;
        if (e.y1 > max_y) max_y = e.y1;
    }
    if (!std::isfinite(min_y) || !std::isfinite(max_y) || (max_y - min_y) <= 1e-7) {
        return {};
    }

    size_t target_strips = 1;
    if (edges.size() >= 64 || threads > 1) {
        const size_t by_threads = static_cast<size_t>(threads) * 4;
        const size_t by_edges = edges.size() / 400;
        target_strips = std::clamp<size_t>(std::max(by_threads, by_edges), 1, 256);
        if (edges.size() < target_strips * 4) {
            target_strips = std::max<size_t>(1, edges.size() / 4);
        }
    }

    std::vector<double> bounds;
    bounds.reserve(target_strips + 1);
    bounds.push_back(min_y);

    if (target_strips > 1) {
        std::vector<double> mids;
        mids.reserve(edges.size());
        for (const auto& e : edges) {
            mids.push_back(0.5 * (e.y0 + e.y1));
        }
        std::sort(mids.begin(), mids.end());
        for (size_t k = 1; k < target_strips; ++k) {
            const size_t idx = (k * mids.size()) / target_strips;
            const double qy = mids[std::min(idx, mids.size() - 1)];
            if (qy > bounds.back() + 1e-5 && qy < max_y - 1e-5) {
                bounds.push_back(qy);
            }
        }
    }

    bounds.push_back(max_y);
    return bounds;
}

void compute_strip_traps(const std::vector<Edge>& all_edges,
                         double sy0,
                         double sy1,
                         BoolOp op,
                         bool split_xor,
                         std::vector<SlabTrap>& out_primary,
                         std::vector<SlabTrap>& out_secondary) {
    // Collect edges overlapping [sy0, sy1]. Since all_edges is sorted by y0, we can stop early!
    std::vector<Edge> strip_edges;
    bool has_a = false;
    bool has_b = false;
    for (const auto& e : all_edges) {
        if (e.y0 >= sy1 - kEps) break;
        if (e.y1 <= sy0 + kEps) continue;
        strip_edges.push_back(e);
        if (e.src == 0) has_a = true;
        else has_b = true;
    }
    if (strip_edges.empty()) return;

    // Fast skip when one operand is missing for operations that require it
    if (!split_xor) {
        if (op == BoolOp::Intersect && (!has_a || !has_b)) return;
        if (op == BoolOp::AMinusB && !has_a) return;
        if (op == BoolOp::BMinusA && !has_b) return;
    }

    std::vector<double> ys;
    ys.reserve(strip_edges.size() * 2 + 2);
    ys.push_back(sy0);
    ys.push_back(sy1);
    for (const auto& e : strip_edges) {
        if (e.y0 > sy0 + 1e-7 && e.y0 < sy1 - 1e-7) ys.push_back(e.y0);
        if (e.y1 > sy0 + 1e-7 && e.y1 < sy1 - 1e-7) ys.push_back(e.y1);
    }

    // Find interior edge-edge intersection Y-coordinates strictly inside (sy0, sy1)
    const size_t ne = strip_edges.size();
    for (size_t i = 0; i < ne; ++i) {
        const Edge& e1 = strip_edges[i];
        const double dx1 = e1.x1 - e1.x0;
        const double dy1 = e1.y1 - e1.y0;
        for (size_t j = i + 1; j < ne; ++j) {
            const Edge& e2 = strip_edges[j];
            if (e2.y0 >= e1.y1 - kEps) break;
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
                const double yi = e1.y0 + t * dy1;
                if (yi > sy0 + 1e-7 && yi < sy1 - 1e-7) {
                    ys.push_back(yi);
                }
            }
        }
    }

    std::sort(ys.begin(), ys.end());
    std::vector<double> uniq_y;
    uniq_y.reserve(ys.size());
    for (double y : ys) {
        if (uniq_y.empty() || (y - uniq_y.back()) > 1e-7) {
            uniq_y.push_back(y);
        }
    }
    if (uniq_y.size() < 2) return;

    // Active Edge Table (AET) sweep across slabs inside this Y-strip
    std::vector<size_t> active;
    active.reserve(64);
    size_t cursor = 0;

    std::vector<Crossing> crossings;
    std::vector<SlabTrap> raw_primary;
    std::vector<SlabTrap> raw_secondary;

    for (size_t s = 0; s + 1 < uniq_y.size(); ++s) {
        const double yb = uniq_y[s];
        const double yt = uniq_y[s + 1];
        if (yt - yb <= 1e-7) continue;
        const double ym = 0.5 * (yb + yt);

        while (cursor < ne && strip_edges[cursor].y0 <= ym) {
            if (strip_edges[cursor].y1 > ym) {
                active.push_back(cursor);
            }
            ++cursor;
        }

        crossings.clear();
        size_t write_idx = 0;
        for (size_t ai = 0; ai < active.size(); ++ai) {
            const size_t idx = active[ai];
            const Edge& e = strip_edges[idx];
            if (e.y1 <= ym) continue;
            active[write_idx++] = idx;
            crossings.push_back({e.x_at(ym), e.x_at(yb), e.x_at(yt), e.src});
        }
        active.resize(write_idx);

        if (crossings.size() < 2) continue;

        std::sort(crossings.begin(), crossings.end(), [](const Crossing& c1, const Crossing& c2) {
            if (std::abs(c1.x_mid - c2.x_mid) > 1e-9) return c1.x_mid < c2.x_mid;
            if (std::abs(c1.x_bot - c2.x_bot) > 1e-9) return c1.x_bot < c2.x_bot;
            return c1.x_top < c2.x_top;
        });

        bool in_a = false;
        bool in_b = false;

        if (!split_xor) {
            bool open_seg = false;
            double seg_xl_b = 0.0, seg_xl_t = 0.0;
            for (size_t k = 0; k < crossings.size(); ++k) {
                const auto& c = crossings[k];
                if (c.src == 0) in_a = !in_a;
                else in_b = !in_b;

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
                        raw_primary.push_back({yb, yt, seg_xl_b, c.x_bot, seg_xl_t, c.x_top});
                    }
                }
            }
        } else {
            bool open_a = false;
            bool open_b = false;
            double ax_b = 0.0, ax_t = 0.0;
            double bx_b = 0.0, bx_t = 0.0;
            for (size_t k = 0; k < crossings.size(); ++k) {
                const auto& c = crossings[k];
                if (c.src == 0) in_a = !in_a;
                else in_b = !in_b;

                if (k + 1 < crossings.size() &&
                    std::abs(crossings[k + 1].x_mid - c.x_mid) <= 1e-9 &&
                    std::abs(crossings[k + 1].x_bot - c.x_bot) <= 1e-9 &&
                    std::abs(crossings[k + 1].x_top - c.x_top) <= 1e-9) {
                    continue;
                }

                const bool a_only = in_a && !in_b;
                const bool b_only = !in_a && in_b;

                if (!open_a && a_only) {
                    open_a = true;
                    ax_b = c.x_bot;
                    ax_t = c.x_top;
                } else if (open_a && !a_only) {
                    open_a = false;
                    if ((c.x_bot - ax_b) > 1e-7 || (c.x_top - ax_t) > 1e-7) {
                        raw_primary.push_back({yb, yt, ax_b, c.x_bot, ax_t, c.x_top});
                    }
                }

                if (!open_b && b_only) {
                    open_b = true;
                    bx_b = c.x_bot;
                    bx_t = c.x_top;
                } else if (open_b && !b_only) {
                    open_b = false;
                    if ((c.x_bot - bx_b) > 1e-7 || (c.x_top - bx_t) > 1e-7) {
                        raw_secondary.push_back({yb, yt, bx_b, c.x_bot, bx_t, c.x_top});
                    }
                }
            }
        }
    }

    out_primary = merge_traps_vertical(raw_primary);
    if (split_xor) {
        out_secondary = merge_traps_vertical(raw_secondary);
    }
}

struct CoreSweepOutput {
    std::vector<SlabTrap> primary;
    std::vector<SlabTrap> secondary;
    bool cancelled = false;
    unsigned int threads_used = 1;
    double elapsed_ms = 0.0;
};

CoreSweepOutput run_parallel_boolean(const std::vector<Polygon>& a,
                                     const std::vector<Polygon>& b,
                                     BoolOp op,
                                     bool split_xor,
                                     const BooleanOptions& opts) {
    const auto t0 = std::chrono::steady_clock::now();
    CoreSweepOutput out;

    const HostCpuInfo cpu = BooleanEngine::detect_cpu_info();
    const unsigned int threads = resolve_thread_count(opts.num_threads, cpu);
    out.threads_used = threads;

    std::mutex cb_mtx;
    auto emit = [&](double pct, size_t done, size_t total, size_t polys,
                    const std::string& stage, const std::string& msg) {
        if (!opts.on_progress) return;
        std::lock_guard<std::mutex> lk(cb_mtx);
        opts.on_progress({pct, done, total, polys, stage, msg});
    };

    auto is_cancelled = [&]() -> bool {
        return opts.cancel_flag && opts.cancel_flag->load(std::memory_order_relaxed);
    };

    {
        std::ostringstream oss;
        oss << "입력 수집 시작: Layer A " << a.size() << "도형, Layer B " << b.size()
            << "도형 (스레드 " << threads << "/" << cpu.available_cores << " 코어)";
        emit(2.0, 0, 0, 0, "collect", oss.str());
    }

    std::vector<Edge> edges;
    edges.reserve((a.size() + b.size()) * 4);
    collect_edges(a, 0, edges);
    collect_edges(b, 1, edges);

    if (edges.empty() || is_cancelled()) {
        out.cancelled = is_cancelled();
        out.elapsed_ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
        emit(out.cancelled ? 0.0 : 100.0, 0, 0, 0, out.cancelled ? "cancelled" : "done",
             out.cancelled ? "사용자에 의해 연산이 취소되었습니다." : "입력 엣지가 없어 연산을 완료했습니다.");
        return out;
    }

    std::sort(edges.begin(), edges.end(), [](const Edge& e1, const Edge& e2) {
        return e1.y0 < e2.y0;
    });

    const auto bounds = build_y_strip_bounds(edges, threads);
    if (bounds.size() < 2) {
        out.elapsed_ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
        emit(100.0, 0, 0, 0, "done", "유효한 Y 범위가 없어 연산을 완료했습니다.");
        return out;
    }

    const size_t num_strips = bounds.size() - 1;
    const unsigned int actual_threads = static_cast<unsigned int>(std::min<size_t>(threads, num_strips));
    out.threads_used = actual_threads;

    {
        std::ostringstream oss;
        oss << "엣지 정렬(" << edges.size() << "개) 및 Y-스트립 " << num_strips
            << "개 분할 완료 → " << actual_threads << " 스레드 병렬 스캔라인 시작";
        emit(8.0, 0, num_strips, 0, "partition", oss.str());
    }

    std::vector<std::vector<SlabTrap>> strip_primary(num_strips);
    std::vector<std::vector<SlabTrap>> strip_secondary(split_xor ? num_strips : 0);

    std::atomic<size_t> next_strip{0};
    std::atomic<size_t> done_strips{0};
    std::atomic<size_t> trap_count{0};
    std::atomic<bool> any_cancelled{false};

    const size_t log_step = std::max<size_t>(1, num_strips / 10);

    auto worker = [&]() {
        while (true) {
            if (is_cancelled()) {
                any_cancelled.store(true, std::memory_order_relaxed);
                return;
            }
            const size_t si = next_strip.fetch_add(1, std::memory_order_relaxed);
            if (si >= num_strips) return;

            std::vector<SlabTrap> p_traps;
            std::vector<SlabTrap> s_traps;
            compute_strip_traps(edges, bounds[si], bounds[si + 1], op, split_xor, p_traps, s_traps);

            const size_t added = p_traps.size() + s_traps.size();
            strip_primary[si] = std::move(p_traps);
            if (split_xor) {
                strip_secondary[si] = std::move(s_traps);
            }

            const size_t d = done_strips.fetch_add(1, std::memory_order_relaxed) + 1;
            const size_t tc = trap_count.fetch_add(added, std::memory_order_relaxed) + added;
            const double pct = 8.0 + 82.0 * (static_cast<double>(d) / static_cast<double>(num_strips));

            std::string log_msg;
            if (d == num_strips || (d % log_step) == 0) {
                const double sec = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
                std::ostringstream oss;
                oss << "스트립 처리 진행: " << d << "/" << num_strips << " ("
                    << std::fixed << std::setprecision(1) << (100.0 * static_cast<double>(d) / static_cast<double>(num_strips))
                    << "%) · 중간 도형 " << tc << "개 · 경과 " << std::setprecision(2) << sec << "s";
                log_msg = oss.str();
            }
            emit(pct, d, num_strips, tc, "compute", log_msg);
        }
    };

    if (actual_threads <= 1) {
        worker();
    } else {
        std::vector<std::thread> pool;
        pool.reserve(actual_threads);
        for (unsigned int t = 0; t < actual_threads; ++t) {
            pool.emplace_back(worker);
        }
        for (auto& th : pool) th.join();
    }

    if (any_cancelled.load(std::memory_order_relaxed) || is_cancelled()) {
        out.cancelled = true;
        out.elapsed_ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
        emit(0.0, done_strips.load(), num_strips, trap_count.load(), "cancelled",
             "사용자에 의해 Boolean 연산이 중단되었습니다.");
        return out;
    }

    emit(92.0, num_strips, num_strips, trap_count.load(), "merge",
         "스트립 경계 도형 수직 병합 및 면적 집계 중...");

    std::vector<SlabTrap> flat_primary;
    size_t total_p = 0;
    for (const auto& v : strip_primary) total_p += v.size();
    flat_primary.reserve(total_p);
    for (auto& v : strip_primary) {
        for (auto& tr : v) flat_primary.push_back(tr);
    }
    out.primary = merge_traps_vertical(flat_primary);

    if (split_xor) {
        std::vector<SlabTrap> flat_secondary;
        size_t total_s = 0;
        for (const auto& v : strip_secondary) total_s += v.size();
        flat_secondary.reserve(total_s);
        for (auto& v : strip_secondary) {
            for (auto& tr : v) flat_secondary.push_back(tr);
        }
        out.secondary = merge_traps_vertical(flat_secondary);
    }

    out.elapsed_ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    {
        std::ostringstream oss;
        oss << "연산 완료: 출력 도형 " << (out.primary.size() + out.secondary.size())
            << "개 · 총 소요시간 " << std::fixed << std::setprecision(2) << (out.elapsed_ms / 1000.0)
            << "s (" << actual_threads << " 스레드)";
        emit(100.0, num_strips, num_strips, out.primary.size() + out.secondary.size(), "done", oss.str());
    }
    return out;
}

} // namespace

HostCpuInfo BooleanEngine::detect_cpu_info() {
    HostCpuInfo info;
    const unsigned int hc = std::thread::hardware_concurrency();
    info.logical_cores = hc > 0 ? hc : 1u;
    info.available_cores = info.logical_cores;

#ifdef __linux__
    cpu_set_t set;
    CPU_ZERO(&set);
    if (sched_getaffinity(0, sizeof(set), &set) == 0) {
        const int cnt = CPU_COUNT(&set);
        if (cnt > 0) {
            info.available_cores = static_cast<unsigned int>(cnt);
        }
    }
#endif

    if (info.available_cores <= 2) {
        info.recommended_cores = info.available_cores;
    } else {
        info.recommended_cores = std::min<unsigned int>(16u, info.available_cores - 1u);
    }
    return info;
}

BooleanResult BooleanEngine::compute(const std::vector<Polygon>& a,
                                     const std::vector<Polygon>& b,
                                     BoolOp op,
                                     int16_t out_layer,
                                     int16_t out_datatype,
                                     const BooleanOptions& opts) {
    auto swept = run_parallel_boolean(a, b, op, false, opts);
    BooleanResult res = swept.cancelled ? BooleanResult{} : traps_to_result(swept.primary, out_layer, out_datatype);
    res.cancelled = swept.cancelled;
    res.threads_used = swept.threads_used;
    res.elapsed_ms = swept.elapsed_ms;
    return res;
}

XorSplitResult BooleanEngine::compute_xor_split(const std::vector<Polygon>& a,
                                                const std::vector<Polygon>& b,
                                                int16_t out_layer_a,
                                                int16_t out_layer_b,
                                                int16_t out_datatype,
                                                const BooleanOptions& opts) {
    auto swept = run_parallel_boolean(a, b, BoolOp::Xor, true, opts);
    XorSplitResult out;
    out.cancelled = swept.cancelled;
    out.threads_used = swept.threads_used;
    out.elapsed_ms = swept.elapsed_ms;
    if (!swept.cancelled) {
        out.a_only = traps_to_result(swept.primary, out_layer_a, out_datatype);
        out.a_only.threads_used = swept.threads_used;
        out.a_only.elapsed_ms = swept.elapsed_ms;
        out.b_only = traps_to_result(swept.secondary, out_layer_b, out_datatype);
        out.b_only.threads_used = swept.threads_used;
        out.b_only.elapsed_ms = swept.elapsed_ms;
    }
    return out;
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

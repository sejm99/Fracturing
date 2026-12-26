#pragma once

#include "fracturing/geometry.hpp"

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace fracturing {

enum class BoolOp {
    Xor,       // (A \ B) U (B \ A)
    AMinusB,   // A \ B
    BMinusA,   // B \ A
    Union,     // A U B
    Intersect  // A n B
};

struct HostCpuInfo {
    unsigned int logical_cores = 1;
    unsigned int available_cores = 1;
    unsigned int recommended_cores = 1;
};

struct BooleanProgress {
    double percent = 0.0;
    size_t done_strips = 0;
    size_t total_strips = 0;
    size_t output_polygons = 0;
    std::string stage;
    std::string message;
};

struct BooleanOptions {
    /// Number of worker threads (0 = auto recommended_cores; clamped to [1, available_cores]).
    unsigned int num_threads = 0;
    /// Optional atomic cancellation flag checked between strips.
    const std::atomic<bool>* cancel_flag = nullptr;
    /// Optional progress/log callback (invoked thread-safely under internal mutex).
    std::function<void(const BooleanProgress&)> on_progress = nullptr;
};

struct BooleanResult {
    std::vector<Polygon> polygons;
    double total_area_um2 = 0.0;
    bool cancelled = false;
    unsigned int threads_used = 1;
    double elapsed_ms = 0.0;
};

struct XorSplitResult {
    BooleanResult a_only;
    BooleanResult b_only;
    bool cancelled = false;
    unsigned int threads_used = 1;
    double elapsed_ms = 0.0;
};

class BooleanEngine {
public:
    /// Detect host CPU count (respecting Linux sched_getaffinity / cgroup limits when available).
    static HostCpuInfo detect_cpu_info();

    /// Exact 2D scanline polygon boolean operation (orthogonal, 45-deg, and arbitrary slanted polygons)
    /// with Y-strip spatial partitioning, multi-threading, progress reporting, and cancellation.
    static BooleanResult compute(const std::vector<Polygon>& a,
                                 const std::vector<Polygon>& b,
                                 BoolOp op,
                                 int16_t out_layer = 999,
                                 int16_t out_datatype = 0,
                                 const BooleanOptions& opts = {});

    /// 1-pass XOR that computes both (A \ B) and (B \ A) simultaneously in a single scanline sweep.
    static XorSplitResult compute_xor_split(const std::vector<Polygon>& a,
                                            const std::vector<Polygon>& b,
                                            int16_t out_layer_a = 999,
                                            int16_t out_layer_b = 1000,
                                            int16_t out_datatype = 0,
                                            const BooleanOptions& opts = {});

    /// Apply uniform outward(+) / inward(-) edge bias in micrometers to polygons.
    static std::vector<Polygon> bias_polygons(const std::vector<Polygon>& src, double bias_um);
};

} // namespace fracturing

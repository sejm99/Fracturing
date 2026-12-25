#include "fracturing/stripe_slicer.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace fracturing {

namespace {

int64_t interpolate_x(int64_t x0, int64_t x1, int64_t y0, int64_t y1, int64_t y) {
    if (y == y0) return x0;
    if (y == y1) return x1;
    double t = static_cast<double>(y - y0) / static_cast<double>(y1 - y0);
    return static_cast<int64_t>(std::llround(static_cast<double>(x0) + t * static_cast<double>(x1 - x0)));
}

} // namespace

StripedPattern StripeSlicer::slice(const std::vector<TrapezoidI>& trapezoids,
                                   const StripeSliceOptions& opts) {
    if (opts.stripe_height == 0) {
        throw std::invalid_argument("stripe_height must be > 0");
    }

    StripedPattern result;
    result.stripe_height = opts.stripe_height;

    if (trapezoids.empty()) {
        return result;
    }

    for (const auto& t : trapezoids) {
        if (t.is_valid()) {
            result.global_bbox.expand(t.bbox());
        }
    }
    if (!result.global_bbox.valid()) {
        return result;
    }

    result.origin_x = opts.shift_to_origin ? result.global_bbox.min_x : 0;
    result.origin_y = opts.shift_to_origin ? result.global_bbox.min_y : 0;

    const int64_t sh = static_cast<int64_t>(opts.stripe_height);
    const int64_t total_height = result.global_bbox.max_y - result.origin_y;
    const uint32_t num_stripes =
        static_cast<uint32_t>(std::max<int64_t>(1, (total_height + sh - 1) / sh));

    result.stripes.resize(num_stripes);
    for (uint32_t i = 0; i < num_stripes; ++i) {
        result.stripes[i].stripe_index = i;
        result.stripes[i].y_origin = static_cast<int64_t>(i) * sh;
    }

    for (const auto& raw : trapezoids) {
        if (!raw.is_valid()) continue;

        TrapezoidI t = raw;
        t.x_bl -= result.origin_x;
        t.x_br -= result.origin_x;
        t.x_tl -= result.origin_x;
        t.x_tr -= result.origin_x;
        t.y_bot -= result.origin_y;
        t.y_top -= result.origin_y;

        if (t.y_top <= 0) continue;

        int64_t first_stripe = std::max<int64_t>(0, t.y_bot / sh);
        int64_t last_stripe = std::min<int64_t>(static_cast<int64_t>(num_stripes) - 1,
                                                (t.y_top - 1) / sh);

        for (int64_t s = first_stripe; s <= last_stripe; ++s) {
            int64_t s_y0 = s * sh;
            int64_t s_y1 = s_y0 + sh;

            int64_t clip_y0 = std::max(t.y_bot, s_y0);
            int64_t clip_y1 = std::min(t.y_top, s_y1);
            if (clip_y1 <= clip_y0) continue;

            TrapezoidI clipped;
            clipped.y_bot = clip_y0 - s_y0; // stripe-local Y [0, sh)
            clipped.y_top = clip_y1 - s_y0; // stripe-local Y (0, sh]
            clipped.x_bl = interpolate_x(t.x_bl, t.x_tl, t.y_bot, t.y_top, clip_y0);
            clipped.x_br = interpolate_x(t.x_br, t.x_tr, t.y_bot, t.y_top, clip_y0);
            clipped.x_tl = interpolate_x(t.x_bl, t.x_tl, t.y_bot, t.y_top, clip_y1);
            clipped.x_tr = interpolate_x(t.x_br, t.x_tr, t.y_bot, t.y_top, clip_y1);

            if (clipped.x_br < clipped.x_bl) std::swap(clipped.x_bl, clipped.x_br);
            if (clipped.x_tr < clipped.x_tl) std::swap(clipped.x_tl, clipped.x_tr);

            if (clipped.is_valid()) {
                result.stripes[static_cast<size_t>(s)].figures.push_back(clipped);
                BBox2I lb = clipped.bbox();
                result.local_bbox.expand(lb.min_x, lb.min_y + s_y0);
                result.local_bbox.expand(lb.max_x, lb.max_y + s_y0);
            }
        }
    }

    // Sort figures within each stripe in e-beam writing order (X ascending, then Y ascending)
    for (auto& stripe : result.stripes) {
        std::sort(stripe.figures.begin(), stripe.figures.end(),
                  [](const TrapezoidI& a, const TrapezoidI& b) {
                      int64_t ax = std::min(a.x_bl, a.x_tl);
                      int64_t bx = std::min(b.x_bl, b.x_tl);
                      if (ax != bx) return ax < bx;
                      if (a.y_bot != b.y_bot) return a.y_bot < b.y_bot;
                      return a.y_top < b.y_top;
                  });
    }

    return result;
}

} // namespace fracturing

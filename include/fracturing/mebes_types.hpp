#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace fracturing {

constexpr size_t kMebesSectorBytes = 2048;
constexpr size_t kMebesSectorWords = kMebesSectorBytes / 2; // 1024 16-bit words

enum class MebesMode : uint16_t {
    Mode4 = 4, // 16-bit figure coordinates (standard compact mode)
    Mode5 = 5, // 32-bit extended figure coordinates (large chip / fine AU)
};

enum class MebesFigureType : uint16_t {
    Rectangle     = 0x0001, // (x, y, width, height)
    Parallelogram = 0x0002, // (x, y, width, height, dx)
    Trapezoid     = 0x0003, // (x, y, w_bot, height, dx_left, dx_right)
    EndOfPattern  = 0xFFFE,
    EndOfStripe   = 0xFFFF,
};

struct MebesHeader {
    uint16_t header_id = 1;
    MebesMode mode = MebesMode::Mode5;
    uint32_t address_unit_pm = 1000; // Address unit in picometers (1000 pm = 1 nm = 0.001 um)
    uint32_t stripe_height = 1024;   // Stripe height in AU
    uint32_t num_stripes = 0;
    uint32_t dir_start_sector = 1;
    uint32_t dir_sector_count = 0;
    uint32_t data_start_sector = 2;
    uint32_t total_sectors = 0;
    int64_t origin_x = 0;
    int64_t origin_y = 0;
    int64_t width_au = 0;
    int64_t height_au = 0;
    uint64_t total_figures = 0;
    std::string pattern_name;
    std::string timestamp_utc;

    double address_unit_um() const { return static_cast<double>(address_unit_pm) * 1e-6; }
    double address_unit_nm() const { return static_cast<double>(address_unit_pm) * 1e-3; }
};

struct MebesStripeDirEntry {
    uint32_t stripe_index = 0;
    uint32_t start_sector = 0;
    uint16_t word_offset = 0;
    uint32_t figure_count = 0;
};

struct MebesFigureStats {
    uint64_t rectangles = 0;
    uint64_t parallelograms = 0;
    uint64_t trapezoids = 0;

    uint64_t total() const { return rectangles + parallelograms + trapezoids; }
};

} // namespace fracturing

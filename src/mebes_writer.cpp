#include "fracturing/mebes_writer.hpp"

#include <array>
#include <cmath>
#include <cstring>
#include <ctime>
#include <fstream>
#include <limits>
#include <sstream>
#include <stdexcept>

namespace fracturing {

namespace {

void write_u16_be(uint8_t* p, uint16_t v) {
    p[0] = static_cast<uint8_t>((v >> 8) & 0xFF);
    p[1] = static_cast<uint8_t>(v & 0xFF);
}

void write_u32_be(uint8_t* p, uint32_t v) {
    p[0] = static_cast<uint8_t>((v >> 24) & 0xFF);
    p[1] = static_cast<uint8_t>((v >> 16) & 0xFF);
    p[2] = static_cast<uint8_t>((v >> 8) & 0xFF);
    p[3] = static_cast<uint8_t>(v & 0xFF);
}

void write_u64_be(uint8_t* p, uint64_t v) {
    for (int i = 7; i >= 0; --i) {
        p[7 - i] = static_cast<uint8_t>((v >> (i * 8)) & 0xFF);
    }
}

void write_i64_be(uint8_t* p, int64_t v) {
    write_u64_be(p, static_cast<uint64_t>(v));
}

void push_u16(std::vector<uint16_t>& words, uint16_t v) {
    words.push_back(v);
}

void push_i16(std::vector<uint16_t>& words, int16_t v) {
    words.push_back(static_cast<uint16_t>(v));
}

void push_u32_words(std::vector<uint16_t>& words, uint32_t v) {
    words.push_back(static_cast<uint16_t>((v >> 16) & 0xFFFF));
    words.push_back(static_cast<uint16_t>(v & 0xFFFF));
}

void push_i32_words(std::vector<uint16_t>& words, int32_t v) {
    push_u32_words(words, static_cast<uint32_t>(v));
}

std::string current_utc_timestamp() {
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

void check_u16(int64_t v, const char* name) {
    if (v < 0 || v > std::numeric_limits<uint16_t>::max()) {
        throw std::overflow_error(std::string("MEBES Mode 4 overflow for unsigned 16-bit field '") +
                                  name + "' (value=" + std::to_string(v) +
                                  "). Use Mode 5 for extended 32-bit coordinates.");
    }
}

void check_i16(int64_t v, const char* name) {
    if (v < std::numeric_limits<int16_t>::min() || v > std::numeric_limits<int16_t>::max()) {
        throw std::overflow_error(std::string("MEBES Mode 4 overflow for signed 16-bit field '") +
                                  name + "' (value=" + std::to_string(v) +
                                  "). Use Mode 5 for extended 32-bit coordinates.");
    }
}

void check_u32(int64_t v, const char* name) {
    if (v < 0 || v > static_cast<int64_t>(std::numeric_limits<uint32_t>::max())) {
        throw std::overflow_error(std::string("MEBES Mode 5 overflow for unsigned 32-bit field '") +
                                  name + "' (value=" + std::to_string(v) + ").");
    }
}

void check_i32(int64_t v, const char* name) {
    if (v < std::numeric_limits<int32_t>::min() || v > std::numeric_limits<int32_t>::max()) {
        throw std::overflow_error(std::string("MEBES Mode 5 overflow for signed 32-bit field '") +
                                  name + "' (value=" + std::to_string(v) + ").");
    }
}

void encode_figure(const TrapezoidI& t,
                   MebesMode mode,
                   std::vector<uint16_t>& words,
                   MebesFigureStats& stats) {
    const int64_t x = t.x_bl;
    const int64_t y = t.y_bot;
    const int64_t w_bot = t.bottom_width();
    const int64_t h = t.height();
    const int64_t dxl = t.dx_left();
    const int64_t dxr = t.dx_right();

    if (t.is_rectangle()) {
        stats.rectangles++;
        push_u16(words, static_cast<uint16_t>(MebesFigureType::Rectangle));
        if (mode == MebesMode::Mode4) {
            check_u16(x, "x");
            check_u16(y, "y");
            check_u16(w_bot, "width");
            check_u16(h, "height");
            push_u16(words, static_cast<uint16_t>(x));
            push_u16(words, static_cast<uint16_t>(y));
            push_u16(words, static_cast<uint16_t>(w_bot));
            push_u16(words, static_cast<uint16_t>(h));
        } else {
            check_u32(x, "x");
            check_u32(y, "y");
            check_u32(w_bot, "width");
            check_u32(h, "height");
            push_u32_words(words, static_cast<uint32_t>(x));
            push_u32_words(words, static_cast<uint32_t>(y));
            push_u32_words(words, static_cast<uint32_t>(w_bot));
            push_u32_words(words, static_cast<uint32_t>(h));
        }
    } else if (t.is_parallelogram()) {
        stats.parallelograms++;
        push_u16(words, static_cast<uint16_t>(MebesFigureType::Parallelogram));
        if (mode == MebesMode::Mode4) {
            check_u16(x, "x");
            check_u16(y, "y");
            check_u16(w_bot, "width");
            check_u16(h, "height");
            check_i16(dxl, "dx");
            push_u16(words, static_cast<uint16_t>(x));
            push_u16(words, static_cast<uint16_t>(y));
            push_u16(words, static_cast<uint16_t>(w_bot));
            push_u16(words, static_cast<uint16_t>(h));
            push_i16(words, static_cast<int16_t>(dxl));
        } else {
            check_u32(x, "x");
            check_u32(y, "y");
            check_u32(w_bot, "width");
            check_u32(h, "height");
            check_i32(dxl, "dx");
            push_u32_words(words, static_cast<uint32_t>(x));
            push_u32_words(words, static_cast<uint32_t>(y));
            push_u32_words(words, static_cast<uint32_t>(w_bot));
            push_u32_words(words, static_cast<uint32_t>(h));
            push_i32_words(words, static_cast<int32_t>(dxl));
        }
    } else {
        stats.trapezoids++;
        push_u16(words, static_cast<uint16_t>(MebesFigureType::Trapezoid));
        if (mode == MebesMode::Mode4) {
            check_u16(x, "x");
            check_u16(y, "y");
            check_u16(w_bot, "w_bot");
            check_u16(h, "height");
            check_i16(dxl, "dx_left");
            check_i16(dxr, "dx_right");
            push_u16(words, static_cast<uint16_t>(x));
            push_u16(words, static_cast<uint16_t>(y));
            push_u16(words, static_cast<uint16_t>(w_bot));
            push_u16(words, static_cast<uint16_t>(h));
            push_i16(words, static_cast<int16_t>(dxl));
            push_i16(words, static_cast<int16_t>(dxr));
        } else {
            check_u32(x, "x");
            check_u32(y, "y");
            check_u32(w_bot, "w_bot");
            check_u32(h, "height");
            check_i32(dxl, "dx_left");
            check_i32(dxr, "dx_right");
            push_u32_words(words, static_cast<uint32_t>(x));
            push_u32_words(words, static_cast<uint32_t>(y));
            push_u32_words(words, static_cast<uint32_t>(w_bot));
            push_u32_words(words, static_cast<uint32_t>(h));
            push_i32_words(words, static_cast<int32_t>(dxl));
            push_i32_words(words, static_cast<int32_t>(dxr));
        }
    }
}

} // namespace

MebesWriteResult MebesWriter::write_file(const std::string& path,
                                         const StripedPattern& pattern,
                                         const MebesWriteOptions& opts) {
    // Encode into memory first so errors (e.g. Mode 4 overflow) never leave a 0-byte file on disk
    std::ostringstream mem(std::ios::binary);
    MebesWriteResult res = write_stream(mem, pattern, opts);
    const std::string bytes = mem.str();

    std::ofstream ofs(path, std::ios::binary | std::ios::trunc);
    if (!ofs) {
        throw std::runtime_error("Failed to open MEBES output file: " + path);
    }
    ofs.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    if (!ofs.good()) {
        throw std::runtime_error("I/O error while writing MEBES file: " + path);
    }
    return res;
}

MebesWriteResult MebesWriter::write_stream(std::ostream& out,
                                           const StripedPattern& pattern,
                                           const MebesWriteOptions& opts) {
    if (opts.address_unit_um <= 0.0) {
        throw std::invalid_argument("address_unit_um must be > 0");
    }

    MebesWriteResult res;
    auto& hdr = res.header;
    hdr.header_id = 1;
    hdr.mode = opts.mode;
    hdr.address_unit_pm = static_cast<uint32_t>(std::llround(opts.address_unit_um * 1e6));
    hdr.stripe_height = pattern.stripe_height;
    hdr.num_stripes = static_cast<uint32_t>(pattern.stripes.size());
    hdr.origin_x = pattern.origin_x;
    hdr.origin_y = pattern.origin_y;
    if (pattern.local_bbox.valid()) {
        hdr.width_au = pattern.local_bbox.max_x - pattern.local_bbox.min_x;
        hdr.height_au = pattern.local_bbox.max_y - pattern.local_bbox.min_y;
    }
    hdr.pattern_name = opts.pattern_name.substr(0, 32);
    hdr.timestamp_utc = current_utc_timestamp();

    // Directory layout: 16 bytes per stripe entry -> 128 entries per 2048-byte sector
    constexpr size_t kDirEntryBytes = 16;
    constexpr size_t kEntriesPerSector = kMebesSectorBytes / kDirEntryBytes; // 128
    hdr.dir_start_sector = 1;
    hdr.dir_sector_count = static_cast<uint32_t>(
        std::max<size_t>(1, (pattern.stripes.size() + kEntriesPerSector - 1) / kEntriesPerSector));
    hdr.data_start_sector = hdr.dir_start_sector + hdr.dir_sector_count;

    // 1. Encode all stripes into a contiguous 16-bit word buffer and record directory pointers
    std::vector<uint16_t> data_words;
    std::vector<MebesStripeDirEntry> dir_entries;
    dir_entries.reserve(pattern.stripes.size());

    for (const auto& stripe : pattern.stripes) {
        size_t word_pos = data_words.size();
        MebesStripeDirEntry entry;
        entry.stripe_index = stripe.stripe_index;
        entry.start_sector = hdr.data_start_sector + static_cast<uint32_t>(word_pos / kMebesSectorWords);
        entry.word_offset = static_cast<uint16_t>(word_pos % kMebesSectorWords);
        entry.figure_count = static_cast<uint32_t>(stripe.figures.size());
        dir_entries.push_back(entry);

        for (const auto& fig : stripe.figures) {
            encode_figure(fig, opts.mode, data_words, res.stats);
        }
        push_u16(data_words, static_cast<uint16_t>(MebesFigureType::EndOfStripe));
    }
    push_u16(data_words, static_cast<uint16_t>(MebesFigureType::EndOfPattern));

    hdr.total_figures = res.stats.total();

    const size_t data_sectors =
        std::max<size_t>(1, (data_words.size() + kMebesSectorWords - 1) / kMebesSectorWords);
    hdr.total_sectors = hdr.data_start_sector + static_cast<uint32_t>(data_sectors);

    // 2. Serialize Sector 0 (Pattern Header)
    std::array<uint8_t, kMebesSectorBytes> header_sector{};
    write_u16_be(header_sector.data() + 0x0000, hdr.header_id);
    write_u16_be(header_sector.data() + 0x0002, static_cast<uint16_t>(hdr.mode));
    write_u32_be(header_sector.data() + 0x0004, hdr.address_unit_pm);
    write_u32_be(header_sector.data() + 0x0008, hdr.stripe_height);
    write_u32_be(header_sector.data() + 0x000C, hdr.num_stripes);
    write_u32_be(header_sector.data() + 0x0010, hdr.dir_start_sector);
    write_u32_be(header_sector.data() + 0x0014, hdr.dir_sector_count);
    write_u32_be(header_sector.data() + 0x0018, hdr.data_start_sector);
    write_u32_be(header_sector.data() + 0x001C, hdr.total_sectors);
    write_i64_be(header_sector.data() + 0x0020, hdr.origin_x);
    write_i64_be(header_sector.data() + 0x0028, hdr.origin_y);
    write_i64_be(header_sector.data() + 0x0030, hdr.width_au);
    write_i64_be(header_sector.data() + 0x0038, hdr.height_au);
    write_u64_be(header_sector.data() + 0x0040, hdr.total_figures);

    std::memcpy(header_sector.data() + 0x0048, hdr.pattern_name.data(),
                std::min<size_t>(hdr.pattern_name.size(), 32));
    std::memcpy(header_sector.data() + 0x0068, hdr.timestamp_utc.data(),
                std::min<size_t>(hdr.timestamp_utc.size(), 32));
    std::memcpy(header_sector.data() + 0x0088, "MEBES   ", 8);

    out.write(reinterpret_cast<const char*>(header_sector.data()), kMebesSectorBytes);

    // 3. Serialize Stripe Directory Sectors
    std::vector<uint8_t> dir_buf(hdr.dir_sector_count * kMebesSectorBytes, 0);
    for (size_t i = 0; i < dir_entries.size(); ++i) {
        uint8_t* p = dir_buf.data() + i * kDirEntryBytes;
        write_u32_be(p + 0, dir_entries[i].stripe_index);
        write_u32_be(p + 4, dir_entries[i].start_sector);
        write_u16_be(p + 8, dir_entries[i].word_offset);
        write_u16_be(p + 10, 0); // reserved
        write_u32_be(p + 12, dir_entries[i].figure_count);
    }
    out.write(reinterpret_cast<const char*>(dir_buf.data()),
              static_cast<std::streamsize>(dir_buf.size()));

    // 4. Serialize Pattern Data Sectors (2048-byte padded)
    std::vector<uint8_t> data_buf(data_sectors * kMebesSectorBytes, 0);
    for (size_t i = 0; i < data_words.size(); ++i) {
        write_u16_be(data_buf.data() + i * 2, data_words[i]);
    }
    out.write(reinterpret_cast<const char*>(data_buf.data()),
              static_cast<std::streamsize>(data_buf.size()));

    if (!out.good()) {
        throw std::runtime_error("I/O error while writing MEBES stream");
    }

    return res;
}

} // namespace fracturing

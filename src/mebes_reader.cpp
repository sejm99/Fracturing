#include "fracturing/mebes_reader.hpp"

#include <cstring>
#include <fstream>
#include <stdexcept>

namespace fracturing {

namespace {

uint16_t read_u16_be(const uint8_t* p) {
    return static_cast<uint16_t>((static_cast<uint16_t>(p[0]) << 8) | p[1]);
}

uint32_t read_u32_be(const uint8_t* p) {
    return (static_cast<uint32_t>(p[0]) << 24) |
           (static_cast<uint32_t>(p[1]) << 16) |
           (static_cast<uint32_t>(p[2]) << 8) |
           static_cast<uint32_t>(p[3]);
}

uint64_t read_u64_be(const uint8_t* p) {
    uint64_t v = 0;
    for (int i = 0; i < 8; ++i) {
        v = (v << 8) | p[i];
    }
    return v;
}

int64_t read_i64_be(const uint8_t* p) {
    return static_cast<int64_t>(read_u64_be(p));
}

std::string read_fixed_ascii(const uint8_t* p, size_t max_len) {
    size_t len = 0;
    while (len < max_len && p[len] != '\0') ++len;
    return std::string(reinterpret_cast<const char*>(p), len);
}

struct WordCursor {
    const std::vector<uint8_t>& buf;
    size_t word_index = 0;

    uint16_t next_u16() {
        size_t byte_pos = word_index * 2;
        if (byte_pos + 2 > buf.size()) {
            throw std::runtime_error("Unexpected EOF while decoding MEBES data words");
        }
        uint16_t v = read_u16_be(buf.data() + byte_pos);
        ++word_index;
        return v;
    }

    int16_t next_i16() { return static_cast<int16_t>(next_u16()); }

    uint32_t next_u32() {
        uint32_t hi = next_u16();
        uint32_t lo = next_u16();
        return (hi << 16) | lo;
    }

    int32_t next_i32() { return static_cast<int32_t>(next_u32()); }
};

} // namespace

MebesDocument MebesReader::read_file(const std::string& path) {
    std::ifstream ifs(path, std::ios::binary);
    if (!ifs) {
        throw std::runtime_error("Failed to open MEBES file: " + path);
    }
    return read_stream(ifs);
}

MebesDocument MebesReader::read_stream(std::istream& in) {
    std::vector<uint8_t> buf((std::istreambuf_iterator<char>(in)),
                             std::istreambuf_iterator<char>());
    if (buf.size() < kMebesSectorBytes) {
        throw std::runtime_error("MEBES file is smaller than one 2048-byte sector");
    }
    if (buf.size() % kMebesSectorBytes != 0) {
        throw std::runtime_error("MEBES file size is not a multiple of 2048 bytes");
    }

    if (std::memcmp(buf.data() + 0x0088, "MEBES   ", 8) != 0) {
        throw std::runtime_error("Invalid MEBES header magic signature");
    }

    MebesDocument doc;
    auto& hdr = doc.header;
    hdr.header_id = read_u16_be(buf.data() + 0x0000);
    uint16_t mode_val = read_u16_be(buf.data() + 0x0002);
    if (mode_val != 4 && mode_val != 5) {
        throw std::runtime_error("Unsupported MEBES mode: " + std::to_string(mode_val));
    }
    hdr.mode = static_cast<MebesMode>(mode_val);
    hdr.address_unit_pm = read_u32_be(buf.data() + 0x0004);
    hdr.stripe_height = read_u32_be(buf.data() + 0x0008);
    hdr.num_stripes = read_u32_be(buf.data() + 0x000C);
    hdr.dir_start_sector = read_u32_be(buf.data() + 0x0010);
    hdr.dir_sector_count = read_u32_be(buf.data() + 0x0014);
    hdr.data_start_sector = read_u32_be(buf.data() + 0x0018);
    hdr.total_sectors = read_u32_be(buf.data() + 0x001C);
    hdr.origin_x = read_i64_be(buf.data() + 0x0020);
    hdr.origin_y = read_i64_be(buf.data() + 0x0028);
    hdr.width_au = read_i64_be(buf.data() + 0x0030);
    hdr.height_au = read_i64_be(buf.data() + 0x0038);
    hdr.total_figures = read_u64_be(buf.data() + 0x0040);
    hdr.pattern_name = read_fixed_ascii(buf.data() + 0x0048, 32);
    hdr.timestamp_utc = read_fixed_ascii(buf.data() + 0x0068, 32);

    if (static_cast<size_t>(hdr.total_sectors) * kMebesSectorBytes != buf.size()) {
        throw std::runtime_error("MEBES total_sectors header mismatch with file size");
    }

    // Read Stripe Directory
    constexpr size_t kDirEntryBytes = 16;
    size_t dir_byte_offset = static_cast<size_t>(hdr.dir_start_sector) * kMebesSectorBytes;
    doc.directory.reserve(hdr.num_stripes);
    for (uint32_t i = 0; i < hdr.num_stripes; ++i) {
        size_t pos = dir_byte_offset + static_cast<size_t>(i) * kDirEntryBytes;
        if (pos + kDirEntryBytes > buf.size()) {
            throw std::runtime_error("Stripe directory truncated");
        }
        MebesStripeDirEntry e;
        e.stripe_index = read_u32_be(buf.data() + pos + 0);
        e.start_sector = read_u32_be(buf.data() + pos + 4);
        e.word_offset = read_u16_be(buf.data() + pos + 8);
        e.figure_count = read_u32_be(buf.data() + pos + 12);
        doc.directory.push_back(e);
    }

    // Decode each stripe using its directory pointer
    doc.stripes.reserve(hdr.num_stripes);
    for (const auto& entry : doc.directory) {
        Stripe stripe;
        stripe.stripe_index = entry.stripe_index;
        stripe.y_origin = static_cast<int64_t>(entry.stripe_index) * hdr.stripe_height;
        stripe.figures.reserve(entry.figure_count);

        WordCursor cur{buf, static_cast<size_t>(entry.start_sector) * kMebesSectorWords +
                                entry.word_offset};

        while (true) {
            uint16_t opcode = cur.next_u16();
            if (opcode == static_cast<uint16_t>(MebesFigureType::EndOfStripe)) {
                break;
            }
            if (opcode == static_cast<uint16_t>(MebesFigureType::EndOfPattern)) {
                break;
            }

            TrapezoidI t;
            if (opcode == static_cast<uint16_t>(MebesFigureType::Rectangle)) {
                int64_t x, y, w, h;
                if (hdr.mode == MebesMode::Mode4) {
                    x = cur.next_u16();
                    y = cur.next_u16();
                    w = cur.next_u16();
                    h = cur.next_u16();
                } else {
                    x = cur.next_u32();
                    y = cur.next_u32();
                    w = cur.next_u32();
                    h = cur.next_u32();
                }
                t.x_bl = x;
                t.x_br = x + w;
                t.x_tl = x;
                t.x_tr = x + w;
                t.y_bot = y;
                t.y_top = y + h;
                doc.stats.rectangles++;
            } else if (opcode == static_cast<uint16_t>(MebesFigureType::Parallelogram)) {
                int64_t x, y, w, h, dx;
                if (hdr.mode == MebesMode::Mode4) {
                    x = cur.next_u16();
                    y = cur.next_u16();
                    w = cur.next_u16();
                    h = cur.next_u16();
                    dx = cur.next_i16();
                } else {
                    x = cur.next_u32();
                    y = cur.next_u32();
                    w = cur.next_u32();
                    h = cur.next_u32();
                    dx = cur.next_i32();
                }
                t.x_bl = x;
                t.x_br = x + w;
                t.x_tl = x + dx;
                t.x_tr = x + w + dx;
                t.y_bot = y;
                t.y_top = y + h;
                doc.stats.parallelograms++;
            } else if (opcode == static_cast<uint16_t>(MebesFigureType::Trapezoid)) {
                int64_t x, y, w, h, dxl, dxr;
                if (hdr.mode == MebesMode::Mode4) {
                    x = cur.next_u16();
                    y = cur.next_u16();
                    w = cur.next_u16();
                    h = cur.next_u16();
                    dxl = cur.next_i16();
                    dxr = cur.next_i16();
                } else {
                    x = cur.next_u32();
                    y = cur.next_u32();
                    w = cur.next_u32();
                    h = cur.next_u32();
                    dxl = cur.next_i32();
                    dxr = cur.next_i32();
                }
                t.x_bl = x;
                t.x_br = x + w;
                t.x_tl = x + dxl;
                t.x_tr = x + w + dxr;
                t.y_bot = y;
                t.y_top = y + h;
                doc.stats.trapezoids++;
            } else {
                throw std::runtime_error("Unknown MEBES figure opcode: " + std::to_string(opcode));
            }
            stripe.figures.push_back(t);
        }

        if (stripe.figures.size() != entry.figure_count) {
            throw std::runtime_error("Stripe figure count mismatch in stripe " +
                                     std::to_string(entry.stripe_index));
        }
        doc.stripes.push_back(std::move(stripe));
    }

    return doc;
}

} // namespace fracturing

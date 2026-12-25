#include "fracturing/gds_writer.hpp"

#include <cmath>
#include <cstdint>
#include <fstream>
#include <stdexcept>
#include <utility>

namespace fracturing {

namespace {

void write_u16(std::ostream& out, uint16_t v) {
    char b[2] = {static_cast<char>((v >> 8) & 0xFF), static_cast<char>(v & 0xFF)};
    out.write(b, 2);
}

void write_i16(std::ostream& out, int16_t v) {
    write_u16(out, static_cast<uint16_t>(v));
}

void write_i32(std::ostream& out, int32_t v) {
    uint32_t u = static_cast<uint32_t>(v);
    char b[4] = {
        static_cast<char>((u >> 24) & 0xFF),
        static_cast<char>((u >> 16) & 0xFF),
        static_cast<char>((u >> 8) & 0xFF),
        static_cast<char>(u & 0xFF)
    };
    out.write(b, 4);
}

void write_rec_hdr(std::ostream& out, uint16_t total_len, uint8_t rec_type, uint8_t data_type) {
    write_u16(out, total_len);
    char hdr[2] = {static_cast<char>(rec_type), static_cast<char>(data_type)};
    out.write(hdr, 2);
}

void write_nodata(std::ostream& out, uint8_t rec_type) {
    write_rec_hdr(out, 4, rec_type, 0x00);
}

void write_i16_rec(std::ostream& out, uint8_t rec_type, int16_t val) {
    write_rec_hdr(out, 6, rec_type, 0x02);
    write_i16(out, val);
}

void write_str_rec(std::ostream& out, uint8_t rec_type, const std::string& s) {
    std::string padded = s.empty() ? "TOP" : s;
    if (padded.size() % 2 != 0) padded.push_back('\0');
    write_rec_hdr(out, static_cast<uint16_t>(4 + padded.size()), rec_type, 0x06);
    out.write(padded.data(), static_cast<std::streamsize>(padded.size()));
}

void encode_ibm_real8(double value, uint8_t out[8]) {
    for (int i = 0; i < 8; ++i) out[i] = 0;
    if (value == 0.0) return;

    const bool neg = value < 0.0;
    double v = std::abs(value);
    int exp16 = 0;
    while (v >= 1.0) { v /= 16.0; ++exp16; }
    while (v < 1.0 / 16.0) { v *= 16.0; --exp16; }

    int biased = exp16 + 64;
    uint64_t mant = static_cast<uint64_t>(std::llround(v * static_cast<double>(1ULL << 56)));
    if (mant >= (1ULL << 56)) {
        mant >>= 4;
        ++biased;
    }

    out[0] = static_cast<uint8_t>((neg ? 0x80 : 0x00) | (biased & 0x7F));
    for (int i = 7; i >= 1; --i) {
        out[i] = static_cast<uint8_t>(mant & 0xFF);
        mant >>= 8;
    }
}

void write_timestamps(std::ostream& out, uint8_t rec_type) {
    write_rec_hdr(out, 4 + 24, rec_type, 0x02);
    for (int i = 0; i < 12; ++i) write_i16(out, 0);
}

} // namespace

void GdsWriter::write_file(const std::string& path,
                           const std::vector<Polygon>& polygons,
                           const std::string& top_cell,
                           double dbu_um) {
    std::ofstream ofs(path, std::ios::binary | std::ios::trunc);
    if (!ofs) {
        throw std::runtime_error("Cannot open GDSII output file: " + path);
    }
    write_stream(ofs, polygons, top_cell, dbu_um);
}

void GdsWriter::write_stream(std::ostream& out,
                             const std::vector<Polygon>& polygons,
                             const std::string& top_cell,
                             double dbu_um) {
    if (dbu_um <= 0.0) dbu_um = 0.001;
    const double inv_dbu = 1.0 / dbu_um;
    const std::string cell = top_cell.empty() ? "MASK_STUDIO_TOP" : top_cell;

    // HEADER (v600), BGNLIB, LIBNAME, UNITS
    write_i16_rec(out, 0x00, 600);
    write_timestamps(out, 0x01);
    write_str_rec(out, 0x02, "MASK_STUDIO");

    uint8_t units_payload[16];
    encode_ibm_real8(dbu_um, units_payload);          // user unit (um) in DBU
    encode_ibm_real8(dbu_um * 1e-6, units_payload + 8); // DBU in meters
    write_rec_hdr(out, 20, 0x03, 0x05);
    out.write(reinterpret_cast<const char*>(units_payload), 16);

    // BGNSTR, STRNAME
    write_timestamps(out, 0x05);
    write_str_rec(out, 0x06, cell);

    // BOUNDARY records
    for (const auto& poly : polygons) {
        if (poly.vertices.size() < 3) continue;
        // GDSII XY record max is 8191 vertices (65532 bytes)
        const size_t n = std::min<size_t>(poly.vertices.size(), 8190);
        write_nodata(out, 0x08); // BOUNDARY
        write_i16_rec(out, 0x0D, poly.layer);
        write_i16_rec(out, 0x0E, poly.datatype);

        const uint16_t xy_bytes = static_cast<uint16_t>((n + 1) * 8);
        write_rec_hdr(out, static_cast<uint16_t>(4 + xy_bytes), 0x10, 0x03);
        for (size_t i = 0; i < n; ++i) {
            write_i32(out, static_cast<int32_t>(std::llround(poly.vertices[i].x * inv_dbu)));
            write_i32(out, static_cast<int32_t>(std::llround(poly.vertices[i].y * inv_dbu)));
        }
        // Close ring by repeating first vertex
        write_i32(out, static_cast<int32_t>(std::llround(poly.vertices[0].x * inv_dbu)));
        write_i32(out, static_cast<int32_t>(std::llround(poly.vertices[0].y * inv_dbu)));
        write_nodata(out, 0x11); // ENDEL
    }

    // ENDSTR, ENDLIB
    write_nodata(out, 0x07);
    write_nodata(out, 0x04);
}

} // namespace fracturing

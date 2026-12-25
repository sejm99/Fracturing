#pragma once

#include <cmath>
#include <cstdint>
#include <fstream>
#include <ostream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace fracturing::test_util {

// Minimal standard GDSII binary writer for generating test fixtures
class GdsTestWriter {
public:
    explicit GdsTestWriter(std::ostream& out) : out_(out) {}

    void write_header(int16_t version = 600) { write_i16_rec(0x00, version); }

    void write_bgnlib() {
        std::vector<int16_t> timestamps(12, 0);
        write_i16_array(0x01, timestamps);
    }

    void write_libname(const std::string& name) { write_str_rec(0x02, name); }

    void write_units(double user_unit_in_dbu, double dbu_in_meters) {
        uint8_t payload[16];
        encode_ibm_real8(user_unit_in_dbu, payload);
        encode_ibm_real8(dbu_in_meters, payload + 8);
        write_raw_rec(0x03, 0x05, payload, 16);
    }

    void write_endlib() { write_nodata_rec(0x04); }

    void write_bgnstr() {
        std::vector<int16_t> timestamps(12, 0);
        write_i16_array(0x05, timestamps);
    }

    void write_strname(const std::string& name) { write_str_rec(0x06, name); }
    void write_endstr() { write_nodata_rec(0x07); }

    void write_boundary(int16_t layer, int16_t datatype,
                        const std::vector<std::pair<int32_t, int32_t>>& pts) {
        write_nodata_rec(0x08);
        write_i16_rec(0x0D, layer);
        write_i16_rec(0x0E, datatype);
        write_xy(pts);
        write_nodata_rec(0x11);
    }

    void write_path(int16_t layer, int16_t datatype, int16_t pathtype, int32_t width,
                    const std::vector<std::pair<int32_t, int32_t>>& pts) {
        write_nodata_rec(0x09);
        write_i16_rec(0x0D, layer);
        write_i16_rec(0x0E, datatype);
        write_i16_rec(0x21, pathtype);
        write_i32_rec(0x0F, width);
        write_xy(pts);
        write_nodata_rec(0x11);
    }

    void write_sref(const std::string& sname, int32_t x, int32_t y,
                    bool reflect_x = false, double mag = 1.0, double angle_deg = 0.0) {
        write_nodata_rec(0x0A);
        write_str_rec(0x12, sname);
        if (reflect_x || mag != 1.0 || angle_deg != 0.0) {
            uint16_t bits = reflect_x ? 0x8000u : 0x0000u;
            write_u16_bitarray(0x1A, bits);
            if (mag != 1.0) write_real8_rec(0x1B, mag);
            if (angle_deg != 0.0) write_real8_rec(0x1C, angle_deg);
        }
        write_xy({{x, y}});
        write_nodata_rec(0x11);
    }

    void write_aref(const std::string& sname, int16_t cols, int16_t rows,
                    std::pair<int32_t, int32_t> origin,
                    std::pair<int32_t, int32_t> col_end,
                    std::pair<int32_t, int32_t> row_end) {
        write_nodata_rec(0x0B);
        write_str_rec(0x12, sname);
        write_i16_array(0x13, {cols, rows});
        write_xy({origin, col_end, row_end});
        write_nodata_rec(0x11);
    }

    static void encode_ibm_real8(double value, uint8_t out[8]) {
        for (int i = 0; i < 8; ++i) out[i] = 0;
        if (value == 0.0) return;

        bool neg = value < 0.0;
        double v = std::abs(value);

        int exp16 = 0;
        while (v >= 1.0) {
            v /= 16.0;
            ++exp16;
        }
        while (v < 1.0 / 16.0) {
            v *= 16.0;
            --exp16;
        }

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

private:
    std::ostream& out_;

    void write_raw_rec(uint8_t rec_type, uint8_t data_type, const uint8_t* data, size_t len) {
        uint16_t total = static_cast<uint16_t>(4 + len);
        uint8_t hdr[4] = {
            static_cast<uint8_t>((total >> 8) & 0xFF),
            static_cast<uint8_t>(total & 0xFF),
            rec_type,
            data_type,
        };
        out_.write(reinterpret_cast<const char*>(hdr), 4);
        if (len > 0) {
            out_.write(reinterpret_cast<const char*>(data), static_cast<std::streamsize>(len));
        }
    }

    void write_nodata_rec(uint8_t rec_type) { write_raw_rec(rec_type, 0x00, nullptr, 0); }

    void write_u16_bitarray(uint8_t rec_type, uint16_t bits) {
        uint8_t buf[2] = {static_cast<uint8_t>((bits >> 8) & 0xFF),
                          static_cast<uint8_t>(bits & 0xFF)};
        write_raw_rec(rec_type, 0x01, buf, 2);
    }

    void write_i16_rec(uint8_t rec_type, int16_t val) {
        uint16_t u = static_cast<uint16_t>(val);
        uint8_t buf[2] = {static_cast<uint8_t>((u >> 8) & 0xFF), static_cast<uint8_t>(u & 0xFF)};
        write_raw_rec(rec_type, 0x02, buf, 2);
    }

    void write_i16_array(uint8_t rec_type, const std::vector<int16_t>& vals) {
        std::vector<uint8_t> buf(vals.size() * 2);
        for (size_t i = 0; i < vals.size(); ++i) {
            uint16_t u = static_cast<uint16_t>(vals[i]);
            buf[i * 2] = static_cast<uint8_t>((u >> 8) & 0xFF);
            buf[i * 2 + 1] = static_cast<uint8_t>(u & 0xFF);
        }
        write_raw_rec(rec_type, 0x02, buf.data(), buf.size());
    }

    void write_i32_rec(uint8_t rec_type, int32_t val) {
        uint32_t u = static_cast<uint32_t>(val);
        uint8_t buf[4] = {
            static_cast<uint8_t>((u >> 24) & 0xFF),
            static_cast<uint8_t>((u >> 16) & 0xFF),
            static_cast<uint8_t>((u >> 8) & 0xFF),
            static_cast<uint8_t>(u & 0xFF),
        };
        write_raw_rec(rec_type, 0x03, buf, 4);
    }

    void write_real8_rec(uint8_t rec_type, double val) {
        uint8_t buf[8];
        encode_ibm_real8(val, buf);
        write_raw_rec(rec_type, 0x05, buf, 8);
    }

    void write_str_rec(uint8_t rec_type, const std::string& s) {
        std::vector<uint8_t> buf(s.begin(), s.end());
        if (buf.size() % 2 != 0) buf.push_back('\0');
        write_raw_rec(rec_type, 0x06, buf.data(), buf.size());
    }

    void write_xy(const std::vector<std::pair<int32_t, int32_t>>& pts) {
        std::vector<uint8_t> buf(pts.size() * 8);
        for (size_t i = 0; i < pts.size(); ++i) {
            uint32_t ux = static_cast<uint32_t>(pts[i].first);
            uint32_t uy = static_cast<uint32_t>(pts[i].second);
            buf[i * 8 + 0] = static_cast<uint8_t>((ux >> 24) & 0xFF);
            buf[i * 8 + 1] = static_cast<uint8_t>((ux >> 16) & 0xFF);
            buf[i * 8 + 2] = static_cast<uint8_t>((ux >> 8) & 0xFF);
            buf[i * 8 + 3] = static_cast<uint8_t>(ux & 0xFF);
            buf[i * 8 + 4] = static_cast<uint8_t>((uy >> 24) & 0xFF);
            buf[i * 8 + 5] = static_cast<uint8_t>((uy >> 16) & 0xFF);
            buf[i * 8 + 6] = static_cast<uint8_t>((uy >> 8) & 0xFF);
            buf[i * 8 + 7] = static_cast<uint8_t>(uy & 0xFF);
        }
        write_raw_rec(0x10, 0x03, buf.data(), buf.size());
    }
};

} // namespace fracturing::test_util

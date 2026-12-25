#include "fracturing/oasis_io.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <fstream>
#include <stdexcept>
#include <unordered_map>

namespace fracturing {

namespace {

constexpr const char kOasisMagic[13] = {
    '%', 'S', 'E', 'M', 'I', '-', 'O', 'A', 'S', 'I', 'S', '\r', '\n'
};

// OASIS Record IDs (SEMI P39)
constexpr uint8_t kRecPad          = 0;
constexpr uint8_t kRecStart        = 1;
constexpr uint8_t kRecEnd          = 2;
constexpr uint8_t kRecCellNameImp  = 3;
constexpr uint8_t kRecCellNameExp  = 4;
constexpr uint8_t kRecTextStrImp   = 5;
constexpr uint8_t kRecTextStrExp   = 6;
constexpr uint8_t kRecPropNameImp  = 7;
constexpr uint8_t kRecPropNameExp  = 8;
constexpr uint8_t kRecPropStrImp   = 9;
constexpr uint8_t kRecPropStrExp   = 10;
constexpr uint8_t kRecLayerName    = 11;
constexpr uint8_t kRecLayerNameTxt = 12;
constexpr uint8_t kRecCellRefNum   = 13;
constexpr uint8_t kRecCellName     = 14;
constexpr uint8_t kRecXYAbsolute   = 15;
constexpr uint8_t kRecXYRelative   = 16;
constexpr uint8_t kRecPlacement    = 17;
constexpr uint8_t kRecPlacementT   = 18;
constexpr uint8_t kRecText         = 19;
constexpr uint8_t kRecRectangle    = 20;
constexpr uint8_t kRecPolygon      = 21;
constexpr uint8_t kRecPath         = 22;
constexpr uint8_t kRecTrapezoidAB  = 23;
constexpr uint8_t kRecTrapezoidA   = 24;
constexpr uint8_t kRecTrapezoidB   = 25;
constexpr uint8_t kRecCTrapezoid   = 26;
constexpr uint8_t kRecCircle       = 27;
constexpr uint8_t kRecProperty     = 28;
constexpr uint8_t kRecPropertyRep  = 29;
constexpr uint8_t kRecXNameImp     = 30;
constexpr uint8_t kRecXNameExp     = 31;
constexpr uint8_t kRecXElement     = 32;
constexpr uint8_t kRecXGeometry    = 33;
constexpr uint8_t kRecCBlock       = 34;

// ---------------- Binary Writers ----------------
void write_u8(std::ostream& out, uint8_t v) {
    out.put(static_cast<char>(v));
}

void write_uint(std::ostream& out, uint64_t v) {
    do {
        uint8_t byte = static_cast<uint8_t>(v & 0x7Fu);
        v >>= 7;
        if (v != 0) byte |= 0x80u;
        write_u8(out, byte);
    } while (v != 0);
}

void write_sint(std::ostream& out, int64_t v) {
    uint64_t encoded = (v < 0) ? ((static_cast<uint64_t>(-(v + 1)) << 1) | 1ULL)
                               : (static_cast<uint64_t>(v) << 1);
    write_uint(out, encoded);
}

void write_string(std::ostream& out, const std::string& s) {
    write_uint(out, s.size());
    if (!s.empty()) {
        out.write(s.data(), static_cast<std::streamsize>(s.size()));
    }
}

void write_real_ieee64(std::ostream& out, double val) {
    write_u8(out, 7); // OASIS real type 7 = IEEE 754 64-bit little-endian float
    uint64_t bits = 0;
    std::memcpy(&bits, &val, 8);
    for (int i = 0; i < 8; ++i) {
        write_u8(out, static_cast<uint8_t>((bits >> (i * 8)) & 0xFF));
    }
}

void write_gdelta(std::ostream& out, int64_t dx, int64_t dy) {
    // 2-delta general form: bit 0 = 1, dx as s-int with low bit 1
    // Per SEMI P39: 2-delta = (|dx| << 2) | (dx < 0 ? 2 : 0) | 1, followed by s-int(dy)
    uint64_t abs_x = (dx < 0) ? static_cast<uint64_t>(-dx) : static_cast<uint64_t>(dx);
    uint64_t first = (abs_x << 2) | (dx < 0 ? 2ULL : 0ULL) | 1ULL;
    write_uint(out, first);
    write_sint(out, dy);
}

// ---------------- Binary Readers ----------------
class OasisStreamReader {
public:
    explicit OasisStreamReader(std::istream& in) : in_(in) {}

    bool eof() { return in_.peek() == std::char_traits<char>::eof(); }

    uint8_t read_u8() {
        int c = in_.get();
        if (c == std::char_traits<char>::eof()) {
            throw std::runtime_error("Unexpected EOF while reading OASIS stream");
        }
        return static_cast<uint8_t>(c);
    }

    uint64_t read_uint() {
        uint64_t result = 0;
        unsigned shift = 0;
        while (true) {
            uint8_t b = read_u8();
            result |= static_cast<uint64_t>(b & 0x7Fu) << shift;
            if ((b & 0x80u) == 0) break;
            shift += 7;
            if (shift > 63) throw std::runtime_error("OASIS u-int overflow");
        }
        return result;
    }

    int64_t read_sint() {
        uint64_t u = read_uint();
        if (u & 1ULL) {
            return -static_cast<int64_t>(u >> 1) - 1;
        }
        return static_cast<int64_t>(u >> 1);
    }

    std::string read_string() {
        uint64_t len = read_uint();
        if (len > 16ULL * 1024 * 1024) {
            throw std::runtime_error("OASIS string length too large");
        }
        std::string s(static_cast<size_t>(len), '\0');
        if (len > 0 && !in_.read(s.data(), static_cast<std::streamsize>(len))) {
            throw std::runtime_error("Unexpected EOF reading OASIS string");
        }
        return s;
    }

    double read_real() {
        uint8_t type = read_u8();
        switch (type) {
            case 0: return static_cast<double>(read_uint());
            case 1: return -static_cast<double>(read_uint());
            case 2: {
                uint64_t d = read_uint();
                return d == 0 ? 0.0 : (1.0 / static_cast<double>(d));
            }
            case 3: {
                uint64_t d = read_uint();
                return d == 0 ? 0.0 : (-1.0 / static_cast<double>(d));
            }
            case 4: {
                uint64_t n = read_uint();
                uint64_t d = read_uint();
                return d == 0 ? 0.0 : (static_cast<double>(n) / static_cast<double>(d));
            }
            case 5: {
                uint64_t n = read_uint();
                uint64_t d = read_uint();
                return d == 0 ? 0.0 : (-static_cast<double>(n) / static_cast<double>(d));
            }
            case 6: {
                uint32_t bits = 0;
                for (int i = 0; i < 4; ++i) bits |= static_cast<uint32_t>(read_u8()) << (i * 8);
                float f = 0.0f;
                std::memcpy(&f, &bits, 4);
                return static_cast<double>(f);
            }
            case 7: {
                uint64_t bits = 0;
                for (int i = 0; i < 8; ++i) bits |= static_cast<uint64_t>(read_u8()) << (i * 8);
                double d = 0.0;
                std::memcpy(&d, &bits, 8);
                return d;
            }
            default:
                throw std::runtime_error("Unsupported OASIS real type: " + std::to_string(type));
        }
    }

    std::pair<int64_t, int64_t> read_gdelta() {
        uint64_t v = read_uint();
        if ((v & 1ULL) == 0) {
            // 1-delta (8 compass directions)
            uint64_t dir = (v >> 1) & 0x7ULL;
            int64_t mag = static_cast<int64_t>(v >> 4);
            switch (dir) {
                case 0: return { mag,  0};
                case 1: return { 0,  mag};
                case 2: return {-mag,  0};
                case 3: return { 0, -mag};
                case 4: return { mag,  mag};
                case 5: return {-mag,  mag};
                case 6: return {-mag, -mag};
                case 7: return { mag, -mag};
            }
            return {0, 0};
        } else {
            // 2-delta general
            bool neg_x = (v & 2ULL) != 0;
            int64_t dx = static_cast<int64_t>(v >> 2);
            if (neg_x) dx = -dx;
            int64_t dy = read_sint();
            return {dx, dy};
        }
    }

    std::vector<Point2I> read_point_list() {
        uint8_t type = read_u8();
        uint64_t count = read_uint();
        std::vector<Point2I> pts;
        pts.reserve(static_cast<size_t>(count) + 2);
        int64_t x = 0, y = 0;
        pts.push_back({0, 0});

        if (type == 0 || type == 1) {
            // Manhattan horizontal-first (0) or vertical-first (1)
            bool horiz = (type == 0);
            for (uint64_t i = 0; i < count; ++i) {
                int64_t d = read_sint();
                if (horiz) x += d;
                else y += d;
                pts.push_back({x, y});
                horiz = !horiz;
            }
        } else if (type == 2 || type == 3) {
            // 2-delta / Manhattan / Octangular delta list
            for (uint64_t i = 0; i < count; ++i) {
                auto [dx, dy] = read_gdelta();
                x += dx;
                y += dy;
                pts.push_back({x, y});
            }
        } else if (type == 4 || type == 5) {
            // General delta (4) or cumulative (5)
            for (uint64_t i = 0; i < count; ++i) {
                auto [dx, dy] = read_gdelta();
                if (type == 4) {
                    x += dx;
                    y += dy;
                } else {
                    x = dx;
                    y = dy;
                }
                pts.push_back({x, y});
            }
        } else {
            throw std::runtime_error("Unsupported OASIS point-list type: " + std::to_string(type));
        }
        return pts;
    }

    void skip_bytes(size_t n) {
        for (size_t i = 0; i < n; ++i) (void)read_u8();
    }

private:
    std::istream& in_;
};

struct OasisCellData {
    std::string name;
    std::vector<Polygon> polygons; // In DBU
};

} // namespace

OasisDocument OasisIO::read_file(const std::string& path) {
    std::ifstream ifs(path, std::ios::binary);
    if (!ifs) {
        throw std::runtime_error("Failed to open OASIS file: " + path);
    }
    return read_stream(ifs);
}

OasisDocument OasisIO::read_stream(std::istream& in) {
    char magic[13];
    if (!in.read(magic, 13) || std::memcmp(magic, kOasisMagic, 13) != 0) {
        throw std::runtime_error("Invalid OASIS file header (expected %SEMI-OASIS)");
    }

    OasisStreamReader r(in);
    OasisDocument doc;

    std::unordered_map<uint64_t, std::string> cell_names;
    uint64_t next_cell_ref = 0;
    std::vector<OasisCellData> cells;
    OasisCellData* cur_cell = nullptr;

    // Modal state per cell
    bool xy_absolute = true;
    int64_t modal_layer = 0;
    int64_t modal_datatype = 0;
    int64_t modal_x = 0;
    int64_t modal_y = 0;
    int64_t modal_w = 0;
    int64_t modal_h = 0;
    std::vector<Point2I> modal_pts;

    while (!r.eof()) {
        uint8_t rec = r.read_u8();
        if (rec == kRecPad) continue;

        if (rec == kRecStart) {
            doc.version = r.read_string();
            doc.unit_per_um = r.read_real();
            if (doc.unit_per_um <= 0.0) doc.unit_per_um = 1000.0;
            uint64_t offset_flag = r.read_uint();
            if (offset_flag == 0) {
                // 12 offset-table u-ints follow in START when offset_flag == 0
                for (int i = 0; i < 12; ++i) (void)r.read_uint();
            }
        } else if (rec == kRecEnd) {
            break;
        } else if (rec == kRecCellNameImp) {
            std::string name = r.read_string();
            cell_names[next_cell_ref++] = name;
        } else if (rec == kRecCellNameExp) {
            std::string name = r.read_string();
            uint64_t ref = r.read_uint();
            cell_names[ref] = name;
        } else if (rec == kRecTextStrImp || rec == kRecPropNameImp ||
                   rec == kRecPropStrImp || rec == kRecXNameImp) {
            (void)r.read_string();
        } else if (rec == kRecTextStrExp || rec == kRecPropNameExp ||
                   rec == kRecPropStrExp || rec == kRecXNameExp) {
            (void)r.read_string();
            (void)r.read_uint();
        } else if (rec == kRecLayerName || rec == kRecLayerNameTxt) {
            (void)r.read_string();
            // Layer/datatype interval specs (simplified skip)
            uint64_t lt = r.read_uint();
            if (lt == 1 || lt == 2 || lt == 3) (void)r.read_uint();
            else if (lt == 4) { (void)r.read_uint(); (void)r.read_uint(); }
            uint64_t dt = r.read_uint();
            if (dt == 1 || dt == 2 || dt == 3) (void)r.read_uint();
            else if (dt == 4) { (void)r.read_uint(); (void)r.read_uint(); }
        } else if (rec == kRecCellRefNum || rec == kRecCellName) {
            OasisCellData c;
            if (rec == kRecCellRefNum) {
                uint64_t ref = r.read_uint();
                auto it = cell_names.find(ref);
                c.name = (it != cell_names.end()) ? it->second : ("CELL_" + std::to_string(ref));
            } else {
                c.name = r.read_string();
            }
            cells.push_back(std::move(c));
            cur_cell = &cells.back();
            // Reset modal state on cell start
            xy_absolute = true;
            modal_layer = 0;
            modal_datatype = 0;
            modal_x = 0;
            modal_y = 0;
            modal_w = 0;
            modal_h = 0;
            modal_pts.clear();
        } else if (rec == kRecXYAbsolute) {
            xy_absolute = true;
        } else if (rec == kRecXYRelative) {
            xy_absolute = false;
        } else if (rec == kRecRectangle) {
            uint8_t info = r.read_u8();
            bool is_square = (info & 0x80u) != 0;
            bool has_w = (info & 0x40u) != 0;
            bool has_h = (info & 0x20u) != 0;
            bool has_x = (info & 0x10u) != 0;
            bool has_y = (info & 0x08u) != 0;
            bool has_rep = (info & 0x04u) != 0;
            bool has_dt = (info & 0x02u) != 0;
            bool has_l = (info & 0x01u) != 0;

            if (has_l) modal_layer = static_cast<int64_t>(r.read_uint());
            if (has_dt) modal_datatype = static_cast<int64_t>(r.read_uint());
            if (has_w) modal_w = static_cast<int64_t>(r.read_uint());
            if (is_square) modal_h = modal_w;
            else if (has_h) modal_h = static_cast<int64_t>(r.read_uint());
            if (has_x) {
                int64_t vx = r.read_sint();
                modal_x = xy_absolute ? vx : (modal_x + vx);
            }
            if (has_y) {
                int64_t vy = r.read_sint();
                modal_y = xy_absolute ? vy : (modal_y + vy);
            }
            if (has_rep) {
                throw std::runtime_error("OASIS repetition records inside RECTANGLE not yet supported");
            }

            if (cur_cell && modal_w > 0 && modal_h > 0) {
                Polygon poly;
                poly.layer = static_cast<int16_t>(modal_layer);
                poly.datatype = static_cast<int16_t>(modal_datatype);
                double x0 = static_cast<double>(modal_x);
                double y0 = static_cast<double>(modal_y);
                double x1 = static_cast<double>(modal_x + modal_w);
                double y1 = static_cast<double>(modal_y + modal_h);
                poly.vertices = {{x0, y0}, {x1, y0}, {x1, y1}, {x0, y1}};
                cur_cell->polygons.push_back(std::move(poly));
            }
        } else if (rec == kRecPolygon) {
            uint8_t info = r.read_u8();
            bool has_pts = (info & 0x20u) != 0;
            bool has_x = (info & 0x10u) != 0;
            bool has_y = (info & 0x08u) != 0;
            bool has_rep = (info & 0x04u) != 0;
            bool has_dt = (info & 0x02u) != 0;
            bool has_l = (info & 0x01u) != 0;

            if (has_l) modal_layer = static_cast<int64_t>(r.read_uint());
            if (has_dt) modal_datatype = static_cast<int64_t>(r.read_uint());
            if (has_pts) modal_pts = r.read_point_list();
            if (has_x) {
                int64_t vx = r.read_sint();
                modal_x = xy_absolute ? vx : (modal_x + vx);
            }
            if (has_y) {
                int64_t vy = r.read_sint();
                modal_y = xy_absolute ? vy : (modal_y + vy);
            }
            if (has_rep) {
                throw std::runtime_error("OASIS repetition records inside POLYGON not yet supported");
            }

            if (cur_cell && modal_pts.size() >= 3) {
                Polygon poly;
                poly.layer = static_cast<int16_t>(modal_layer);
                poly.datatype = static_cast<int16_t>(modal_datatype);
                poly.vertices.reserve(modal_pts.size());
                for (const auto& p : modal_pts) {
                    poly.vertices.push_back({static_cast<double>(modal_x + p.x),
                                             static_cast<double>(modal_y + p.y)});
                }
                poly.normalize();
                if (poly.vertices.size() >= 3) {
                    cur_cell->polygons.push_back(std::move(poly));
                }
            }
        } else if (rec == kRecTrapezoidAB || rec == kRecTrapezoidA || rec == kRecTrapezoidB) {
            uint8_t info = r.read_u8();
            bool vert = (info & 0x80u) != 0;
            bool has_w = (info & 0x40u) != 0;
            bool has_h = (info & 0x20u) != 0;
            bool has_x = (info & 0x10u) != 0;
            bool has_y = (info & 0x08u) != 0;
            bool has_dt = (info & 0x02u) != 0;
            bool has_l = (info & 0x01u) != 0;

            if (has_l) modal_layer = static_cast<int64_t>(r.read_uint());
            if (has_dt) modal_datatype = static_cast<int64_t>(r.read_uint());
            if (has_w) modal_w = static_cast<int64_t>(r.read_uint());
            if (has_h) modal_h = static_cast<int64_t>(r.read_uint());
            int64_t da = 0, db = 0;
            if (rec == kRecTrapezoidAB) { da = r.read_sint(); db = r.read_sint(); }
            else if (rec == kRecTrapezoidA) { da = r.read_sint(); }
            else { db = r.read_sint(); }
            if (has_x) {
                int64_t vx = r.read_sint();
                modal_x = xy_absolute ? vx : (modal_x + vx);
            }
            if (has_y) {
                int64_t vy = r.read_sint();
                modal_y = xy_absolute ? vy : (modal_y + vy);
            }

            if (cur_cell && modal_w > 0 && modal_h > 0 && !vert) {
                int64_t x_bl = modal_x + std::max<int64_t>(0, -da);
                int64_t x_tl = modal_x + std::max<int64_t>(0, da);
                int64_t x_br = modal_x + modal_w + std::min<int64_t>(0, -db);
                int64_t x_tr = modal_x + modal_w + std::min<int64_t>(0, db);
                Polygon poly;
                poly.layer = static_cast<int16_t>(modal_layer);
                poly.datatype = static_cast<int16_t>(modal_datatype);
                poly.vertices = {
                    {static_cast<double>(x_bl), static_cast<double>(modal_y)},
                    {static_cast<double>(x_br), static_cast<double>(modal_y)},
                    {static_cast<double>(x_tr), static_cast<double>(modal_y + modal_h)},
                    {static_cast<double>(x_tl), static_cast<double>(modal_y + modal_h)}
                };
                poly.normalize();
                if (poly.vertices.size() >= 3) cur_cell->polygons.push_back(std::move(poly));
            }
        } else if (rec == kRecText) {
            uint8_t info = r.read_u8();
            bool has_str = (info & 0x40u) != 0;
            bool is_ref = (info & 0x20u) != 0;
            bool has_x = (info & 0x10u) != 0;
            bool has_y = (info & 0x08u) != 0;
            bool has_l = (info & 0x01u) != 0;
            bool has_t = (info & 0x02u) != 0;
            if (has_str) {
                if (is_ref) (void)r.read_uint();
                else (void)r.read_string();
            }
            if (has_l) (void)r.read_uint();
            if (has_t) (void)r.read_uint();
            if (has_x) (void)r.read_sint();
            if (has_y) (void)r.read_sint();
        } else if (rec == kRecPropertyRep) {
            // Repeats previous property; no payload
        } else if (rec == kRecCBlock) {
            throw std::runtime_error("Compressed OASIS CBLOCK (zlib) is not supported in this build");
        } else {
            throw std::runtime_error("Unsupported OASIS record ID: " + std::to_string(rec));
        }
    }

    // Convert all cell polygons from DBU to micrometers
    const double inv_u = 1.0 / doc.unit_per_um;
    if (!cells.empty()) {
        doc.top_cell = cells.front().name;
    }
    for (auto& c : cells) {
        for (auto& p : c.polygons) {
            for (auto& v : p.vertices) {
                v.x *= inv_u;
                v.y *= inv_u;
            }
            doc.polygons.push_back(std::move(p));
        }
    }

    return doc;
}

void OasisIO::write_file(const std::string& path, const OasisDocument& doc) {
    std::ofstream ofs(path, std::ios::binary | std::ios::trunc);
    if (!ofs) {
        throw std::runtime_error("Failed to open OASIS output file: " + path);
    }
    write_stream(ofs, doc);
}

void OasisIO::write_stream(std::ostream& out, const OasisDocument& doc) {
    const double unit = doc.unit_per_um > 0.0 ? doc.unit_per_um : 1000.0;
    const std::string cell_name = doc.top_cell.empty() ? "TOP" : doc.top_cell;

    // 1. Magic bytes
    out.write(kOasisMagic, 13);

    // 2. START record (ID 1): version, unit, offset-flag=1 (offsets stored in END)
    write_u8(out, kRecStart);
    write_string(out, "1.0");
    write_real_ieee64(out, unit);
    write_uint(out, 1);

    // 3. CELL record by explicit name (ID 14)
    write_u8(out, kRecCellName);
    write_string(out, cell_name);

    // 4. Write all polygons (rectangles as RECTANGLE, general polygons as POLYGON)
    for (const auto& poly : doc.polygons) {
        if (poly.vertices.size() < 3) continue;

        // Convert vertices to integer DBU
        std::vector<Point2I> pts;
        pts.reserve(poly.vertices.size());
        for (const auto& v : poly.vertices) {
            pts.push_back({static_cast<int64_t>(std::llround(v.x * unit)),
                           static_cast<int64_t>(std::llround(v.y * unit))});
        }

        // Check if axis-aligned rectangle (4 vertices)
        bool is_rect = false;
        int64_t rx0 = 0, ry0 = 0, rw = 0, rh = 0;
        if (pts.size() == 4) {
            int64_t minx = pts[0].x, maxx = pts[0].x;
            int64_t miny = pts[0].y, maxy = pts[0].y;
            for (const auto& p : pts) {
                minx = std::min(minx, p.x);
                maxx = std::max(maxx, p.x);
                miny = std::min(miny, p.y);
                maxy = std::max(maxy, p.y);
            }
            bool all_corners = true;
            for (const auto& p : pts) {
                if ((p.x != minx && p.x != maxx) || (p.y != miny && p.y != maxy)) {
                    all_corners = false;
                    break;
                }
            }
            if (all_corners && maxx > minx && maxy > miny) {
                is_rect = true;
                rx0 = minx;
                ry0 = miny;
                rw = maxx - minx;
                rh = maxy - miny;
            }
        }

        uint64_t layer = static_cast<uint64_t>(std::max<int16_t>(0, poly.layer));
        uint64_t dt = static_cast<uint64_t>(std::max<int16_t>(0, poly.datatype));

        if (is_rect) {
            // RECTANGLE (ID 20): info = W(0x40)|H(0x20)|X(0x10)|Y(0x08)|DT(0x02)|L(0x01) = 0x7B
            write_u8(out, kRecRectangle);
            write_u8(out, 0x7Bu);
            write_uint(out, layer);
            write_uint(out, dt);
            write_uint(out, static_cast<uint64_t>(rw));
            write_uint(out, static_cast<uint64_t>(rh));
            write_sint(out, rx0);
            write_sint(out, ry0);
        } else {
            // POLYGON (ID 21): info = PTS(0x20)|X(0x10)|Y(0x08)|DT(0x02)|L(0x01) = 0x3B
            write_u8(out, kRecPolygon);
            write_u8(out, 0x3Bu);
            write_uint(out, layer);
            write_uint(out, dt);
            // Point list type 4 (general delta list) with pts.size() - 1 deltas from pts[0]
            write_u8(out, 4);
            write_uint(out, pts.size() - 1);
            for (size_t i = 1; i < pts.size(); ++i) {
                write_gdelta(out, pts[i].x - pts[i - 1].x, pts[i].y - pts[i - 1].y);
            }
            write_sint(out, pts[0].x);
            write_sint(out, pts[0].y);
        }
    }

    // 5. END record (ID 2): 12 zero offset-table entries + padding string + validation scheme 0
    write_u8(out, kRecEnd);
    for (int i = 0; i < 12; ++i) write_uint(out, 0);
    // Padding string so total END record is valid (standard 256-byte END block)
    std::string pad(240, '\0');
    write_string(out, pad);
    write_u8(out, 0); // validation scheme 0 (none)

    if (!out.good()) {
        throw std::runtime_error("I/O error while writing OASIS stream");
    }
}

} // namespace fracturing

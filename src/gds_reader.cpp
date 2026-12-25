#include "fracturing/gds_reader.hpp"

#include <cmath>
#include <cstring>
#include <fstream>
#include <stdexcept>
#include <unordered_set>

namespace fracturing {

namespace {

// GDSII Record Type constants (high byte of 2-byte record header type/datatype pair)
constexpr uint8_t kRecHeader     = 0x00;
constexpr uint8_t kRecBgnLib     = 0x01;
constexpr uint8_t kRecLibName    = 0x02;
constexpr uint8_t kRecUnits      = 0x03;
constexpr uint8_t kRecEndLib     = 0x04;
constexpr uint8_t kRecBgnStr     = 0x05;
constexpr uint8_t kRecStrName    = 0x06;
constexpr uint8_t kRecEndStr     = 0x07;
constexpr uint8_t kRecBoundary   = 0x08;
constexpr uint8_t kRecPath       = 0x09;
constexpr uint8_t kRecSRef       = 0x0A;
constexpr uint8_t kRecARef       = 0x0B;
constexpr uint8_t kRecText       = 0x0C;
constexpr uint8_t kRecLayer      = 0x0D;
constexpr uint8_t kRecDataType   = 0x0E;
constexpr uint8_t kRecWidth      = 0x0F;
constexpr uint8_t kRecXY         = 0x10;
constexpr uint8_t kRecEndEl      = 0x11;
constexpr uint8_t kRecSName      = 0x12;
constexpr uint8_t kRecColRow     = 0x13;
constexpr uint8_t kRecNode       = 0x15;
constexpr uint8_t kRecSTrans     = 0x1A;
constexpr uint8_t kRecMag        = 0x1B;
constexpr uint8_t kRecAngle      = 0x1C;
constexpr uint8_t kRecPathType   = 0x21;
constexpr uint8_t kRecBox        = 0x2D;
constexpr uint8_t kRecBoxType    = 0x2E;
constexpr uint8_t kRecBgnExtn    = 0x30;
constexpr uint8_t kRecEndExtn    = 0x31;

uint16_t read_u16_be(const uint8_t* p) {
    return static_cast<uint16_t>((static_cast<uint16_t>(p[0]) << 8) | p[1]);
}

int16_t read_i16_be(const uint8_t* p) {
    return static_cast<int16_t>(read_u16_be(p));
}

int32_t read_i32_be(const uint8_t* p) {
    uint32_t v = (static_cast<uint32_t>(p[0]) << 24) |
                 (static_cast<uint32_t>(p[1]) << 16) |
                 (static_cast<uint32_t>(p[2]) << 8) |
                 static_cast<uint32_t>(p[3]);
    return static_cast<int32_t>(v);
}

std::string read_gds_string(const std::vector<uint8_t>& payload) {
    size_t len = payload.size();
    while (len > 0 && payload[len - 1] == '\0') {
        --len;
    }
    return std::string(reinterpret_cast<const char*>(payload.data()), len);
}

enum class ElementKind {
    None,
    Boundary,
    Path,
    Box,
    SRef,
    ARef,
    Other
};

} // namespace

std::vector<std::string> GdsLibrary::top_cell_names() const {
    std::unordered_set<std::string> referenced;
    for (const auto& s : structures) {
        for (const auto& sr : s.srefs) referenced.insert(sr.sname);
        for (const auto& ar : s.arefs) referenced.insert(ar.sname);
    }
    std::vector<std::string> tops;
    for (const auto& s : structures) {
        if (referenced.find(s.name) == referenced.end()) {
            tops.push_back(s.name);
        }
    }
    return tops;
}

double GdsReader::decode_ibm_real8(const uint8_t bytes[8]) {
    uint64_t mantissa = 0;
    for (int i = 1; i < 8; ++i) {
        mantissa = (mantissa << 8) | bytes[i];
    }
    if (mantissa == 0) {
        return 0.0;
    }
    bool negative = (bytes[0] & 0x80) != 0;
    int exponent = static_cast<int>(bytes[0] & 0x7F) - 64;
    // Value = (-1)^sign * (mantissa / 2^56) * 16^exponent
    //       = (-1)^sign * mantissa * 2^(4*exponent - 56)
    double val = std::ldexp(static_cast<double>(mantissa), 4 * exponent - 56);
    return negative ? -val : val;
}

GdsLibrary GdsReader::read_file(const std::string& path) {
    std::ifstream ifs(path, std::ios::binary);
    if (!ifs) {
        throw std::runtime_error("Failed to open GDS file: " + path);
    }
    return read_stream(ifs);
}

GdsLibrary GdsReader::read_stream(std::istream& in) {
    GdsLibrary lib;
    bool in_structure = false;
    GdsStructure current_struct;
    ElementKind elem_kind = ElementKind::None;

    GdsBoundary cur_boundary;
    GdsPath cur_path;
    GdsBox cur_box;
    GdsSRef cur_sref;
    GdsARef cur_aref;

    uint8_t header[4];
    std::vector<uint8_t> payload;

    while (in.read(reinterpret_cast<char*>(header), 4)) {
        uint16_t rec_len = read_u16_be(header);
        uint8_t rec_type = header[2];

        if (rec_len < 4) {
            throw std::runtime_error("Invalid GDSII record length (< 4)");
        }
        size_t payload_len = static_cast<size_t>(rec_len - 4);
        payload.resize(payload_len);
        if (payload_len > 0) {
            if (!in.read(reinterpret_cast<char*>(payload.data()),
                         static_cast<std::streamsize>(payload_len))) {
                throw std::runtime_error("Unexpected EOF while reading GDSII record payload");
            }
        }

        switch (rec_type) {
            case kRecHeader:
                if (payload_len >= 2) {
                    lib.version = read_i16_be(payload.data());
                }
                break;

            case kRecBgnLib:
                break;

            case kRecLibName:
                lib.name = read_gds_string(payload);
                break;

            case kRecUnits:
                if (payload_len >= 16) {
                    lib.user_unit_in_dbu = decode_ibm_real8(payload.data());
                    lib.dbu_in_meters = decode_ibm_real8(payload.data() + 8);
                }
                break;

            case kRecEndLib:
                return lib;

            case kRecBgnStr:
                in_structure = true;
                current_struct = GdsStructure{};
                break;

            case kRecStrName:
                if (in_structure) {
                    current_struct.name = read_gds_string(payload);
                }
                break;

            case kRecEndStr:
                if (in_structure) {
                    lib.structure_index[current_struct.name] = lib.structures.size();
                    lib.structures.push_back(std::move(current_struct));
                    in_structure = false;
                }
                break;

            case kRecBoundary:
                elem_kind = ElementKind::Boundary;
                cur_boundary = GdsBoundary{};
                break;

            case kRecPath:
                elem_kind = ElementKind::Path;
                cur_path = GdsPath{};
                break;

            case kRecBox:
                elem_kind = ElementKind::Box;
                cur_box = GdsBox{};
                break;

            case kRecSRef:
                elem_kind = ElementKind::SRef;
                cur_sref = GdsSRef{};
                break;

            case kRecARef:
                elem_kind = ElementKind::ARef;
                cur_aref = GdsARef{};
                break;

            case kRecText:
            case kRecNode:
                elem_kind = ElementKind::Other;
                break;

            case kRecLayer:
                if (payload_len >= 2) {
                    int16_t layer = read_i16_be(payload.data());
                    if (elem_kind == ElementKind::Boundary) cur_boundary.layer = layer;
                    else if (elem_kind == ElementKind::Path) cur_path.layer = layer;
                    else if (elem_kind == ElementKind::Box) cur_box.layer = layer;
                }
                break;

            case kRecDataType:
                if (payload_len >= 2) {
                    int16_t dt = read_i16_be(payload.data());
                    if (elem_kind == ElementKind::Boundary) cur_boundary.datatype = dt;
                    else if (elem_kind == ElementKind::Path) cur_path.datatype = dt;
                }
                break;

            case kRecBoxType:
                if (payload_len >= 2 && elem_kind == ElementKind::Box) {
                    cur_box.boxtype = read_i16_be(payload.data());
                }
                break;

            case kRecPathType:
                if (payload_len >= 2 && elem_kind == ElementKind::Path) {
                    cur_path.pathtype = read_i16_be(payload.data());
                }
                break;

            case kRecWidth:
                if (payload_len >= 4 && elem_kind == ElementKind::Path) {
                    cur_path.width = read_i32_be(payload.data());
                }
                break;

            case kRecBgnExtn:
                if (payload_len >= 4 && elem_kind == ElementKind::Path) {
                    cur_path.bgnextn = read_i32_be(payload.data());
                }
                break;

            case kRecEndExtn:
                if (payload_len >= 4 && elem_kind == ElementKind::Path) {
                    cur_path.endextn = read_i32_be(payload.data());
                }
                break;

            case kRecSName:
                if (elem_kind == ElementKind::SRef) {
                    cur_sref.sname = read_gds_string(payload);
                } else if (elem_kind == ElementKind::ARef) {
                    cur_aref.sname = read_gds_string(payload);
                }
                break;

            case kRecSTrans:
                if (payload_len >= 2) {
                    uint16_t bits = read_u16_be(payload.data());
                    bool reflect = (bits & 0x8000u) != 0;
                    if (elem_kind == ElementKind::SRef) cur_sref.transform.reflect_x = reflect;
                    else if (elem_kind == ElementKind::ARef) cur_aref.transform.reflect_x = reflect;
                }
                break;

            case kRecMag:
                if (payload_len >= 8) {
                    double mag = decode_ibm_real8(payload.data());
                    if (elem_kind == ElementKind::SRef) cur_sref.transform.magnification = mag;
                    else if (elem_kind == ElementKind::ARef) cur_aref.transform.magnification = mag;
                }
                break;

            case kRecAngle:
                if (payload_len >= 8) {
                    double ang = decode_ibm_real8(payload.data());
                    if (elem_kind == ElementKind::SRef) cur_sref.transform.angle_deg = ang;
                    else if (elem_kind == ElementKind::ARef) cur_aref.transform.angle_deg = ang;
                }
                break;

            case kRecColRow:
                if (payload_len >= 4 && elem_kind == ElementKind::ARef) {
                    cur_aref.cols = read_i16_be(payload.data());
                    cur_aref.rows = read_i16_be(payload.data() + 2);
                }
                break;

            case kRecXY: {
                size_t num_pts = payload_len / 8;
                auto parse_pts = [&]() {
                    std::vector<Point2I> pts;
                    pts.reserve(num_pts);
                    for (size_t i = 0; i < num_pts; ++i) {
                        int32_t x = read_i32_be(payload.data() + i * 8);
                        int32_t y = read_i32_be(payload.data() + i * 8 + 4);
                        pts.push_back(Point2I{x, y});
                    }
                    return pts;
                };

                if (elem_kind == ElementKind::Boundary) {
                    cur_boundary.points = parse_pts();
                } else if (elem_kind == ElementKind::Path) {
                    cur_path.points = parse_pts();
                } else if (elem_kind == ElementKind::Box) {
                    cur_box.points = parse_pts();
                } else if (elem_kind == ElementKind::SRef && num_pts >= 1) {
                    auto pts = parse_pts();
                    cur_sref.origin = pts[0];
                } else if (elem_kind == ElementKind::ARef && num_pts >= 3) {
                    auto pts = parse_pts();
                    cur_aref.origin = pts[0];
                    cur_aref.col_end = pts[1];
                    cur_aref.row_end = pts[2];
                }
                break;
            }

            case kRecEndEl:
                if (in_structure) {
                    if (elem_kind == ElementKind::Boundary) {
                        current_struct.boundaries.push_back(std::move(cur_boundary));
                    } else if (elem_kind == ElementKind::Path) {
                        current_struct.paths.push_back(std::move(cur_path));
                    } else if (elem_kind == ElementKind::Box) {
                        current_struct.boxes.push_back(std::move(cur_box));
                    } else if (elem_kind == ElementKind::SRef) {
                        current_struct.srefs.push_back(std::move(cur_sref));
                    } else if (elem_kind == ElementKind::ARef) {
                        current_struct.arefs.push_back(std::move(cur_aref));
                    }
                }
                elem_kind = ElementKind::None;
                break;

            default:
                // Ignore unsupported/metadata records safely (e.g., PROPATTR, PROPVALUE, FONTS, etc.)
                break;
        }
    }

    return lib;
}

} // namespace fracturing

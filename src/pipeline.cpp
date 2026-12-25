#include "fracturing/pipeline.hpp"

#include "fracturing/gds_reader.hpp"

#include <stdexcept>

namespace fracturing {

ConversionReport GdsToMebesPipeline::convert(const ConversionConfig& cfg) {
    if (cfg.address_unit_um <= 0.0) {
        throw std::invalid_argument("address_unit_um must be > 0");
    }
    if (cfg.scale <= 0.0) {
        throw std::invalid_argument("scale must be > 0");
    }

    // 1. Read GDSII binary file
    GdsLibrary lib = GdsReader::read_file(cfg.input_gds_path);

    ConversionReport report;
    report.library_name = lib.name;
    report.gds_dbu_um = lib.dbu_in_meters * 1e6; // meters -> micrometers
    if (report.gds_dbu_um <= 0.0) {
        report.gds_dbu_um = 0.001; // fallback 1 nm
    }
    report.coordinate_scale = (report.gds_dbu_um / cfg.address_unit_um) * cfg.scale;

    // Resolve top cell name for reporting and pattern header
    std::string resolved_top = cfg.top_cell;
    if (resolved_top.empty()) {
        auto tops = lib.top_cell_names();
        if (!tops.empty()) {
            resolved_top = tops.front();
        } else if (!lib.structures.empty()) {
            resolved_top = lib.structures.front().name;
        }
    }
    report.top_cell = resolved_top;

    // 2. Flatten hierarchy & filter layers
    FlattenOptions flat_opts;
    flat_opts.top_cell = resolved_top;
    flat_opts.layers = cfg.layers;
    flat_opts.coordinate_scale = report.coordinate_scale;
    flat_opts.mirror_x = cfg.mirror_x;
    flat_opts.mirror_y = cfg.mirror_y;

    std::vector<Polygon> polygons = GdsFlattener::flatten(lib, flat_opts);
    report.polygon_count = polygons.size();
    for (const auto& p : polygons) {
        report.input_area_au2 += p.area();
    }

    // 3. Fracture polygons into horizontal trapezoids (integer AU)
    FractureOptions frac_opts;
    frac_opts.merge_adjacent = cfg.merge_adjacent;

    std::vector<TrapezoidI> traps = Fracturer::fracture_polygons_to_int(polygons, frac_opts);
    report.fractured_trapezoids = traps.size();

    // 4. Slice trapezoids into MEBES stripes
    StripeSliceOptions slice_opts;
    slice_opts.stripe_height = cfg.stripe_height;
    slice_opts.shift_to_origin = true;

    StripedPattern striped = StripeSlicer::slice(traps, slice_opts);
    for (const auto& s : striped.stripes) {
        for (const auto& f : s.figures) {
            report.output_area_au2 += f.area();
        }
    }

    // 5. Write MEBES Mode 4/5 binary file
    MebesWriteOptions write_opts;
    write_opts.mode = cfg.mode;
    write_opts.address_unit_um = cfg.address_unit_um;
    write_opts.pattern_name = cfg.pattern_name.empty()
                                  ? (resolved_top.empty() ? "PATTERN" : resolved_top)
                                  : cfg.pattern_name;

    report.mebes = MebesWriter::write_file(cfg.output_mebes_path, striped, write_opts);
    return report;
}

} // namespace fracturing

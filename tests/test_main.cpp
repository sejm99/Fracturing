#include "fracturing/batch_runner.hpp"
#include "fracturing/boolean_ops.hpp"
#include "fracturing/density.hpp"
#include "fracturing/fracturer.hpp"
#include "fracturing/gds_flattener.hpp"
#include "fracturing/gds_reader.hpp"
#include "fracturing/gds_writer.hpp"
#include "fracturing/job_deck.hpp"
#include "fracturing/mebes_reader.hpp"
#include "fracturing/mebes_writer.hpp"
#include "fracturing/oasis_io.hpp"
#include "fracturing/pg_project.hpp"
#include "fracturing/pipeline.hpp"
#include "fracturing/stripe_slicer.hpp"
#include "gds_test_writer.hpp"

#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

using namespace fracturing;
using fracturing::test_util::GdsTestWriter;

namespace {

int g_failures = 0;

void expect_true(bool cond, const std::string& msg) {
    if (!cond) {
        std::cerr << "[FAIL] " << msg << "\n";
        ++g_failures;
    }
}

void expect_near(double actual, double expected, double tol, const std::string& msg) {
    if (std::abs(actual - expected) > tol) {
        std::cerr << "[FAIL] " << msg << " (actual=" << actual << ", expected=" << expected
                  << ", tol=" << tol << ")\n";
        ++g_failures;
    }
}

void test_ibm_real8_roundtrip() {
    const double cases[] = {0.0, 1.0, -1.0, 1e-3, 1e-9, 0.001, 45.0, -90.5, 123456.75};
    for (double v : cases) {
        uint8_t buf[8];
        GdsTestWriter::encode_ibm_real8(v, buf);
        double decoded = GdsReader::decode_ibm_real8(buf);
        double tol = std::max(1e-15, std::abs(v) * 1e-12);
        expect_near(decoded, v, tol, "IBM Real8 roundtrip for " + std::to_string(v));
    }
}

void test_fracturer_shapes() {
    // 1. L-shaped concave polygon (area = 100*100 - 50*50 = 7500)
    Polygon l_shape;
    l_shape.vertices = {{0, 0}, {100, 0}, {100, 50}, {50, 50}, {50, 100}, {0, 100}};
    auto l_traps = Fracturer::fracture_polygons_to_int({l_shape});
    expect_true(l_traps.size() == 2, "L-shape should fracture into 2 rectangles");
    double l_area = 0.0;
    for (const auto& t : l_traps) {
        expect_true(t.is_rectangle(), "L-shape fragments must be rectangles");
        l_area += t.area();
    }
    expect_near(l_area, 7500.0, 1e-6, "L-shape fractured area conservation");

    // 2. 45-degree slanted parallelogram (base=100, height=200, dx=200 -> area=20000)
    Polygon para;
    para.vertices = {{0, 0}, {100, 0}, {300, 200}, {200, 200}};
    auto p_traps = Fracturer::fracture_polygons_to_int({para});
    expect_true(p_traps.size() == 1, "Parallelogram should fracture into 1 figure");
    if (!p_traps.empty()) {
        expect_true(p_traps[0].is_parallelogram(), "Should classify as parallelogram");
        expect_near(p_traps[0].area(), 20000.0, 1e-6, "Parallelogram area");
    }

    // 3. Diamond (45-degree rotated square with diagonal 200 -> area = 200*200/2 = 20000)
    Polygon diamond;
    diamond.vertices = {{100, 0}, {200, 100}, {100, 200}, {0, 100}};
    auto d_traps = Fracturer::fracture_polygons_to_int({diamond});
    expect_true(d_traps.size() == 2, "Diamond should fracture into 2 triangular trapezoids");
    double d_area = 0.0;
    for (const auto& t : d_traps) d_area += t.area();
    expect_near(d_area, 20000.0, 1e-6, "Diamond area conservation");
}

void test_stripe_slicing() {
    // Tall parallelogram spanning 3 stripes of height 100 (y in [50, 350])
    TrapezoidI tall;
    tall.y_bot = 50;
    tall.y_top = 350;
    tall.x_bl = 100;
    tall.x_br = 200;
    tall.x_tl = 400;
    tall.x_tr = 500;
    const double orig_area = tall.area(); // 100 * 300 = 30000

    StripeSliceOptions opts;
    opts.stripe_height = 100;
    opts.shift_to_origin = true;

    StripedPattern sp = StripeSlicer::slice({tall}, opts);
    expect_true(sp.stripes.size() == 3, "300 AU tall figure should span 3 stripes of 100 AU");
    double sliced_area = 0.0;
    for (const auto& s : sp.stripes) {
        expect_true(s.figures.size() == 1, "Each stripe should have 1 clipped figure");
        for (const auto& f : s.figures) {
            expect_true(f.y_bot >= 0 && f.y_top <= 100, "Stripe-local Y must be in [0, 100]");
            sliced_area += f.area();
        }
    }
    expect_near(sliced_area, orig_area, 1e-6, "Stripe slicing preserves total area");
}

void test_end_to_end_gds_to_mebes() {
    const auto tmp_dir = std::filesystem::temp_directory_path() / "fracturing_test";
    std::filesystem::create_directories(tmp_dir);
    const std::string gds_path = (tmp_dir / "sample.gds").string();
    const std::string mebes5_path = (tmp_dir / "sample_m5.mebes").string();
    const std::string mebes4_path = (tmp_dir / "sample_m4.mebes").string();

    // Create a hierarchical GDSII file with:
    // - UNIT_CELL: 1 rectangle (layer 1:0, 100x200) + 1 slanted trapezoid (layer 1:0)
    //              + 1 rectangle on layer 2:0 (should be filtered out when filtering layer 1)
    // - TOP: AREF 2x2 of UNIT_CELL + SREF rotated 90 deg + PATH on layer 1:0
    {
        std::ofstream ofs(gds_path, std::ios::binary | std::ios::trunc);
        GdsTestWriter w(ofs);
        w.write_header(600);
        w.write_bgnlib();
        w.write_libname("TESTLIB");
        w.write_units(1e-3, 1e-9); // 1 DBU = 1 nm

        // Child cell
        w.write_bgnstr();
        w.write_strname("UNIT_CELL");
        // Rectangle: 100 x 200 = 20000 nm^2
        w.write_boundary(1, 0, {{0, 0}, {100, 0}, {100, 200}, {0, 200}, {0, 0}});
        // Parallelogram: base=100, height=100, dx=100 -> 10000 nm^2
        w.write_boundary(1, 0, {{200, 0}, {300, 0}, {400, 100}, {300, 100}, {200, 0}});
        // Distractor layer 2:0
        w.write_boundary(2, 0, {{0, 0}, {50, 0}, {50, 50}, {0, 50}, {0, 0}});
        w.write_endstr();

        // Top cell
        w.write_bgnstr();
        w.write_strname("TOP");
        // 2x2 array of UNIT_CELL spaced by 1000 in X and 1000 in Y
        w.write_aref("UNIT_CELL", 2, 2, {0, 0}, {2000, 0}, {0, 2000});
        // Rotated SREF at (500, 2500)
        w.write_sref("UNIT_CELL", 500, 2500, false, 1.0, 90.0);
        // Horizontal PATH: length 400, width 40, pathtype 0 -> area = 16000 nm^2
        w.write_path(1, 0, 0, 40, {{0, 3000}, {400, 3000}});
        // Trapezoid on layer 1:0 (height=600 spanning y=2560 stripe boundary, slope=+-1/4 -> exact integer snap)
        w.write_boundary(1, 0, {{1000, 2400}, {1400, 2400}, {1550, 3000}, {850, 3000}, {1000, 2400}});
        w.write_endstr();

        w.write_endlib();
    }

    // Expected input area on layer 1:0:
    // - UNIT_CELL area = 20000 + 10000 = 30000
    // - 2x2 AREF = 4 * 30000 = 120000
    // - 1 rotated SREF = 30000
    // - PATH = 400 * 40 = 16000
    // - Trapezoid = 0.5 * (400 + 700) * 600 = 330000
    // Total = 496000 AU^2 (at 1 nm AU)
    const double expected_area = 496000.0;

    // 1. Test Mode 5 conversion & readback
    {
        ConversionConfig cfg;
        cfg.input_gds_path = gds_path;
        cfg.output_mebes_path = mebes5_path;
        cfg.layers = {LayerFilter{1, int16_t{0}}};
        cfg.mode = MebesMode::Mode5;
        cfg.address_unit_um = 0.001; // 1 nm
        cfg.stripe_height = 512;

        auto report = GdsToMebesPipeline::convert(cfg);
        expect_true(report.top_cell == "TOP", "Auto-detected top cell should be TOP");
        expect_near(report.input_area_au2, expected_area, 1.0, "Mode 5 input area");
        expect_near(report.output_area_au2, expected_area, 1.0, "Mode 5 output area");

        auto file_size = std::filesystem::file_size(mebes5_path);
        expect_true(file_size % kMebesSectorBytes == 0, "MEBES file size must be 2048B-aligned");

        auto doc = MebesReader::read_file(mebes5_path);
        expect_true(doc.header.mode == MebesMode::Mode5, "Decoded mode should be Mode 5");
        expect_true(doc.header.stripe_height == 512, "Decoded stripe height should be 512");
        expect_true(doc.header.total_figures == report.mebes.header.total_figures,
                    "Decoded figure count matches written count");
        expect_true(doc.stats.rectangles > 0, "Should contain Rectangle primitives");
        expect_true(doc.stats.parallelograms > 0, "Should contain Parallelogram primitives");
        expect_true(doc.stats.trapezoids > 0, "Should contain Trapezoid primitives");
        expect_near(doc.total_area_au2(), expected_area, 1.0, "Mode 5 decoded area matches GDS");
    }

    // 2. Test Mode 4 conversion & readback
    {
        ConversionConfig cfg;
        cfg.input_gds_path = gds_path;
        cfg.output_mebes_path = mebes4_path;
        cfg.layers = {LayerFilter{1, int16_t{0}}};
        cfg.mode = MebesMode::Mode4;
        cfg.address_unit_um = 0.001;
        cfg.stripe_height = 1024;

        auto report = GdsToMebesPipeline::convert(cfg);
        auto doc = MebesReader::read_file(mebes4_path);
        expect_true(doc.header.mode == MebesMode::Mode4, "Decoded mode should be Mode 4");
        expect_near(doc.total_area_au2(), expected_area, 1.0, "Mode 4 decoded area matches GDS");
    }

    // 3. Test Mode 4 overflow detection on > 65535 AU coordinate
    {
        TrapezoidI big;
        big.y_bot = 0;
        big.y_top = 100;
        big.x_bl = 70000;
        big.x_br = 70100;
        big.x_tl = 70000;
        big.x_tr = 70100;
        StripeSliceOptions so;
        so.stripe_height = 1024;
        so.shift_to_origin = false;
        auto sp = StripeSlicer::slice({big}, so);

        std::ostringstream oss;
        bool threw = false;
        try {
            MebesWriteOptions wo;
            wo.mode = MebesMode::Mode4;
            MebesWriter::write_stream(oss, sp, wo);
        } catch (const std::overflow_error&) {
            threw = true;
        }
        expect_true(threw, "Mode 4 should throw overflow_error when X > 65535");

        // Mode 5 must handle it cleanly
        std::ostringstream oss5;
        MebesWriteOptions wo5;
        wo5.mode = MebesMode::Mode5;
        MebesWriter::write_stream(oss5, sp, wo5);
        std::istringstream iss5(oss5.str());
        auto doc5 = MebesReader::read_stream(iss5);
        expect_near(doc5.total_area_au2(), 10000.0, 1e-6, "Mode 5 handles >65535 coordinates");
    }

    std::filesystem::remove_all(tmp_dir);
}

void test_batch_and_scanner() {
    const auto tmp_dir = std::filesystem::temp_directory_path() / "fracturing_batch_test";
    std::filesystem::remove_all(tmp_dir);
    std::filesystem::create_directories(tmp_dir);

    const std::string gds_path = (tmp_dir / "multi_layer.gds").string();
    const std::string out_dir = (tmp_dir / "out").string();

    {
        std::ofstream ofs(gds_path, std::ios::binary | std::ios::trunc);
        GdsTestWriter w(ofs);
        w.write_header(600);
        w.write_bgnlib();
        w.write_libname("MULTILIB");
        w.write_units(1e-3, 1e-9);

        w.write_bgnstr();
        w.write_strname("CHIP_TOP");
        // Layer 1:0 -> 100 x 200 = 20000
        w.write_boundary(1, 0, {{0, 0}, {100, 0}, {100, 200}, {0, 200}, {0, 0}});
        // Layer 2:0 -> 300 x 100 = 30000
        w.write_boundary(2, 0, {{500, 0}, {800, 0}, {800, 100}, {500, 100}, {500, 0}});
        // Layer 10:5 -> 50 x 50 = 2500
        w.write_boundary(10, 5, {{0, 500}, {50, 500}, {50, 550}, {0, 550}, {0, 500}});
        w.write_endstr();

        w.write_endlib();
    }

    // 1. Scan GDS layers
    auto scan = BatchRunner::scan_gds(gds_path);
    expect_true(scan.library_name == "MULTILIB", "Scanned library name should be MULTILIB");
    expect_true(scan.top_cells.size() == 1 && scan.top_cells[0] == "CHIP_TOP",
                "Scanned top cell should be CHIP_TOP");
    expect_true(scan.layers.size() == 3, "Should detect 3 distinct (layer, datatype) pairs");

    // 2. Parse batch text with user-defined MEBES output names and multi-layer merge
    std::ostringstream batch_txt;
    batch_txt << "# Sample multi-layer batch\n"
              << "input = " << gds_path << "\n"
              << "output_dir = " << out_dir << "\n"
              << "mode = 5\n"
              << "au = 0.001\n"
              << "stripe = 1024\n\n"
              << "1:0, custom_metal1.mebes, METAL1\n"
              << "2:0, custom_via1.mebes, VIA1, 4\n"
              << "1:0+2:0, combined_m1_v1.mebes, COMBINED\n"
              << "10:5, poly_special.mebes, POLY_S\n";

    auto cfg = BatchRunner::parse_batch_text(batch_txt.str());
    expect_true(cfg.jobs.size() == 4, "Batch text should parse 4 jobs");

    auto results = BatchRunner::run(cfg);
    expect_true(results.size() == 4, "Batch runner should return 4 results");
    for (const auto& r : results) {
        expect_true(r.success, "Batch job should succeed: " + r.job.output_filename + " (" + r.error_message + ")");
        expect_true(std::filesystem::exists(r.resolved_output_path),
                    "Output MEBES file must exist: " + r.resolved_output_path);
    }

    // Verify user-defined names, modes, and areas
    auto doc_m1 = MebesReader::read_file((std::filesystem::path(out_dir) / "custom_metal1.mebes").string());
    expect_true(doc_m1.header.pattern_name == "METAL1", "Pattern name should match user definition");
    expect_near(doc_m1.total_area_au2(), 20000.0, 1e-6, "Layer 1:0 area");

    auto doc_v1 = MebesReader::read_file((std::filesystem::path(out_dir) / "custom_via1.mebes").string());
    expect_true(doc_v1.header.mode == MebesMode::Mode4, "Per-job Mode 4 override should apply");
    expect_near(doc_v1.total_area_au2(), 30000.0, 1e-6, "Layer 2:0 area");

    auto doc_comb = MebesReader::read_file((std::filesystem::path(out_dir) / "combined_m1_v1.mebes").string());
    expect_near(doc_comb.total_area_au2(), 50000.0, 1e-6, "Combined 1:0+2:0 area");

    auto doc_poly = MebesReader::read_file((std::filesystem::path(out_dir) / "poly_special.mebes").string());
    expect_near(doc_poly.total_area_au2(), 2500.0, 1e-6, "Layer 10:5 area");

    std::filesystem::remove_all(tmp_dir);
}

void test_mebes_12_2_and_job_deck() {
    // 1. Validate MEBES 12.2 naming rule
    expect_true(BatchRunner::is_valid_mebes_filename("METAL1_L01.00"), "Valid 12.2 filename");
    expect_true(BatchRunner::is_valid_mebes_filename("ABCDEFGHIJKL.01"), "Exact 12.2 boundary");
    expect_true(!BatchRunner::is_valid_mebes_filename("ABCDEFGHIJKLM.01"), "13-char base should fail");
    expect_true(!BatchRunner::is_valid_mebes_filename("METAL1.mebes"), "5-char ext should fail");
    expect_true(!BatchRunner::is_valid_mebes_filename("METAL1.1"), "1-char ext should fail");

    std::string formatted = BatchRunner::format_mebes_filename("very_long_metal_layer_name", "01");
    expect_true(BatchRunner::is_valid_mebes_filename(formatted), "Formatted name must satisfy 12.2");
    expect_true(formatted == "VERY_LONG_ME.01", "Formatted name should truncate to 12 chars + .01");

    // 2. Parse Job Deck (.jb) text
    const std::string jb_text =
        "# Sample MEBES Job Deck\n"
        "TITLE TEST_RETICLE\n"
        "PLATESIZE 6\n"
        "MODE 5\n"
        "ADDRESS 0.001\n"
        "ROW 1\n"
        "  PATTERN MASK_M1.01 (100.5, 200.0) LABEL METAL1\n"
        "  ARRAY   MASK_V1.02 0 0 2 3 1000 1500\n"
        "ENDROW\n";

    JobDeck deck = JobDeckParser::parse_text(jb_text, ".");
    expect_true(deck.title == "TEST_RETICLE", "Job Deck title parsed");
    expect_near(deck.plate_size_um, 152400.0, 1e-3, "6-inch plate size = 152400 um");
    expect_true(deck.placements.size() == 2, "Job Deck should parse 2 placements");
    if (deck.placements.size() == 2) {
        expect_true(deck.placements[0].pattern_file == "MASK_M1.01", "First pattern file");
        expect_near(deck.placements[0].x_um, 100.5, 1e-6, "First pattern X");
        expect_near(deck.placements[0].y_um, 200.0, 1e-6, "First pattern Y");
        expect_true(deck.placements[1].cols == 2 && deck.placements[1].rows == 3, "Array 2x3");
        expect_near(deck.placements[1].pitch_x_um, 1000.0, 1e-6, "Array pitch X");
        expect_near(deck.placements[1].pitch_y_um, 1500.0, 1e-6, "Array pitch Y");
    }
}

void test_oasis_roundtrip() {
    OasisDocument doc;
    doc.top_cell = "EXPORT_TOP";
    doc.unit_per_um = 1000.0;

    // 1. Axis-aligned rectangle on layer 1:0 (10 um x 20 um = 200 um^2)
    Polygon rect;
    rect.layer = 1;
    rect.datatype = 0;
    rect.vertices = {{0.0, 0.0}, {10.0, 0.0}, {10.0, 20.0}, {0.0, 20.0}};
    doc.polygons.push_back(rect);

    // 2. General slanted trapezoid on layer 2:5 (base 10, top 14, height 5 -> area = 60 um^2)
    Polygon trap;
    trap.layer = 2;
    trap.datatype = 5;
    trap.vertices = {{5.0, 2.0}, {15.0, 2.0}, {17.0, 7.0}, {3.0, 7.0}};
    doc.polygons.push_back(trap);

    std::ostringstream oss(std::ios::binary);
    OasisIO::write_stream(oss, doc);
    std::string bytes = oss.str();

    expect_true(bytes.size() > 20, "OASIS binary should be non-empty");
    expect_true(bytes.rfind("%SEMI-OASIS\r\n", 0) == 0, "OASIS magic header must match SEMI P39");

    std::istringstream iss(bytes, std::ios::binary);
    OasisDocument decoded = OasisIO::read_stream(iss);
    expect_true(decoded.top_cell == "EXPORT_TOP", "OASIS cell name preserved");
    expect_near(decoded.unit_per_um, 1000.0, 1e-6, "OASIS unit preserved");
    expect_true(decoded.polygons.size() == 2, "OASIS polygon count preserved");

    double total_area = 0.0;
    for (const auto& p : decoded.polygons) total_area += p.area();
    expect_near(total_area, 260.0, 1e-4, "OASIS roundtrip total area preserved");
    if (decoded.polygons.size() == 2) {
        expect_true(decoded.polygons[0].layer == 1 && decoded.polygons[0].datatype == 0,
                    "OASIS layer 1:0 preserved");
        expect_true(decoded.polygons[1].layer == 2 && decoded.polygons[1].datatype == 5,
                    "OASIS layer 2:5 preserved");
    }
}

void test_density_report() {
    // 100x100 um chip with two 50x50 um squares (quadrants BL and TR) -> exactly 50% global density
    Polygon p1;
    p1.layer = 1; p1.datatype = 0;
    p1.vertices = {{0, 0}, {50, 0}, {50, 50}, {0, 50}};

    Polygon p2;
    p2.layer = 2; p2.datatype = 0;
    p2.vertices = {{50, 50}, {100, 50}, {100, 100}, {50, 100}};

    auto rep = DensityAnalyzer::analyze("test_chip.gds", {p1, p2}, 2);
    expect_near(rep.chip_area_um2, 10000.0, 1e-6, "Chip area should be 10000 um^2");
    expect_near(rep.total_pattern_area_um2, 5000.0, 1e-6, "Pattern area should be 5000 um^2");
    expect_near(rep.global_density_pct, 50.0, 1e-6, "Global density should be 50%");
    expect_near(rep.local_min_pct, 0.0, 1e-6, "Min local 2x2 density should be 0%");
    expect_near(rep.local_max_pct, 100.0, 1e-6, "Max local 2x2 density should be 100%");

    std::string txt = DensityAnalyzer::format_text_report(rep);
    expect_true(txt.find("Global Density   : 50.00 %") != std::string::npos,
                "Text report should contain Global Density 50.00 %");
    expect_true(txt.find("Local Density Matrix") != std::string::npos,
                "Text report should contain Local Density Matrix");

    // Fixed µm window test: 28x38 um fully filled rectangle with 10x10 um window -> 3x4 tiles, all 100%
    Polygon full_rect;
    full_rect.layer = 1; full_rect.datatype = 0;
    full_rect.vertices = {{0, 0}, {28, 0}, {28, 38}, {0, 38}};
    auto rep_um = DensityAnalyzer::analyze("full_chip.gds", {full_rect}, 16, 10.0, 10.0);
    expect_true(rep_um.fixed_window_mode, "Should be in fixed window mode");
    expect_true(rep_um.grid_cols == 3 && rep_um.grid_rows == 4, "28x38 um with 10um window should yield 3x4 tiles");
    expect_near(rep_um.cell_width_um, 10.0, 1e-6, "Cell width should be 10 um");
    expect_near(rep_um.cell_height_um, 10.0, 1e-6, "Cell height should be 10 um");
    expect_near(rep_um.local_min_pct, 100.0, 1e-6, "Edge-clipped full rectangle should have 100% min density");
    expect_near(rep_um.local_max_pct, 100.0, 1e-6, "Edge-clipped full rectangle should have 100% max density");
    std::string txt_um = DensityAnalyzer::format_text_report(rep_um);
    expect_true(txt_um.find("Fixed Window, 3 x 4 tiles") != std::string::npos,
                "Report should indicate Fixed Window and 3 x 4 tiles");
}

void test_mask_scale_4x_and_mirror() {
    const auto tmp_dir = std::filesystem::temp_directory_path() / "fracturing_4x_test";
    std::filesystem::remove_all(tmp_dir);
    std::filesystem::create_directories(tmp_dir);
    const std::string gds_path = (tmp_dir / "wafer_1x.gds").string();
    const std::string mebes_path = (tmp_dir / "MASK_4X.01").string();

    {
        std::ofstream ofs(gds_path, std::ios::binary | std::ios::trunc);
        GdsTestWriter w(ofs);
        w.write_header(600);
        w.write_bgnlib();
        w.write_libname("WAFER1X");
        w.write_units(1e-3, 1e-9);
        w.write_bgnstr();
        w.write_strname("TOP");
        // 100 nm x 200 nm rectangle at (10, 20) -> 1X area = 20000 nm^2
        w.write_boundary(1, 0, {{10, 20}, {110, 20}, {110, 220}, {10, 220}, {10, 20}});
        w.write_endstr();
        w.write_endlib();
    }

    ConversionConfig cfg;
    cfg.input_gds_path = gds_path;
    cfg.output_mebes_path = mebes_path;
    cfg.mode = MebesMode::Mode5;
    cfg.address_unit_um = 0.001; // 1 nm
    cfg.scale = 4.0;             // 4X ASML Reticle scale
    cfg.mirror_x = true;         // Horizontal chrome-side mirror
    cfg.stripe_height = 1024;

    auto report = GdsToMebesPipeline::convert(cfg);
    // 4X area = 16 * 20000 = 320000 AU^2
    expect_near(report.output_area_au2, 320000.0, 1.0, "4X scaled MEBES area must be 16x Wafer 1X area");
    // Mirrored X range: [10, 110] * (-4) = [-440, -40] -> origin_x = -440
    expect_true(report.mebes.header.origin_x == -440, "Mirror X + 4X origin_x should be -440 AU");
    expect_true(report.mebes.header.width_au == 400, "4X width should be 400 AU");
    expect_true(report.mebes.header.height_au == 800, "4X height should be 800 AU");

    std::filesystem::remove_all(tmp_dir);
}

void test_bias_and_offgrid_qa() {
    const auto tmp_dir = std::filesystem::temp_directory_path() / "fracturing_bias_qa_test";
    std::filesystem::remove_all(tmp_dir);
    std::filesystem::create_directories(tmp_dir);
    const std::string gds_path = (tmp_dir / "bias_qa.gds").string();
    const std::string mebes_path = (tmp_dir / "BIAS_QA.01").string();

    {
        std::ofstream ofs(gds_path, std::ios::binary | std::ios::trunc);
        GdsTestWriter w(ofs);
        w.write_header(600);
        w.write_bgnlib();
        w.write_libname("BIASQA");
        // 1 dbu = 0.0005 um (0.5 nm) so odd dbu coordinates are half-AU off-grid on 0.001 um MEBES grid
        w.write_units(5e-4, 5e-10);
        w.write_bgnstr();
        w.write_strname("TOP");
        // 10 um x 10 um square at (0.0005, 0.0005) um -> dbu (1, 1) to (20001, 20001)
        w.write_boundary(1, 0, {{1, 1}, {20001, 1}, {20001, 20001}, {1, 20001}, {1, 1}});
        w.write_endstr();
        w.write_endlib();
    }

    ConversionConfig cfg;
    cfg.input_gds_path = gds_path;
    cfg.output_mebes_path = mebes_path;
    cfg.mode = MebesMode::Mode5;
    cfg.address_unit_um = 0.001; // 1 nm AU
    cfg.bias_um = 0.1;           // +0.1 um per side -> 10.2 x 10.2 um = 104.04 um^2 = 104,040,000 AU^2
    cfg.stripe_height = 2048;

    auto report = GdsToMebesPipeline::convert(cfg);
    // Vertices at -99.5 AU and +10100.5 AU snap via llround to -100 AU and +10101 AU -> 10201 x 10201 = 104,060,401 AU^2
    expect_near(report.output_area_au2, 104060401.0, 1.0, "+0.1 um bias on half-AU off-grid 10x10 um square");
    expect_true(report.offgrid_vertex_count == 4, "4 vertices at 0.5 nm on 1 nm AU grid should be flagged off-grid");
    expect_near(report.max_offgrid_nm, 0.5, 0.05, "Max off-grid error should be ~0.5 nm");

    // Also test exact on-grid +0.1 um bias (0..10 um -> -0.1..10.1 um = 10.2x10.2 um = 104,040,000 AU^2, 0 off-grid)
    const std::string gds_ongrid = (tmp_dir / "bias_ongrid.gds").string();
    {
        std::ofstream ofs(gds_ongrid, std::ios::binary | std::ios::trunc);
        GdsTestWriter w(ofs);
        w.write_header(600);
        w.write_bgnlib();
        w.write_libname("ONGRID");
        w.write_units(1e-3, 1e-9);
        w.write_bgnstr();
        w.write_strname("TOP");
        w.write_boundary(1, 0, {{0, 0}, {10000, 0}, {10000, 10000}, {0, 10000}, {0, 0}});
        w.write_endstr();
        w.write_endlib();
    }
    cfg.input_gds_path = gds_ongrid;
    auto report_on = GdsToMebesPipeline::convert(cfg);
    expect_near(report_on.output_area_au2, 104040000.0, 1.0, "On-grid +0.1 um bias on 10x10 um must yield exact 104,040,000 AU^2");
    expect_true(report_on.offgrid_vertex_count == 0, "On-grid polygon must report 0 off-grid vertices");

    std::filesystem::remove_all(tmp_dir);
}

void test_pg_work_m1() {
    // 1. Official NIST FIPS 180-4 SHA-256 vector for "abc"
    const uint8_t abc[3] = {'a', 'b', 'c'};
    const std::string sha_abc = PgWorkEngine::sha256_bytes(abc, 3);
    expect_true(sha_abc == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad",
                "SHA-256('abc') must match FIPS 180-4 vector");

    // 2. Stage 1: Incoming DB Tape-in QA on GDS
    const auto tmp_dir = std::filesystem::temp_directory_path() / "fracturing_pg_m1_test";
    std::filesystem::remove_all(tmp_dir);
    std::filesystem::create_directories(tmp_dir);
    const std::string gds_path = (tmp_dir / "tapein_chip.gds").string();
    {
        std::ofstream ofs(gds_path, std::ios::binary | std::ios::trunc);
        GdsTestWriter w(ofs);
        w.write_header(600);
        w.write_bgnlib();
        w.write_libname("TAPEIN");
        w.write_units(1e-3, 1e-9);
        w.write_bgnstr();
        w.write_strname("CHIP_TOP");
        // 5000 x 6000 um chip outline on layer 1:0
        w.write_boundary(1, 0, {{0, 0}, {5000000, 0}, {5000000, 6000000}, {0, 6000000}, {0, 0}});
        w.write_endstr();
        w.write_endlib();
    }

    auto qa = PgWorkEngine::inspect_db(gds_path, 0.001);
    expect_true(qa.passed, "On-grid non-empty GDS should pass Tape-in QA");
    expect_true(qa.sha256_hex.size() == 64, "SHA-256 hex digest must be 64 chars");
    expect_true(qa.top_cell == "CHIP_TOP", "Top cell should be CHIP_TOP");
    expect_near(qa.chip_width_um, 5000.0, 1e-3, "Chip width should be 5000 um");
    expect_near(qa.chip_height_um, 6000.0, 1e-3, "Chip height should be 6000 um");
    expect_true(qa.total_offgrid_vertices == 0, "On-grid DB must have 0 off-grid vertices");
    expect_true(PgWorkEngine::format_tapein_text_report(qa).find("SHA-256 Checksum") != std::string::npos,
                "Tape-in text report must include SHA-256");

    // 3. Stage 2: 6-inch Reticle Shot Map (ASML 4X auto-fit & Out-of-Field check)
    ReticleMapConfig mcfg;
    mcfg.product_name = "DBH_TEST";
    mcfg.revision = "R01";
    mcfg.preset = "asml4x";
    mcfg.scale = 4.0;
    mcfg.chip_w_um = qa.chip_width_um;
    mcfg.chip_h_um = qa.chip_height_um;
    mcfg.scribe_x_um = 80.0;
    mcfg.scribe_y_um = 80.0;
    mcfg.cols = 0; // auto-fit
    mcfg.rows = 0; // auto-fit

    auto mres = PgWorkEngine::compute_reticle_map(mcfg);
    // 4X pitch: 20320 x 24320 um -> floor(104000/20320)=5 cols, floor(132000/24320)=5 rows = 25 dies
    expect_true(mres.cols == 5 && mres.rows == 5 && mres.total_dies == 25,
                "ASML 4X auto-fit for 5x6 mm chip + 80 um scribe must yield 5x5 = 25 dies");
    expect_true(mres.fits_exposure_field && mres.fits_pellicle_zone,
                "Auto-fit 5x5 array must fit exposure field and pellicle zone");
    expect_true(PgWorkEngine::generate_map_sheet_html(mcfg, mres).find("<svg") != std::string::npos,
                "Map sheet HTML must contain inline SVG");
    expect_true(PgWorkEngine::generate_job_deck_text(mcfg, mres).find("ARRAY ") != std::string::npos,
                "Generated Job Deck must contain ARRAY placement");

    // Verify Out-of-Field detection when forcing 10 cols
    mcfg.cols = 10;
    auto mres_oof = PgWorkEngine::compute_reticle_map(mcfg);
    expect_true(!mres_oof.fits_exposure_field, "10 cols at 20.32 mm pitch must fail exposure field check");

    std::filesystem::remove_all(tmp_dir);
}

void test_boolean_xor_and_gds_export() {
    // Two overlapping 10x10 um squares: A=[0..10]x[0..10], B=[5..15]x[0..10]
    Polygon a;
    a.layer = 1; a.datatype = 0;
    a.vertices = {{0, 0}, {10, 0}, {10, 10}, {0, 10}};

    Polygon b;
    b.layer = 2; b.datatype = 0;
    b.vertices = {{5, 0}, {15, 0}, {15, 10}, {5, 10}};

    auto r_xor = BooleanEngine::compute({a}, {b}, BoolOp::Xor, 999, 0);
    auto r_amb = BooleanEngine::compute({a}, {b}, BoolOp::AMinusB, 999, 0);
    auto r_bma = BooleanEngine::compute({a}, {b}, BoolOp::BMinusA, 1000, 0);
    auto r_uni = BooleanEngine::compute({a}, {b}, BoolOp::Union, 10, 0);
    auto r_int = BooleanEngine::compute({a}, {b}, BoolOp::Intersect, 11, 0);
    auto r_same = BooleanEngine::compute({a}, {a}, BoolOp::Xor, 999, 0);

    expect_near(r_xor.total_area_um2, 100.0, 1e-4, "XOR area of shifted 10x10 squares must be 100 um^2");
    expect_near(r_amb.total_area_um2, 50.0, 1e-4, "A-B area must be 50 um^2");
    expect_near(r_bma.total_area_um2, 50.0, 1e-4, "B-A area must be 50 um^2");
    expect_near(r_uni.total_area_um2, 150.0, 1e-4, "Union area must be 150 um^2");
    expect_near(r_int.total_area_um2, 50.0, 1e-4, "Intersect area must be 50 um^2");
    expect_true(r_same.polygons.empty() && r_same.total_area_um2 == 0.0, "Identical polygons XOR must be empty");

    // Roundtrip XOR polygons through real GDSII binary export (GdsWriter -> GdsReader)
    std::ostringstream gds_oss(std::ios::binary);
    GdsWriter::write_stream(gds_oss, r_xor.polygons, "XOR_TOP", 0.001);
    std::string gds_bytes = gds_oss.str();
    expect_true(gds_bytes.size() > 60, "GDSII binary output should be non-empty");

    std::istringstream gds_iss(gds_bytes, std::ios::binary);
    GdsLibrary lib = GdsReader::read_stream(gds_iss);
    FlattenOptions fopts;
    fopts.coordinate_scale = lib.dbu_in_meters * 1e6;
    auto read_back = GdsFlattener::flatten(lib, fopts);
    double rb_area = 0.0;
    for (const auto& p : read_back) {
        expect_true(p.layer == 999 && p.datatype == 0, "Exported XOR GDS layer must be 999:0");
        rb_area += p.area();
    }
    expect_near(rb_area, 100.0, 1e-3, "GDSII roundtrip XOR area must equal 100 um^2");

    // Test BooleanEngine::bias_polygons (+0.5 um on 10x10 -> 11x11 = 121 um^2)
    auto biased = BooleanEngine::bias_polygons({a}, 0.5);
    expect_true(biased.size() == 1, "Bias should produce 1 polygon");
    if (!biased.empty()) {
        expect_near(biased[0].area(), 121.0, 1e-3, "+0.5 um bias on 10x10 square must yield 121 um^2");
    }

    // Test Tone Inversion (14x14 frame minus 10x10 square = 196 - 100 = 96 um^2)
    Polygon frame;
    frame.layer = 1; frame.datatype = 0;
    frame.vertices = {{-2, -2}, {12, -2}, {12, 12}, {-2, 12}};
    auto inv = BooleanEngine::compute({frame}, {a}, BoolOp::AMinusB, 1, 0);
    expect_near(inv.total_area_um2, 96.0, 1e-3, "Tone inversion of 10x10 in 14x14 frame must yield 96 um^2");

    // Test multi-cell GDSII hierarchy export (GdsWriter::write_hierarchy_stream) & hierarchy_depth tracking
    GdsCellDef top_cell;
    top_cell.name = "H_TOP";
    top_cell.polygons = {a};
    top_cell.srefs.push_back(GdsSRefPlacement{"SUB_PATCH", 50.0, 20.0});
    GdsCellDef sub_cell;
    sub_cell.name = "SUB_PATCH";
    Polygon sub_p;
    sub_p.layer = 2; sub_p.datatype = 0;
    sub_p.vertices = {{0, 0}, {4, 0}, {4, 5}, {0, 5}}; // 20 um^2
    sub_cell.polygons = {sub_p};

    std::ostringstream h_out(std::ios::binary);
    GdsWriter::write_hierarchy_stream(h_out, {top_cell, sub_cell}, 0.001);
    std::istringstream h_in(h_out.str(), std::ios::binary);
    GdsLibrary h_lib = GdsReader::read_stream(h_in);
    expect_true(h_lib.structures.size() == 2, "Multi-cell GDSII should contain 2 structures");
    FlattenOptions h_fo;
    h_fo.coordinate_scale = 0.001;
    auto h_flat = GdsFlattener::flatten(h_lib, h_fo);
    expect_true(h_flat.size() == 2, "Flattened hierarchy should have 2 polygons");
    int d0_cnt = 0, d1_cnt = 0;
    for (const auto& p : h_flat) {
        if (p.hierarchy_depth == 0) ++d0_cnt;
        if (p.hierarchy_depth == 1) ++d1_cnt;
    }
    expect_true(d0_cnt == 1 && d1_cnt == 1, "Flattened hierarchy must preserve depth 0 (TOP) and depth 1 (SUB_PATCH)");
}

void test_parallel_boolean_cpu_and_progress() {
    const auto cpu = BooleanEngine::detect_cpu_info();
    expect_true(cpu.logical_cores >= 1, "detect_cpu_info logical_cores must be >= 1");
    expect_true(cpu.available_cores >= 1, "detect_cpu_info available_cores must be >= 1");
    expect_true(cpu.recommended_cores >= 1 && cpu.recommended_cores <= cpu.available_cores,
                "detect_cpu_info recommended_cores must be within [1, available_cores]");

    // Build a 16x16 array of overlapping rectangles + a few slanted polygons (260+ shapes)
    std::vector<Polygon> pa, pb;
    for (int gy = 0; gy < 16; ++gy) {
        for (int gx = 0; gx < 16; ++gx) {
            double x0 = gx * 20.0;
            double y0 = gy * 20.0;
            Polygon p1;
            p1.layer = 1; p1.datatype = 0;
            p1.vertices = {{x0, y0}, {x0 + 10.0, y0}, {x0 + 10.0, y0 + 10.0}, {x0, y0 + 10.0}};
            pa.push_back(p1);

            Polygon p2;
            p2.layer = 2; p2.datatype = 0;
            // Shifted by +5 in X: overlap is 5x10=50, A-only=50, B-only=50 per cell
            p2.vertices = {{x0 + 5.0, y0}, {x0 + 15.0, y0}, {x0 + 15.0, y0 + 10.0}, {x0 + 5.0, y0 + 10.0}};
            pb.push_back(p2);
        }
    }

    BooleanOptions opt1;
    opt1.num_threads = 1;
    auto r1 = BooleanEngine::compute(pa, pb, BoolOp::Xor, 999, 0, opt1);

    int progress_calls = 0;
    double last_pct = 0.0;
    int log_lines = 0;
    BooleanOptions optN;
    optN.num_threads = std::min(4u, cpu.available_cores);
    optN.on_progress = [&](const BooleanProgress& pr) {
        ++progress_calls;
        last_pct = pr.percent;
        if (!pr.message.empty()) ++log_lines;
    };
    auto rN = BooleanEngine::compute(pa, pb, BoolOp::Xor, 999, 0, optN);

    const double expected_xor = 256.0 * 100.0; // 256 cells * (50 A-only + 50 B-only)
    expect_near(r1.total_area_um2, expected_xor, 1e-2, "Single-thread grid XOR area must equal 25600 um^2");
    expect_near(rN.total_area_um2, expected_xor, 1e-2, "Multi-thread grid XOR area must equal 25600 um^2");
    expect_near(r1.total_area_um2, rN.total_area_um2, 1e-4, "1-thread and N-thread XOR areas must match");
    expect_true(progress_calls >= 3, "Progress callback must be invoked multiple times");
    expect_near(last_pct, 100.0, 1e-3, "Final progress percent must reach 100%");
    expect_true(log_lines >= 2, "Progress callback must emit human-readable log messages");

    // Verify 1-pass compute_xor_split matches A-only + B-only
    auto split_res = BooleanEngine::compute_xor_split(pa, pb, 999, 1000, 0, optN);
    expect_true(!split_res.cancelled, "compute_xor_split should not be cancelled");
    expect_near(split_res.a_only.total_area_um2, 256.0 * 50.0, 1e-2, "1-pass XOR A-only area must equal 12800 um^2");
    expect_near(split_res.b_only.total_area_um2, 256.0 * 50.0, 1e-2, "1-pass XOR B-only area must equal 12800 um^2");

    // Verify cancellation flag
    std::atomic<bool> cancel{true};
    BooleanOptions optCancel;
    optCancel.num_threads = 2;
    optCancel.cancel_flag = &cancel;
    auto rc = BooleanEngine::compute(pa, pb, BoolOp::Xor, 999, 0, optCancel);
    expect_true(rc.cancelled, "BooleanEngine::compute must respect cancel_flag");
}

} // namespace

int main() {
    test_ibm_real8_roundtrip();
    test_fracturer_shapes();
    test_stripe_slicing();
    test_end_to_end_gds_to_mebes();
    test_batch_and_scanner();
    test_mebes_12_2_and_job_deck();
    test_oasis_roundtrip();
    test_density_report();
    test_mask_scale_4x_and_mirror();
    test_bias_and_offgrid_qa();
    test_pg_work_m1();
    test_boolean_xor_and_gds_export();
    test_parallel_boolean_cpu_and_progress();

    if (g_failures == 0) {
        std::cout << "All tests passed!\n";
        return 0;
    }
    std::cerr << g_failures << " test(s) failed.\n";
    return 1;
}

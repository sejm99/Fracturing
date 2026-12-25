#pragma once

#include "fracturing/batch_runner.hpp"
#include "fracturing/mebes_reader.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace fracturing {

struct JobDeckPlacement {
    std::string pattern_file;     // 12.2 MEBES filename or relative/absolute path
    std::string resolved_path;    // Resolved path on disk (if found)
    double x_um = 0.0;            // Placement origin X in micrometers
    double y_um = 0.0;            // Placement origin Y in micrometers
    int cols = 1;                 // Array columns
    int rows = 1;                 // Array rows
    double pitch_x_um = 0.0;      // Column pitch in micrometers
    double pitch_y_um = 0.0;      // Row pitch in micrometers
    double angle_deg = 0.0;       // Rotation (0, 90, 180, 270)
    bool mirror_x = false;
    bool mirror_y = false;
    std::string label;            // Optional chip/row label
};

struct JobDeck {
    std::string title = "UNTITLED_JOB";
    std::string directory = ".";  // Directory containing referenced MEBES files
    double plate_size_um = 152400.0; // Standard 6-inch photomask = 152.4 mm = 152400 um
    int mode = 5;
    double address_unit_um = 0.001;
    uint32_t stripe_height = 1024;
    std::vector<JobDeckPlacement> placements;
    std::string raw_text;
};

class JobDeckParser {
public:
    static JobDeck parse_file(const std::string& path);
    static JobDeck parse_text(const std::string& text, const std::string& base_dir = ".");

    // Generates a standard MEBES Job Deck (.jb) text from batch results
    static std::string generate_from_batch(const std::string& title,
                                           const std::vector<BatchJobResult>& results,
                                           const std::string& output_dir = "./mebes_out",
                                           double plate_size_um = 152400.0);
};

} // namespace fracturing

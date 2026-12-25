#pragma once

#include <cstdint>
#include <string>

namespace fracturing {

enum class GuiAppMode {
    All,
    ViewerOnly,
    FractureOnly
};

struct GuiServerOptions {
    uint16_t port = 8765;
    bool open_browser = true;
    GuiAppMode app_mode = GuiAppMode::All;
    std::string initial_gds_path;
    std::string initial_mebes_path;
    std::string initial_job_deck_path;
};

class GuiServer {
public:
    // Starts the local HTTP GUI server on 127.0.0.1 and blocks until shutdown.
    // Returns 0 on clean exit.
    static int run(const GuiServerOptions& opts = {});
};

} // namespace fracturing

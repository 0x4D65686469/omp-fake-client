#include "cli/parser.hpp"
#include "log/logger.hpp"
#include "app/application.hpp"
#include "util/signal.hpp"

#include <cstdio>

int main(int argc, char* argv[]) {

    ofc::util::install_shutdown_handler();

    auto config_opt = ofc::parse_args(argc, argv);
    if (!config_opt) {
        return 1;  // help printed or error
    }

    const auto& cfg = *config_opt;

    // Configure logger before anything else
    auto& log = ofc::Logger::instance();
    log.set_colors(!cfg.no_colors);
    if (cfg.verbose)     log.set_level(ofc::LogLevel::Debug);
    else if (cfg.quiet)  log.set_level(ofc::LogLevel::Warn);
    else                 log.set_level(ofc::LogLevel::Info);

    ofc::Application app(cfg);
    return app.run();
}
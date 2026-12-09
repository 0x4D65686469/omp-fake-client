#pragma once

#include <cstdint>
#include <string>

namespace ofc {

struct Config {
    // Connection
    std::string host;
    std::uint16_t port = 7777;
    std::string nickname;
    std::string password;

    // Client identity
    std::string client_version = "0.3.7-R5";
    int         netgame_version = 4057;
    std::uint32_t gpci_factor = 0x3e9;

    // Behavior
    int  sync_interval_ms = 100;
    int  ping_interval_sec = 3;
    bool print_all_rpcs = false;

    // Auth
    bool use_omp_auth = true;

    // Logging
    bool verbose = false;
    bool quiet = false;
    bool no_colors = false;
};

} // namespace ofc
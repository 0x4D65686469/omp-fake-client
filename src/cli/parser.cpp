#include "cli/parser.hpp"
#include "util/string.hpp"
#include "log/logger.hpp"

#include <cstdio>
#include <string_view>

namespace ofc {

namespace {

void usage(const char* p) {
    std::printf("Usage: %s --host <ip> --nick <name> [options]\n"
                "Run '%s --help' for full options.\n", p, p);
}

} // namespace

void print_help(const char* program) {
    std::printf(
        "omp-fake-client - fake SA-MP / open.mp client\n\n"
        "Usage: %s [options]\n\n"
        "Required:\n"
        "  --host <ip>            Server IP / hostname\n"
        "  --nick <name>          Player nickname (max 24 chars)\n\n"
        "Connection:\n"
        "  --port <port>          Server port (default 7777)\n"
        "  --password <pass>      Server password\n\n"
        "Client identity:\n"
        "  --version <str>        Client version string (default 0.3.7-R5)\n"
        "  --netgame-version <n>  NETGAME_VERSION (default 4057)\n"
        "  --gpci-factor <hex>    GPCI factor (default 0x3e9)\n\n"
        "Behavior:\n"
        "  --sync-ms <ms>         Position sync interval (default 100)\n"
        "  --ping-sec <s>         Scores/pings interval (default 3)\n"
        "  --print-rpcs           Print every RPC ID received\n"
        "  --no-omp-auth          Use raw GPCI instead of OMP AUTH_KEY\n\n"
        "Logging:\n"
        "  --verbose              Debug output\n"
        "  --quiet                Warnings and errors only\n"
        "  --no-colors            Disable ANSI colors\n\n"
        "  --help                 Show this help\n",
        program);
}

std::optional<Config> parse_args(int argc, char* argv[]) {
    Config cfg;
    auto next_val = [&](int& i) -> const char* {
        if (i + 1 >= argc) {
            OFC_LOG_ERROR("Option '%s' needs a value", argv[i]);
            return nullptr;
        }
        return argv[++i];
    };

    for (int i = 1; i < argc; ++i) {
        std::string_view a = argv[i];
        if (a == "--help" || a == "-h") { print_help(argv[0]); return std::nullopt; }
        else if (a == "--host")     { auto v = next_val(i); if (!v) return std::nullopt; cfg.host = v; }
        else if (a == "--port")     { auto v = next_val(i); if (!v) return std::nullopt;
                                      auto p = util::parse_int(v);
                                      if (!p || *p < 1 || *p > 65535) { OFC_LOG_ERROR("bad port"); return std::nullopt; }
                                      cfg.port = static_cast<std::uint16_t>(*p); }
        else if (a == "--nick")     { auto v = next_val(i); if (!v) return std::nullopt; cfg.nickname = v; }
        else if (a == "--password") { auto v = next_val(i); if (!v) return std::nullopt; cfg.password = v; }
        else if (a == "--version")  { auto v = next_val(i); if (!v) return std::nullopt; cfg.client_version = v; }
        else if (a == "--netgame-version") { auto v = next_val(i); if (!v) return std::nullopt;
                                             auto p = util::parse_int(v);
                                             if (!p) return std::nullopt;
                                             cfg.netgame_version = static_cast<int>(*p); }
        else if (a == "--gpci-factor") { auto v = next_val(i); if (!v) return std::nullopt;
                                         auto p = util::parse_hex(v);
                                         if (!p) return std::nullopt;
                                         cfg.gpci_factor = static_cast<std::uint32_t>(*p); }
        else if (a == "--sync-ms")  { auto v = next_val(i); if (!v) return std::nullopt;
                                      auto p = util::parse_int(v);
                                      if (!p || *p < 10) return std::nullopt;
                                      cfg.sync_interval_ms = static_cast<int>(*p); }
        else if (a == "--ping-sec") { auto v = next_val(i); if (!v) return std::nullopt;
                                      auto p = util::parse_int(v);
                                      if (!p || *p < 1) return std::nullopt;
                                      cfg.ping_interval_sec = static_cast<int>(*p); }
        else if (a == "--print-rpcs")  { cfg.print_all_rpcs = true; }
        else if (a == "--no-omp-auth") { cfg.use_omp_auth = false; }
        else if (a == "--verbose")     { cfg.verbose = true; }
        else if (a == "--quiet")       { cfg.quiet = true; }
        else if (a == "--no-colors")   { cfg.no_colors = true; }
        else {
            OFC_LOG_ERROR("Unknown option: %.*s", (int)a.size(), a.data());
            usage(argv[0]);
            return std::nullopt;
        }
    }

    if (cfg.host.empty())     { OFC_LOG_ERROR("--host is required"); usage(argv[0]); return std::nullopt; }
    if (cfg.nickname.empty()) { OFC_LOG_ERROR("--nick is required"); usage(argv[0]); return std::nullopt; }
    if (cfg.nickname.size() > 24) { OFC_LOG_ERROR("nickname too long (max 24)"); return std::nullopt; }

    return cfg;
}

} // namespace ofc
#include "util/signal.hpp"

#include <atomic>

#ifdef _WIN32
#  include <windows.h>
#else
#  include <csignal>
#endif

namespace ofc::util {

namespace {

std::atomic<bool> g_should_shutdown{false};

#ifdef _WIN32

BOOL WINAPI console_ctrl_handler(DWORD event_type) {
    switch (event_type) {
        case CTRL_C_EVENT:
        case CTRL_BREAK_EVENT:
        case CTRL_CLOSE_EVENT:
        case CTRL_LOGOFF_EVENT:
        case CTRL_SHUTDOWN_EVENT:
            g_should_shutdown.store(true, std::memory_order_relaxed);
            return TRUE;   // we handled it
        default:
            return FALSE;
    }
}

#else

void posix_signal_handler(int) {
    g_should_shutdown.store(true, std::memory_order_relaxed);
}

#endif

} // namespace

void install_shutdown_handler() {
#ifdef _WIN32
    SetConsoleCtrlHandler(console_ctrl_handler, TRUE);
#else
    std::signal(SIGINT, posix_signal_handler);
    std::signal(SIGTERM, posix_signal_handler);
#endif
}

bool should_shutdown() noexcept {
    return g_should_shutdown.load(std::memory_order_relaxed);
}

} // namespace ofc::util
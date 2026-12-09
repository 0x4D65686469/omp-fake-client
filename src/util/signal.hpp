#pragma once

namespace ofc::util {

/// Install SIGINT / SIGTERM handler (POSIX). Idempotent.
void install_shutdown_handler();

/// Returns true if a shutdown was requested. Safe to call from any thread.
bool should_shutdown() noexcept;

} // namespace ofc::util
#pragma once

#include "cli/config.hpp"
#include <optional>

namespace ofc {

/// Parse command-line args into Config.
/// Returns std::nullopt on error or when --help was shown.
std::optional<Config> parse_args(int argc, char* argv[]);

/// Print usage/help.
void print_help(const char* program);

} // namespace ofc
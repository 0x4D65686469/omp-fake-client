#pragma once

#include <optional>
#include <string>
#include <string_view>
#include <cstdint>
#include <cstdlib>
#include <cerrno>

namespace ofc::util {

inline std::optional<std::int64_t> parse_int(std::string_view s) noexcept {
    if (s.empty()) return std::nullopt;
    std::string tmp(s);
    char* end = nullptr;
    errno = 0;
    long long v = std::strtoll(tmp.c_str(), &end, 10);
    if (errno != 0 || end == tmp.c_str() || *end != '\0') return std::nullopt;
    return static_cast<std::int64_t>(v);
}

inline std::optional<std::uint64_t> parse_hex(std::string_view s) noexcept {
    if (s.empty()) return std::nullopt;
    std::string tmp(s);
    if (tmp.size() > 2 && tmp[0] == '0' && (tmp[1] == 'x' || tmp[1] == 'X'))
        tmp.erase(0, 2);
    char* end = nullptr;
    errno = 0;
    unsigned long long v = std::strtoull(tmp.c_str(), &end, 16);
    if (errno != 0 || end == tmp.c_str() || *end != '\0') return std::nullopt;
    return static_cast<std::uint64_t>(v);
}

} // namespace ofc::util
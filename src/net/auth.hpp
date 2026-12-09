#pragma once

#include "net/constants.hpp"
#include <cstddef>
#include <cstdint>

namespace ofc::samp::auth {

/// Generate SA-MP GPCI key (max 64 chars incl null).
/// Returns number of chars written (excluding null).
std::size_t generate_gpci(char out[64], std::uint32_t factor) noexcept;

/// Generate open.mp AUTH_KEY response (exactly 40 hex chars).
bool generate_omp_response(const char* challenge, std::size_t challenge_len,
                           char (&out)[auth_response_length + 1]) noexcept;

} // namespace ofc::samp::auth
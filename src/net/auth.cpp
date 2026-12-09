#include "net/auth.hpp"
#include "math/math.hpp"
#include "SAMPRakNet.hpp"

namespace ofc::samp::auth {

std::size_t generate_gpci(char out[64], std::uint32_t factor) noexcept {
    return static_cast<std::size_t>(::gen_gpci(out, factor));
}

bool generate_omp_response(const char* challenge, std::size_t challenge_len,
                           char (&out)[auth_response_length + 1]) noexcept {
    return SAMPRakNet::GenerateAuthResponse(
        challenge,
        static_cast<unsigned int>(challenge_len),
        out);
}

} // namespace ofc::samp::auth
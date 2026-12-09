#include <cmath>
#include <cstring>
#include <cstdint>
#include <utility>
#include <cstdlib>
#include <algorithm>
#include <array>
#include <type_traits>

#include "math/math.hpp"

// Forward declarations
void matrix_vect4_mult(const float matrix[16], const float in[4], float out[4]);
void vect4_copy(const float in[4], float out[4]);

// Helpers
namespace {

constexpr float kNearZeroEps = 0.001f;

inline int near_zero(float v) noexcept
{
    if (!std::isfinite(v))
        return 1;
    return std::fabs(v) < kNearZeroEps;
}

template <std::size_t N>
inline bool all_near_zero(const float (&v)[N]) noexcept
{
    for (std::size_t i = 0; i < N; ++i)
        if (!near_zero(v[i]))
            return false;
    return true;
}

template <std::size_t N>
inline float length_n(const float (&in)[N]) noexcept
{
    float sum = 0.0f;
    for (std::size_t i = 0; i < N; ++i)
        sum += in[i] * in[i];
    return std::sqrt(sum);
}

template <std::size_t N>
inline void normalize_n(const float (&in)[N], float (&out)[N]) noexcept
{
    const float m = length_n(in);
    for (std::size_t i = 0; i < N; ++i)
        out[i] = in[i] / m;
}

} // namespace

// vect2
void vect2_normalize(const float in[2], float out[2])
{
    normalize_n<2>(*reinterpret_cast<const float(*)[2]>(in),
                   *reinterpret_cast<float(*)[2]>(out));
}

float vect2_length(const float in[2])
{
    return length_n<2>(*reinterpret_cast<const float(*)[2]>(in));
}

int vect2_near_zero(const float in[2])
{
    return near_zero(in[0]) && near_zero(in[1]);
}

void vect2_copy(const uint8_t in[2], uint8_t out[2])
{
    std::memcpy(out, in, sizeof(uint8_t) * 2);
}

// vect3
void vect3_zero(float out[3])
{
    out[0] = out[1] = out[2] = 0.0f;
}

void vect3_normalize(const float in[3], float out[3])
{
    normalize_n<3>(*reinterpret_cast<const float(*)[3]>(in),
                   *reinterpret_cast<float(*)[3]>(out));
}

float vect3_length(const float in[3])
{
    return length_n<3>(*reinterpret_cast<const float(*)[3]>(in));
}

void vect3_div(const float in[3], float m, float out[3])
{
    for (int i = 0; i < 3; ++i)
        out[i] = in[i] / m;
}

void vect3_mult(const float in[3], float m, float out[3])
{
    for (int i = 0; i < 3; ++i)
        out[i] = in[i] * m;
}

void vect3_vect3_mult(const float in1[3], const float in2[3], float out[3])
{
    for (int i = 0; i < 3; ++i)
        out[i] = in1[i] * in2[i];
}

void vect3_vect3_add(const float in1[3], const float in2[3], float out[3])
{
    for (int i = 0; i < 3; ++i)
        out[i] = in1[i] + in2[i];
}

void vect3_vect3_sub(const float in1[3], const float in2[3], float out[3])
{
    for (int i = 0; i < 3; ++i)
        out[i] = in1[i] - in2[i];
}

void vect3_invert(const float in[3], float out[3])
{
    for (int i = 0; i < 3; ++i)
        out[i] = -in[i];
}

int vect3_near_zero(const float in[3])
{
    return all_near_zero<3>(*reinterpret_cast<const float(*)[3]>(in)) ? 1 : 0;
}

void vect3_copy(const float in[3], float out[3])
{
    std::memcpy(out, in, sizeof(float) * 3);
}

float vect3_dist(const float in1[3], const float in2[3])
{
    float dist[3];
    vect3_vect3_sub(in1, in2, dist);
    return vect3_length(dist);
}

float vect3_dot_product(const float in1[3], const float in2[3])
{
    return in1[0] * in2[0] + in1[1] * in2[1] + in1[2] * in2[2];
}

void vect3_cross_product(const float in1[3], const float in2[3], float out[3])
{
    out[0] = (in1[1] * in2[2]) - (in2[1] * in1[2]);
    out[1] = (in1[2] * in2[0]) - (in2[2] * in1[0]);
    out[2] = (in1[0] * in2[1]) - (in2[0] * in1[1]);
}

// vect4
int vect4_near_zero(const float in[4])
{
    return all_near_zero<4>(*reinterpret_cast<const float(*)[4]>(in)) ? 1 : 0;
}

void vect4_copy(const uint8_t in[4], uint8_t out[4])
{
    std::memcpy(out, in, sizeof(uint8_t) * 4);
}

void vect4_copy(const float in[4], float out[4])
{
    std::memcpy(out, in, sizeof(float) * 4);
}

// matrix
void matrix_copy(const float in[16], float out[16])
{
    std::memcpy(out, in, sizeof(float) * 16);
}

void matrix_vect4_mult(const float matrix[16], const float in[4], float out[4])
{
    float res[4];
    for (int i = 0; i < 4; ++i)
    {
        res[i] = in[0] * matrix[0 + i] + in[1] * matrix[4 + i]
               + in[2] * matrix[8 + i] + in[3] * matrix[12 + i];
    }
    vect4_copy(res, out);
}

void matrix_vect3_mult(const float matrix[16], const float in[3], float out[3])
{
    const float in4[4] = { in[0], in[1], in[2], 1.0f };
    float out4[4];
    matrix_vect4_mult(matrix, in4, out4);
    vect3_copy(out4, out);
}

void matrix_matrix_mult(const float in1[16], const float in2[16], float out[16])
{
    float res[16];
    for (int i = 0; i < 4; ++i)
    {
        for (int j = 0; j < 4; ++j)
        {
            res[i * 4 + j] =
                  in1[i * 4 + 0] * in2[0 + j]
                + in1[i * 4 + 1] * in2[4 + j]
                + in1[i * 4 + 2] * in2[8 + j]
                + in1[i * 4 + 3] * in2[12 + j];
        }
    }
    matrix_copy(res, out);
}

void matrix_vect3_rotate(const float in[16], const float vect[3], float t, float out[16])
{
    const float x = vect[0], y = vect[1], z = vect[2];
    const float sin_t = std::sin(t), cos_t = std::cos(t);
    const float one_c = 1.0f - cos_t;

    const float matrix[16] =
    {
        cos_t + one_c * x * x,       one_c * x * y - sin_t * z,   one_c * x * z + sin_t * y,   0.0f,
        one_c * y * x + sin_t * z,   cos_t + one_c * y * y,       one_c * y * z - sin_t * x,   0.0f,
        one_c * z * x - sin_t * y,   one_c * z * y + sin_t * x,   cos_t + one_c * z * z,       0.0f,
        0.0f,                        0.0f,                        0.0f,                        1.0f
    };

    float res[16];
    matrix_matrix_mult(in, matrix, res);
    vect4_copy(&in[4 * 3], &res[4 * 3]);
    matrix_copy(res, out);
}

// NOTE: behavior preserved as-is (function only copies, like the original).
void matrix_vect3_switchXY(const float in[16], float out[16])
{
    float res[16];
    vect4_copy(&in[4 * 0], &res[4 * 0]);
    vect4_copy(&in[4 * 1], &res[4 * 1]);
    vect4_copy(&in[4 * 2], &res[4 * 2]);
    vect4_copy(&in[4 * 3], &res[4 * 3]);
    matrix_copy(res, out);
}

void matrix_identity(float out[16])
{
    static const float id[16] =
    {
        1.0f, 0.0f, 0.0f, 0.0f,
        0.0f, 1.0f, 0.0f, 0.0f,
        0.0f, 0.0f, 1.0f, 0.0f,
        0.0f, 0.0f, 0.0f, 1.0f
    };
    matrix_copy(id, out);
}

// Quaternion <-> orthogonal matrix
void GetOrthMatrix(float m00, float m01, float m02,
                   float m10, float m11, float m12,
                   float m20, float m21, float m22,
                   float* fOutW, float* fOutX, float* fOutY, float* fOutZ)
{
    (void)m01; (void)m10;

    auto safe_sqrt_half = [](float sum) {
        if (sum < 0.0f) sum = 0.0f;
        double q = std::sqrt(static_cast<double>(sum)) / 2.0;
        return q < 0.0 ? 0.0 : q;
    };

    double qw = safe_sqrt_half(1.0f + m00 + m11 + m22);
    double qx = safe_sqrt_half(1.0f + m00 - m11 - m22);
    double qy = safe_sqrt_half(1.0f - m00 + m11 - m22);
    double qz = safe_sqrt_half(1.0f - m00 - m11 + m22);

    qx = std::copysign(qx, static_cast<double>(m21 - m12));
    qy = std::copysign(qy, static_cast<double>(m02 - m20));
    qz = std::copysign(qz, static_cast<double>(m10 - m01));

    *fOutW = static_cast<float>(qw);
    *fOutX = static_cast<float>(qx);
    *fOutY = static_cast<float>(qy);
    *fOutZ = static_cast<float>(qz);
}

void MakeOrthMatrix(float fInW, float fInX, float fInY, float fInZ,
                    float* m00, float* m01, float* m02,
                    float* m10, float* m11, float* m12,
                    float* m20, float* m21, float* m22)
{
    const float sqw = fInW * fInW;
    const float sqx = fInX * fInX;
    const float sqy = fInY * fInY;
    const float sqz = fInZ * fInZ;

    *m00 = (sqx - sqy - sqz + sqw);
    *m11 = (-sqx + sqy - sqz + sqw);
    *m22 = (-sqx - sqy + sqz + sqw);

    float tmp1 = fInX * fInY;
    float tmp2 = fInZ * fInW;
    *m10 = 2.0f * (tmp1 + tmp2);
    *m01 = 2.0f * (tmp1 - tmp2);

    tmp1 = fInX * fInZ;
    tmp2 = fInY * fInW;
    *m20 = 2.0f * (tmp1 - tmp2);
    *m02 = 2.0f * (tmp1 + tmp2);

    tmp1 = fInY * fInZ;
    tmp2 = fInX * fInW;
    *m21 = 2.0f * (tmp1 + tmp2);
    *m12 = 2.0f * (tmp1 - tmp2);
}

// BIG_NUM_MUL - gen_gpci
void BIG_NUM_MUL(unsigned long in[5], unsigned long out[6], unsigned long factor)
{
    unsigned long src[5] = { 0 };
    for (int i = 0; i < 5; ++i)
    {
        const unsigned long v = in[4 - i];
        src[i] = (v >> 24)
               | ((v << 8)  & 0x00FF0000UL)
               | ((v >> 8)  & 0x0000FF00UL)
               | (v << 24);
    }

    std::uint64_t carry = 0;
    for (int i = 0; i < 5; ++i)
    {
        const std::uint64_t tmp = static_cast<std::uint64_t>(src[i]) * factor + carry;
        out[i] = static_cast<unsigned long>(tmp & 0xFFFFFFFFULL);
        carry = tmp >> 32;
    }
    out[5] = static_cast<unsigned long>(carry);

    auto* out_bytes = reinterpret_cast<unsigned char*>(out);
    for (int i = 0; i < 12; ++i)
        std::swap(out_bytes[i], out_bytes[23 - i]);
}

int gen_gpci(char buf[64], unsigned long factor)
{
    unsigned char out[6 * 4] = { 0 };

    static constexpr char alphanum[] =
        "0123456789"
        "ABCDEFGHIJKLMNOPQRSTUVWXYZ";

    for (int i = 0; i < 6 * 4; ++i)
        out[i] = static_cast<unsigned char>(alphanum[std::rand() % (sizeof(alphanum) - 1)]);

    BIG_NUM_MUL(reinterpret_cast<unsigned long*>(out),
                reinterpret_cast<unsigned long*>(out),
                factor);

    unsigned int notzero = 0;
    buf[0] = '0'; buf[1] = '\0';

    if (factor == 0)
        return 1;

    int pos = 0;
    for (int i = 0; i < 24; ++i)
    {
        const unsigned char tmp  = out[i] >> 4;
        const unsigned char tmp2 = out[i] & 0x0F;

        if (notzero || tmp)
        {
            buf[pos++] = static_cast<char>((tmp > 9) ? (tmp + 55) : (tmp + 48));
            if (!notzero) notzero = 1;
        }

        if (notzero || tmp2)
        {
            buf[pos++] = static_cast<char>((tmp2 > 9) ? (tmp2 + 55) : (tmp2 + 48));
            if (!notzero) notzero = 1;
        }
    }
    buf[pos] = '\0';

    return pos;
}
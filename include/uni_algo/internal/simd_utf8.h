/* C++ Standard Library wrapper for Unicode Algorithms Implementation.
 * License: Public Domain or MIT - choose whatever you want.
 * See LICENSE.md */

#ifndef UNI_ALGO_INTERNAL_SIMD_UTF8_H_UAIH
#define UNI_ALGO_INTERNAL_SIMD_UTF8_H_UAIH

// Vectorized UTF-8 validation used by una::is_valid_utf8 for longer strings.
//
// The checks follow the lookup method described in
//   John Keiser, Daniel Lemire, "Validating UTF-8 In Less Than One Instruction Per Byte",
//   Software: Practice and Experience 51(5), 2021. https://arxiv.org/abs/2010.03090
// Every byte is checked together with the 3 bytes before it: three 16-entry tables,
// indexed by the high and low half of the previous byte and the high half of the current one,
// give a set of error bits each, and a byte is ill-formed when all three tables agree on an error.
// The second, third and fourth bytes of longer sequences are checked separately.
//
// x86-64: AVX2, chosen at run time (the program also runs on CPUs without it)
// AArch64: NEON (always present)
// Anything else, or UNI_ALGO_DISABLE_SIMD: the portable code in impl/impl_conv.h is used.
// The result is always the same as the portable code; when the text is ill-formed
// the caller runs the portable code to find the position of the error.

#include <cstddef>
#include <cstring>

#include "../config.h"

#if !defined(UNI_ALGO_DISABLE_SIMD)
#  if (defined(__x86_64__) || (defined(_M_X64) && !defined(_M_ARM64EC))) && \
      (defined(__GNUC__) || defined(__clang__) || defined(_MSC_VER))
#    define UNI_ALGO_INTERNAL_SIMD_UTF8_AVX2
#    include <immintrin.h>
#    if defined(_MSC_VER) && !defined(__clang__)
#      include <intrin.h>
#    endif
#  elif defined(__aarch64__) && defined(__ARM_NEON) && (defined(__GNUC__) || defined(__clang__))
#    define UNI_ALGO_INTERNAL_SIMD_UTF8_NEON
#    include <arm_neon.h>
#  endif
#endif

#if defined(UNI_ALGO_INTERNAL_SIMD_UTF8_AVX2) || defined(UNI_ALGO_INTERNAL_SIMD_UTF8_NEON)
#define UNI_ALGO_INTERNAL_SIMD_UTF8

// Intrinsics need raw pointers, casts and C arrays, so the C++ Core Guidelines checks are off here
// NOLINTBEGIN

namespace una::detail::simd {

// Shorter strings are faster with the portable code
inline constexpr std::size_t utf8_min_size = 32;

// Error bits of the lookup tables (one bit can mean two errors that never meet in the same pair)
inline constexpr unsigned char e_short    = 1 << 0; // lead byte not followed by a continuation byte
inline constexpr unsigned char e_long     = 1 << 1; // continuation byte after ASCII
inline constexpr unsigned char e_over3    = 1 << 2; // E0 80..9F (overlong 3-byte form)
inline constexpr unsigned char e_large    = 1 << 3; // F4 90..BF, F5..FF (above U+10FFFF)
inline constexpr unsigned char e_surr     = 1 << 4; // ED A0..BF (surrogates)
inline constexpr unsigned char e_over2    = 1 << 5; // C0, C1 (overlong 2-byte form)
inline constexpr unsigned char e_f0_or_80 = 1 << 6; // F0 80..8F (overlong 4-byte form) or F5..FF 80..8F
inline constexpr unsigned char e_2cont    = 1 << 7; // continuation after continuation (checked separately)
inline constexpr unsigned char e_carry    = e_short | e_long | e_2cont;

// Indexed by the high 4 bits of the previous byte
alignas(16) inline constexpr unsigned char utf8_prev_high[16] = {
    e_long, e_long, e_long, e_long, e_long, e_long, e_long, e_long, // 0xxx ASCII
    e_2cont, e_2cont, e_2cont, e_2cont,                             // 10xx continuation
    e_short | e_over2,                                              // 1100
    e_short,                                                        // 1101
    e_short | e_over3 | e_surr,                                     // 1110
    e_short | e_large | e_f0_or_80                                  // 1111
};
// Indexed by the low 4 bits of the previous byte
alignas(16) inline constexpr unsigned char utf8_prev_low[16] = {
    e_carry | e_over3 | e_over2 | e_f0_or_80, // xxxx0000
    e_carry | e_over2,                        // xxxx0001
    e_carry, e_carry,                         // xxxx0010, xxxx0011
    e_carry | e_large,                        // xxxx0100 (F4)
    e_carry | e_large | e_f0_or_80, e_carry | e_large | e_f0_or_80, e_carry | e_large | e_f0_or_80,
    e_carry | e_large | e_f0_or_80, e_carry | e_large | e_f0_or_80, e_carry | e_large | e_f0_or_80,
    e_carry | e_large | e_f0_or_80, e_carry | e_large | e_f0_or_80,
    e_carry | e_large | e_f0_or_80 | e_surr,  // xxxx1101 (ED)
    e_carry | e_large | e_f0_or_80, e_carry | e_large | e_f0_or_80
};
// Indexed by the high 4 bits of the current byte
alignas(16) inline constexpr unsigned char utf8_cur_high[16] = {
    e_short, e_short, e_short, e_short, e_short, e_short, e_short, e_short, // ASCII
    e_long | e_over2 | e_2cont | e_over3 | e_f0_or_80,                      // 1000
    e_long | e_over2 | e_2cont | e_over3 | e_large,                         // 1001
    e_long | e_over2 | e_2cont | e_surr | e_large,                          // 1010
    e_long | e_over2 | e_2cont | e_surr | e_large,                          // 1011
    e_short, e_short, e_short, e_short                                      // lead bytes
};

#if defined(UNI_ALGO_INTERNAL_SIMD_UTF8_AVX2)

#if defined(__GNUC__) || defined(__clang__)
#  define uaiw_simd_target_avx2 __attribute__((target("avx2")))
#else
#  define uaiw_simd_target_avx2
#endif

inline bool cpu_has_avx2() noexcept
{
#if defined(__AVX2__)
    return true;
#elif defined(_MSC_VER) && !defined(__clang__)
    int r[4] = {};
    __cpuid(r, 0);
    if (r[0] < 7)
        return false;
    __cpuid(r, 1);
    const bool osxsave = (r[2] & (1 << 27)) != 0;
    const bool avx = (r[2] & (1 << 28)) != 0;
    if (!osxsave || !avx || (_xgetbv(0) & 6) != 6) // The OS saves the YMM registers
        return false;
    __cpuidex(r, 7, 0);
    return (r[1] & (1 << 5)) != 0;
#else
    __builtin_cpu_init();
    return __builtin_cpu_supports("avx2") != 0;
#endif
}

inline bool use_avx2() noexcept
{
    static const bool result = cpu_has_avx2();
    return result;
}

// The 32 bytes before `in` shifted in, so that byte i of the result is byte i - N of the stream
template<int N>
uaiw_simd_target_avx2 inline __m256i avx2_prev(__m256i in, __m256i prev) noexcept
{
    return _mm256_alignr_epi8(in, _mm256_permute2x128_si256(prev, in, 0x21), 16 - N);
}

uaiw_simd_target_avx2 inline __m256i avx2_errors(__m256i in, __m256i prev) noexcept
{
    const __m256i low4 = _mm256_set1_epi8(0x0F);
    const __m256i t_prev_high = _mm256_broadcastsi128_si256(_mm_load_si128(reinterpret_cast<const __m128i*>(utf8_prev_high)));
    const __m256i t_prev_low = _mm256_broadcastsi128_si256(_mm_load_si128(reinterpret_cast<const __m128i*>(utf8_prev_low)));
    const __m256i t_cur_high = _mm256_broadcastsi128_si256(_mm_load_si128(reinterpret_cast<const __m128i*>(utf8_cur_high)));

    const __m256i prev1 = avx2_prev<1>(in, prev);
    const __m256i e1 = _mm256_shuffle_epi8(t_prev_high, _mm256_and_si256(_mm256_srli_epi16(prev1, 4), low4));
    const __m256i e2 = _mm256_shuffle_epi8(t_prev_low, _mm256_and_si256(prev1, low4));
    const __m256i e3 = _mm256_shuffle_epi8(t_cur_high, _mm256_and_si256(_mm256_srli_epi16(in, 4), low4));
    const __m256i pair_errors = _mm256_and_si256(_mm256_and_si256(e1, e2), e3);

    // A byte 2 positions after E0..FF or 3 positions after F0..FF must be a continuation byte;
    // such a byte got e_2cont from the pair check above, so xor clears it there and sets it if missing
    const __m256i after3 = _mm256_subs_epu8(avx2_prev<2>(in, prev), _mm256_set1_epi8(static_cast<char>(0xE0 - 0x80)));
    const __m256i after4 = _mm256_subs_epu8(avx2_prev<3>(in, prev), _mm256_set1_epi8(static_cast<char>(0xF0 - 0x80)));
    const __m256i must_continue = _mm256_and_si256(_mm256_or_si256(after3, after4), _mm256_set1_epi8(static_cast<char>(0x80)));

    return _mm256_xor_si256(must_continue, pair_errors);
}

// Non-zero if the last 3 bytes of `prev` start a sequence that needs more bytes
uaiw_simd_target_avx2 inline __m256i avx2_incomplete(__m256i prev) noexcept
{
    const __m256i max_allowed = _mm256_setr_epi8(
        -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
        -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
        static_cast<char>(0xF0 - 1), static_cast<char>(0xE0 - 1), static_cast<char>(0xC0 - 1));
    return _mm256_subs_epu8(prev, max_allowed);
}

uaiw_simd_target_avx2 inline bool avx2_is_valid_utf8(const char* p, std::size_t n) noexcept
{
    __m256i prev = _mm256_setzero_si256();
    __m256i errors = _mm256_setzero_si256();

    std::size_t i = 0;
    for (; n - i >= 64; i += 64)
    {
        const __m256i a = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(p + i));
        const __m256i b = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(p + i + 32));

        if (_mm256_movemask_epi8(_mm256_or_si256(a, b)) == 0)
            errors = _mm256_or_si256(errors, avx2_incomplete(prev)); // ASCII
        else
        {
            errors = _mm256_or_si256(errors, avx2_errors(a, prev));
            errors = _mm256_or_si256(errors, avx2_errors(b, a));
        }
        prev = b;
    }

    // The tail is padded with zeros (ASCII), so a sequence cut by the end of the text is an error
    alignas(32) char tail[64] = {};
    std::memcpy(tail, p + i, n - i);
    const __m256i a = _mm256_load_si256(reinterpret_cast<const __m256i*>(tail));
    const __m256i b = _mm256_load_si256(reinterpret_cast<const __m256i*>(tail + 32));
    errors = _mm256_or_si256(errors, avx2_errors(a, prev));
    errors = _mm256_or_si256(errors, avx2_errors(b, a));

    return _mm256_testz_si256(errors, errors) != 0;
}

#undef uaiw_simd_target_avx2

#elif defined(UNI_ALGO_INTERNAL_SIMD_UTF8_NEON)

template<int N>
inline uint8x16_t neon_prev(uint8x16_t in, uint8x16_t prev) noexcept
{
    return vextq_u8(prev, in, 16 - N);
}

inline uint8x16_t neon_errors(uint8x16_t in, uint8x16_t prev) noexcept
{
    const uint8x16_t low4 = vdupq_n_u8(0x0F);
    const uint8x16_t prev1 = neon_prev<1>(in, prev);
    const uint8x16_t e1 = vqtbl1q_u8(vld1q_u8(utf8_prev_high), vshrq_n_u8(prev1, 4));
    const uint8x16_t e2 = vqtbl1q_u8(vld1q_u8(utf8_prev_low), vandq_u8(prev1, low4));
    const uint8x16_t e3 = vqtbl1q_u8(vld1q_u8(utf8_cur_high), vshrq_n_u8(in, 4));
    const uint8x16_t pair_errors = vandq_u8(vandq_u8(e1, e2), e3);

    // See avx2_errors
    const uint8x16_t after3 = vqsubq_u8(neon_prev<2>(in, prev), vdupq_n_u8(0xE0 - 0x80));
    const uint8x16_t after4 = vqsubq_u8(neon_prev<3>(in, prev), vdupq_n_u8(0xF0 - 0x80));
    const uint8x16_t must_continue = vandq_u8(vorrq_u8(after3, after4), vdupq_n_u8(0x80));

    return veorq_u8(must_continue, pair_errors);
}

inline uint8x16_t neon_incomplete(uint8x16_t prev) noexcept
{
    alignas(16) static constexpr unsigned char max_allowed[16] = {
        0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
        0xF0 - 1, 0xE0 - 1, 0xC0 - 1};
    return vqsubq_u8(prev, vld1q_u8(max_allowed));
}

inline bool neon_is_valid_utf8(const char* p, std::size_t n) noexcept
{
    const unsigned char* s = reinterpret_cast<const unsigned char*>(p);

    uint8x16_t prev = vdupq_n_u8(0);
    uint8x16_t errors = vdupq_n_u8(0);

    std::size_t i = 0;
    for (; n - i >= 64; i += 64)
    {
        const uint8x16_t a = vld1q_u8(s + i);
        const uint8x16_t b = vld1q_u8(s + i + 16);
        const uint8x16_t c = vld1q_u8(s + i + 32);
        const uint8x16_t d = vld1q_u8(s + i + 48);

        if (vmaxvq_u8(vorrq_u8(vorrq_u8(a, b), vorrq_u8(c, d))) < 0x80)
            errors = vorrq_u8(errors, neon_incomplete(prev)); // ASCII
        else
        {
            errors = vorrq_u8(errors, neon_errors(a, prev));
            errors = vorrq_u8(errors, neon_errors(b, a));
            errors = vorrq_u8(errors, neon_errors(c, b));
            errors = vorrq_u8(errors, neon_errors(d, c));
        }
        prev = d;
    }

    // See avx2_is_valid_utf8
    alignas(16) unsigned char tail[64] = {};
    std::memcpy(tail, s + i, n - i);
    for (std::size_t j = 0; j < 64; j += 16)
    {
        const uint8x16_t a = vld1q_u8(tail + j);
        errors = vorrq_u8(errors, neon_errors(a, prev));
        prev = a;
    }

    return vmaxvq_u8(errors) == 0;
}

#endif

// Returns true if [p, p + n) is well-formed UTF-8. Only for n >= utf8_min_size.
inline bool is_valid_utf8(const char* p, std::size_t n, bool& done) noexcept
{
#if defined(UNI_ALGO_INTERNAL_SIMD_UTF8_AVX2)
    if (!use_avx2())
    {
        done = false;
        return false;
    }
    done = true;
    return avx2_is_valid_utf8(p, n);
#else
    done = true;
    return neon_is_valid_utf8(p, n);
#endif
}

} // namespace una::detail::simd

// NOLINTEND

#endif // UNI_ALGO_INTERNAL_SIMD_UTF8_AVX2 || UNI_ALGO_INTERNAL_SIMD_UTF8_NEON

#endif // UNI_ALGO_INTERNAL_SIMD_UTF8_H_UAIH

/* C++ Standard Library wrapper for Unicode Algorithms Implementation.
 * License: Public Domain or MIT - choose whatever you want.
 * See LICENSE.md */

#ifndef UNI_ALGO_INTERNAL_SIMD_GRAPHEME_H_UAIH
#define UNI_ALGO_INTERNAL_SIMD_GRAPHEME_H_UAIH

// Vectorized grapheme cluster boundaries (UAX #29) for the forward UTF-8 grapheme view.
//
// The text is read in windows of 64 bytes. Every code point gets one of a few classes
// (simd_grapheme_classes.h) and each class becomes a 64-bit mask with one bit per byte,
// set at the first byte of the code points of that class. The rules are then evaluated
// for all code points of the window at once with integer operations on these masks:
// - "the code point before" is the mask shifted by one byte, after the bits were spread
//   over the continuation bytes of their code point;
// - the rules that look further back (GB9c: Consonant [Extend Linker]* Linker [Extend Linker]* x Consonant,
//   GB11: ExtPict Extend* ZWJ x ExtPict) need "a run of these classes that started with that class";
//   one addition finds all such runs in the window, because the carry of x + y runs through the ones of x.
// The state at the end of a window comes from the same masks, so the next window
// (or the portable code) continues exactly where this one stopped.
//
// The window is not used, and the portable rules in impl/impl_segment_grapheme.h decide, when:
// the window has ill-formed UTF-8 (the portable iterator decides how to replace it),
// a code point of a class that the masks do not handle (Prepend, Regional_Indicator, Hangul L, V, T),
// or the state before the window needs such a rule. The result is always the same as the portable code.
//
// Classes of the code points: x86-64 with AVX-512 VBMI2 decodes all code points of a window
// with vector instructions and looks them up with gathers (chosen at run time);
// x86-64 with AVX2 and AArch64 NEON make the byte masks with vector instructions and look up
// the code points that are not ASCII one by one. Anything else, or UNI_ALGO_DISABLE_SIMD:
// only the portable code is used.

#include <cstddef>
#include <cstdint>
#include <cstring>

#include "../config.h"

#if !defined(UNI_ALGO_DISABLE_SIMD)
#  if (defined(__x86_64__) || (defined(_M_X64) && !defined(_M_ARM64EC))) && \
      (defined(__GNUC__) || defined(__clang__) || defined(_MSC_VER))
#    define UNI_ALGO_INTERNAL_SIMD_GRAPHEME_X86
#    include <immintrin.h>
#    if defined(_MSC_VER) && !defined(__clang__)
#      include <intrin.h>
#    endif
#  elif defined(__aarch64__) && defined(__ARM_NEON) && (defined(__GNUC__) || defined(__clang__))
#    define UNI_ALGO_INTERNAL_SIMD_GRAPHEME_NEON
#    include <arm_neon.h>
#  endif
#endif

#if defined(UNI_ALGO_INTERNAL_SIMD_GRAPHEME_X86) || defined(UNI_ALGO_INTERNAL_SIMD_GRAPHEME_NEON)
#define UNI_ALGO_INTERNAL_SIMD_GRAPHEME

#include "simd_grapheme_classes.h"
#include "simd_grapheme_data.h"
#include "../impl/impl_segment_grapheme.h"

// Intrinsics need raw pointers, casts and C arrays, so the C++ Core Guidelines checks are off here
// NOLINTBEGIN

namespace una::detail::simd {

// A window reads up to this many bytes from its start
inline constexpr std::size_t grapheme_window_read = 72;

// --------------------------------------------------------------------------------------
// Portable parts
// --------------------------------------------------------------------------------------

inline int grapheme_ctz(std::uint64_t x) noexcept // x != 0
{
#if defined(_MSC_VER) && !defined(__clang__)
    unsigned long r = 0;
    _BitScanForward64(&r, x);
    return static_cast<int>(r);
#else
    return __builtin_ctzll(x);
#endif
}

inline int grapheme_clz(std::uint64_t x) noexcept // x != 0
{
#if defined(_MSC_VER) && !defined(__clang__)
    unsigned long r = 0;
    _BitScanReverse64(&r, x);
    return 63 - static_cast<int>(r);
#else
    return __builtin_clzll(x);
#endif
}

inline unsigned grapheme_class(char32_t c) noexcept
{
    const unsigned block = grapheme_class_stage1[c >> 8];
    const unsigned x = grapheme_class_stage2[block * 128 + ((c & 0xFF) >> 1)];
    return (c & 1) ? (x >> 4) : (x & 0xF);
}

// The window is checked to be well-formed before this is used
inline char32_t grapheme_decode(const unsigned char* s) noexcept
{
    const char32_t b0 = s[0];
    if (b0 < 0x80)
        return b0;
    if (b0 < 0xE0)
        return ((b0 & 0x1F) << 6) | (s[1] & 0x3Fu);
    if (b0 < 0xF0)
        return ((b0 & 0x0F) << 12) | ((s[1] & 0x3Fu) << 6) | (s[2] & 0x3Fu);
    return ((b0 & 0x07) << 18) | ((s[1] & 0x3Fu) << 12) | ((s[2] & 0x3Fu) << 6) | (s[3] & 0x3Fu);
}

// Byte masks of a window, bit i is byte i
struct grapheme_bytes
{
    std::uint64_t high = 0;    // 80..FF
    std::uint64_t cont = 0;    // 80..BF
    std::uint64_t lead2 = 0;   // C2..DF
    std::uint64_t lead3 = 0;   // E0..EF
    std::uint64_t lead4 = 0;   // F0..F4
    std::uint64_t bad = 0;     // C0, C1, F5..FF
    std::uint64_t e0 = 0;      // E0
    std::uint64_t ed = 0;      // ED
    std::uint64_t f0 = 0;      // F0
    std::uint64_t f4 = 0;      // F4
    std::uint64_t a0_bf = 0;   // A0..BF
    std::uint64_t x90_bf = 0;  // 90..BF
    std::uint64_t control = 0; // 00..1F, 7F
    std::uint64_t cr = 0;      // 0D
    std::uint64_t lf = 0;      // 0A
};

// Masks of the classes, a bit is set at the first byte of a code point
struct grapheme_classes
{
    std::uint64_t c[12] = {};
    std::uint64_t cr = 0; // CR is also in gc_ctrl, LF is only needed for GB3 (CR x LF)
    std::uint64_t lf = 0;
};

// Finds the code points of the window and checks that they are well-formed.
// The window is the code points that start in the first 61 bytes, so they all end in the 64 bytes.
// lead: first bytes of these code points, size: bytes of the window.
inline bool grapheme_utf8(const grapheme_bytes& b, std::uint64_t& lead, std::size_t& size) noexcept
{
    lead = ~b.cont & ((std::uint64_t{1} << 61) - 1);

    if (!(lead & 1) || (lead & b.bad))
        return false;

    const std::uint64_t l2 = lead & b.lead2;
    const std::uint64_t l3 = lead & b.lead3;
    const std::uint64_t l4 = lead & b.lead4;
    const std::uint64_t expected = ((l2 | l3 | l4) << 1) | ((l3 | l4) << 2) | (l4 << 3);

    size = static_cast<std::size_t>(64 - grapheme_clz(lead | expected));
    const std::uint64_t in = (size == 64) ? ~std::uint64_t{0} : ((std::uint64_t{1} << size) - 1);

    if ((b.cont & in) != expected)
        return false; // a missing or an extra continuation byte
    if ((((lead & b.e0) << 1) & ~b.a0_bf) || (((lead & b.ed) << 1) & b.a0_bf) ||
        (((lead & b.f0) << 1) & ~b.x90_bf) || (((lead & b.f4) << 1) & b.x90_bf))
        return false; // overlong, surrogate or above U+10FFFF

    return true;
}

// r[i] = seed[i] | (keep[i] & r[i - 1]), r[-1] = carry
// The ones of keep that follow a set bit of r are found with one addition:
// adding the bit at the start of a run of ones clears the whole run.
inline std::uint64_t grapheme_runs(std::uint64_t seed, std::uint64_t keep, bool carry) noexcept
{
    const std::uint64_t r = seed | (carry ? (keep & 1) : 0);
    const std::uint64_t fill = keep & ~r;
    const std::uint64_t start = (r << 1) & fill;
    return r | (fill & ~(fill + start));
}

inline bool grapheme_state_ok(const impl_segment_grapheme_state* st) noexcept
{
    // The rules for these need the portable code
    if (st->state == state_segment_grapheme_begin)
        return false;
    const type_codept p = segment_grapheme_prop(st->prev_cp_prop);
    return p != prop_GB_Prepend && p != prop_GB_L;
}

// Evaluates the rules for the window. Returns the boundaries (bit i: a boundary before byte i)
// and updates the state to the state after the last code point of the window.
inline std::uint64_t grapheme_rules(const grapheme_classes& k,
                                    std::uint64_t lead, std::size_t size,
                                    impl_segment_grapheme_state* st) noexcept
{
    const std::uint64_t in = (size == 64) ? ~std::uint64_t{0} : ((std::uint64_t{1} << size) - 1);
    const std::uint64_t cont = ~lead & in;

    const std::uint64_t plain = k.c[gc_plain] | k.c[gc_lv] | k.c[gc_lvt];
    const std::uint64_t ctrl = k.c[gc_ctrl];
    const std::uint64_t ext = k.c[gc_ext] | k.c[gc_ext_link] | k.c[gc_ext_cb];
    const std::uint64_t zwj = k.c[gc_zwj];
    const std::uint64_t cons = k.c[gc_cons];
    const std::uint64_t ep = k.c[gc_ep];
    const std::uint64_t linker = k.c[gc_ext_link];
    const std::uint64_t incb_ext = k.c[gc_ext_cb] | k.c[gc_zwj];

    const type_codept prev = segment_grapheme_prop(st->prev_cp_prop);
    const bool in_ctrl = prev == prop_GB_Control || prev == prop_GB_LF || prev == prop_GB_CR;
    const bool in_cr = prev == prop_GB_CR;
    const bool in_linker = st->InCB_Linker;
    const bool in_ep = st->state == state_segment_grapheme_EP;
    const bool in_ep_zwj = st->state == state_segment_grapheme_EP_ZWJ;

    // A bit of a code point is spread over its continuation bytes,
    // so (x << 1) at the first byte of a code point is x of the code point before it
    const std::uint64_t ctrl_all = grapheme_runs(ctrl, cont, false);
    // GB9c: after Linker, or after Linker followed by InCB=Extend or Linker
    const std::uint64_t linked = grapheme_runs(linker, incb_ext | linker | cont, in_linker);
    // GB11: after ExtPict Extend*
    const std::uint64_t ep_ext = grapheme_runs(ep, ext | cont, in_ep);
    // GB11: after ExtPict Extend* ZWJ
    const std::uint64_t ep_zwj = grapheme_runs(zwj & ((ep_ext << 1) | (in_ep ? 1 : 0)), cont, false);

    const std::uint64_t after_ctrl = (ctrl_all << 1) | (in_ctrl ? 1 : 0);             // GB4
    const std::uint64_t after_linker = (linked << 1) | (in_linker ? 1 : 0);           // GB9c
    const std::uint64_t after_ep_zwj = (ep_zwj << 1) | (in_ep_zwj ? 1 : 0);           // GB11

    // GB4, GB5, GB999 for these classes; GB9 and GB9a otherwise (Extend, ZWJ and SpacingMark never break)
    const std::uint64_t breaks = lead & (after_ctrl | ctrl | plain |
                                         (cons & ~after_linker) | (ep & ~after_ep_zwj)) &
                                 ~(k.lf & ((k.cr << 1) | (in_cr ? 1 : 0))); // GB3

    // The state after the last code point. The forward rules only look at the property
    // of the code point before when it is CR, LF, Control, Prepend or Hangul, so the property
    // is stored only for these (the others are the same as Other there, and prev_cp is not used).
    const int last = 63 - grapheme_clz(lead);
    const std::uint64_t bit = std::uint64_t{1} << last;

    st->prev_cp = 0;
    st->prev_cp_prop = (k.cr & bit) ? prop_GB_CR : (ctrl & bit) ? prop_GB_Control : (k.c[gc_lv] & bit) ? prop_GB_LV :
                       (k.c[gc_lvt] & bit) ? prop_GB_LVT : 0;
    st->InCB_Linker = (linked & bit) != 0;
    if (ep_ext & bit)
        st->state = state_segment_grapheme_EP;
    else if (ep_zwj & bit)
        st->state = state_segment_grapheme_EP_ZWJ;
    else
        st->state = state_segment_grapheme_continue;

    return breaks;
}

// A window of ASCII only
inline std::uint64_t grapheme_ascii(const grapheme_bytes& b, grapheme_classes& k, impl_segment_grapheme_state* st) noexcept
{
    k.c[gc_ctrl] = b.control;
    k.c[gc_plain] = ~b.control;
    k.cr = b.cr;
    k.lf = b.lf;
    return grapheme_rules(k, ~std::uint64_t{0}, 64, st);
}

// The classes of the code points that are not ASCII, one by one
inline void grapheme_lookup(const unsigned char* p, std::uint64_t lead, grapheme_classes& k) noexcept
{
    while (lead)
    {
        const int i = grapheme_ctz(lead);
        lead &= lead - 1;
        k.c[grapheme_class(grapheme_decode(p + i))] |= std::uint64_t{1} << i;
    }
}

// Window of mixed ASCII and other code points, classes of the others found one by one
inline bool grapheme_window_scalar(const unsigned char* p, const grapheme_bytes& b, grapheme_classes& k,
                                   impl_segment_grapheme_state* st, std::uint64_t& bounds, std::size_t& size) noexcept
{
    std::uint64_t lead = 0;
    if (!grapheme_utf8(b, lead, size))
        return false;

    const std::uint64_t ascii = lead & ~b.high;

    grapheme_lookup(p, lead & b.high, k);
    if (k.c[gc_spec])
        return false;
    k.c[gc_ctrl] |= ascii & b.control;
    k.c[gc_plain] |= ascii & ~b.control;
    k.cr = ascii & b.cr;
    k.lf = ascii & b.lf;

    bounds = grapheme_rules(k, lead, size, st);
    return true;
}

#if defined(UNI_ALGO_INTERNAL_SIMD_GRAPHEME_X86)

// --------------------------------------------------------------------------------------
// x86-64
// --------------------------------------------------------------------------------------

// With AVX-512 the compiler can give local variables 64-byte alignment, which the fake stack
// of AddressSanitizer (detect_stack_use_after_return) does not keep, so these functions are
// not instrumented by it. They only read the 72 bytes that the caller checked.
#if defined(__GNUC__) || defined(__clang__)
#  define uaiw_simd_no_asan __attribute__((no_sanitize("address")))
#elif defined(_MSC_VER)
#  define uaiw_simd_no_asan __declspec(no_sanitize_address)
#else
#  define uaiw_simd_no_asan
#endif

#if defined(__GNUC__) || defined(__clang__)
#  define uaiw_simd_target_g_avx2 __attribute__((target("avx2,popcnt")))
#  define uaiw_simd_target_g_avx512 __attribute__((target("avx2,popcnt,bmi2,avx512f,avx512bw,avx512vbmi,avx512vbmi2")))
#else
#  define uaiw_simd_target_g_avx2
#  define uaiw_simd_target_g_avx512
#endif

// 0: none, 1: AVX2, 2: AVX-512 VBMI2
inline int grapheme_cpu_level() noexcept
{
#if defined(_MSC_VER) && !defined(__clang__)
    int r[4] = {};
    __cpuid(r, 0);
    if (r[0] < 7)
        return 0;
    __cpuid(r, 1);
    const bool osxsave = (r[2] & (1 << 27)) != 0;
    const bool avx = (r[2] & (1 << 28)) != 0;
    if (!osxsave || !avx)
        return 0;
    const unsigned long long xcr0 = _xgetbv(0);
    if ((xcr0 & 6) != 6) // The OS saves the YMM registers
        return 0;
    __cpuidex(r, 7, 0);
    if ((r[1] & (1 << 5)) == 0) // AVX2
        return 0;
    const bool avx512 = (xcr0 & 0xE6) == 0xE6 &&   // and the ZMM and mask registers
                        (r[1] & (1 << 16)) != 0 && // AVX512F
                        (r[1] & (1 << 30)) != 0 && // AVX512BW
                        (r[1] & (1 << 8)) != 0 &&  // BMI2
                        (r[2] & (1 << 1)) != 0 &&  // AVX512VBMI
                        (r[2] & (1 << 6)) != 0;    // AVX512VBMI2
    return avx512 ? 2 : 1;
#else
    __builtin_cpu_init();
    if (!__builtin_cpu_supports("avx2"))
        return 0;
    if (__builtin_cpu_supports("avx512f") && __builtin_cpu_supports("avx512bw") &&
        __builtin_cpu_supports("avx512vbmi") && __builtin_cpu_supports("avx512vbmi2") &&
        __builtin_cpu_supports("bmi2"))
        return 2;
    return 1;
#endif
}

inline int grapheme_level() noexcept
{
    static const int level = grapheme_cpu_level();
    return level;
}

uaiw_simd_target_g_avx2 inline std::uint64_t avx2_mask(__m256i a, __m256i b) noexcept
{
    return (static_cast<std::uint64_t>(static_cast<std::uint32_t>(_mm256_movemask_epi8(b))) << 32) |
           static_cast<std::uint32_t>(_mm256_movemask_epi8(a));
}

// Bytes in [lo, hi], unsigned
uaiw_simd_target_g_avx2 inline __m256i avx2_range(__m256i x, unsigned char lo, unsigned char hi) noexcept
{
    const __m256i d = _mm256_sub_epi8(x, _mm256_set1_epi8(static_cast<char>(lo)));
    return _mm256_cmpeq_epi8(_mm256_min_epu8(d, _mm256_set1_epi8(static_cast<char>(hi - lo))), d);
}

uaiw_simd_target_g_avx2 inline std::uint64_t avx2_range64(__m256i a, __m256i b, unsigned char lo, unsigned char hi) noexcept
{
    return avx2_mask(avx2_range(a, lo, hi), avx2_range(b, lo, hi));
}

uaiw_simd_target_g_avx2 uaiw_simd_no_asan inline bool avx2_grapheme_window(const unsigned char* p, impl_segment_grapheme_state* st,
                                                                            std::uint64_t& bounds, std::size_t& size) noexcept
{
    const __m256i a = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(p));
    const __m256i b = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(p + 32));

    grapheme_bytes m;
    grapheme_classes k;
    m.high = avx2_mask(a, b);
    m.control = avx2_range64(a, b, 0x00, 0x1F) | avx2_range64(a, b, 0x7F, 0x7F);
    m.cr = avx2_range64(a, b, 0x0D, 0x0D);
    m.lf = avx2_range64(a, b, 0x0A, 0x0A);

    if (m.high == 0)
    {
        size = 64;
        bounds = grapheme_ascii(m, k, st);
        return true;
    }

    m.cont = avx2_range64(a, b, 0x80, 0xBF);
    m.lead2 = avx2_range64(a, b, 0xC2, 0xDF);
    m.lead3 = avx2_range64(a, b, 0xE0, 0xEF);
    m.lead4 = avx2_range64(a, b, 0xF0, 0xF4);
    m.bad = avx2_range64(a, b, 0xC0, 0xC1) | avx2_range64(a, b, 0xF5, 0xFF);
    m.e0 = avx2_range64(a, b, 0xE0, 0xE0);
    m.ed = avx2_range64(a, b, 0xED, 0xED);
    m.f0 = avx2_range64(a, b, 0xF0, 0xF0);
    m.f4 = avx2_range64(a, b, 0xF4, 0xF4);
    m.a0_bf = avx2_range64(a, b, 0xA0, 0xBF);
    m.x90_bf = avx2_range64(a, b, 0x90, 0xBF);

    return grapheme_window_scalar(p, m, k, st, bounds, size);
}

uaiw_simd_target_g_avx512 inline std::uint64_t avx512_range(__m512i x, unsigned char lo, unsigned char hi) noexcept
{
    return _mm512_cmple_epu8_mask(_mm512_sub_epi8(x, _mm512_set1_epi8(static_cast<char>(lo))),
                                  _mm512_set1_epi8(static_cast<char>(hi - lo)));
}

// Without optimization GCC defines the gather intrinsics as macros that pass the
// 0xFFFF mask to a builtin taking a signed short, which -Wsign-conversion reports
#if defined(__GNUC__) && !defined(__clang__)
#  pragma GCC diagnostic push
#  pragma GCC diagnostic ignored "-Wsign-conversion"
#endif
uaiw_simd_target_g_avx512 uaiw_simd_no_asan inline bool avx512_grapheme_window(const unsigned char* p, impl_segment_grapheme_state* st,
                                                                                std::uint64_t& bounds, std::size_t& size) noexcept
{
    const __m512i w = _mm512_loadu_si512(p);

    grapheme_bytes m;
    grapheme_classes k;
    m.high = _mm512_movepi8_mask(w);
    m.control = avx512_range(w, 0x00, 0x1F) | _mm512_cmpeq_epi8_mask(w, _mm512_set1_epi8(static_cast<char>(0x7F)));
    m.cr = _mm512_cmpeq_epi8_mask(w, _mm512_set1_epi8(static_cast<char>(0x0D)));
    m.lf = _mm512_cmpeq_epi8_mask(w, _mm512_set1_epi8(static_cast<char>(0x0A)));

    if (m.high == 0)
    {
        size = 64;
        bounds = grapheme_ascii(m, k, st);
        return true;
    }

    m.cont = avx512_range(w, 0x80, 0xBF);
    m.lead2 = avx512_range(w, 0xC2, 0xDF);
    m.lead3 = avx512_range(w, 0xE0, 0xEF);
    m.lead4 = avx512_range(w, 0xF0, 0xF4);
    m.bad = avx512_range(w, 0xC0, 0xC1) | avx512_range(w, 0xF5, 0xFF);
    m.e0 = _mm512_cmpeq_epi8_mask(w, _mm512_set1_epi8(static_cast<char>(0xE0)));
    m.ed = _mm512_cmpeq_epi8_mask(w, _mm512_set1_epi8(static_cast<char>(0xED)));
    m.f0 = _mm512_cmpeq_epi8_mask(w, _mm512_set1_epi8(static_cast<char>(0xF0)));
    m.f4 = _mm512_cmpeq_epi8_mask(w, _mm512_set1_epi8(static_cast<char>(0xF4)));
    m.a0_bf = avx512_range(w, 0xA0, 0xBF);
    m.x90_bf = avx512_range(w, 0x90, 0xBF);

    std::uint64_t lead = 0;
    if (!grapheme_utf8(m, lead, size))
        return false;

    const std::uint64_t ascii = lead & ~m.high;

    const std::uint64_t other = lead & m.high;
    const int count = static_cast<int>(_mm_popcnt_u64(other));

    if (count <= 4)
    {
        // A few code points are faster one by one (measured)
        grapheme_lookup(p, other, k);
        if (k.c[gc_spec])
            return false;
        k.c[gc_ctrl] |= ascii & m.control;
        k.c[gc_plain] |= ascii & ~m.control;
        k.cr = ascii & m.cr;
        k.lf = ascii & m.lf;

        bounds = grapheme_rules(k, lead, size, st);
        return true;
    }

    // The first bytes of the code points that are not ASCII and the 3 bytes after each,
    // packed together: lane j of these is code point j
    __m512i b0 = _mm512_maskz_compress_epi8(other, w);
    __m512i b1 = _mm512_maskz_compress_epi8(other, _mm512_loadu_si512(p + 1));
    __m512i b2 = _mm512_maskz_compress_epi8(other, _mm512_loadu_si512(p + 2));
    __m512i b3 = _mm512_maskz_compress_epi8(other, _mm512_loadu_si512(p + 3));

    const __m512i zero = _mm512_setzero_si512();
    const __m512i low6 = _mm512_set1_epi32(0x3F);
    const __m512i low8 = _mm512_set1_epi32(0xFF);
    __m512i classes = zero;

    const __m512i t0 = _mm512_load_si512(grapheme_class_stage1);
    const __m512i t1 = _mm512_load_si512(grapheme_class_stage1 + 64);
    const __m512i t2 = _mm512_load_si512(grapheme_class_stage1 + 128);
    const __m512i t3 = _mm512_load_si512(grapheme_class_stage1 + 192);

    for (int j = 0; j < count; j += 16)
    {
        // Lanes j..j+15 to 32 bits, then move the next 16 lanes down
        const __m512i c0 = _mm512_cvtepu8_epi32(_mm512_castsi512_si128(b0));
        const __m512i c1 = _mm512_and_si512(_mm512_cvtepu8_epi32(_mm512_castsi512_si128(b1)), low6);
        const __m512i c2 = _mm512_and_si512(_mm512_cvtepu8_epi32(_mm512_castsi512_si128(b2)), low6);
        const __m512i c3 = _mm512_and_si512(_mm512_cvtepu8_epi32(_mm512_castsi512_si128(b3)), low6);
        b0 = _mm512_alignr_epi32(zero, b0, 4);
        b1 = _mm512_alignr_epi32(zero, b1, 4);
        b2 = _mm512_alignr_epi32(zero, b2, 4);
        b3 = _mm512_alignr_epi32(zero, b3, 4);

        // Decode: the first byte says the length
        const __m512i cp2 = _mm512_or_si512(_mm512_slli_epi32(_mm512_and_si512(c0, _mm512_set1_epi32(0x1F)), 6), c1);
        const __m512i cp3 = _mm512_or_si512(_mm512_slli_epi32(_mm512_and_si512(c0, _mm512_set1_epi32(0x0F)), 12),
                                            _mm512_or_si512(_mm512_slli_epi32(c1, 6), c2));
        const __m512i cp4 = _mm512_or_si512(_mm512_or_si512(_mm512_slli_epi32(_mm512_and_si512(c0, _mm512_set1_epi32(0x07)), 18),
                                                            _mm512_slli_epi32(c1, 12)),
                                            _mm512_or_si512(_mm512_slli_epi32(c2, 6), c3));
        const __mmask16 is3 = _mm512_cmpge_epu32_mask(c0, _mm512_set1_epi32(0xE0));
        const __mmask16 is4 = _mm512_cmpge_epu32_mask(c0, _mm512_set1_epi32(0xF0));
        const __m512i cp = _mm512_mask_mov_epi32(_mm512_mask_mov_epi32(cp2, is3, cp3), is4, cp4);
        // Unused lanes are zero (U+0000 is looked up but not used)

        // Two stages, see simd_grapheme_data.h; 4 bytes are read at every index
        // The first stage of the Basic Multilingual Plane (256 bytes) is looked up with byte permutes,
        // they are much faster than a gather; the other planes need the gather
        const __m512i hi8 = _mm512_srli_epi32(cp, 8);
        __m512i block;
        if (_mm512_cmpge_epu32_mask(hi8, _mm512_set1_epi32(0x100)) == 0)
        {
            const __m512i lo = _mm512_permutex2var_epi8(t0, hi8, t1);
            const __m512i hi = _mm512_permutex2var_epi8(t2, hi8, t3);
            block = _mm512_and_si512(_mm512_mask_blend_epi8(_mm512_test_epi8_mask(hi8, _mm512_set1_epi32(0x80)), lo, hi), low8);
        }
        else
            block = _mm512_and_si512(_mm512_i32gather_epi32(hi8, grapheme_class_stage1, 1), low8);
        const __m512i index = _mm512_add_epi32(_mm512_slli_epi32(block, 7), _mm512_srli_epi32(_mm512_and_si512(cp, low8), 1));
        const __m512i pair = _mm512_and_si512(_mm512_i32gather_epi32(index, grapheme_class_stage2, 1), low8);
        const __m512i shift = _mm512_slli_epi32(_mm512_and_si512(cp, _mm512_set1_epi32(1)), 2);
        const __m512i cls = _mm512_and_si512(_mm512_srlv_epi32(pair, shift), _mm512_set1_epi32(0xF));

        // 16 classes to bytes, put above the ones before
        classes = _mm512_alignr_epi32(_mm512_castsi128_si512(_mm512_cvtepi32_epi8(cls)), classes, 4);
    }

    // The classes are in the top lanes now: move them down, then back to the positions in the window
    const int rounds = (count + 15) / 16;
    if (rounds == 1)
        classes = _mm512_alignr_epi32(zero, classes, 12);
    else if (rounds == 2)
        classes = _mm512_alignr_epi32(zero, classes, 8);
    else if (rounds == 3)
        classes = _mm512_alignr_epi32(zero, classes, 4);
    classes = _mm512_maskz_expand_epi8(other, classes);

    for (int c = 0; c < 12; ++c)
        k.c[c] = other & _mm512_cmpeq_epi8_mask(classes, _mm512_set1_epi8(static_cast<char>(c)));

    if (k.c[gc_spec])
        return false;
    k.c[gc_ctrl] |= ascii & m.control;
    k.c[gc_plain] |= ascii & ~m.control;
    k.cr = ascii & m.cr;
    k.lf = ascii & m.lf;

    bounds = grapheme_rules(k, lead, size, st);
    return true;
}
#if defined(__GNUC__) && !defined(__clang__)
#  pragma GCC diagnostic pop
#endif

#undef uaiw_simd_target_g_avx2
#undef uaiw_simd_target_g_avx512
#undef uaiw_simd_no_asan

#elif defined(UNI_ALGO_INTERNAL_SIMD_GRAPHEME_NEON)

// --------------------------------------------------------------------------------------
// AArch64
// --------------------------------------------------------------------------------------

inline std::uint64_t neon_mask(uint8x16_t a, uint8x16_t b, uint8x16_t c, uint8x16_t d) noexcept
{
    // Every byte is 0x00 or 0xFF: keep one bit of each and add them up in pairs
    alignas(16) static constexpr unsigned char bits[16] = {1, 2, 4, 8, 16, 32, 64, 128, 1, 2, 4, 8, 16, 32, 64, 128};
    const uint8x16_t m = vld1q_u8(bits);
    const uint8x16_t ab = vpaddq_u8(vandq_u8(a, m), vandq_u8(b, m));
    const uint8x16_t cd = vpaddq_u8(vandq_u8(c, m), vandq_u8(d, m));
    const uint8x16_t abcd = vpaddq_u8(ab, cd);
    return vgetq_lane_u64(vreinterpretq_u64_u8(vpaddq_u8(abcd, abcd)), 0);
}

struct neon_bytes
{
    uint8x16_t v[4];
};

inline std::uint64_t neon_range(const neon_bytes& x, unsigned char lo, unsigned char hi) noexcept
{
    const uint8x16_t l = vdupq_n_u8(lo);
    const uint8x16_t n = vdupq_n_u8(static_cast<unsigned char>(hi - lo));
    return neon_mask(vcleq_u8(vsubq_u8(x.v[0], l), n), vcleq_u8(vsubq_u8(x.v[1], l), n),
                     vcleq_u8(vsubq_u8(x.v[2], l), n), vcleq_u8(vsubq_u8(x.v[3], l), n));
}

inline bool neon_grapheme_window(const unsigned char* p, impl_segment_grapheme_state* st,
                                 std::uint64_t& bounds, std::size_t& size) noexcept
{
    neon_bytes x;
    for (int i = 0; i < 4; ++i)
        x.v[i] = vld1q_u8(p + i * 16);

    grapheme_bytes m;
    grapheme_classes k;
    m.control = neon_range(x, 0x00, 0x1F) | neon_range(x, 0x7F, 0x7F);
    m.cr = neon_range(x, 0x0D, 0x0D);
    m.lf = neon_range(x, 0x0A, 0x0A);

    if (vmaxvq_u8(vorrq_u8(vorrq_u8(x.v[0], x.v[1]), vorrq_u8(x.v[2], x.v[3]))) < 0x80)
    {
        size = 64;
        bounds = grapheme_ascii(m, k, st);
        return true;
    }

    m.high = neon_range(x, 0x80, 0xFF);
    m.cont = neon_range(x, 0x80, 0xBF);
    m.lead2 = neon_range(x, 0xC2, 0xDF);
    m.lead3 = neon_range(x, 0xE0, 0xEF);
    m.lead4 = neon_range(x, 0xF0, 0xF4);
    m.bad = neon_range(x, 0xC0, 0xC1) | neon_range(x, 0xF5, 0xFF);
    m.e0 = neon_range(x, 0xE0, 0xE0);
    m.ed = neon_range(x, 0xED, 0xED);
    m.f0 = neon_range(x, 0xF0, 0xF0);
    m.f4 = neon_range(x, 0xF4, 0xF4);
    m.a0_bf = neon_range(x, 0xA0, 0xBF);
    m.x90_bf = neon_range(x, 0x90, 0xBF);

    return grapheme_window_scalar(p, m, k, st, bounds, size);
}

#endif

// For the tests: a lower level than the CPU supports (-1: no change)
inline int grapheme_test_level = -1;

// Which code finds the classes: 0 the portable code only, 1 one by one, 2 all at once
inline int grapheme_simd_level() noexcept
{
#if defined(UNI_ALGO_INTERNAL_SIMD_GRAPHEME_X86)
    const int level = grapheme_level();
#else
    const int level = 1;
#endif
    return (grapheme_test_level >= 0 && grapheme_test_level < level) ? grapheme_test_level : level;
}

// One window at p, at least grapheme_window_read bytes must be readable from p
// and grapheme_state_ok must be true for the state.
// Returns false if the portable code must be used for the next code point; the state is then unchanged.
// Otherwise bounds has a bit for every boundary in the window (bit i: before byte i)
// and size is the size of the window (it ends at the end of a code point).
inline bool grapheme_window(const unsigned char* p, impl_segment_grapheme_state* st,
                            std::uint64_t& bounds, std::size_t& size, int level) noexcept
{
#if defined(UNI_ALGO_INTERNAL_SIMD_GRAPHEME_X86)
    if (level == 2)
        return avx512_grapheme_window(p, st, bounds, size);
    if (level == 1)
        return avx2_grapheme_window(p, st, bounds, size);
    return false;
#else
    return (level == 1) ? neon_grapheme_window(p, st, bounds, size) : false;
#endif
}

} // namespace una::detail::simd

// NOLINTEND

#endif // UNI_ALGO_INTERNAL_SIMD_GRAPHEME_X86 || UNI_ALGO_INTERNAL_SIMD_GRAPHEME_NEON

#endif // UNI_ALGO_INTERNAL_SIMD_GRAPHEME_H_UAIH

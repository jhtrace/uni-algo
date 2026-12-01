/* Unicode Algorithms Implementation by Marl Gigical.
 * License: Public Domain or MIT - sign whatever you want.
 * See notice at the end of this file. */

#ifndef UNI_ALGO_IMPL_CASE_H_UAIH
#define UNI_ALGO_IMPL_CASE_H_UAIH

#include "impl_iter.h"
// Note that title case has cross dependency with word segmentation module
// and if it's disabled all title case functions must be disabled too
#ifndef UNI_ALGO_DISABLE_SEGMENT_WORD
#include "impl_segment_word.h"
#endif

#include "internal_defines.h"
#include "internal_stages.h"

#ifndef UNI_ALGO_STATIC_DATA
#include "data/extern_case.h"
#else
#include "data/data_case.h"
#endif

UNI_ALGO_IMPL_NAMESPACE_BEGIN

// The length of a destination (result) string must be premultiplied with one of these
// Example: destination_length = source_length * impl_x_function_name
#ifndef UNI_ALGO_DISABLE_FULL_CASE
uaix_const size_t impl_x_case_map_utf8  = 3; // tag_unicode_unstable_value
uaix_const size_t impl_x_case_map_utf16 = 3; // tag_unicode_unstable_value
#else
uaix_const size_t impl_x_case_map_utf8  = 3; // tag_unicode_unstable_value
uaix_const size_t impl_x_case_map_utf16 = 1; // tag_unicode_unstable_value
#endif
#ifdef __cplusplus
uaix_const size_t impl_max_case_expand  = 3; // tag_unicode_unstable_value
#else // tag_synchronize
#define impl_max_case_expand 3
#endif
// Full case mapping and case folding data covers code points up to this value,
// it was 0xFFFF before Unicode 18.0.0 that added U+1DF95 with full case mapping.
// Must be the same as SPECIAL_CASING_MAX in gen/gen.h
uaix_const type_codept impl_special_casing_max = 0x1FFFF; // tag_unicode_unstable_value
// All these values are Unicode unstable values even though Case_Folding is stable,
// but Lowercase_Mapping, Uppercase_Mapping, Titlecase_Mapping are not stable.
// https://www.unicode.org/policies/stability_policy.html#Property_Value

// Modes for case map functions
//uaix_const int impl_case_map_mode_null     = 0;
uaix_const int impl_case_map_mode_casefold   = 1;
uaix_const int impl_case_map_mode_uppercase  = 2;
uaix_const int impl_case_map_mode_lowercase  = 3;
uaix_const int impl_case_map_mode_titlecase  = 4;

uaix_const type_codept prop_Cased            = 1 << 0;
uaix_const type_codept prop_Cased_Ignorable  = 1 << 1;
uaix_const type_codept prop_Lowercase        = 1 << 2;
uaix_const type_codept prop_Uppercase        = 1 << 3;
uaix_const type_codept prop_Soft_Dotted      = 1 << 4; // impl_case_locale.h
uaix_const type_codept prop_CCC_NOT_0        = 1 << 5; // impl_case_locale.h
uaix_const type_codept prop_CCC_230          = 1 << 6; // impl_case_locale.h

struct case_special_buffer
{
    uaix_array(type_codept, cps, impl_max_case_expand);
};

struct case_special_pair
{
    size_t size;
    size_t count;
};

uaix_always_inline
uaix_static type_codept stages_lower(type_codept c)
{
    const type_codept v = stages(c, stage1_lower, stage2_lower);
    return v ? v : c;
}

uaix_always_inline
uaix_static type_codept stages_upper(type_codept c)
{
    const type_codept v = stages(c, stage1_upper, stage2_upper);
    return v ? v : c;
}

uaix_always_inline
uaix_static type_codept stages_fold(type_codept c)
{
    const type_codept v = stages(c, stage1_fold, stage2_fold);
    return v ? v : c;
}

// Fast route for ASCII: the same results as stages_lower/stages_upper/stages_fold for c <= 0x7F,
// ASCII has no special casing so stages_special_* functions are not needed either.

uaix_always_inline
uaix_static type_codept case_ascii_lower(type_codept c)
{
    return c + ((type_codept)(c - 0x41 < 26) << 5); // A-Z -> a-z
}

uaix_always_inline
uaix_static type_codept case_ascii_upper(type_codept c)
{
    return c - ((type_codept)(c - 0x61 < 26) << 5); // a-z -> A-Z
}

#ifdef __cplusplus
template<typename it_in_utf8, typename it_end_utf8, typename it_out_utf8>
#endif
uaix_always_inline_tmpl
uaix_static void fast_ascii_case_map_utf8(it_in_utf8* s, it_end_utf8 last, it_out_utf8* dst, bool upper)
{
    // Maps ASCII bytes 8 at a time and stops at the first non-ASCII byte,
    // the caller processes the rest as usual.
    // C++ Note: works only with contiguous or random access input iterators
    // See fast_ascii_skip_utf8 in impl_conv.h for details about the load.

    it_in_utf8 src = *s;
    it_out_utf8 out = *dst;

    // The bytes that must be changed are in the range [lo, hi]: A-Z or a-z
    // For an ASCII byte b: b + (0x80 - lo) has high bit set if b >= lo
    // and b + (0x7F - hi) has high bit set if b > hi, there is no carry between bytes because b <= 0x7F.
    const unsigned long long add_lo = upper ? 0x1F1F1F1F1F1F1F1FULL : 0x3F3F3F3F3F3F3F3FULL;
    const unsigned long long add_hi = upper ? 0x0505050505050505ULL : 0x2525252525252525ULL;

    while (last - src >= 8)
    {
        unsigned long long c = 0;
        c |= ((unsigned long long)(unsigned char)*(src+0));
        c |= ((unsigned long long)(unsigned char)*(src+1)) << 8;
        c |= ((unsigned long long)(unsigned char)*(src+2)) << 16;
        c |= ((unsigned long long)(unsigned char)*(src+3)) << 24;
        c |= ((unsigned long long)(unsigned char)*(src+4)) << 32;
        c |= ((unsigned long long)(unsigned char)*(src+5)) << 40;
        c |= ((unsigned long long)(unsigned char)*(src+6)) << 48;
        c |= ((unsigned long long)(unsigned char)*(src+7)) << 56;

        unsigned long long m = c & 0x8080808080808080ULL;

        if (m != 0)
        {
            // Map ASCII bytes before the first non-ASCII byte in the block
            m &= (~m + 1);
            const unsigned long long n = ((m >> 7) * 0x0001020304050607ULL) >> 56;
            for (unsigned long long i = 0; i < n; ++i, c >>= 8)
                *out++ = (type_char8)(upper ? case_ascii_upper((type_codept)(c & 0xFF)) : case_ascii_lower((type_codept)(c & 0xFF)));
            src += (int)n;
            break;
        }

        // 0x20 for every byte in [lo, hi] and 0 for others
        const unsigned long long x = (((c + add_lo) & ~(c + add_hi)) & 0x8080808080808080ULL) >> 2;
        c = upper ? c - x : c + x;

        *out++ = (type_char8)(c & 0xFF);
        *out++ = (type_char8)((c >> 8) & 0xFF);
        *out++ = (type_char8)((c >> 16) & 0xFF);
        *out++ = (type_char8)((c >> 24) & 0xFF);
        *out++ = (type_char8)((c >> 32) & 0xFF);
        *out++ = (type_char8)((c >> 40) & 0xFF);
        *out++ = (type_char8)((c >> 48) & 0xFF);
        *out++ = (type_char8)((c >> 56) & 0xFF);

        src += 8;
    }

    *s = src;
    *dst = out;
}

#ifndef UNI_ALGO_DISABLE_SEGMENT_WORD

uaix_always_inline
uaix_static type_codept stages_title(type_codept c)
{
    const type_codept v = stages(c, stage1_title, stage2_title);
    return v ? v : c;
}

#endif // UNI_ALGO_DISABLE_SEGMENT_WORD

#ifndef UNI_ALGO_DISABLE_COLLATE

uaix_always_inline
uaix_static type_codept stages_order(type_codept c)
{
    const type_codept v = stages(c, stage1_order, stage2_order);
    return v ? v : c + 0x110000;
    // Sort code points that are not in DUCET in code point order
    // The result must never be > 0x3FBFFF or it will break our experimental sort keys
}

#endif // UNI_ALGO_DISABLE_COLLATE

uaix_always_inline
uaix_static type_codept stages_case_prop(type_codept c)
{
    return stages(c, stage1_case_prop, stage2_case_prop);
}

#ifndef UNI_ALGO_DISABLE_FULL_CASE

uaix_always_inline
uaix_static size_t stages_special_fold(type_codept c, struct case_special_buffer* const buffer)
{
    if (c <= impl_special_casing_max)
    {
        const size_t n = stages(c, stage1_special_fold, stage2_special_fold);
        buffer->cps[0] = stage3_special_fold[n][1];
        buffer->cps[1] = stage3_special_fold[n][2];
        buffer->cps[2] = stage3_special_fold[n][3];
        return stage3_special_fold[n][0];
    }
    return 0;
}

uaix_always_inline
uaix_static bool stages_special_fold_check(type_codept c)
{
    // This function itself is optimization

    if (c <= impl_special_casing_max)
    {
        const size_t n = stages(c, stage1_special_fold, stage2_special_fold);
        return n ? true : false;
    }
    return false;
}

uaix_always_inline
uaix_static size_t stages_special_upper(type_codept c, struct case_special_buffer* const buffer)
{
    if (c <= impl_special_casing_max)
    {
        const size_t n = stages(c, stage1_special_upper, stage2_special_upper);
        buffer->cps[0] = stage3_special_upper[n][1];
        buffer->cps[1] = stage3_special_upper[n][2];
        buffer->cps[2] = stage3_special_upper[n][3];
        return stage3_special_upper[n][0];
    }
    return 0;
}

uaix_always_inline
uaix_static bool stages_special_upper_check(type_codept c)
{
    // This function itself is optimization

    if (c <= impl_special_casing_max)
    {
        const size_t n = stages(c, stage1_special_upper, stage2_special_upper);
        return n ? true : false;
    }
    return false;
}

#ifndef UNI_ALGO_DISABLE_SEGMENT_WORD

uaix_always_inline
uaix_static size_t stages_special_title(type_codept c, struct case_special_buffer* const buffer)
{
    if (c <= impl_special_casing_max)
    {
        const size_t n = stages(c, stage1_special_title, stage2_special_title);
        buffer->cps[0] = stage3_special_title[n][1];
        buffer->cps[1] = stage3_special_title[n][2];
        buffer->cps[2] = stage3_special_title[n][3];
        return stage3_special_title[n][0];
    }
    return 0;
}

uaix_always_inline
uaix_static bool stages_special_title_check(type_codept c)
{
    // This function itself is optimization

    if (c <= impl_special_casing_max)
    {
        const size_t n = stages(c, stage1_special_title, stage2_special_title);
        return n ? true : false;
    }
    return false;
}

#endif // UNI_ALGO_DISABLE_SEGMENT_WORD

#endif // UNI_ALGO_DISABLE_FULL_CASE

#ifndef UNI_ALGO_DISABLE_FULL_CASE

#ifdef __cplusplus
template<typename it_in_utf8, typename it_end_utf8>
#endif
uaix_static bool case_final_sigma_fwd_utf8(it_in_utf8 first, it_end_utf8 last)
{
    /* Final_Sigma special case from The Unicode Standard:
     * C is preceded by a sequence consisting of a cased letter and then zero or more
     * case-ignorable characters, and C is not followed by a sequence consisting of zero
     * or more case-ignorable characters and then a cased letter.
     * \p{cased}(\p{case-ignorable})* U+03A3 !((\p{case-ignorable})*\p{cased})
     * The algorithm has two parts: this forward function and reverse function below.
     */

    it_in_utf8 src = first;
    type_codept c = 0; // tag_can_be_uninitialized

    while (src != last)
    {
        src = iter_utf8(src, last, &c, iter_replacement);

        const type_codept prop = stages_case_prop(c);

        if (prop & prop_Cased_Ignorable)
            continue;
        return (prop & prop_Cased) ? true : false;
    }

    return false;
}

#ifdef __cplusplus
template<typename it_in_utf8>
#endif
uaix_static bool case_final_sigma_rev_utf8(it_in_utf8 first, it_in_utf8 last)
{
    it_in_utf8 src = last;
    type_codept c = 0; // tag_can_be_uninitialized

    while (src != first)
    {
        src = iter_rev_utf8(first, src, &c, iter_replacement);

        const type_codept prop = stages_case_prop(c);

        if (prop & prop_Cased_Ignorable)
            continue;
        return (prop & prop_Cased) ? true : false;
    }

    return false;
}

#ifdef __cplusplus
template<typename it_in_utf16, typename it_end_utf16>
#endif
uaix_static bool case_final_sigma_fwd_utf16(it_in_utf16 first, it_end_utf16 last)
{
    it_in_utf16 src = first;
    type_codept c = 0; // tag_can_be_uninitialized

    while (src != last)
    {
        src = iter_utf16(src, last, &c, iter_replacement);

        const type_codept prop = stages_case_prop(c);

        if (prop & prop_Cased_Ignorable)
            continue;
        return (prop & prop_Cased) ? true : false;
    }

    return false;
}

#ifdef __cplusplus
template<typename it_in_utf16>
#endif
uaix_static bool case_final_sigma_rev_utf16(it_in_utf16 first, it_in_utf16 last)
{
    it_in_utf16 src = last;
    type_codept c = 0; // tag_can_be_uninitialized

    while (src != first)
    {
        src = iter_rev_utf16(first, src, &c, iter_replacement);

        const type_codept prop = stages_case_prop(c);

        if (prop & prop_Cased_Ignorable)
            continue;
        return (prop & prop_Cased) ? true : false;
    }

    return false;
}

#endif // UNI_ALGO_DISABLE_FULL_CASE

#ifndef UNI_ALGO_DISABLE_SEGMENT_WORD

// Forward declaration for title case functions

#ifdef __cplusplus
template<typename it_in_utf8, typename it_end_utf8, typename it_out_utf8>
#endif
uaix_static size_t case_title_utf8(it_in_utf8 first, it_end_utf8 last, it_out_utf8 result);

#ifdef __cplusplus
template<typename it_in_utf16, typename it_end_utf16, typename it_out_utf16>
#endif
uaix_static size_t case_title_utf16(it_in_utf16 first, it_end_utf16 last, it_out_utf16 result);

#endif // UNI_ALGO_DISABLE_SEGMENT_WORD

// The Unicode Standard: 3.13 Default Case Algorithms:
// Default Case Conversion (locale-independent)
// Default Case Folding
#ifdef __cplusplus
template<typename it_in_utf8, typename it_end_utf8, typename it_out_utf8, bool contiguous = true>
#endif
uaix_static size_t impl_case_map_utf8(it_in_utf8 first, it_end_utf8 last, it_out_utf8 result, int mode)
{
    // C++ Note: contiguous = false must be used with input iterators that are not random access
    // or if last is a sentinel of a different type, see impl_utf8to16 in impl_conv.h

    it_in_utf8 src = first;
    it_out_utf8 dst = result;
    type_codept c = 0; // tag_can_be_uninitialized

    if (mode == impl_case_map_mode_lowercase)
    {
        while (src != last)
        {
            const type_codept a = (*src & 0xFF);
            if (a <= 0x7F) // Fast route for ASCII
            {
                *dst++ = (type_char8)case_ascii_lower(a);
                ++src;
                // Process the rest of ASCII run 8 bytes at a time if the next 4 bytes are ASCII too
                // See impl_utf8to32 in impl_conv.h for details
#ifdef __cplusplus
                if constexpr (contiguous)
#endif
                    if (last - src >= 8 && ((*src | *(src+1) | *(src+2) | *(src+3)) & 0x80) == 0)
                        fast_ascii_case_map_utf8(&src, last, &dst, false);
                continue;
            }

#ifndef UNI_ALGO_DISABLE_FULL_CASE
            it_in_utf8 prev = src;
#endif
            src = iter_utf8(src, last, &c, iter_replacement);

#ifndef UNI_ALGO_DISABLE_FULL_CASE
            if (c == 0x0130) // tag_lowercase_special
            {
                *dst++ = (type_char8)(type_codept)0x69;
                *dst++ = (type_char8)(type_codept)0xCC;
                *dst++ = (type_char8)(type_codept)0x87;
                continue;
            }
            if (c == 0x03A3) // Final_Sigma
            {
                if (!case_final_sigma_fwd_utf8(src, last) &&
                    case_final_sigma_rev_utf8(first, prev))
                {
                    *dst++ = (type_char8)(type_codept)0xCF;
                    *dst++ = (type_char8)(type_codept)0x82;
                    continue;
                }
            }
#endif
            c = stages_lower(c);

            dst = codepoint_to_utf8(c, dst);
        }
    }
    else if (mode == impl_case_map_mode_uppercase)
    {
        while (src != last)
        {
            const type_codept a = (*src & 0xFF);
            if (a <= 0x7F) // Fast route for ASCII
            {
                *dst++ = (type_char8)case_ascii_upper(a);
                ++src;
                // Process the rest of ASCII run 8 bytes at a time if the next 4 bytes are ASCII too
                // See impl_utf8to32 in impl_conv.h for details
#ifdef __cplusplus
                if constexpr (contiguous)
#endif
                    if (last - src >= 8 && ((*src | *(src+1) | *(src+2) | *(src+3)) & 0x80) == 0)
                        fast_ascii_case_map_utf8(&src, last, &dst, true);
                continue;
            }

            src = iter_utf8(src, last, &c, iter_replacement);

#ifndef UNI_ALGO_DISABLE_FULL_CASE
            if (stages_special_upper_check(c))
            {
                struct case_special_buffer buffer = {{0}}; // tag_can_be_uninitialized
                const size_t size = stages_special_upper(c, &buffer);

                for (size_t i = 0; i < size; ++i)
                    dst = codepoint_to_utf8(buffer.cps[i], dst);

                continue;
            }
#endif
            c = stages_upper(c);

            dst = codepoint_to_utf8(c, dst);
        }
    }
    else if (mode == impl_case_map_mode_casefold)
    {
        while (src != last)
        {
            const type_codept a = (*src & 0xFF);
            if (a <= 0x7F) // Fast route for ASCII
            {
                *dst++ = (type_char8)case_ascii_lower(a);
                ++src;
                // Process the rest of ASCII run 8 bytes at a time if the next 4 bytes are ASCII too
                // See impl_utf8to32 in impl_conv.h for details
#ifdef __cplusplus
                if constexpr (contiguous)
#endif
                    if (last - src >= 8 && ((*src | *(src+1) | *(src+2) | *(src+3)) & 0x80) == 0)
                        fast_ascii_case_map_utf8(&src, last, &dst, false);
                continue;
            }

            src = iter_utf8(src, last, &c, iter_replacement);

#ifndef UNI_ALGO_DISABLE_FULL_CASE
            if (stages_special_fold_check(c))
            {
                struct case_special_buffer buffer = {{0}}; // tag_can_be_uninitialized
                const size_t size = stages_special_fold(c, &buffer);

                for (size_t i = 0; i < size; ++i)
                    dst = codepoint_to_utf8(buffer.cps[i], dst);

                continue;
            }
#endif
            c = stages_fold(c);

            dst = codepoint_to_utf8(c, dst);
        }
    }
#ifndef UNI_ALGO_DISABLE_SEGMENT_WORD
    else if (mode == impl_case_map_mode_titlecase)
        return case_title_utf8(first, last, result);
#endif

    return (size_t)(dst - result);
}

// The Unicode Standard: 3.13 Default Case Algorithms:
// Default Case Conversion (locale-independent)
// Default Case Folding
#ifdef __cplusplus
template<typename it_in_utf16, typename it_end_utf16, typename it_out_utf16>
#endif
uaix_static size_t impl_case_map_utf16(it_in_utf16 first, it_end_utf16 last, it_out_utf16 result, int mode)
{
    it_in_utf16 src = first;
    it_out_utf16 dst = result;
    type_codept c = 0; // tag_can_be_uninitialized

    if (mode == impl_case_map_mode_lowercase)
    {
        while (src != last)
        {
            const type_codept a = (*src & 0xFFFF);
            if (a <= 0x7F) // Fast route for ASCII
            {
                *dst++ = (type_char16)case_ascii_lower(a);
                ++src;
                continue;
            }

#ifndef UNI_ALGO_DISABLE_FULL_CASE
            it_in_utf16 prev = src;
#endif
            src = iter_utf16(src, last, &c, iter_replacement);

#ifndef UNI_ALGO_DISABLE_FULL_CASE
            if (c == 0x0130) // tag_lowercase_special
            {
                *dst++ = (type_char16)0x0069;
                *dst++ = (type_char16)0x0307;
                continue;
            }
            if (c == 0x03A3) // Final_Sigma
            {
                if (!case_final_sigma_fwd_utf16(src, last) &&
                    case_final_sigma_rev_utf16(first, prev))
                {
                    *dst++ = (type_char16)0x03C2;
                    continue;
                }
            }
#endif
            c = stages_lower(c);

            dst = codepoint_to_utf16(c, dst);
        }
    }
    else if (mode == impl_case_map_mode_uppercase)
    {
        while (src != last)
        {
            const type_codept a = (*src & 0xFFFF);
            if (a <= 0x7F) // Fast route for ASCII
            {
                *dst++ = (type_char16)case_ascii_upper(a);
                ++src;
                continue;
            }

            src = iter_utf16(src, last, &c, iter_replacement);

#ifndef UNI_ALGO_DISABLE_FULL_CASE
            if (stages_special_upper_check(c))
            {
                struct case_special_buffer buffer = {{0}}; // tag_can_be_uninitialized
                const size_t size = stages_special_upper(c, &buffer);

                for (size_t i = 0; i < size; ++i)
                    dst = codepoint_to_utf16(buffer.cps[i], dst);

                continue;
            }
#endif
            c = stages_upper(c);

            dst = codepoint_to_utf16(c, dst);
        }
    }
    else if (mode == impl_case_map_mode_casefold)
    {
        while (src != last)
        {
            const type_codept a = (*src & 0xFFFF);
            if (a <= 0x7F) // Fast route for ASCII
            {
                *dst++ = (type_char16)case_ascii_lower(a);
                ++src;
                continue;
            }

            src = iter_utf16(src, last, &c, iter_replacement);

#ifndef UNI_ALGO_DISABLE_FULL_CASE
            if (stages_special_fold_check(c))
            {
                struct case_special_buffer buffer = {{0}}; // tag_can_be_uninitialized
                const size_t size = stages_special_fold(c, &buffer);

                for (size_t i = 0; i < size; ++i)
                    dst = codepoint_to_utf16(buffer.cps[i], dst);

                continue;
            }
#endif
            c = stages_fold(c);

            dst = codepoint_to_utf16(c, dst);
        }
    }
#ifndef UNI_ALGO_DISABLE_SEGMENT_WORD
    else if (mode == impl_case_map_mode_titlecase)
        return case_title_utf16(first, last, result);
#endif

    return (size_t)(dst - result);
}

#ifndef UNI_ALGO_DISABLE_FULL_CASE

#ifdef __cplusplus
template<typename it_in_utf8, typename it_end_utf8>
#endif
uaix_always_inline_tmpl
uaix_static it_in_utf8 iter_fold_utf8(it_in_utf8 first, it_end_utf8 last, type_codept* const codepoint,
                                      struct case_special_pair* const pair, struct case_special_buffer* const buffer)
{
    it_in_utf8 src = first;

    if (pair->count == 0)
    {
        src = iter_utf8(first, last, codepoint, iter_replacement);

        if (stages_special_fold_check(*codepoint))
        {
            pair->size = stages_special_fold(*codepoint, buffer);
            pair->count = pair->size;
        }
    }
    if (pair->count != 0)
        *codepoint = buffer->cps[pair->size - pair->count--];

    return src;
}

#ifdef __cplusplus
template<typename it_in_utf16, typename it_end_utf16>
#endif
uaix_always_inline_tmpl
uaix_static it_in_utf16 iter_fold_utf16(it_in_utf16 first, it_end_utf16 last, type_codept* const codepoint,
                                        struct case_special_pair* const pair, struct case_special_buffer* const buffer)
{
    it_in_utf16 src = first;

    if (pair->count == 0)
    {
        src = iter_utf16(first, last, codepoint, iter_replacement);

        if (stages_special_fold_check(*codepoint))
        {
            pair->size = stages_special_fold(*codepoint, buffer);
            pair->count = pair->size;
        }
    }
    if (pair->count != 0)
        *codepoint = buffer->cps[pair->size - pair->count--];

    return src;
}

#endif // UNI_ALGO_DISABLE_FULL_CASE

// if caseless == false then result in code point order
// if caseless == true then The Unicode Standard: 3.13 Default Caseless Matching
// with result in code point order
#ifdef __cplusplus
template<typename it_in_utf8, typename it_end_utf8>
#endif
uaix_static int impl_case_compare_utf8(it_in_utf8 first1, it_end_utf8 last1,
                                       it_in_utf8 first2, it_end_utf8 last2, bool caseless)
{
    it_in_utf8 src1 = first1;
    it_in_utf8 src2 = first2;
    type_codept c1 = 0; // tag_can_be_uninitialized
    type_codept c2 = 0; // tag_can_be_uninitialized
#ifndef UNI_ALGO_DISABLE_FULL_CASE
    struct case_special_buffer buffer1 = {{0}}; // tag_can_be_uninitialized
    struct case_special_buffer buffer2 = {{0}}; // tag_can_be_uninitialized
    struct case_special_pair pair1 = {0, 0}; // tag_must_be_initialized
    struct case_special_pair pair2 = {0, 0}; // tag_must_be_initialized
#endif

    // Optimization for long mostly equal strings
    while (src1 != last1 && src2 != last2 && *src1 == *src2) // Fast comparison to locate the difference
    {
        src1 += 1;
        src2 += 1;
    }
    // Go back by 3 for correct codepoint calculation below, this is needed at the end of a string too
    // because an ill-formed sequence at the end is a code point (U+FFFD) that can be a prefix of another one
    src1 = (src1 - first1 >= 3) ? src1 - 3 : first1;
    src2 = (src2 - first2 >= 3) ? src2 - 3 : first2;

    if (!caseless)
    {
        while (src1 != last1 && src2 != last2)
        {
            src1 = iter_utf8(src1, last1, &c1, iter_replacement);
            src2 = iter_utf8(src2, last2, &c2, iter_replacement);

            if (c1 != c2)
                return (c1 < c2) ? -1 : 1;
        }
        return (src2 == last2) - (src1 == last1);
    }

#ifndef UNI_ALGO_DISABLE_FULL_CASE
    while ((src1 != last1 || pair1.count) && (src2 != last2 || pair2.count))
    {
        if (pair1.count == 0 && pair2.count == 0) // Fast route for ASCII
        {
            // src1 != last1 and src2 != last2 here because of the loop condition
            const type_codept a1 = (*src1 & 0xFF);
            const type_codept a2 = (*src2 & 0xFF);
            if (a1 <= 0x7F && a2 <= 0x7F)
            {
                ++src1;
                ++src2;
                c1 = case_ascii_lower(a1);
                c2 = case_ascii_lower(a2);
                if (c1 != c2)
                    return (c1 < c2) ? -1 : 1;
                continue;
            }
        }
        src1 = iter_fold_utf8(src1, last1, &c1, &pair1, &buffer1);
        src2 = iter_fold_utf8(src2, last2, &c2, &pair2, &buffer2);
#else
    while (src1 != last1 && src2 != last2)
    {
        src1 = iter_utf8(src1, last1, &c1, iter_replacement);
        src2 = iter_utf8(src2, last2, &c2, iter_replacement);
#endif
        if (c1 == c2) // Optimization
            continue;

        c1 = stages_fold(c1);
        c2 = stages_fold(c2);

        if (c1 != c2)
            return (c1 < c2) ? -1 : 1;
    }

#ifndef UNI_ALGO_DISABLE_FULL_CASE
    return (src2 == last2 && pair2.count == 0) - (src1 == last1 && pair1.count == 0);
#else
    return (src2 == last2) - (src1 == last1);
#endif
}

// if caseless == false then result in code point order
// if caseless == true then The Unicode Standard: 3.13 Default Caseless Matching
// with result in code point order
#ifdef __cplusplus
template<typename it_in_utf16, typename it_end_utf16>
#endif
uaix_static int impl_case_compare_utf16(it_in_utf16 first1, it_end_utf16 last1,
                                        it_in_utf16 first2, it_end_utf16 last2, bool caseless)
{
    it_in_utf16 src1 = first1;
    it_in_utf16 src2 = first2;
    type_codept c1 = 0; // tag_can_be_uninitialized
    type_codept c2 = 0; // tag_can_be_uninitialized
#ifndef UNI_ALGO_DISABLE_FULL_CASE
    struct case_special_buffer buffer1 = {{0}}; // tag_can_be_uninitialized
    struct case_special_buffer buffer2 = {{0}}; // tag_can_be_uninitialized
    struct case_special_pair pair1 = {0, 0}; // tag_must_be_initialized
    struct case_special_pair pair2 = {0, 0}; // tag_must_be_initialized
#endif

    // Optimization for long mostly equal strings
    while (src1 != last1 && src2 != last2 && *src1 == *src2) // Fast comparison to locate the difference
    {
        src1 += 1;
        src2 += 1;
    }
    // Go back by 1 for correct codepoint calculation below, this is needed at the end of a string too
    // because a lone surrogate at the end is a code point (U+FFFD) that can be a prefix of a pair
    if (src1 != first1) src1 -= 1;
    if (src2 != first2) src2 -= 1;

    if (!caseless)
    {
        while (src1 != last1 && src2 != last2)
        {
            src1 = iter_utf16(src1, last1, &c1, iter_replacement);
            src2 = iter_utf16(src2, last2, &c2, iter_replacement);

            if (c1 != c2)
                return (c1 < c2) ? -1 : 1;
        }
        return (src2 == last2) - (src1 == last1);
    }

#ifndef UNI_ALGO_DISABLE_FULL_CASE
    while ((src1 != last1 || pair1.count) && (src2 != last2 || pair2.count))
    {
        if (pair1.count == 0 && pair2.count == 0) // Fast route for ASCII
        {
            // src1 != last1 and src2 != last2 here because of the loop condition
            const type_codept a1 = (*src1 & 0xFFFF);
            const type_codept a2 = (*src2 & 0xFFFF);
            if (a1 <= 0x7F && a2 <= 0x7F)
            {
                ++src1;
                ++src2;
                c1 = case_ascii_lower(a1);
                c2 = case_ascii_lower(a2);
                if (c1 != c2)
                    return (c1 < c2) ? -1 : 1;
                continue;
            }
        }
        src1 = iter_fold_utf16(src1, last1, &c1, &pair1, &buffer1);
        src2 = iter_fold_utf16(src2, last2, &c2, &pair2, &buffer2);
#else
    while (src1 != last1 && src2 != last2)
    {
        src1 = iter_utf16(src1, last1, &c1, iter_replacement);
        src2 = iter_utf16(src2, last2, &c2, iter_replacement);
#endif
        if (c1 == c2) // Optimization
            continue;

        c1 = stages_fold(c1);
        c2 = stages_fold(c2);

        if (c1 != c2)
            return (c1 < c2) ? -1 : 1;
    }

#ifndef UNI_ALGO_DISABLE_FULL_CASE
    return (src2 == last2 && pair2.count == 0) - (src1 == last1 && pair1.count == 0);
#else
    return (src2 == last2) - (src1 == last1);
#endif
}

#ifndef UNI_ALGO_DISABLE_COLLATE

// if caseless == false then result in DUCET order
// if caseless == true then The Unicode Standard: 3.13 Default Caseless Matching
// with result in DUCET order
#ifdef __cplusplus
template<typename it_in_utf8, typename it_end_utf8>
#endif
uaix_static int impl_case_collate_utf8(it_in_utf8 first1, it_end_utf8 last1,
                                       it_in_utf8 first2, it_end_utf8 last2, bool caseless)
{
    it_in_utf8 src1 = first1;
    it_in_utf8 src2 = first2;
    type_codept c1 = 0; // tag_can_be_uninitialized
    type_codept c2 = 0; // tag_can_be_uninitialized
#ifndef UNI_ALGO_DISABLE_FULL_CASE
    struct case_special_buffer buffer1 = {{0}}; // tag_can_be_uninitialized
    struct case_special_buffer buffer2 = {{0}}; // tag_can_be_uninitialized
    struct case_special_pair pair1 = {0, 0}; // tag_must_be_initialized
    struct case_special_pair pair2 = {0, 0}; // tag_must_be_initialized
#endif

    // Optimization for long mostly equal strings
    while (src1 != last1 && src2 != last2 && *src1 == *src2) // Fast comparison to locate the difference
    {
        src1 += 1;
        src2 += 1;
    }
    // Go back by 3 for correct codepoint calculation below, this is needed at the end of a string too
    // because an ill-formed sequence at the end is a code point (U+FFFD) that can be a prefix of another one
    src1 = (src1 - first1 >= 3) ? src1 - 3 : first1;
    src2 = (src2 - first2 >= 3) ? src2 - 3 : first2;

    if (!caseless)
    {
        while (src1 != last1 && src2 != last2)
        {
            src1 = iter_utf8(src1, last1, &c1, iter_replacement);
            src2 = iter_utf8(src2, last2, &c2, iter_replacement);

            if (c1 == c2) // Optimization
                continue;

            c1 = stages_order(c1);
            c2 = stages_order(c2);

            if (c1 != c2)
                return (c1 < c2) ? -1 : 1;
        }
        return (src2 == last2) - (src1 == last1);
    }

#ifndef UNI_ALGO_DISABLE_FULL_CASE
    while ((src1 != last1 || pair1.count) && (src2 != last2 || pair2.count))
    {
        src1 = iter_fold_utf8(src1, last1, &c1, &pair1, &buffer1);
        src2 = iter_fold_utf8(src2, last2, &c2, &pair2, &buffer2);
#else
    while (src1 != last1 && src2 != last2)
    {
        src1 = iter_utf8(src1, last1, &c1, iter_replacement);
        src2 = iter_utf8(src2, last2, &c2, iter_replacement);
#endif
        if (c1 == c2) // Optimization
            continue;

        c1 = stages_fold(c1);
        c2 = stages_fold(c2);

        c1 = stages_order(c1);
        c2 = stages_order(c2);

        if (c1 != c2)
            return (c1 < c2) ? -1 : 1;
    }

#ifndef UNI_ALGO_DISABLE_FULL_CASE
    return (src2 == last2 && pair2.count == 0) - (src1 == last1 && pair1.count == 0);
#else
    return (src2 == last2) - (src1 == last1);
#endif
}

// if caseless == false then result in DUCET order
// if caseless == true then The Unicode Standard: 3.13 Default Caseless Matching
// with result in DUCET order
#ifdef __cplusplus
template<typename it_in_utf16, typename it_end_utf16>
#endif
uaix_static int impl_case_collate_utf16(it_in_utf16 first1, it_end_utf16 last1,
                                        it_in_utf16 first2, it_end_utf16 last2, bool caseless)
{
    it_in_utf16 src1 = first1;
    it_in_utf16 src2 = first2;
    type_codept c1 = 0; // tag_can_be_uninitialized
    type_codept c2 = 0; // tag_can_be_uninitialized
#ifndef UNI_ALGO_DISABLE_FULL_CASE
    struct case_special_buffer buffer1 = {{0}}; // tag_can_be_uninitialized
    struct case_special_buffer buffer2 = {{0}}; // tag_can_be_uninitialized
    struct case_special_pair pair1 = {0, 0}; // tag_must_be_initialized
    struct case_special_pair pair2 = {0, 0}; // tag_must_be_initialized
#endif

    // Optimization for long mostly equal strings
    while (src1 != last1 && src2 != last2 && *src1 == *src2) // Fast comparison to locate the difference
    {
        src1 += 1;
        src2 += 1;
    }
    // Go back by 1 for correct codepoint calculation below, this is needed at the end of a string too
    // because a lone surrogate at the end is a code point (U+FFFD) that can be a prefix of a pair
    if (src1 != first1) src1 -= 1;
    if (src2 != first2) src2 -= 1;

    if (!caseless)
    {
        while (src1 != last1 && src2 != last2)
        {
            src1 = iter_utf16(src1, last1, &c1, iter_replacement);
            src2 = iter_utf16(src2, last2, &c2, iter_replacement);

            if (c1 == c2) // Optimization
                continue;

            c1 = stages_order(c1);
            c2 = stages_order(c2);

            if (c1 != c2)
                return (c1 < c2) ? -1 : 1;
        }
        return (src2 == last2) - (src1 == last1);
    }

#ifndef UNI_ALGO_DISABLE_FULL_CASE
    while ((src1 != last1 || pair1.count) && (src2 != last2 || pair2.count))
    {
        src1 = iter_fold_utf16(src1, last1, &c1, &pair1, &buffer1);
        src2 = iter_fold_utf16(src2, last2, &c2, &pair2, &buffer2);
#else
    while (src1 != last1 && src2 != last2)
    {
        src1 = iter_utf16(src1, last1, &c1, iter_replacement);
        src2 = iter_utf16(src2, last2, &c2, iter_replacement);
#endif
        if (c1 == c2) // Optimization
            continue;

        c1 = stages_fold(c1);
        c2 = stages_fold(c2);

        c1 = stages_order(c1);
        c2 = stages_order(c2);

        if (c1 != c2)
            return (c1 < c2) ? -1 : 1;
    }

#ifndef UNI_ALGO_DISABLE_FULL_CASE
    return (src2 == last2 && pair2.count == 0) - (src1 == last1 && pair1.count == 0);
#else
    return (src2 == last2) - (src1 == last1);
#endif
}

#endif // UNI_ALGO_DISABLE_COLLATE

// if caseless == false then search by code points
// if caseless == true then The Unicode Standard: 3.13 Default Caseless Matching
// with search by code points
#ifdef __cplusplus
template<typename it_in_utf8, typename it_end_utf8>
#endif
uaix_static bool impl_case_find_utf8(it_in_utf8 first1, it_end_utf8 last1,
                                     it_in_utf8 first2, it_end_utf8 last2, bool caseless,
                                     size_t* const found_pos, size_t* const found_end)
{
    it_in_utf8 src1 = first1;
    it_in_utf8 src2 = first2;
    it_in_utf8 back = src1;
    it_in_utf8 prev = src1;
    type_codept c1 = 0; // tag_can_be_uninitialized
    type_codept c2 = 0; // tag_can_be_uninitialized
#ifndef UNI_ALGO_DISABLE_FULL_CASE
    struct case_special_buffer buffer1 = {{0}}; // tag_can_be_uninitialized
    struct case_special_buffer buffer2 = {{0}}; // tag_can_be_uninitialized
    struct case_special_pair pair1 = {0, 0}; // tag_must_be_initialized
    struct case_special_pair pair2 = {0, 0}; // tag_must_be_initialized
#endif

    if (!caseless)
    {
        while (src1 != last1 && src2 != last2)
        {
            src1 = iter_utf8(src1, last1, &c1, iter_replacement);
            src2 = iter_utf8(src2, last2, &c2, iter_replacement);

            if (back == prev)
                back = src1;

            if (c1 != c2) // Restart
            {
                src2 = first2;
                src1 = back;
                prev = back;
                back = prev;
            }
        }

        if (src2 == last2)
        {
            *found_pos = (size_t)(prev - first1);
            *found_end = (size_t)(src1 - first1);
            return true;
        }

        return false;
    }

#ifndef UNI_ALGO_DISABLE_FULL_CASE
    while ((src1 != last1 || pair1.count) && (src2 != last2 || pair2.count))
    {
        src1 = iter_fold_utf8(src1, last1, &c1, &pair1, &buffer1);
        src2 = iter_fold_utf8(src2, last2, &c2, &pair2, &buffer2);
#else
    while (src1 != last1 && src2 != last2)
    {
        src1 = iter_utf8(src1, last1, &c1, iter_replacement);
        src2 = iter_utf8(src2, last2, &c2, iter_replacement);
#endif
        if (back == prev)
            back = src1;

        //if (c1 == c2) // Optimization // TODO: Test me
        //	continue;

        c1 = stages_fold(c1);
        c2 = stages_fold(c2);

#ifndef UNI_ALGO_DISABLE_FULL_CASE
        if (c1 != c2 || (src2 == last2 && !pair2.count && pair1.count)) // Restart
        {
            pair2.count = 0;
            pair1.count = 0;
#else
        if (c1 != c2) // Restart
        {
#endif
            src2 = first2;
            src1 = back;
            prev = back;
            back = prev;
        }
    }

#ifndef UNI_ALGO_DISABLE_FULL_CASE
    if (src2 == last2 && pair2.count == 0)
#else
    if (src2 == last2)
#endif
    {
        *found_pos = (size_t)(prev - first1);
        *found_end = (size_t)(src1 - first1);
        return true;
    }

    return false;
}

// if caseless == false then search by code points
// if caseless == true then The Unicode Standard: 3.13 Default Caseless Matching
// with search by code points
#ifdef __cplusplus
template<typename it_in_utf16, typename it_end_utf16>
#endif
uaix_static bool impl_case_find_utf16(it_in_utf16 first1, it_end_utf16 last1,
                                      it_in_utf16 first2, it_end_utf16 last2, bool caseless,
                                      size_t* const found_pos, size_t* const found_end)
{
    it_in_utf16 src1 = first1;
    it_in_utf16 src2 = first2;
    it_in_utf16 back = src1;
    it_in_utf16 prev = src1;
    type_codept c1 = 0; // tag_can_be_uninitialized
    type_codept c2 = 0; // tag_can_be_uninitialized
#ifndef UNI_ALGO_DISABLE_FULL_CASE
    struct case_special_buffer buffer1 = {{0}}; // tag_can_be_uninitialized
    struct case_special_buffer buffer2 = {{0}}; // tag_can_be_uninitialized
    struct case_special_pair pair1 = {0, 0}; // tag_must_be_initialized
    struct case_special_pair pair2 = {0, 0}; // tag_must_be_initialized
#endif

    if (!caseless)
    {
        while (src1 != last1 && src2 != last2)
        {
            src1 = iter_utf16(src1, last1, &c1, iter_replacement);
            src2 = iter_utf16(src2, last2, &c2, iter_replacement);

            if (back == prev)
                back = src1;

            if (c1 != c2) // Restart
            {
                src2 = first2;
                src1 = back;
                prev = back;
                back = prev;
            }
        }

        if (src2 == last2)
        {
            *found_pos = (size_t)(prev - first1);
            *found_end = (size_t)(src1 - first1);
            return true;
        }

        return false;
    }

#ifndef UNI_ALGO_DISABLE_FULL_CASE
    while ((src1 != last1 || pair1.count) && (src2 != last2 || pair2.count))
    {
        src1 = iter_fold_utf16(src1, last1, &c1, &pair1, &buffer1);
        src2 = iter_fold_utf16(src2, last2, &c2, &pair2, &buffer2);
#else
    while (src1 != last1 && src2 != last2)
    {
        src1 = iter_utf16(src1, last1, &c1, iter_replacement);
        src2 = iter_utf16(src2, last2, &c2, iter_replacement);
#endif
        if (back == prev)
            back = src1;

        //if (c1 == c2) // Optimization // TODO: Test me
        //	continue;

        c1 = stages_fold(c1);
        c2 = stages_fold(c2);

#ifndef UNI_ALGO_DISABLE_FULL_CASE
        if (c1 != c2 || (src2 == last2 && !pair2.count && pair1.count)) // Restart
        {
            pair2.count = 0;
            pair1.count = 0;
#else
        if (c1 != c2) // Restart
        {
#endif
            src2 = first2;
            src1 = back;
            prev = back;
            back = prev;
        }
    }

#ifndef UNI_ALGO_DISABLE_FULL_CASE
    if (src2 == last2 && pair2.count == 0)
#else
    if (src2 == last2)
#endif
    {
        *found_pos = (size_t)(prev - first1);
        *found_end = (size_t)(src1 - first1);
        return true;
    }

    return false;
}

#ifdef __cplusplus
template<typename it_in_utf8, typename it_end_utf8>
#endif
uaix_static bool impl_case_like_utf8(it_in_utf8 first1, it_end_utf8 last1,
                                     it_in_utf8 first2, it_end_utf8 last2, bool caseless,
                                     type_codept all, type_codept one, type_codept escape)
{
    it_in_utf8 src1 = first1;
    it_in_utf8 src2 = first2;
    it_in_utf8 back1 = src1;
    it_in_utf8 prev1 = src1;
    it_in_utf8 back2 = src2;
    type_codept c1 = 0; // tag_can_be_uninitialized
    type_codept c2 = 0; // tag_can_be_uninitialized
    bool skip1 = false; // tag_must_be_initialized
    bool multi = false; // tag_must_be_initialized
    bool prev_escape = false; // tag_must_be_initialized
#ifndef UNI_ALGO_DISABLE_FULL_CASE
    struct case_special_buffer buffer1 = {{0}}; // tag_can_be_uninitialized
    struct case_special_buffer buffer2 = {{0}}; // tag_can_be_uninitialized
    struct case_special_pair pair1 = {0, 0}; // tag_must_be_initialized
    struct case_special_pair pair2 = {0, 0}; // tag_must_be_initialized
#endif

    // Only ASCII is supported for all and one in a pattern
    // because we use code units in some places to simplify the code
    // it is not affects escape
    if (all > 0x7F || one > 0x7F)
        return false;

    // If all == escape or one == escape set it to a code point
    // that is outside Unicode range so we just ignore one of them
    if (all == escape) all = 0xFFFFFFFF;
    if (one == escape) one = 0xFFFFFFFF;

    if (!caseless) // no-op
        return false;

#ifndef UNI_ALGO_DISABLE_FULL_CASE
    while ((src1 != last1 || pair1.count || skip1) && (src2 != last2 || pair2.count))
    {
        if (skip1)
            skip1 = false;
        else
            src1 = iter_fold_utf8(src1, last1, &c1, &pair1, &buffer1);
        src2 = iter_fold_utf8(src2, last2, &c2, &pair2, &buffer2);
#else
    while ((src1 != last1 || skip1) && src2 != last2)
    {
        if (skip1)
            skip1 = false;
        else
            src1 = iter_utf8(src1, last1, &c1, iter_replacement);
        src2 = iter_utf8(src2, last2, &c2, iter_replacement);
#endif

        if (back1 == prev1)
            back1 = src1;

        if (prev_escape)
            prev_escape = false;
        else
        {
            // If escape == 0 it won't be used
            if (escape && c2 == escape)
            {
                prev_escape = true;
                skip1 = true;
                continue;
            }
            if (c2 == all)
            {
                back1 = src1;
                back2 = src2;
                skip1 = true;
                multi = true;
                continue;
            }
            if (c2 == one)
                continue;
        }

        //if (c1 == c2) // Optimization // TODO: Test me
        //	continue;

        c1 = stages_fold(c1);
        c2 = stages_fold(c2);

#ifndef UNI_ALGO_DISABLE_FULL_CASE
        if (c1 != c2
            || (src2 != last2 && ((type_codept)*src2 == all || (type_codept)*src2 == one)
            && !pair2.count && pair1.count)) // Restart
        {
            pair2.count = 0;
            pair1.count = 0;
#else
        if (c1 != c2) // Restart
        {
#endif
            if (multi)
                src2 = back2;
            else
                return false;

            src1 = back1;
            prev1 = back1;
            back1 = prev1;
        }
    }

    //if (src2 == last2 && (src1 == last1 || c2 == '%'))
    //	return true;
    //if ((src2 == last2 || (*src2 == '%' && ++src2 == last2)) && (src1 == last1 || c2 == '%'))
    //	return true;

#ifndef UNI_ALGO_DISABLE_FULL_CASE
    // Test: "abc123xyz789" "%abc%xyz%"
    //if ((src1 == last1 && pair1.count == 0) || (first2 == last2 || c2 == all)) // second empty = not match
    if ((src1 == last1 && pair1.count == 0) || (first2 != last2 && c2 == all)) // second empty = match
    {
#else
    //if (src1 == last1 || (first2 == last2 || c2 == all)) // second empty = not match
    if (src1 == last1 || (first2 != last2 && c2 == all)) // second empty = match
    {
#endif
        // Test: "abc123xyz" "%abc%xyz%" | "abc123xyz" "%abc%xyz%%%"
        while (src2 != last2 && (type_codept)*src2 == all) ++src2;

        if (src2 == last2)
            return true;
    }

    return false;
}

#ifndef UNI_ALGO_DISABLE_SEGMENT_WORD

#ifdef __cplusplus
template<typename it_in_utf8, typename it_end_utf8, typename it_out_utf8>
#endif
uaix_static size_t case_title_utf8(it_in_utf8 first, it_end_utf8 last, it_out_utf8 result)
{
    /* Title case rules from The Unicode Standard:
     * toTitlecase(X): Find the word boundaries in X according to The Unicode Standard Annex #29,
     * "Unicode Text Segmentation." For each word boundary, find the first cased character F
     * following the word boundary. If F exists, map F to Titlecase_Mapping(F);
     * then map all characters C between F and the following word boundary to Lowercase_Mapping(C).
     */

    it_in_utf8 src = first;
    it_in_utf8 brk = first;
    it_in_utf8 prev_brk = first;
    it_out_utf8 dst = result;
    type_codept c = 0; // tag_can_be_uninitialized
    bool found_break = false; // tag_must_be_initialized
    bool make_lower = false; // tag_must_be_initialized

    type_codept word_prop = 0; // Not used here
    struct impl_segment_word_state state = {0,0,0,0,0,0,0}; // tag_can_be_uninitialized
    impl_segment_word_state_reset(&state);

    while (src != last)
    {
        it_in_utf8 prev = src;
        src = iter_utf8(src, last, &c, iter_replacement);

        if (!found_break)
        {
            // Find break (if at the end then force break)
            if (segment_word_utf8(&state, c, &word_prop, src, last) || src == last)
            {
                //brk = prev;
                brk = src;
                src = prev_brk;
                prev_brk = prev;
                found_break = true;
                make_lower = false;
            }
            continue;
        }
        //else if (brk == prev)
        else if (brk == src) // Found previous break
        {
            found_break = false;
            // If not at the end then find next break else output last code point
            if (src != last)
                continue;
        }

        if (!make_lower)
        {
            // If Cased then make it title else output as is
            if (stages_case_prop(c) & prop_Cased)
            {
                // Make lower all code points after title
                make_lower = true;

#ifndef UNI_ALGO_DISABLE_FULL_CASE
                if (stages_special_title_check(c))
                {
                    struct case_special_buffer buffer = {{0}};
                    const size_t size = stages_special_title(c, &buffer);

                    for (size_t i = 0; i < size; ++i)
                        dst = codepoint_to_utf8(buffer.cps[i], dst);

                    continue;
                }
#endif
                c = stages_title(c);
            }
        }
        else
        {
#ifndef UNI_ALGO_DISABLE_FULL_CASE
            if (c == 0x0130) // tag_lowercase_special
            {
                *dst++ = (type_char8)(type_codept)0x69;
                *dst++ = (type_char8)(type_codept)0xCC;
                *dst++ = (type_char8)(type_codept)0x87;
                continue;
            }
            if (c == 0x03A3) // Final_Sigma
            {
                if (!case_final_sigma_fwd_utf8(src, last) &&
                    case_final_sigma_rev_utf8(first, prev))
                {
                    *dst++ = (type_char8)(type_codept)0xCF;
                    *dst++ = (type_char8)(type_codept)0x82;
                    continue;
                }
            }
#endif
            c = stages_lower(c);
        }

        dst = codepoint_to_utf8(c, dst);
    }

    return (size_t)(dst - result);
}

#ifdef __cplusplus
template<typename it_in_utf16, typename it_end_utf16, typename it_out_utf16>
#endif
uaix_static size_t case_title_utf16(it_in_utf16 first, it_end_utf16 last, it_out_utf16 result)
{
    it_in_utf16 src = first;
    it_in_utf16 brk = first;
    it_in_utf16 prev_brk = first;
    it_out_utf16 dst = result;
    type_codept c = 0; // tag_can_be_uninitialized
    bool found_break = false; // tag_must_be_initialized
    bool make_lower = false; // tag_must_be_initialized

    type_codept word_prop = 0; // Not used here
    struct impl_segment_word_state state = {0,0,0,0,0,0,0}; // tag_can_be_uninitialized
    impl_segment_word_state_reset(&state);

    while (src != last)
    {
        it_in_utf16 prev = src;
        src = iter_utf16(src, last, &c, iter_replacement);

        if (!found_break)
        {
            // Find break (if at the end then force break)
            if (segment_word_utf16(&state, c, &word_prop, src, last) || src == last)
            {
                //brk = prev;
                brk = src;
                src = prev_brk;
                prev_brk = prev;
                found_break = true;
                make_lower = false;
            }
            continue;
        }
        //else if (brk == prev)
        else if (brk == src) // Found previous break
        {
            found_break = false;
            // If not at the end then find next break else output last code point
            if (src != last)
                continue;
        }

        if (!make_lower)
        {
            // If Cased then make it title else output as is
            if (stages_case_prop(c) & prop_Cased)
            {
                // Make lower all code points after title
                make_lower = true;

#ifndef UNI_ALGO_DISABLE_FULL_CASE
                if (stages_special_title_check(c))
                {
                    struct case_special_buffer buffer = {{0}};
                    const size_t size = stages_special_title(c, &buffer);

                    for (size_t i = 0; i < size; ++i)
                        dst = codepoint_to_utf16(buffer.cps[i], dst);

                    continue;
                }
#endif
                c = stages_title(c);
            }
        }
        else
        {
#ifndef UNI_ALGO_DISABLE_FULL_CASE
            if (c == 0x0130) // tag_lowercase_special
            {
                *dst++ = (type_char16)0x0069;
                *dst++ = (type_char16)0x0307;
                continue;
            }
            else if (c == 0x03A3) // Final_Sigma
            {
                if (!case_final_sigma_fwd_utf16(src, last) &&
                    case_final_sigma_rev_utf16(first, prev))
                {
                    *dst++ = (type_char16)0x03C2;
                    continue;
                }
            }
#endif
            c = stages_lower(c);
        }

        dst = codepoint_to_utf16(c, dst);
    }

    return (size_t)(dst - result);
}

#endif // UNI_ALGO_DISABLE_SEGMENT_WORD

// This is just an example how sort keys can look with this simple collation algorithm.
// They are not that usefull so these functions are disabled for now.
#ifdef UNI_ALGO_EXPERIMENTAL

#ifndef UNI_ALGO_DISABLE_COLLATE

#ifndef UNI_ALGO_DISABLE_FULL_CASE
uaix_const size_t impl_x_case_sortkey_utf8  = 5; // tag_unicode_stable_value
uaix_const size_t impl_x_case_sortkey_utf16 = 9; // tag_unicode_stable_value
#else
uaix_const size_t impl_x_case_sortkey_utf8  = 3; // tag_unicode_stable_value
uaix_const size_t impl_x_case_sortkey_utf16 = 3; // tag_unicode_stable_value
#endif
// All these values are Unicode stable values because Case_Folding is stable,
// https://www.unicode.org/policies/stability_policy.html#Property_Value

#ifdef __cplusplus
template<typename it_out_utf8>
#endif
uaix_always_inline_tmpl
uaix_static it_out_utf8 codepoint_to_sortkey(type_codept c, it_out_utf8 dst)
{
    // Store sort key as 3 bytes for every code point, without null bytes
    // This is not very effective but at least this is simple and fast
    // xxxxxxxx+1 1xxxxxxx 1xxxxxxx (max is 0x3FBFFF (256-1)*128*128)
    // our code point weight cannot be > 0x3FBFFF
    *dst++ = (type_char8)(        (c >> 14) + 1);
    *dst++ = (type_char8)(0x80 | ((c >> 7) & 0x7F));
    *dst++ = (type_char8)(0x80 |  (c       & 0x7F));

    return dst;
}

// This function guarantees that comparing 2 sort keys with binary comparison
// gives exactly the same result as comparing 2 strings with impl_case_collate_utf8
#ifdef __cplusplus
template<typename it_in_utf8, typename it_end_utf8, typename it_out_utf8>
#endif
uaix_static size_t impl_case_sortkey_utf8(it_in_utf8 first, it_end_utf8 last, it_out_utf8 result, bool caseless)
{
    it_in_utf8 src = first;
    it_out_utf8 dst = result;
    type_codept c = 0; // tag_can_be_uninitialized
#ifndef UNI_ALGO_DISABLE_FULL_CASE
    struct case_special_buffer buffer = {{0}}; // tag_can_be_uninitialized
    struct case_special_pair pair = {0, 0}; // tag_must_be_initialized
#endif

    // The algorithm must be consistent with impl_utf8collate

    if (!caseless)
    {
        while (src != last)
        {
            src = iter_utf8(src, last, &c, iter_replacement);

            c = stages_order(c);

            dst = codepoint_to_sortkey(c, dst);
        }

        return (size_t)(dst - result);
    }

#ifndef UNI_ALGO_DISABLE_FULL_CASE
    while (src != last || pair.count)
    {
        src = iter_fold_utf8(src, last, &c, &pair, &buffer);
#else
    while (src != last)
    {
        src = iter_utf8(src, last, &c, iter_replacement);
#endif
        c = stages_fold(c);
        c = stages_order(c);

        dst = codepoint_to_sortkey(c, dst);
    }

    return (size_t)(dst - result);
}

// This function guarantees that comparing 2 sort keys with binary comparison
// gives exactly the same result as comparing 2 strings with impl_case_collate_utf16
#ifdef __cplusplus
template<typename it_in_utf16, typename it_end_utf16, typename it_out_utf8>
#endif
uaix_static size_t impl_case_sortkey_utf16(it_in_utf16 first, it_end_utf16 last, it_out_utf8 result, bool caseless)
{
    it_in_utf16 src = first;
    it_out_utf8 dst = result;
    type_codept c = 0; // tag_can_be_uninitialized
#ifndef UNI_ALGO_DISABLE_FULL_CASE
    struct case_special_buffer buffer = {{0}}; // tag_can_be_uninitialized
    struct case_special_pair pair = {0, 0}; // tag_must_be_initialized
#endif

    // The algorithm must be consistent with impl_utf8collate

    if (!caseless)
    {
        while (src != last)
        {
            src = iter_utf16(src, last, &c, iter_replacement);

            c = stages_order(c);

            dst = codepoint_to_sortkey(c, dst);
        }

        return (size_t)(dst - result);
    }

#ifndef UNI_ALGO_DISABLE_FULL_CASE
    while (src != last || pair.count)
    {
        src = iter_fold_utf16(src, last, &c, &pair, &buffer);
#else
    while (src != last)
    {
        src = iter_utf16(src, last, &c, iter_replacement);
#endif
        c = stages_fold(c);
        c = stages_order(c);

        dst = codepoint_to_sortkey(c, dst);
    }

    return (size_t)(dst - result);
}

#ifdef __cplusplus
template<typename it_in_utf8, typename it_end_utf8, typename it_out_utf8>
#endif
uaix_static size_t impl_case_sortkey_loc_utf8(it_in_utf8 first, it_end_utf8 last, it_out_utf8 result, int mode, type_codept language)
{
    if (language == 0)
        return impl_case_sortkey_utf8(first, last, result, mode ? true : false);
    return 0;
}

#ifdef __cplusplus
template<typename it_in_utf16, typename it_end_utf16, typename it_out_utf8>
#endif
uaix_static size_t impl_case_sortkey_loc_utf16(it_in_utf16 first, it_end_utf16 last, it_out_utf8 result, int mode, type_codept language)
{
    if (language == 0)
        return impl_case_sortkey_utf16(first, last, result, mode ? true : false);
    return 0;
}

#endif // UNI_ALGO_DISABLE_COLLATE

#endif // UNI_ALGO_EXPERIMENTAL

#ifdef __cplusplus
template<typename it_in_utf8, typename it_end_utf8, typename it_out_utf8, bool contiguous = true>
#endif
uaix_static size_t impl_case_map_loc_utf8(it_in_utf8 first, it_end_utf8 last, it_out_utf8 result, int mode, type_codept language)
{
    // This function is a simple wrapper for case-insensitive casemap
    // with the same number of parameters as locale case functions
    // to make it easier to use with C++ templates.

    if (language == 0)
#ifdef __cplusplus
        return impl_case_map_utf8<it_in_utf8, it_end_utf8, it_out_utf8, contiguous>(first, last, result, mode);
#else
        return impl_case_map_utf8(first, last, result, mode);
#endif
    return 0;
}

#ifdef __cplusplus
template<typename it_in_utf16, typename it_end_utf16, typename it_out_utf16>
#endif
uaix_static size_t impl_case_map_loc_utf16(it_in_utf16 first, it_end_utf16 last, it_out_utf16 result, int mode, type_codept language)
{
    if (language == 0)
        return impl_case_map_utf16(first, last, result, mode);
    return 0;
}

// Expose properties for a wrapper
// Must always be at the end of the file

uaix_always_inline
uaix_static type_codept impl_case_get_prop(type_codept c)
{
    // Treat all invalid as replacement character (U+FFFD)
    if (c > 0x10FFFF)
        c = 0xFFFD;

    return stages(c, stage1_case_prop, stage2_case_prop);
}

uaix_always_inline
uaix_static bool impl_case_is_lowercase_prop(type_codept prop)
{
    // The Unicode Standard: DerivedCoreProperties.txt -> Lowercase
    return (prop & prop_Lowercase) ? true : false;
}

uaix_always_inline
uaix_static bool impl_case_is_uppercase_prop(type_codept prop)
{
    // The Unicode Standard: DerivedCoreProperties.txt -> Uppercase
    return (prop & prop_Uppercase) ? true : false;
}

uaix_always_inline
uaix_static bool impl_case_is_cased_prop(type_codept prop)
{
    // The Unicode Standard: DerivedCoreProperties.txt -> Cased
    return (prop & prop_Cased) ? true : false;
}

uaix_always_inline
uaix_static bool impl_case_is_case_ignorable_prop(type_codept prop)
{
    // The Unicode Standard: DerivedCoreProperties.txt -> Case_Ignorable
    return (prop & prop_Cased_Ignorable) ? true : false;
}

uaix_always_inline
uaix_static bool impl_case_is_soft_dotted_prop(type_codept prop)
{
    // The Unicode Standard: PropList.txt -> Soft_Dotted
    return (prop & prop_Soft_Dotted) ? true : false;
}

uaix_always_inline
uaix_static type_codept impl_case_to_simple_lowercase(type_codept c)
{
    return (c <= 0x10FFFF && !(c >= 0xD800 && c <= 0xDFFF)) ? stages_lower(c) : 0xFFFD;
}

uaix_always_inline
uaix_static type_codept impl_case_to_simple_uppercase(type_codept c)
{
    return (c <= 0x10FFFF && !(c >= 0xD800 && c <= 0xDFFF)) ? stages_upper(c) : 0xFFFD;
}

uaix_always_inline
uaix_static type_codept impl_case_to_simple_casefold(type_codept c)
{
    return (c <= 0x10FFFF && !(c >= 0xD800 && c <= 0xDFFF)) ? stages_fold(c) : 0xFFFD;
}

#ifndef UNI_ALGO_DISABLE_SEGMENT_WORD
uaix_always_inline
uaix_static type_codept impl_case_to_simple_titlecase(type_codept c)
{
    return (c <= 0x10FFFF && !(c >= 0xD800 && c <= 0xDFFF)) ? stages_title(c) : 0xFFFD;
}
#endif // UNI_ALGO_DISABLE_SEGMENT_WORD

#ifndef UNI_ALGO_DISABLE_FULL_CASE

#ifdef __cplusplus
template<typename it_out_utf32>
#endif
uaix_always_inline_tmpl
uaix_static size_t impl_case_to_lowercase(type_codept c, it_out_utf32 dst)
{
    if (c == 0x0130) // tag_lowercase_special
    {
        *dst++ = 0x0069;
        *dst++ = 0x0307;
        return 2;
    }
    *dst = (type_char32)impl_case_to_simple_lowercase(c);
    return 1;

}

#ifdef __cplusplus
template<typename it_out_utf32>
#endif
uaix_always_inline_tmpl
uaix_static size_t impl_case_to_uppercase(type_codept c, it_out_utf32 dst)
{
    const size_t n = (c <= impl_special_casing_max) ? stages(c, stage1_special_upper, stage2_special_upper) : 0;
    if (n)
    {
        *dst++ = stage3_special_upper[n][1];
        *dst++ = stage3_special_upper[n][2];
        *dst++ = stage3_special_upper[n][3];
        return stage3_special_upper[n][0];
    }
    *dst = (type_char32)impl_case_to_simple_uppercase(c);
    return 1;
}

#ifdef __cplusplus
template<typename it_out_utf32>
#endif
uaix_always_inline_tmpl
uaix_static size_t impl_case_to_casefold(type_codept c, it_out_utf32 dst)
{
    const size_t n = (c <= impl_special_casing_max) ? stages(c, stage1_special_fold, stage2_special_fold) : 0;
    if (n)
    {
        *dst++ = stage3_special_fold[n][1];
        *dst++ = stage3_special_fold[n][2];
        *dst++ = stage3_special_fold[n][3];
        return stage3_special_fold[n][0];
    }
    *dst = (type_char32)impl_case_to_simple_casefold(c);
    return 1;
}

#ifndef UNI_ALGO_DISABLE_SEGMENT_WORD
#ifdef __cplusplus
template<typename it_out_utf32>
#endif
uaix_always_inline_tmpl
uaix_static size_t impl_case_to_titlecase(type_codept c, it_out_utf32 dst)
{
    const size_t n = (c <= impl_special_casing_max) ? stages(c, stage1_special_title, stage2_special_title) : 0;
    if (n)
    {
        *dst++ = stage3_special_title[n][1];
        *dst++ = stage3_special_title[n][2];
        *dst++ = stage3_special_title[n][3];
        return stage3_special_title[n][0];
    }
    *dst = impl_case_to_simple_titlecase(c);
    return 1;
}
#endif // UNI_ALGO_DISABLE_SEGMENT_WORD

#endif // UNI_ALGO_DISABLE_FULL_CASE

UNI_ALGO_IMPL_NAMESPACE_END

#include "internal_undefs.h"

#endif // UNI_ALGO_IMPL_CASE_H_UAIH

/* Public Domain Contract
 *
 * This is free and unencumbered software released into the public domain.
 *
 * Anyone is free to copy, modify, publish, use, compile, sell, or distribute this
 * software, either in source code form or as a compiled binary, for any purpose,
 * commercial or non-commercial, and by any means.
 *
 * In jurisdictions that recognize copyright laws, the author or authors of this
 * software dedicate any and all copyright interest in the software to the public
 * domain. We make this dedication for the benefit of the public at large and to
 * the detriment of our heirs and successors. We intend this dedication to be an
 * overt act of relinquishment in perpetuity of all present and future rights to
 * this software under copyright law.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO  THE  WARRANTIES  OF  MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR  PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN
 * ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION
 * WITH THE  SOFTWARE  OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
 *
 * MIT Contract
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO  THE WARRANTIES OF  MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT,  TORT OR OTHERWISE, ARISING FROM,
 * OUT OF  OR  IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */

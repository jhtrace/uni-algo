/* Unicode Algorithms Implementation.
 * License: Public Domain or MIT - sign whatever you want.
 * See notice at the end of this file. */

#ifndef UNI_ALGO_IMPL_WIDTH_H_UAIH
#define UNI_ALGO_IMPL_WIDTH_H_UAIH

#include "impl_iter.h"
#include "impl_prop.h"
#include "impl_segment_grapheme.h"

#include "internal_defines.h"

UNI_ALGO_IMPL_NAMESPACE_BEGIN

// Display width of a string: the number of columns the string takes in a terminal
// or in a monospaced font. The string is split into extended grapheme clusters (UAX #29)
// and the width of a cluster is the sum of the widths of its code points (see impl_prop_display_width)
// with these exceptions that follow how emoji are shown (UTS #51):
// 1. A cluster that starts with Emoji=Yes and contains VARIATION SELECTOR-16 (U+FE0F) takes 2 columns.
// 2. A cluster that starts with Emoji=Yes and contains VARIATION SELECTOR-15 (U+FE0E) takes 1 column.
// 3. A cluster that starts with Extended_Pictographic (emoji ZWJ sequences, emoji modifier sequences,
//    emoji tag sequences) takes the width of its widest code point.
// 4. A cluster that starts with Regional_Indicator takes 2 columns if it is a pair (a flag), 1 otherwise.

struct width_cluster
{
    type_codept base;
    size_t width_sum;
    size_t width_max;
    bool single;
    bool has_RI;
    bool has_VS15;
    bool has_VS16;
};

uaix_always_inline
uaix_static void width_cluster_start(struct width_cluster* const cluster, type_codept c, size_t ambiguous_width)
{
    const size_t width = impl_prop_display_width(c, ambiguous_width);

    cluster->base = c;
    cluster->width_sum = width;
    cluster->width_max = width;
    cluster->single = true;
    cluster->has_RI = false;
    cluster->has_VS15 = false;
    cluster->has_VS16 = false;
}

uaix_always_inline
uaix_static void width_cluster_add(struct width_cluster* const cluster, type_codept c, size_t ambiguous_width)
{
    if (c == 0xFE0F)
        cluster->has_VS16 = true;
    else if (c == 0xFE0E)
        cluster->has_VS15 = true;
    else if (c >= 0x1F1E6 && c <= 0x1F1FF)
        cluster->has_RI = true;

    const size_t width = impl_prop_display_width(c, ambiguous_width);

    cluster->single = false;
    cluster->width_sum += width;
    if (width > cluster->width_max)
        cluster->width_max = width;
}

uaix_always_inline
uaix_static size_t width_cluster_end(const struct width_cluster* const cluster)
{
    // A cluster of one code point takes the width of the code point
    if (cluster->single)
        return cluster->width_sum;

    const type_codept base_prop2 = impl_prop_get_prop2(cluster->base);

    if (base_prop2 & prop2_Emoji)
    {
        if (cluster->has_VS16)
            return 2;
        if (cluster->has_VS15)
            return 1;
    }
    if (base_prop2 & prop2_Extended_Pictographic)
        return cluster->width_max;
    // A pair of Regional_Indicator
    if (cluster->has_RI && cluster->base >= 0x1F1E6 && cluster->base <= 0x1F1FF)
        return 2;

    return cluster->width_sum;
}

#ifdef __cplusplus
template<typename it_in_utf8, typename it_end_utf8>
#endif
uaix_static size_t impl_display_width_utf8(it_in_utf8 first, it_end_utf8 last, size_t ambiguous_width)
{
    it_in_utf8 src = first;
    size_t result = 0;

    if (src == last)
        return 0;

    struct impl_segment_grapheme_state state = {0,0,0,false}; // tag_can_be_uninitialized
    impl_segment_grapheme_state_reset(&state);

    struct width_cluster cluster = {0,0,0,false,false,false,false}; // tag_can_be_uninitialized

    type_codept c = 0; // tag_can_be_uninitialized
    src = iter_utf8(src, last, &c, iter_replacement);
    inline_segment_grapheme(&state, c);
    width_cluster_start(&cluster, c, ambiguous_width);

    while (src != last)
    {
        // Fast route for runs of printable ASCII: every printable ASCII code point that is followed
        // by ASCII is a cluster of 1 column, there is always a boundary before printable ASCII
        // except after Prepend (GB9b). The last code point of the run starts a new cluster because
        // it can be followed by Extend etc.
        if ((*src & 0xFF) >= 0x20 && (*src & 0xFF) < 0x7F &&
            segment_grapheme_prop(state.prev_cp_prop) != prop_GB_Prepend)
        {
            result += width_cluster_end(&cluster);

            size_t count = 0;
            do
            {
                c = (*src & 0xFF);
                ++src;
                ++count;
            }
            while (src != last && (*src & 0xFF) >= 0x20 && (*src & 0xFF) < 0x7F);

            result += count - 1;
            width_cluster_start(&cluster, c, ambiguous_width);

            // The same state as segment_grapheme_ascii leaves after printable ASCII
            state.state = state_segment_grapheme_continue;
            state.InCB_Linker = false;
            state.prev_cp = c;
            state.prev_cp_prop = 0;

            continue;
        }

        src = iter_utf8(src, last, &c, iter_replacement);

        if (inline_segment_grapheme(&state, c))
        {
            result += width_cluster_end(&cluster);
            width_cluster_start(&cluster, c, ambiguous_width);
        }
        else
            width_cluster_add(&cluster, c, ambiguous_width);
    }

    return result + width_cluster_end(&cluster);
}

// UTF-16 function is generated from UTF-8 function but uses 0xFFFF mask in the fast route for ASCII

#ifdef __cplusplus
template<typename it_in_utf16, typename it_end_utf16>
#endif
uaix_static size_t impl_display_width_utf16(it_in_utf16 first, it_end_utf16 last, size_t ambiguous_width)
{
    it_in_utf16 src = first;
    size_t result = 0;

    if (src == last)
        return 0;

    struct impl_segment_grapheme_state state = {0,0,0,false}; // tag_can_be_uninitialized
    impl_segment_grapheme_state_reset(&state);

    struct width_cluster cluster = {0,0,0,false,false,false,false}; // tag_can_be_uninitialized

    type_codept c = 0; // tag_can_be_uninitialized
    src = iter_utf16(src, last, &c, iter_replacement);
    inline_segment_grapheme(&state, c);
    width_cluster_start(&cluster, c, ambiguous_width);

    while (src != last)
    {
        // Fast route for runs of printable ASCII: every printable ASCII code point that is followed
        // by ASCII is a cluster of 1 column, there is always a boundary before printable ASCII
        // except after Prepend (GB9b). The last code point of the run starts a new cluster because
        // it can be followed by Extend etc.
        if ((*src & 0xFFFF) >= 0x20 && (*src & 0xFFFF) < 0x7F &&
            segment_grapheme_prop(state.prev_cp_prop) != prop_GB_Prepend)
        {
            result += width_cluster_end(&cluster);

            size_t count = 0;
            do
            {
                c = (*src & 0xFFFF);
                ++src;
                ++count;
            }
            while (src != last && (*src & 0xFFFF) >= 0x20 && (*src & 0xFFFF) < 0x7F);

            result += count - 1;
            width_cluster_start(&cluster, c, ambiguous_width);

            // The same state as segment_grapheme_ascii leaves after printable ASCII
            state.state = state_segment_grapheme_continue;
            state.InCB_Linker = false;
            state.prev_cp = c;
            state.prev_cp_prop = 0;

            continue;
        }

        src = iter_utf16(src, last, &c, iter_replacement);

        if (inline_segment_grapheme(&state, c))
        {
            result += width_cluster_end(&cluster);
            width_cluster_start(&cluster, c, ambiguous_width);
        }
        else
            width_cluster_add(&cluster, c, ambiguous_width);
    }

    return result + width_cluster_end(&cluster);
}

UNI_ALGO_IMPL_NAMESPACE_END

#include "internal_undefs.h"

#endif // UNI_ALGO_IMPL_WIDTH_H_UAIH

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

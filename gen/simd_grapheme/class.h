/* Generator for Unicode Algorithms Implementation.
 * License: Public Domain or MIT - choose whatever you want.
 * See LICENSE.md */

// The class of a code point for the vectorized grapheme cluster boundaries
// (include/uni_algo/internal/simd_grapheme.h), made from the grapheme data of the library.
// Used by gen/simd_grapheme/main.cpp to make the table and by the tests to check it.

#pragma once

#include "../../include/uni_algo/internal/simd_grapheme_classes.h"
#include "../../include/uni_algo/ranges_grapheme.h"

inline unsigned char gen_simd_grapheme_class(char32_t c)
{
    using namespace una::detail;
    namespace s = una::detail::simd;

    if (c >= 0xD800 && c <= 0xDFFF)
        return s::gc_plain; // never seen: the iterator gives U+FFFD for surrogates

    const type_codept raw = stages_segment_grapheme_prop(c);
    const type_codept prop = segment_grapheme_prop(raw);
    const type_codept incb = segment_grapheme_prop_inCB(raw);

    if (prop == 0 && incb == 0)
        return s::gc_plain;
    if (prop == 0 && incb == prop_GB_InCB_Consonant)
        return s::gc_cons;
    if ((prop == prop_GB_Control || prop == prop_GB_LF) && incb == 0)
        return s::gc_ctrl;
    if (prop == prop_GB_Extend && incb == 0)
        return s::gc_ext;
    if (prop == prop_GB_Extend && incb == prop_GB_InCB_Linker)
        return s::gc_ext_link;
    if (prop == prop_GB_Extend && incb == prop_GB_InCB_Extend)
        return s::gc_ext_cb;
    if (prop == prop_GB_ZWJ && incb == prop_GB_InCB_Extend)
        return s::gc_zwj;
    if (prop == prop_GB_SpacingMark && incb == 0)
        return s::gc_spm;
    if (prop == prop_GB_Extended_Pictographic && incb == 0)
        return s::gc_ep;
    if (prop == prop_GB_LV && incb == 0)
        return s::gc_lv;
    if (prop == prop_GB_LVT && incb == 0)
        return s::gc_lvt;

    // CR, Prepend, Regional_Indicator, L, V, T and any combination not listed above
    return s::gc_spec;
}

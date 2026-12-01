/* Unicode Algorithms Implementation by Marl Gigical.
 * License: Public Domain or MIT - sign whatever you want.
 * See notice at the end of this file. */

#ifndef UNI_ALGO_IMPL_SEGMENT_LINE_BREAK_H_UAIH
#define UNI_ALGO_IMPL_SEGMENT_LINE_BREAK_H_UAIH

#include "impl_iter.h"

#include "internal_defines.h"
#include "internal_stages.h"

#ifndef UNI_ALGO_STATIC_DATA
#include "data/extern_segment_line_break.h"
#else
#include "data/data_segment_line_break.h"
#endif

UNI_ALGO_IMPL_NAMESPACE_BEGIN

// Unicode Line Breaking Algorithm
// https://www.unicode.org/reports/tr14/
//
// The default algorithm without tailoring. LB1 is resolved by the generator in the default way:
// AI, SG and XX are AL, SA is CM if General_Category is Mn or Mc and AL otherwise, CJ is NS.
// So there is no dictionary or other line breaking inside words for scripts like Thai, Lao,
// Khmer or Myanmar, between their words there is a break opportunity only where there are spaces.

// See generator_segment_line_break in gen/gen.h

uaix_const type_codept prop_LB_AL    = 0;
uaix_const type_codept prop_LB_BK    = 1;
uaix_const type_codept prop_LB_CR    = 2;
uaix_const type_codept prop_LB_LF    = 3;
uaix_const type_codept prop_LB_NL    = 4;
uaix_const type_codept prop_LB_SP    = 5;
uaix_const type_codept prop_LB_ZW    = 6;
uaix_const type_codept prop_LB_CM    = 7;
uaix_const type_codept prop_LB_ZWJ   = 8;
uaix_const type_codept prop_LB_WJ    = 9;
uaix_const type_codept prop_LB_GL    = 10;
uaix_const type_codept prop_LB_EX    = 11;
uaix_const type_codept prop_LB_CL    = 12;
uaix_const type_codept prop_LB_CP    = 13;
uaix_const type_codept prop_LB_SY    = 14;
uaix_const type_codept prop_LB_OP    = 15;
uaix_const type_codept prop_LB_QU    = 16; // QU that is neither Pi nor Pf
uaix_const type_codept prop_LB_QU_Pi = 17; // QU and General_Category=Pi
uaix_const type_codept prop_LB_QU_Pf = 18; // QU and General_Category=Pf
uaix_const type_codept prop_LB_IS    = 19;
uaix_const type_codept prop_LB_NS    = 20;
uaix_const type_codept prop_LB_B2    = 21;
uaix_const type_codept prop_LB_CB    = 22;
uaix_const type_codept prop_LB_HY    = 23;
uaix_const type_codept prop_LB_HH    = 24;
uaix_const type_codept prop_LB_BA    = 25;
uaix_const type_codept prop_LB_BB    = 26;
uaix_const type_codept prop_LB_HL    = 27;
uaix_const type_codept prop_LB_IN    = 28;
uaix_const type_codept prop_LB_NU    = 29;
uaix_const type_codept prop_LB_PR    = 30;
uaix_const type_codept prop_LB_PO    = 31;
uaix_const type_codept prop_LB_ID    = 32;
uaix_const type_codept prop_LB_EB    = 33;
uaix_const type_codept prop_LB_EM    = 34;
uaix_const type_codept prop_LB_JL    = 35;
uaix_const type_codept prop_LB_JV    = 36;
uaix_const type_codept prop_LB_JT    = 37;
uaix_const type_codept prop_LB_H2    = 38;
uaix_const type_codept prop_LB_H3    = 39;
uaix_const type_codept prop_LB_AK    = 40;
uaix_const type_codept prop_LB_AP    = 41;
uaix_const type_codept prop_LB_AS    = 42;
uaix_const type_codept prop_LB_VF    = 43;
uaix_const type_codept prop_LB_VI    = 44;
uaix_const type_codept prop_LB_RI    = 45;
// Not in the data
uaix_const type_codept prop_LB_eot   = 62; // End of text in a lookahead
uaix_const type_codept prop_LB_sot   = 63; // Start of text, nothing before an element

uaix_const type_codept mask_LB_class           = 0x3F;
uaix_const type_codept flag_LB_EastAsian       = 0x40;  // East_Asian_Width is F, W or H
uaix_const type_codept flag_LB_ExtPictCn       = 0x80;  // Extended_Pictographic and General_Category is Cn
uaix_const type_codept flag_LB_DottedCircle    = 0x100; // U+25CC DOTTED CIRCLE (LB28a), not in the data

uaix_const int impl_line_break_none      = 0; // No break opportunity
uaix_const int impl_line_break_allowed   = 1; // Break opportunity
uaix_const int impl_line_break_mandatory = 2; // Mandatory break after a hard line break

uaix_const int state_segment_line_break_begin    = 0;
uaix_const int state_segment_line_break_continue = 1;

// Where we are in a number for LB25: NU ( SY | IS )* ( CL | CP )?
uaix_const int num_segment_line_break_none  = 0;
uaix_const int num_segment_line_break_nu    = 1; // NU ( SY | IS )*
uaix_const int num_segment_line_break_close = 2; // NU ( SY | IS )* ( CL | CP )

uaix_always_inline
uaix_static type_codept segment_line_break_prop(type_codept c)
{
    const type_codept prop = stages(c, stage1_segment_line_break, stage2_segment_line_break);

    return (c == 0x25CC) ? (prop | flag_LB_DottedCircle) : prop;
}

uaix_always_inline
uaix_static bool segment_line_break_is_hard(type_codept k)
{
    return (k == prop_LB_BK || k == prop_LB_CR || k == prop_LB_LF || k == prop_LB_NL);
}

uaix_always_inline
uaix_static bool segment_line_break_is_qu(type_codept k)
{
    return (k == prop_LB_QU || k == prop_LB_QU_Pi || k == prop_LB_QU_Pf);
}

uaix_always_inline
uaix_static bool segment_line_break_is_korean(type_codept k)
{
    return (k == prop_LB_JL || k == prop_LB_JV || k == prop_LB_JT || k == prop_LB_H2 || k == prop_LB_H3);
}

uaix_always_inline
uaix_static bool segment_line_break_is_aksara(type_codept prop)
{
    // LB28a: AK | DottedCircle | AS
    const type_codept k = prop & mask_LB_class;
    return (k == prop_LB_AK || k == prop_LB_AS || (prop & flag_LB_DottedCircle));
}

uaix_always_inline
uaix_static bool segment_line_break_is_lb15b(type_codept prop)
{
    // LB15b: × QU_Pf ( SP | GL | WJ | CL | QU | CP | EX | IS | SY | BK | CR | LF | NL | ZW | eot )
    const type_codept k = prop & mask_LB_class;
    return (k == prop_LB_SP || k == prop_LB_GL || k == prop_LB_WJ || k == prop_LB_CL ||
            segment_line_break_is_qu(k) || k == prop_LB_CP || k == prop_LB_EX || k == prop_LB_IS ||
            k == prop_LB_SY || segment_line_break_is_hard(k) || k == prop_LB_ZW || k == prop_LB_eot);
}

uaix_always_inline
uaix_static bool segment_line_break_is_restart(type_codept k)
{
    // A code point after which the state of the rules depends only on the code point itself,
    // the reverse rules use it as a point to restart the forward rules from.
    // Excluded are the code points after which the rules look further back:
    // spaces (LB8, LB14 - LB17), quotation marks (LB15a, LB19a), hyphens (LB20a, LB21a),
    // VI (LB28a), parts of numbers (LB25) and regional indicators (LB30a).
    // Combining marks and ZWJ are excluded because they are a part of the code point before them (LB9).
    return !(k == prop_LB_SP || segment_line_break_is_qu(k) || k == prop_LB_HY || k == prop_LB_HH ||
             k == prop_LB_VI || k == prop_LB_SY || k == prop_LB_IS || k == prop_LB_CL || k == prop_LB_CP ||
             k == prop_LB_RI || k == prop_LB_CM || k == prop_LB_ZWJ);
}

struct impl_segment_line_break_state
{
    // The rules work on elements: a code point with the combining marks and ZWJ after it (LB9).
    // The values below are prop_LB_* with flag_LB_* of the first code point of an element.

    type_codept prev_cp_prop; // Line_Break class of the previous code point (for LB4 - LB8a)
    type_codept p_prop;       // Previous element
    type_codept pp_prop;      // The element before it
    type_codept b_prop;       // The last element that is not SP (for X SP* in LB8, LB14 - LB17)
    type_codept ri_count;     // Number of RI elements in a row (LB30a)

    int num;   // LB25
    int state;

    bool qu_pi_context; // QU_Pi in b_prop follows BK, CR, LF, NL, OP, QU, GL, SP, ZW or sot (LB15a)
};

uaix_always_inline
uaix_static void impl_segment_line_break_state_reset(struct impl_segment_line_break_state* const state)
{
    state->prev_cp_prop = prop_LB_sot;
    state->p_prop = prop_LB_sot;
    state->pp_prop = prop_LB_sot;
    state->b_prop = prop_LB_sot;
    state->ri_count = 0;

    state->num = num_segment_line_break_none;
    state->state = state_segment_line_break_begin;

    state->qu_pi_context = false;
}

uaix_always_inline
uaix_static void segment_line_break_update(struct impl_segment_line_break_state* const state,
                                           type_codept c_prop, type_codept c_raw_k)
{
    // c_prop is a new element, c_raw_k is the Line_Break class of its code point before LB10

    const type_codept k = c_prop & mask_LB_class;
    const type_codept p_k = state->p_prop & mask_LB_class;

    if (k == prop_LB_QU_Pi)
        state->qu_pi_context = (segment_line_break_is_hard(p_k) || p_k == prop_LB_OP || segment_line_break_is_qu(p_k) ||
                                p_k == prop_LB_GL || p_k == prop_LB_SP || p_k == prop_LB_ZW || p_k == prop_LB_sot);

    if (k == prop_LB_RI)
        state->ri_count = (p_k == prop_LB_RI) ? state->ri_count + 1 : 1;
    else
        state->ri_count = 0;

    if (k == prop_LB_NU)
        state->num = num_segment_line_break_nu;
    else if (k == prop_LB_SY || k == prop_LB_IS)
        state->num = (state->num == num_segment_line_break_nu) ? num_segment_line_break_nu : num_segment_line_break_none;
    else if (k == prop_LB_CL || k == prop_LB_CP)
        state->num = (state->num == num_segment_line_break_nu) ? num_segment_line_break_close : num_segment_line_break_none;
    else
        state->num = num_segment_line_break_none;

    state->pp_prop = state->p_prop;
    state->p_prop = c_prop;
    if (k != prop_LB_SP)
        state->b_prop = c_prop;

    state->prev_cp_prop = c_raw_k;
}

#ifdef __cplusplus
template<typename it_in_utf8, typename it_end_utf8>
#endif
uaix_always_inline_tmpl
uaix_static it_in_utf8 segment_line_break_next_utf8(it_in_utf8 first, it_end_utf8 last, type_codept* const next)
{
    // Lookahead for the rules LB15b, LB15c, LB19a, LB25 and LB28a.
    // first points to the code point after an element that takes the combining marks after it (LB9),
    // skip them and return the next element in next or prop_LB_eot at the end of the text.

    it_in_utf8 src = first;
    type_codept c = 0; // tag_can_be_uninitialized

    while (src != last)
    {
        src = iter_utf8(src, last, &c, iter_replacement);

        const type_codept prop = segment_line_break_prop(c);
        const type_codept k = prop & mask_LB_class;

        if (k != prop_LB_CM && k != prop_LB_ZWJ)
        {
            *next = prop;
            return src;
        }
    }

    *next = prop_LB_eot;
    return src;
}

#ifdef __cplusplus
template<typename it_in_utf8, typename it_end_utf8>
#endif
uaix_always_inline_tmpl
uaix_static type_codept segment_line_break_peek_utf8(it_in_utf8 first, it_end_utf8 last)
{
    type_codept next = 0; // tag_can_be_uninitialized
    segment_line_break_next_utf8(first, last, &next);
    return next;
}

#ifdef __cplusplus
template<typename it_in_utf8, typename it_end_utf8>
#endif
uaix_static bool segment_line_break_peek_nu_utf8(it_in_utf8 first, it_end_utf8 last)
{
    // LB25: ... OP NU and ... OP IS NU
    type_codept next = 0; // tag_can_be_uninitialized
    it_in_utf8 src = segment_line_break_next_utf8(first, last, &next);
    if ((next & mask_LB_class) == prop_LB_NU)
        return true;
    if ((next & mask_LB_class) != prop_LB_IS)
        return false;
    segment_line_break_next_utf8(src, last, &next);
    return (next & mask_LB_class) == prop_LB_NU;
}

#ifdef __cplusplus
template<typename it_in_utf8, typename it_end_utf8>
#endif
uaix_always_inline_tmpl
uaix_static int segment_line_break_utf8(struct impl_segment_line_break_state* const state, type_codept c,
                                        it_in_utf8 first, it_end_utf8 last)
{
    // c is the current code point, first points to the code point after it.
    // Returns the break status before c: impl_line_break_none, impl_line_break_allowed
    // or impl_line_break_mandatory (the break after a hard line break).

    type_codept c_prop = segment_line_break_prop(c);
    type_codept c_k = c_prop & mask_LB_class;
    const type_codept c_raw_k = c_k;

    const type_codept prev = state->prev_cp_prop;

    const type_codept p_prop = state->p_prop;
    const type_codept p_k = p_prop & mask_LB_class;
    const type_codept pp_k = state->pp_prop & mask_LB_class;
    const type_codept b_k = state->b_prop & mask_LB_class;

    // Fast path for the most common pairs: no rule before LB28 applies to two letters and
    // no rule before LB31 applies to two ideographs or Hangul syllables (except LB8a after ZWJ),
    // and the state after them is simple. It cannot be the start of the text because p_k is sot there.
    if (((p_k == prop_LB_AL || p_k == prop_LB_HL) && (c_k == prop_LB_AL || c_k == prop_LB_HL)) || // LB28
        ((p_k == prop_LB_ID || p_k == prop_LB_H2 || p_k == prop_LB_H3) &&
         (c_k == prop_LB_ID || c_k == prop_LB_H2 || c_k == prop_LB_H3) && prev != prop_LB_ZWJ)) // LB31
    {
        state->prev_cp_prop = c_raw_k;
        state->pp_prop = p_prop;
        state->p_prop = c_prop;
        state->b_prop = c_prop;
        state->ri_count = 0;
        state->num = num_segment_line_break_none;

        return (c_k == prop_LB_AL || c_k == prop_LB_HL) ? impl_line_break_none : impl_line_break_allowed;
    }

    // LB9: a combining mark or ZWJ after an element that is not a hard line break, space or ZW
    // becomes part of it, LB10: otherwise it is AL
    bool absorb = false;
    if (c_k == prop_LB_CM || c_k == prop_LB_ZWJ)
    {
        if (state->state != state_segment_line_break_begin && !segment_line_break_is_hard(p_k) &&
            p_k != prop_LB_SP && p_k != prop_LB_ZW)
            absorb = true;
        else // LB10
        {
            c_prop = prop_LB_AL;
            c_k = prop_LB_AL;
        }
    }

    int result = impl_line_break_none; // tag_can_be_uninitialized

    // https://www.unicode.org/reports/tr14/#Algorithm

    if (state->state == state_segment_line_break_begin) // LB2
    {
        state->state = state_segment_line_break_continue;
        result = impl_line_break_none; // NOLINT
    }
    else if (prev == prop_LB_BK) // LB4
        result = impl_line_break_mandatory; // NOLINT
    else if (prev == prop_LB_CR && c_k == prop_LB_LF) // LB5
        result = impl_line_break_none; // NOLINT
    else if (prev == prop_LB_CR || prev == prop_LB_LF || prev == prop_LB_NL) // LB5
        result = impl_line_break_mandatory; // NOLINT
    else if (segment_line_break_is_hard(c_k)) // LB6
        result = impl_line_break_none; // NOLINT
    else if (c_k == prop_LB_SP || c_k == prop_LB_ZW) // LB7
        result = impl_line_break_none; // NOLINT
    else if (b_k == prop_LB_ZW) // LB8
        result = impl_line_break_allowed; // NOLINT
    else if (prev == prop_LB_ZWJ) // LB8a
        result = impl_line_break_none; // NOLINT
    else if (absorb) // LB9
        result = impl_line_break_none; // NOLINT
    else
    {
        if (c_k == prop_LB_WJ || p_k == prop_LB_WJ) // LB11
            result = impl_line_break_none; // NOLINT
        else if (p_k == prop_LB_GL) // LB12
            result = impl_line_break_none; // NOLINT
        else if (c_k == prop_LB_GL && p_k != prop_LB_SP && p_k != prop_LB_HY && p_k != prop_LB_HH) // LB12a
            result = impl_line_break_none; // NOLINT
        else if (c_k == prop_LB_EX || c_k == prop_LB_CL || c_k == prop_LB_CP || c_k == prop_LB_SY) // LB13
            result = impl_line_break_none; // NOLINT
        else if (b_k == prop_LB_OP) // LB14
            result = impl_line_break_none; // NOLINT
        else if (b_k == prop_LB_QU_Pi && state->qu_pi_context) // LB15a
            result = impl_line_break_none; // NOLINT
        else if (c_k == prop_LB_QU_Pf &&
                 segment_line_break_is_lb15b(segment_line_break_peek_utf8(first, last))) // LB15b
            result = impl_line_break_none; // NOLINT
        else if (p_k == prop_LB_SP && c_k == prop_LB_IS &&
                 (segment_line_break_peek_utf8(first, last) & mask_LB_class) == prop_LB_NU) // LB15c
            result = impl_line_break_allowed; // NOLINT
        else if (c_k == prop_LB_IS) // LB15d
            result = impl_line_break_none; // NOLINT
        else if ((b_k == prop_LB_CL || b_k == prop_LB_CP) && c_k == prop_LB_NS) // LB16
            result = impl_line_break_none; // NOLINT
        else if (b_k == prop_LB_B2 && c_k == prop_LB_B2) // LB17
            result = impl_line_break_none; // NOLINT
        else if (p_k == prop_LB_SP) // LB18
            result = impl_line_break_allowed; // NOLINT
        else if (c_k == prop_LB_QU || c_k == prop_LB_QU_Pf) // LB19
            result = impl_line_break_none; // NOLINT
        else if (p_k == prop_LB_QU || p_k == prop_LB_QU_Pi) // LB19
            result = impl_line_break_none; // NOLINT
        // Only QU_Pi before and QU_Pf after are left for LB19a
        else if (c_k == prop_LB_QU_Pi && !(p_prop & flag_LB_EastAsian)) // LB19a
            result = impl_line_break_none; // NOLINT
        else if (c_k == prop_LB_QU_Pi &&
                 !(segment_line_break_peek_utf8(first, last) & flag_LB_EastAsian)) // LB19a
            result = impl_line_break_none; // NOLINT
        else if (p_k == prop_LB_QU_Pf && !(c_prop & flag_LB_EastAsian)) // LB19a
            result = impl_line_break_none; // NOLINT
        else if (p_k == prop_LB_QU_Pf && !(state->pp_prop & flag_LB_EastAsian)) // LB19a
            result = impl_line_break_none; // NOLINT
        else if (c_k == prop_LB_CB || p_k == prop_LB_CB) // LB20
            result = impl_line_break_allowed; // NOLINT
        else if ((p_k == prop_LB_HY || p_k == prop_LB_HH) && (c_k == prop_LB_AL || c_k == prop_LB_HL) &&
                 (segment_line_break_is_hard(pp_k) || pp_k == prop_LB_SP || pp_k == prop_LB_ZW ||
                  pp_k == prop_LB_CB || pp_k == prop_LB_GL || pp_k == prop_LB_sot)) // LB20a
            result = impl_line_break_none; // NOLINT
        else if (c_k == prop_LB_BA || c_k == prop_LB_HH || c_k == prop_LB_HY || c_k == prop_LB_NS ||
                 p_k == prop_LB_BB) // LB21
            result = impl_line_break_none; // NOLINT
        else if ((p_k == prop_LB_HY || p_k == prop_LB_HH) && pp_k == prop_LB_HL && c_k != prop_LB_HL) // LB21a
            result = impl_line_break_none; // NOLINT
        else if (p_k == prop_LB_SY && c_k == prop_LB_HL) // LB21b
            result = impl_line_break_none; // NOLINT
        else if (c_k == prop_LB_IN) // LB22
            result = impl_line_break_none; // NOLINT
        else if ((p_k == prop_LB_AL || p_k == prop_LB_HL) && c_k == prop_LB_NU) // LB23
            result = impl_line_break_none; // NOLINT
        else if (p_k == prop_LB_NU && (c_k == prop_LB_AL || c_k == prop_LB_HL)) // LB23
            result = impl_line_break_none; // NOLINT
        else if (p_k == prop_LB_PR && (c_k == prop_LB_ID || c_k == prop_LB_EB || c_k == prop_LB_EM)) // LB23a
            result = impl_line_break_none; // NOLINT
        else if ((p_k == prop_LB_ID || p_k == prop_LB_EB || p_k == prop_LB_EM) && c_k == prop_LB_PO) // LB23a
            result = impl_line_break_none; // NOLINT
        else if ((p_k == prop_LB_PR || p_k == prop_LB_PO) && (c_k == prop_LB_AL || c_k == prop_LB_HL)) // LB24
            result = impl_line_break_none; // NOLINT
        else if ((p_k == prop_LB_AL || p_k == prop_LB_HL) && (c_k == prop_LB_PR || c_k == prop_LB_PO)) // LB24
            result = impl_line_break_none; // NOLINT
        else if (state->num != num_segment_line_break_none && (c_k == prop_LB_PO || c_k == prop_LB_PR)) // LB25
            result = impl_line_break_none; // NOLINT
        else if ((p_k == prop_LB_PO || p_k == prop_LB_PR) && c_k == prop_LB_OP &&
                 segment_line_break_peek_nu_utf8(first, last)) // LB25
            result = impl_line_break_none; // NOLINT
        else if ((p_k == prop_LB_PO || p_k == prop_LB_PR || p_k == prop_LB_HY || p_k == prop_LB_IS ||
                  state->num == num_segment_line_break_nu) && c_k == prop_LB_NU) // LB25
            result = impl_line_break_none; // NOLINT
        else if (p_k == prop_LB_JL &&
                 (c_k == prop_LB_JL || c_k == prop_LB_JV || c_k == prop_LB_H2 || c_k == prop_LB_H3)) // LB26
            result = impl_line_break_none; // NOLINT
        else if ((p_k == prop_LB_JV || p_k == prop_LB_H2) && (c_k == prop_LB_JV || c_k == prop_LB_JT)) // LB26
            result = impl_line_break_none; // NOLINT
        else if ((p_k == prop_LB_JT || p_k == prop_LB_H3) && c_k == prop_LB_JT) // LB26
            result = impl_line_break_none; // NOLINT
        else if (segment_line_break_is_korean(p_k) && c_k == prop_LB_PO) // LB27
            result = impl_line_break_none; // NOLINT
        else if (p_k == prop_LB_PR && segment_line_break_is_korean(c_k)) // LB27
            result = impl_line_break_none; // NOLINT
        else if ((p_k == prop_LB_AL || p_k == prop_LB_HL) && (c_k == prop_LB_AL || c_k == prop_LB_HL)) // LB28
            result = impl_line_break_none; // NOLINT
        else if (p_k == prop_LB_AP && segment_line_break_is_aksara(c_prop)) // LB28a
            result = impl_line_break_none; // NOLINT
        else if (segment_line_break_is_aksara(p_prop) && (c_k == prop_LB_VF || c_k == prop_LB_VI)) // LB28a
            result = impl_line_break_none; // NOLINT
        else if (p_k == prop_LB_VI && segment_line_break_is_aksara(state->pp_prop) &&
                 (c_k == prop_LB_AK || (c_prop & flag_LB_DottedCircle))) // LB28a
            result = impl_line_break_none; // NOLINT
        else if (segment_line_break_is_aksara(p_prop) && segment_line_break_is_aksara(c_prop) &&
                 (segment_line_break_peek_utf8(first, last) & mask_LB_class) == prop_LB_VF) // LB28a
            result = impl_line_break_none; // NOLINT
        else if (p_k == prop_LB_IS && (c_k == prop_LB_AL || c_k == prop_LB_HL)) // LB29
            result = impl_line_break_none; // NOLINT
        else if ((p_k == prop_LB_AL || p_k == prop_LB_HL || p_k == prop_LB_NU) &&
                 c_k == prop_LB_OP && !(c_prop & flag_LB_EastAsian)) // LB30
            result = impl_line_break_none; // NOLINT
        else if (p_k == prop_LB_CP && !(p_prop & flag_LB_EastAsian) &&
                 (c_k == prop_LB_AL || c_k == prop_LB_HL || c_k == prop_LB_NU)) // LB30
            result = impl_line_break_none; // NOLINT
        else if (p_k == prop_LB_RI && c_k == prop_LB_RI && (state->ri_count % 2) != 0) // LB30a
            result = impl_line_break_none; // NOLINT
        else if (p_k == prop_LB_EB && c_k == prop_LB_EM) // LB30b
            result = impl_line_break_none; // NOLINT
        else if ((p_prop & flag_LB_ExtPictCn) && c_k == prop_LB_EM) // LB30b
            result = impl_line_break_none; // NOLINT
        else // LB31
            result = impl_line_break_allowed; // NOLINT
    }

    if (absorb)
        state->prev_cp_prop = c_raw_k;
    else
        segment_line_break_update(state, c_prop, c_raw_k);

    return result;
}

#ifdef __cplusplus
template<typename it_in_utf8, typename it_end_utf8>
#endif
uaix_static int impl_segment_line_break_utf8(struct impl_segment_line_break_state* const state, type_codept c,
                                             it_in_utf8 first, it_end_utf8 last)
{
    return segment_line_break_utf8(state, c, first, last);
}

#ifdef __cplusplus
template<typename it_in_utf8, typename it_end_utf8>
#endif
uaix_always_inline_tmpl
uaix_static int inline_segment_line_break_utf8(struct impl_segment_line_break_state* const state, type_codept c,
                                               it_in_utf8 first, it_end_utf8 last)
{
    return segment_line_break_utf8(state, c, first, last);
}

// -------------
// REVERSE RULES
// -------------

#ifdef __cplusplus
template<typename it_in_utf8>
#endif
uaix_static type_codept segment_line_break_prev_utf8(it_in_utf8 first, it_in_utf8 pos, it_in_utf8* const start)
{
    // Returns the element that ends right before pos (LB9, LB10) and its start in start,
    // or prop_LB_sot if there is nothing before pos.

    it_in_utf8 src = pos;
    type_codept c = 0; // tag_can_be_uninitialized
    bool marks = false;

    while (src != first)
    {
        const it_in_utf8 after = src;
        src = iter_rev_utf8(first, src, &c, iter_replacement);

        const type_codept prop = segment_line_break_prop(c);
        const type_codept k = prop & mask_LB_class;

        if (k == prop_LB_CM || k == prop_LB_ZWJ)
        {
            marks = true;
            continue;
        }
        if (marks && (segment_line_break_is_hard(k) || k == prop_LB_SP || k == prop_LB_ZW))
        {
            // The marks after it are AL (LB10)
            *start = after;
            return prop_LB_AL;
        }

        *start = src;
        return prop;
    }

    *start = first;
    return marks ? prop_LB_AL : prop_LB_sot;
}

#ifdef __cplusplus
template<typename it_in_utf8, typename it_end_utf8>
#endif
uaix_always_inline_tmpl
uaix_static it_in_utf8 segment_line_break_rev_utf8(it_in_utf8 first, it_in_utf8 pos, it_end_utf8 last)
{
    // Returns the last line break opportunity before pos, or first if there is none.
    //
    // Many rules depend on more than one element before a position so they cannot be applied
    // backward one code point at a time. Instead go back to a code point after which the state
    // of the forward rules can be found from a few elements before it, or to the start of the text,
    // apply the forward rules from there and take the last break opportunity before pos.
    // If there is none, repeat from that point. Every code point is visited a constant number
    // of times except in long runs of regional indicators like in the word segmentation.

    it_in_utf8 end = pos;

    while (end != first)
    {
        it_in_utf8 src = end;
        it_in_utf8 restart = first;
        it_in_utf8 next_end = first;
        type_codept c = 0; // tag_can_be_uninitialized

        struct impl_segment_line_break_state state = {0,0,0,0,0,0,0,false}; // tag_can_be_uninitialized
        impl_segment_line_break_state_reset(&state);

        // The code point right before end is never a restart point:
        // a break right before it is what we may be looking for.
        src = iter_rev_utf8(first, src, &c, iter_replacement);

        while (src != first)
        {
            const it_in_utf8 after = src;
            src = iter_rev_utf8(first, src, &c, iter_replacement);

            const type_codept prop = segment_line_break_prop(c);
            const type_codept k = prop & mask_LB_class;

            if (segment_line_break_is_restart(k))
            {
                // The state depends only on this code point
                segment_line_break_update(&state, prop, k);
            }
            else if (segment_line_break_is_qu(k) || k == prop_LB_HY || k == prop_LB_HH || k == prop_LB_VI)
            {
                // The state depends on this code point and the element before it
                it_in_utf8 start = first;
                state.p_prop = segment_line_break_prev_utf8(first, src, &start);
                segment_line_break_update(&state, prop, k);
            }
            else if (k == prop_LB_SP)
            {
                // The state depends on the element before the spaces and the one before it for LB15a
                it_in_utf8 sp = src;         // The start of the spaces
                it_in_utf8 sp_next = after;  // After the first space
                it_in_utf8 start = first;
                while (sp != first)
                {
                    const it_in_utf8 next = sp;
                    sp = iter_rev_utf8(first, sp, &c, iter_replacement);
                    if ((segment_line_break_prop(c) & mask_LB_class) != prop_LB_SP)
                    {
                        sp = next;
                        break;
                    }
                    sp_next = next;
                }
                const type_codept b = segment_line_break_prev_utf8(first, sp, &start);
                if ((b & mask_LB_class) == prop_LB_QU_Pi)
                    state.p_prop = segment_line_break_prev_utf8(first, start, &start);
                segment_line_break_update(&state, b, b & mask_LB_class);
                segment_line_break_update(&state, prop, k);
                // There are no break opportunities before spaces (LB7) except the first one (LB4, LB5)
                next_end = sp_next;
            }
            else
                continue;

            restart = after;
            if (k != prop_LB_SP)
                next_end = after;
            state.state = state_segment_line_break_continue;
            break;
        }

        // At the start of the text there is always a break opportunity
        it_in_utf8 boundary = restart;
        bool found = (restart == first);

        src = restart;
        while (src != end)
        {
            const it_in_utf8 prev = src;
            src = iter_utf8(src, end, &c, iter_replacement);

            if (segment_line_break_utf8(&state, c, src, last) != impl_line_break_none)
            {
                boundary = prev;
                found = true;
            }
        }

        if (found)
            return boundary;

        end = next_end;
    }

    return first;
}

#ifdef __cplusplus
template<typename it_in_utf8, typename it_end_utf8>
#endif
uaix_static it_in_utf8 impl_segment_line_break_rev_utf8(it_in_utf8 first, it_in_utf8 pos, it_end_utf8 last)
{
    return segment_line_break_rev_utf8(first, pos, last);
}

#ifdef __cplusplus
template<typename it_in_utf8, typename it_end_utf8>
#endif
uaix_always_inline_tmpl
uaix_static it_in_utf8 inline_segment_line_break_rev_utf8(it_in_utf8 first, it_in_utf8 pos, it_end_utf8 last)
{
    return segment_line_break_rev_utf8(first, pos, last);
}

#ifdef __cplusplus
template<typename it_in_utf8>
#endif
uaix_static bool impl_segment_line_break_is_mandatory_utf8(it_in_utf8 first, it_in_utf8 pos)
{
    // Returns true if the text first..pos ends with a hard line break (BK, CR, LF, NL),
    // that is the break opportunity at pos is a mandatory break (LB4, LB5).

    if (first == pos)
        return false;

    type_codept c = 0; // tag_can_be_uninitialized
    iter_rev_utf8(first, pos, &c, iter_replacement);

    return segment_line_break_is_hard(segment_line_break_prop(c) & mask_LB_class);
}

// BEGIN: GENERATED UTF-16 FUNCTIONS
#ifndef UNI_ALGO_DOC_GENERATED_UTF16

#ifdef __cplusplus
template<typename it_in_utf16, typename it_end_utf16>
#endif
uaix_always_inline_tmpl
uaix_static it_in_utf16 segment_line_break_next_utf16(it_in_utf16 first, it_end_utf16 last, type_codept* const next)
{
    // Lookahead for the rules LB15b, LB15c, LB19a, LB25 and LB28a.
    // first points to the code point after an element that takes the combining marks after it (LB9),
    // skip them and return the next element in next or prop_LB_eot at the end of the text.

    it_in_utf16 src = first;
    type_codept c = 0; // tag_can_be_uninitialized

    while (src != last)
    {
        src = iter_utf16(src, last, &c, iter_replacement);

        const type_codept prop = segment_line_break_prop(c);
        const type_codept k = prop & mask_LB_class;

        if (k != prop_LB_CM && k != prop_LB_ZWJ)
        {
            *next = prop;
            return src;
        }
    }

    *next = prop_LB_eot;
    return src;
}

#ifdef __cplusplus
template<typename it_in_utf16, typename it_end_utf16>
#endif
uaix_always_inline_tmpl
uaix_static type_codept segment_line_break_peek_utf16(it_in_utf16 first, it_end_utf16 last)
{
    type_codept next = 0; // tag_can_be_uninitialized
    segment_line_break_next_utf16(first, last, &next);
    return next;
}

#ifdef __cplusplus
template<typename it_in_utf16, typename it_end_utf16>
#endif
uaix_static bool segment_line_break_peek_nu_utf16(it_in_utf16 first, it_end_utf16 last)
{
    // LB25: ... OP NU and ... OP IS NU
    type_codept next = 0; // tag_can_be_uninitialized
    it_in_utf16 src = segment_line_break_next_utf16(first, last, &next);
    if ((next & mask_LB_class) == prop_LB_NU)
        return true;
    if ((next & mask_LB_class) != prop_LB_IS)
        return false;
    segment_line_break_next_utf16(src, last, &next);
    return (next & mask_LB_class) == prop_LB_NU;
}

#ifdef __cplusplus
template<typename it_in_utf16, typename it_end_utf16>
#endif
uaix_always_inline_tmpl
uaix_static int segment_line_break_utf16(struct impl_segment_line_break_state* const state, type_codept c,
                                        it_in_utf16 first, it_end_utf16 last)
{
    // c is the current code point, first points to the code point after it.
    // Returns the break status before c: impl_line_break_none, impl_line_break_allowed
    // or impl_line_break_mandatory (the break after a hard line break).

    type_codept c_prop = segment_line_break_prop(c);
    type_codept c_k = c_prop & mask_LB_class;
    const type_codept c_raw_k = c_k;

    const type_codept prev = state->prev_cp_prop;

    const type_codept p_prop = state->p_prop;
    const type_codept p_k = p_prop & mask_LB_class;
    const type_codept pp_k = state->pp_prop & mask_LB_class;
    const type_codept b_k = state->b_prop & mask_LB_class;

    // Fast path for the most common pairs: no rule before LB28 applies to two letters and
    // no rule before LB31 applies to two ideographs or Hangul syllables (except LB8a after ZWJ),
    // and the state after them is simple. It cannot be the start of the text because p_k is sot there.
    if (((p_k == prop_LB_AL || p_k == prop_LB_HL) && (c_k == prop_LB_AL || c_k == prop_LB_HL)) || // LB28
        ((p_k == prop_LB_ID || p_k == prop_LB_H2 || p_k == prop_LB_H3) &&
         (c_k == prop_LB_ID || c_k == prop_LB_H2 || c_k == prop_LB_H3) && prev != prop_LB_ZWJ)) // LB31
    {
        state->prev_cp_prop = c_raw_k;
        state->pp_prop = p_prop;
        state->p_prop = c_prop;
        state->b_prop = c_prop;
        state->ri_count = 0;
        state->num = num_segment_line_break_none;

        return (c_k == prop_LB_AL || c_k == prop_LB_HL) ? impl_line_break_none : impl_line_break_allowed;
    }

    // LB9: a combining mark or ZWJ after an element that is not a hard line break, space or ZW
    // becomes part of it, LB10: otherwise it is AL
    bool absorb = false;
    if (c_k == prop_LB_CM || c_k == prop_LB_ZWJ)
    {
        if (state->state != state_segment_line_break_begin && !segment_line_break_is_hard(p_k) &&
            p_k != prop_LB_SP && p_k != prop_LB_ZW)
            absorb = true;
        else // LB10
        {
            c_prop = prop_LB_AL;
            c_k = prop_LB_AL;
        }
    }

    int result = impl_line_break_none; // tag_can_be_uninitialized

    // https://www.unicode.org/reports/tr14/#Algorithm

    if (state->state == state_segment_line_break_begin) // LB2
    {
        state->state = state_segment_line_break_continue;
        result = impl_line_break_none; // NOLINT
    }
    else if (prev == prop_LB_BK) // LB4
        result = impl_line_break_mandatory; // NOLINT
    else if (prev == prop_LB_CR && c_k == prop_LB_LF) // LB5
        result = impl_line_break_none; // NOLINT
    else if (prev == prop_LB_CR || prev == prop_LB_LF || prev == prop_LB_NL) // LB5
        result = impl_line_break_mandatory; // NOLINT
    else if (segment_line_break_is_hard(c_k)) // LB6
        result = impl_line_break_none; // NOLINT
    else if (c_k == prop_LB_SP || c_k == prop_LB_ZW) // LB7
        result = impl_line_break_none; // NOLINT
    else if (b_k == prop_LB_ZW) // LB8
        result = impl_line_break_allowed; // NOLINT
    else if (prev == prop_LB_ZWJ) // LB8a
        result = impl_line_break_none; // NOLINT
    else if (absorb) // LB9
        result = impl_line_break_none; // NOLINT
    else
    {
        if (c_k == prop_LB_WJ || p_k == prop_LB_WJ) // LB11
            result = impl_line_break_none; // NOLINT
        else if (p_k == prop_LB_GL) // LB12
            result = impl_line_break_none; // NOLINT
        else if (c_k == prop_LB_GL && p_k != prop_LB_SP && p_k != prop_LB_HY && p_k != prop_LB_HH) // LB12a
            result = impl_line_break_none; // NOLINT
        else if (c_k == prop_LB_EX || c_k == prop_LB_CL || c_k == prop_LB_CP || c_k == prop_LB_SY) // LB13
            result = impl_line_break_none; // NOLINT
        else if (b_k == prop_LB_OP) // LB14
            result = impl_line_break_none; // NOLINT
        else if (b_k == prop_LB_QU_Pi && state->qu_pi_context) // LB15a
            result = impl_line_break_none; // NOLINT
        else if (c_k == prop_LB_QU_Pf &&
                 segment_line_break_is_lb15b(segment_line_break_peek_utf16(first, last))) // LB15b
            result = impl_line_break_none; // NOLINT
        else if (p_k == prop_LB_SP && c_k == prop_LB_IS &&
                 (segment_line_break_peek_utf16(first, last) & mask_LB_class) == prop_LB_NU) // LB15c
            result = impl_line_break_allowed; // NOLINT
        else if (c_k == prop_LB_IS) // LB15d
            result = impl_line_break_none; // NOLINT
        else if ((b_k == prop_LB_CL || b_k == prop_LB_CP) && c_k == prop_LB_NS) // LB16
            result = impl_line_break_none; // NOLINT
        else if (b_k == prop_LB_B2 && c_k == prop_LB_B2) // LB17
            result = impl_line_break_none; // NOLINT
        else if (p_k == prop_LB_SP) // LB18
            result = impl_line_break_allowed; // NOLINT
        else if (c_k == prop_LB_QU || c_k == prop_LB_QU_Pf) // LB19
            result = impl_line_break_none; // NOLINT
        else if (p_k == prop_LB_QU || p_k == prop_LB_QU_Pi) // LB19
            result = impl_line_break_none; // NOLINT
        // Only QU_Pi before and QU_Pf after are left for LB19a
        else if (c_k == prop_LB_QU_Pi && !(p_prop & flag_LB_EastAsian)) // LB19a
            result = impl_line_break_none; // NOLINT
        else if (c_k == prop_LB_QU_Pi &&
                 !(segment_line_break_peek_utf16(first, last) & flag_LB_EastAsian)) // LB19a
            result = impl_line_break_none; // NOLINT
        else if (p_k == prop_LB_QU_Pf && !(c_prop & flag_LB_EastAsian)) // LB19a
            result = impl_line_break_none; // NOLINT
        else if (p_k == prop_LB_QU_Pf && !(state->pp_prop & flag_LB_EastAsian)) // LB19a
            result = impl_line_break_none; // NOLINT
        else if (c_k == prop_LB_CB || p_k == prop_LB_CB) // LB20
            result = impl_line_break_allowed; // NOLINT
        else if ((p_k == prop_LB_HY || p_k == prop_LB_HH) && (c_k == prop_LB_AL || c_k == prop_LB_HL) &&
                 (segment_line_break_is_hard(pp_k) || pp_k == prop_LB_SP || pp_k == prop_LB_ZW ||
                  pp_k == prop_LB_CB || pp_k == prop_LB_GL || pp_k == prop_LB_sot)) // LB20a
            result = impl_line_break_none; // NOLINT
        else if (c_k == prop_LB_BA || c_k == prop_LB_HH || c_k == prop_LB_HY || c_k == prop_LB_NS ||
                 p_k == prop_LB_BB) // LB21
            result = impl_line_break_none; // NOLINT
        else if ((p_k == prop_LB_HY || p_k == prop_LB_HH) && pp_k == prop_LB_HL && c_k != prop_LB_HL) // LB21a
            result = impl_line_break_none; // NOLINT
        else if (p_k == prop_LB_SY && c_k == prop_LB_HL) // LB21b
            result = impl_line_break_none; // NOLINT
        else if (c_k == prop_LB_IN) // LB22
            result = impl_line_break_none; // NOLINT
        else if ((p_k == prop_LB_AL || p_k == prop_LB_HL) && c_k == prop_LB_NU) // LB23
            result = impl_line_break_none; // NOLINT
        else if (p_k == prop_LB_NU && (c_k == prop_LB_AL || c_k == prop_LB_HL)) // LB23
            result = impl_line_break_none; // NOLINT
        else if (p_k == prop_LB_PR && (c_k == prop_LB_ID || c_k == prop_LB_EB || c_k == prop_LB_EM)) // LB23a
            result = impl_line_break_none; // NOLINT
        else if ((p_k == prop_LB_ID || p_k == prop_LB_EB || p_k == prop_LB_EM) && c_k == prop_LB_PO) // LB23a
            result = impl_line_break_none; // NOLINT
        else if ((p_k == prop_LB_PR || p_k == prop_LB_PO) && (c_k == prop_LB_AL || c_k == prop_LB_HL)) // LB24
            result = impl_line_break_none; // NOLINT
        else if ((p_k == prop_LB_AL || p_k == prop_LB_HL) && (c_k == prop_LB_PR || c_k == prop_LB_PO)) // LB24
            result = impl_line_break_none; // NOLINT
        else if (state->num != num_segment_line_break_none && (c_k == prop_LB_PO || c_k == prop_LB_PR)) // LB25
            result = impl_line_break_none; // NOLINT
        else if ((p_k == prop_LB_PO || p_k == prop_LB_PR) && c_k == prop_LB_OP &&
                 segment_line_break_peek_nu_utf16(first, last)) // LB25
            result = impl_line_break_none; // NOLINT
        else if ((p_k == prop_LB_PO || p_k == prop_LB_PR || p_k == prop_LB_HY || p_k == prop_LB_IS ||
                  state->num == num_segment_line_break_nu) && c_k == prop_LB_NU) // LB25
            result = impl_line_break_none; // NOLINT
        else if (p_k == prop_LB_JL &&
                 (c_k == prop_LB_JL || c_k == prop_LB_JV || c_k == prop_LB_H2 || c_k == prop_LB_H3)) // LB26
            result = impl_line_break_none; // NOLINT
        else if ((p_k == prop_LB_JV || p_k == prop_LB_H2) && (c_k == prop_LB_JV || c_k == prop_LB_JT)) // LB26
            result = impl_line_break_none; // NOLINT
        else if ((p_k == prop_LB_JT || p_k == prop_LB_H3) && c_k == prop_LB_JT) // LB26
            result = impl_line_break_none; // NOLINT
        else if (segment_line_break_is_korean(p_k) && c_k == prop_LB_PO) // LB27
            result = impl_line_break_none; // NOLINT
        else if (p_k == prop_LB_PR && segment_line_break_is_korean(c_k)) // LB27
            result = impl_line_break_none; // NOLINT
        else if ((p_k == prop_LB_AL || p_k == prop_LB_HL) && (c_k == prop_LB_AL || c_k == prop_LB_HL)) // LB28
            result = impl_line_break_none; // NOLINT
        else if (p_k == prop_LB_AP && segment_line_break_is_aksara(c_prop)) // LB28a
            result = impl_line_break_none; // NOLINT
        else if (segment_line_break_is_aksara(p_prop) && (c_k == prop_LB_VF || c_k == prop_LB_VI)) // LB28a
            result = impl_line_break_none; // NOLINT
        else if (p_k == prop_LB_VI && segment_line_break_is_aksara(state->pp_prop) &&
                 (c_k == prop_LB_AK || (c_prop & flag_LB_DottedCircle))) // LB28a
            result = impl_line_break_none; // NOLINT
        else if (segment_line_break_is_aksara(p_prop) && segment_line_break_is_aksara(c_prop) &&
                 (segment_line_break_peek_utf16(first, last) & mask_LB_class) == prop_LB_VF) // LB28a
            result = impl_line_break_none; // NOLINT
        else if (p_k == prop_LB_IS && (c_k == prop_LB_AL || c_k == prop_LB_HL)) // LB29
            result = impl_line_break_none; // NOLINT
        else if ((p_k == prop_LB_AL || p_k == prop_LB_HL || p_k == prop_LB_NU) &&
                 c_k == prop_LB_OP && !(c_prop & flag_LB_EastAsian)) // LB30
            result = impl_line_break_none; // NOLINT
        else if (p_k == prop_LB_CP && !(p_prop & flag_LB_EastAsian) &&
                 (c_k == prop_LB_AL || c_k == prop_LB_HL || c_k == prop_LB_NU)) // LB30
            result = impl_line_break_none; // NOLINT
        else if (p_k == prop_LB_RI && c_k == prop_LB_RI && (state->ri_count % 2) != 0) // LB30a
            result = impl_line_break_none; // NOLINT
        else if (p_k == prop_LB_EB && c_k == prop_LB_EM) // LB30b
            result = impl_line_break_none; // NOLINT
        else if ((p_prop & flag_LB_ExtPictCn) && c_k == prop_LB_EM) // LB30b
            result = impl_line_break_none; // NOLINT
        else // LB31
            result = impl_line_break_allowed; // NOLINT
    }

    if (absorb)
        state->prev_cp_prop = c_raw_k;
    else
        segment_line_break_update(state, c_prop, c_raw_k);

    return result;
}

#ifdef __cplusplus
template<typename it_in_utf16, typename it_end_utf16>
#endif
uaix_static int impl_segment_line_break_utf16(struct impl_segment_line_break_state* const state, type_codept c,
                                             it_in_utf16 first, it_end_utf16 last)
{
    return segment_line_break_utf16(state, c, first, last);
}

#ifdef __cplusplus
template<typename it_in_utf16, typename it_end_utf16>
#endif
uaix_always_inline_tmpl
uaix_static int inline_segment_line_break_utf16(struct impl_segment_line_break_state* const state, type_codept c,
                                               it_in_utf16 first, it_end_utf16 last)
{
    return segment_line_break_utf16(state, c, first, last);
}

// -------------
// REVERSE RULES
// -------------

#ifdef __cplusplus
template<typename it_in_utf16>
#endif
uaix_static type_codept segment_line_break_prev_utf16(it_in_utf16 first, it_in_utf16 pos, it_in_utf16* const start)
{
    // Returns the element that ends right before pos (LB9, LB10) and its start in start,
    // or prop_LB_sot if there is nothing before pos.

    it_in_utf16 src = pos;
    type_codept c = 0; // tag_can_be_uninitialized
    bool marks = false;

    while (src != first)
    {
        const it_in_utf16 after = src;
        src = iter_rev_utf16(first, src, &c, iter_replacement);

        const type_codept prop = segment_line_break_prop(c);
        const type_codept k = prop & mask_LB_class;

        if (k == prop_LB_CM || k == prop_LB_ZWJ)
        {
            marks = true;
            continue;
        }
        if (marks && (segment_line_break_is_hard(k) || k == prop_LB_SP || k == prop_LB_ZW))
        {
            // The marks after it are AL (LB10)
            *start = after;
            return prop_LB_AL;
        }

        *start = src;
        return prop;
    }

    *start = first;
    return marks ? prop_LB_AL : prop_LB_sot;
}

#ifdef __cplusplus
template<typename it_in_utf16, typename it_end_utf16>
#endif
uaix_always_inline_tmpl
uaix_static it_in_utf16 segment_line_break_rev_utf16(it_in_utf16 first, it_in_utf16 pos, it_end_utf16 last)
{
    // Returns the last line break opportunity before pos, or first if there is none.
    //
    // Many rules depend on more than one element before a position so they cannot be applied
    // backward one code point at a time. Instead go back to a code point after which the state
    // of the forward rules can be found from a few elements before it, or to the start of the text,
    // apply the forward rules from there and take the last break opportunity before pos.
    // If there is none, repeat from that point. Every code point is visited a constant number
    // of times except in long runs of regional indicators like in the word segmentation.

    it_in_utf16 end = pos;

    while (end != first)
    {
        it_in_utf16 src = end;
        it_in_utf16 restart = first;
        it_in_utf16 next_end = first;
        type_codept c = 0; // tag_can_be_uninitialized

        struct impl_segment_line_break_state state = {0,0,0,0,0,0,0,false}; // tag_can_be_uninitialized
        impl_segment_line_break_state_reset(&state);

        // The code point right before end is never a restart point:
        // a break right before it is what we may be looking for.
        src = iter_rev_utf16(first, src, &c, iter_replacement);

        while (src != first)
        {
            const it_in_utf16 after = src;
            src = iter_rev_utf16(first, src, &c, iter_replacement);

            const type_codept prop = segment_line_break_prop(c);
            const type_codept k = prop & mask_LB_class;

            if (segment_line_break_is_restart(k))
            {
                // The state depends only on this code point
                segment_line_break_update(&state, prop, k);
            }
            else if (segment_line_break_is_qu(k) || k == prop_LB_HY || k == prop_LB_HH || k == prop_LB_VI)
            {
                // The state depends on this code point and the element before it
                it_in_utf16 start = first;
                state.p_prop = segment_line_break_prev_utf16(first, src, &start);
                segment_line_break_update(&state, prop, k);
            }
            else if (k == prop_LB_SP)
            {
                // The state depends on the element before the spaces and the one before it for LB15a
                it_in_utf16 sp = src;         // The start of the spaces
                it_in_utf16 sp_next = after;  // After the first space
                it_in_utf16 start = first;
                while (sp != first)
                {
                    const it_in_utf16 next = sp;
                    sp = iter_rev_utf16(first, sp, &c, iter_replacement);
                    if ((segment_line_break_prop(c) & mask_LB_class) != prop_LB_SP)
                    {
                        sp = next;
                        break;
                    }
                    sp_next = next;
                }
                const type_codept b = segment_line_break_prev_utf16(first, sp, &start);
                if ((b & mask_LB_class) == prop_LB_QU_Pi)
                    state.p_prop = segment_line_break_prev_utf16(first, start, &start);
                segment_line_break_update(&state, b, b & mask_LB_class);
                segment_line_break_update(&state, prop, k);
                // There are no break opportunities before spaces (LB7) except the first one (LB4, LB5)
                next_end = sp_next;
            }
            else
                continue;

            restart = after;
            if (k != prop_LB_SP)
                next_end = after;
            state.state = state_segment_line_break_continue;
            break;
        }

        // At the start of the text there is always a break opportunity
        it_in_utf16 boundary = restart;
        bool found = (restart == first);

        src = restart;
        while (src != end)
        {
            const it_in_utf16 prev = src;
            src = iter_utf16(src, end, &c, iter_replacement);

            if (segment_line_break_utf16(&state, c, src, last) != impl_line_break_none)
            {
                boundary = prev;
                found = true;
            }
        }

        if (found)
            return boundary;

        end = next_end;
    }

    return first;
}

#ifdef __cplusplus
template<typename it_in_utf16, typename it_end_utf16>
#endif
uaix_static it_in_utf16 impl_segment_line_break_rev_utf16(it_in_utf16 first, it_in_utf16 pos, it_end_utf16 last)
{
    return segment_line_break_rev_utf16(first, pos, last);
}

#ifdef __cplusplus
template<typename it_in_utf16, typename it_end_utf16>
#endif
uaix_always_inline_tmpl
uaix_static it_in_utf16 inline_segment_line_break_rev_utf16(it_in_utf16 first, it_in_utf16 pos, it_end_utf16 last)
{
    return segment_line_break_rev_utf16(first, pos, last);
}

#ifdef __cplusplus
template<typename it_in_utf16>
#endif
uaix_static bool impl_segment_line_break_is_mandatory_utf16(it_in_utf16 first, it_in_utf16 pos)
{
    // Returns true if the text first..pos ends with a hard line break (BK, CR, LF, NL),
    // that is the break opportunity at pos is a mandatory break (LB4, LB5).

    if (first == pos)
        return false;

    type_codept c = 0; // tag_can_be_uninitialized
    iter_rev_utf16(first, pos, &c, iter_replacement);

    return segment_line_break_is_hard(segment_line_break_prop(c) & mask_LB_class);
}

#endif // UNI_ALGO_DOC_GENERATED_UTF16
// END: GENERATED UTF-16 FUNCTIONS

UNI_ALGO_IMPL_NAMESPACE_END

#include "internal_undefs.h"

#endif // UNI_ALGO_IMPL_SEGMENT_LINE_BREAK_H_UAIH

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

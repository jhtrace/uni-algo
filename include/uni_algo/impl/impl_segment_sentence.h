/* Unicode Algorithms Implementation by Marl Gigical.
 * License: Public Domain or MIT - sign whatever you want.
 * See notice at the end of this file. */

#ifndef UNI_ALGO_IMPL_SEGMENT_SENTENCE_H_UAIH
#define UNI_ALGO_IMPL_SEGMENT_SENTENCE_H_UAIH

#include "impl_iter.h"

#include "internal_defines.h"
#include "internal_stages.h"

#ifndef UNI_ALGO_STATIC_DATA
#include "data/extern_segment_sentence.h"
#else
#include "data/data_segment_sentence.h"
#endif

UNI_ALGO_IMPL_NAMESPACE_BEGIN

// See generator_segment_sentence in gen/gen.h

uaix_const type_codept prop_SB_CR        = 1;
uaix_const type_codept prop_SB_LF        = 2;
uaix_const type_codept prop_SB_Sep       = 3;
uaix_const type_codept prop_SB_Extend    = 4;
uaix_const type_codept prop_SB_Format    = 5;
uaix_const type_codept prop_SB_Sp        = 6;
uaix_const type_codept prop_SB_Lower     = 7;
uaix_const type_codept prop_SB_Upper     = 8;
uaix_const type_codept prop_SB_OLetter   = 9;
uaix_const type_codept prop_SB_Numeric   = 10;
uaix_const type_codept prop_SB_ATerm     = 11;
uaix_const type_codept prop_SB_SContinue = 12;
uaix_const type_codept prop_SB_STerm     = 13;
uaix_const type_codept prop_SB_Close     = 14;

uaix_const int state_segment_sentence_begin    = 0;
uaix_const int state_segment_sentence_continue = 1;

// Where we are in a sequence SATerm Close* Sp* that ends a sentence (SB8 - SB11)
uaix_const int seq_segment_sentence_none    = 0;
uaix_const int seq_segment_sentence_A_close = 1; // ATerm Close*
uaix_const int seq_segment_sentence_A_sp    = 2; // ATerm Close* Sp+
uaix_const int seq_segment_sentence_S_close = 3; // STerm Close*
uaix_const int seq_segment_sentence_S_sp    = 4; // STerm Close* Sp+

uaix_always_inline
uaix_static type_codept stages_segment_sentence_prop(type_codept c)
{
    return stages(c, stage1_segment_sentence, stage2_segment_sentence);
}

uaix_always_inline
uaix_static bool segment_sentence_is_parasep(type_codept prop)
{
    return (prop == prop_SB_CR || prop == prop_SB_LF || prop == prop_SB_Sep);
}

uaix_always_inline
uaix_static bool segment_sentence_skip(type_codept prop)
{
    return (prop == prop_SB_Extend || prop == prop_SB_Format);
}

uaix_always_inline
uaix_static bool segment_sentence_is_plain(type_codept prop)
{
    // A code point after which the state of the rules does not depend on anything before it,
    // the reverse rules use it as a point to restart the forward rules from.
    return (prop == 0 || prop == prop_SB_Lower || prop == prop_SB_Upper || prop == prop_SB_OLetter ||
            prop == prop_SB_Numeric || prop == prop_SB_SContinue);
}

struct impl_segment_sentence_state
{
    type_codept prev_cp_prop;  // Previous code point
    type_codept prev_cp1_prop; // Previous code point with SB5 rule
    type_codept prev_cp2_prop; // The one before it with SB5 rule

    int state;
    int seq;
};

uaix_always_inline
uaix_static void impl_segment_sentence_state_reset(struct impl_segment_sentence_state* const state)
{
    state->prev_cp_prop = 0;
    state->prev_cp1_prop = 0;
    state->prev_cp2_prop = 0;

    state->state = state_segment_sentence_begin;
    state->seq = seq_segment_sentence_none;
}

uaix_always_inline
uaix_static void segment_sentence_update(struct impl_segment_sentence_state* const state, type_codept c_prop)
{
    state->prev_cp_prop = c_prop;

    if (segment_sentence_skip(c_prop))
        return;

    state->prev_cp2_prop = state->prev_cp1_prop;
    state->prev_cp1_prop = c_prop;

    if (c_prop == prop_SB_ATerm)
        state->seq = seq_segment_sentence_A_close;
    else if (c_prop == prop_SB_STerm)
        state->seq = seq_segment_sentence_S_close;
    else if (c_prop == prop_SB_Close)
    {
        if (state->seq != seq_segment_sentence_A_close && state->seq != seq_segment_sentence_S_close)
            state->seq = seq_segment_sentence_none;
    }
    else if (c_prop == prop_SB_Sp)
    {
        if (state->seq == seq_segment_sentence_A_close || state->seq == seq_segment_sentence_A_sp)
            state->seq = seq_segment_sentence_A_sp;
        else if (state->seq == seq_segment_sentence_S_close || state->seq == seq_segment_sentence_S_sp)
            state->seq = seq_segment_sentence_S_sp;
        else
            state->seq = seq_segment_sentence_none;
    }
    else
        state->seq = seq_segment_sentence_none;
}

#ifdef __cplusplus
template<typename it_in_utf8, typename it_end_utf8>
#endif
uaix_static bool segment_sentence_skip_lower_utf8(it_in_utf8 first, it_end_utf8 last)
{
    // SB8: ( not (OLetter | Upper | Lower | ParaSep | SATerm) )* Lower
    // The first code point is already checked by the caller so start from the next one.

    it_in_utf8 src = first;
    type_codept c = 0; // tag_can_be_uninitialized

    while (src != last)
    {
        src = iter_utf8(src, last, &c, iter_replacement);

        const type_codept prop = stages_segment_sentence_prop(c);

        if (prop == prop_SB_Lower)
            return true;
        if (prop == prop_SB_OLetter || prop == prop_SB_Upper || segment_sentence_is_parasep(prop) ||
            prop == prop_SB_ATerm || prop == prop_SB_STerm)
            return false;
    }
    return false;
}

#ifdef __cplusplus
template<typename it_in_utf8, typename it_end_utf8>
#endif
uaix_always_inline_tmpl
uaix_static bool segment_sentence_utf8(struct impl_segment_sentence_state* const state, type_codept c,
                                       it_in_utf8 first, it_end_utf8 last)
{
    // c is the current code point, first points to the code point after it.
    // Returns true if there is a sentence boundary before c.

    const type_codept c_prop = stages_segment_sentence_prop(c);
    const type_codept p_prop = state->prev_cp_prop;

    // Previous values of code points with SB5 rule
    const type_codept p1_prop = state->prev_cp1_prop;
    const type_codept p2_prop = state->prev_cp2_prop;

    const int seq = state->seq;

    bool result = false; // tag_can_be_uninitialized

    // https://www.unicode.org/reports/tr29/#Sentence_Boundary_Rules

    if (state->state == state_segment_sentence_begin) // SB1
    {
        state->state = state_segment_sentence_continue;
        result = false; // NOLINT
    }
    else if (p_prop == prop_SB_CR && c_prop == prop_SB_LF) // SB3
        result = false; // NOLINT
    else if (segment_sentence_is_parasep(p_prop)) // SB4
        result = true; // NOLINT
    else if (segment_sentence_skip(c_prop)) // SB5
        result = false; // NOLINT

    // p_prop must not be used anymore because SB5 takes effect below this line

    else if (p1_prop == prop_SB_ATerm && c_prop == prop_SB_Numeric) // SB6
        result = false; // NOLINT
    else if ((p2_prop == prop_SB_Upper || p2_prop == prop_SB_Lower) &&
             p1_prop == prop_SB_ATerm && c_prop == prop_SB_Upper) // SB7
        result = false; // NOLINT
    else if (seq != seq_segment_sentence_none &&
             (c_prop == prop_SB_SContinue || c_prop == prop_SB_ATerm || c_prop == prop_SB_STerm)) // SB8a
        result = false; // NOLINT
    else if ((seq == seq_segment_sentence_A_close || seq == seq_segment_sentence_S_close) &&
             (c_prop == prop_SB_Close || c_prop == prop_SB_Sp || segment_sentence_is_parasep(c_prop))) // SB9
        result = false; // NOLINT
    else if (seq != seq_segment_sentence_none &&
             (c_prop == prop_SB_Sp || segment_sentence_is_parasep(c_prop))) // SB10
        result = false; // NOLINT
    // SB8 goes after SB8a - SB10 because they also never break, and that way the lookahead runs
    // only once at the end of SATerm Close* Sp* instead of from every Close and Sp in it
    else if ((seq == seq_segment_sentence_A_close || seq == seq_segment_sentence_A_sp) &&
             (c_prop == prop_SB_Lower ||
              (c_prop != prop_SB_OLetter && c_prop != prop_SB_Upper && !segment_sentence_is_parasep(c_prop) &&
               c_prop != prop_SB_ATerm && c_prop != prop_SB_STerm &&
               segment_sentence_skip_lower_utf8(first, last)))) // SB8
        result = false; // NOLINT
    else if (seq != seq_segment_sentence_none) // SB11
        result = true; // NOLINT
    else // SB998
        result = false; // NOLINT

    segment_sentence_update(state, c_prop);

    return result;
}

#ifdef __cplusplus
template<typename it_in_utf8, typename it_end_utf8>
#endif
uaix_static bool impl_segment_sentence_utf8(struct impl_segment_sentence_state* const state, type_codept c,
                                            it_in_utf8 first, it_end_utf8 last)
{
    return segment_sentence_utf8(state, c, first, last);
}

#ifdef __cplusplus
template<typename it_in_utf8, typename it_end_utf8>
#endif
uaix_always_inline_tmpl
uaix_static bool inline_segment_sentence_utf8(struct impl_segment_sentence_state* const state, type_codept c,
                                              it_in_utf8 first, it_end_utf8 last)
{
    return segment_sentence_utf8(state, c, first, last);
}

// -------------
// REVERSE RULES
// -------------

#ifdef __cplusplus
template<typename it_in_utf8, typename it_end_utf8>
#endif
uaix_always_inline_tmpl
uaix_static it_in_utf8 segment_sentence_rev_utf8(it_in_utf8 first, it_in_utf8 pos, it_end_utf8 last)
{
    // Returns the last sentence boundary before pos, or first if there is none.
    //
    // The rules cannot be applied backward one code point at a time like for words because SB8 - SB11
    // depend on the whole sequence SATerm Close* Sp* before a code point. Instead go back to a point
    // where the state of the forward rules is known: after a paragraph separator, after a code point
    // that ends any such sequence (see segment_sentence_is_plain), or the start of the text.
    // Then apply the forward rules from that point and take the last boundary before pos.
    // If there is none, repeat from that point. Every code point is visited a constant number
    // of times except in long runs of terminators, spaces and closing punctuation.

    it_in_utf8 end = pos;

    while (end != first)
    {
        it_in_utf8 src = end;
        it_in_utf8 restart = first;
        type_codept restart_prop = 0;
        bool restart_plain = false;
        type_codept c = 0; // tag_can_be_uninitialized

        // The code point right before end is never a restart point:
        // a boundary right before it is what we may be looking for.
        src = iter_rev_utf8(first, src, &c, iter_replacement);
        type_codept next_prop = stages_segment_sentence_prop(c);

        while (src != first)
        {
            const it_in_utf8 after = src;
            src = iter_rev_utf8(first, src, &c, iter_replacement);

            const type_codept prop = stages_segment_sentence_prop(c);

            if (prop == prop_SB_CR && next_prop == prop_SB_LF) // SB3
            {
                next_prop = prop;
                continue;
            }
            if (segment_sentence_is_parasep(prop))
            {
                restart = after;
                break;
            }
            if (segment_sentence_is_plain(prop))
            {
                restart = after;
                restart_prop = prop;
                restart_plain = true;
                break;
            }
            next_prop = prop;
        }

        struct impl_segment_sentence_state state = {0,0,0,0,0}; // tag_can_be_uninitialized
        impl_segment_sentence_state_reset(&state);

        // After a paragraph separator or at the start of the text there is always a boundary (SB1, SB4).
        // After a plain code point there is never one, so the state can start right after it.
        it_in_utf8 boundary = restart;
        bool found = !restart_plain;

        if (restart_plain)
        {
            state.state = state_segment_sentence_continue;
            state.prev_cp_prop = restart_prop;
            state.prev_cp1_prop = restart_prop;
        }

        src = restart;
        while (src != end)
        {
            const it_in_utf8 prev = src;
            src = iter_utf8(src, end, &c, iter_replacement);

            if (segment_sentence_utf8(&state, c, src, last))
            {
                boundary = prev;
                found = true;
            }
        }

        if (found)
            return boundary;

        end = restart;
    }

    return first;
}

#ifdef __cplusplus
template<typename it_in_utf8, typename it_end_utf8>
#endif
uaix_static it_in_utf8 impl_segment_sentence_rev_utf8(it_in_utf8 first, it_in_utf8 pos, it_end_utf8 last)
{
    return segment_sentence_rev_utf8(first, pos, last);
}

#ifdef __cplusplus
template<typename it_in_utf8, typename it_end_utf8>
#endif
uaix_always_inline_tmpl
uaix_static it_in_utf8 inline_segment_sentence_rev_utf8(it_in_utf8 first, it_in_utf8 pos, it_end_utf8 last)
{
    return segment_sentence_rev_utf8(first, pos, last);
}

// BEGIN: GENERATED UTF-16 FUNCTIONS
#ifndef UNI_ALGO_DOC_GENERATED_UTF16

#ifdef __cplusplus
template<typename it_in_utf16, typename it_end_utf16>
#endif
uaix_static bool segment_sentence_skip_lower_utf16(it_in_utf16 first, it_end_utf16 last)
{
    // SB8: ( not (OLetter | Upper | Lower | ParaSep | SATerm) )* Lower
    // The first code point is already checked by the caller so start from the next one.

    it_in_utf16 src = first;
    type_codept c = 0; // tag_can_be_uninitialized

    while (src != last)
    {
        src = iter_utf16(src, last, &c, iter_replacement);

        const type_codept prop = stages_segment_sentence_prop(c);

        if (prop == prop_SB_Lower)
            return true;
        if (prop == prop_SB_OLetter || prop == prop_SB_Upper || segment_sentence_is_parasep(prop) ||
            prop == prop_SB_ATerm || prop == prop_SB_STerm)
            return false;
    }
    return false;
}

#ifdef __cplusplus
template<typename it_in_utf16, typename it_end_utf16>
#endif
uaix_always_inline_tmpl
uaix_static bool segment_sentence_utf16(struct impl_segment_sentence_state* const state, type_codept c,
                                       it_in_utf16 first, it_end_utf16 last)
{
    // c is the current code point, first points to the code point after it.
    // Returns true if there is a sentence boundary before c.

    const type_codept c_prop = stages_segment_sentence_prop(c);
    const type_codept p_prop = state->prev_cp_prop;

    // Previous values of code points with SB5 rule
    const type_codept p1_prop = state->prev_cp1_prop;
    const type_codept p2_prop = state->prev_cp2_prop;

    const int seq = state->seq;

    bool result = false; // tag_can_be_uninitialized

    // https://www.unicode.org/reports/tr29/#Sentence_Boundary_Rules

    if (state->state == state_segment_sentence_begin) // SB1
    {
        state->state = state_segment_sentence_continue;
        result = false; // NOLINT
    }
    else if (p_prop == prop_SB_CR && c_prop == prop_SB_LF) // SB3
        result = false; // NOLINT
    else if (segment_sentence_is_parasep(p_prop)) // SB4
        result = true; // NOLINT
    else if (segment_sentence_skip(c_prop)) // SB5
        result = false; // NOLINT

    // p_prop must not be used anymore because SB5 takes effect below this line

    else if (p1_prop == prop_SB_ATerm && c_prop == prop_SB_Numeric) // SB6
        result = false; // NOLINT
    else if ((p2_prop == prop_SB_Upper || p2_prop == prop_SB_Lower) &&
             p1_prop == prop_SB_ATerm && c_prop == prop_SB_Upper) // SB7
        result = false; // NOLINT
    else if (seq != seq_segment_sentence_none &&
             (c_prop == prop_SB_SContinue || c_prop == prop_SB_ATerm || c_prop == prop_SB_STerm)) // SB8a
        result = false; // NOLINT
    else if ((seq == seq_segment_sentence_A_close || seq == seq_segment_sentence_S_close) &&
             (c_prop == prop_SB_Close || c_prop == prop_SB_Sp || segment_sentence_is_parasep(c_prop))) // SB9
        result = false; // NOLINT
    else if (seq != seq_segment_sentence_none &&
             (c_prop == prop_SB_Sp || segment_sentence_is_parasep(c_prop))) // SB10
        result = false; // NOLINT
    // SB8 goes after SB8a - SB10 because they also never break, and that way the lookahead runs
    // only once at the end of SATerm Close* Sp* instead of from every Close and Sp in it
    else if ((seq == seq_segment_sentence_A_close || seq == seq_segment_sentence_A_sp) &&
             (c_prop == prop_SB_Lower ||
              (c_prop != prop_SB_OLetter && c_prop != prop_SB_Upper && !segment_sentence_is_parasep(c_prop) &&
               c_prop != prop_SB_ATerm && c_prop != prop_SB_STerm &&
               segment_sentence_skip_lower_utf16(first, last)))) // SB8
        result = false; // NOLINT
    else if (seq != seq_segment_sentence_none) // SB11
        result = true; // NOLINT
    else // SB998
        result = false; // NOLINT

    segment_sentence_update(state, c_prop);

    return result;
}

#ifdef __cplusplus
template<typename it_in_utf16, typename it_end_utf16>
#endif
uaix_static bool impl_segment_sentence_utf16(struct impl_segment_sentence_state* const state, type_codept c,
                                            it_in_utf16 first, it_end_utf16 last)
{
    return segment_sentence_utf16(state, c, first, last);
}

#ifdef __cplusplus
template<typename it_in_utf16, typename it_end_utf16>
#endif
uaix_always_inline_tmpl
uaix_static bool inline_segment_sentence_utf16(struct impl_segment_sentence_state* const state, type_codept c,
                                              it_in_utf16 first, it_end_utf16 last)
{
    return segment_sentence_utf16(state, c, first, last);
}


#ifdef __cplusplus
template<typename it_in_utf16, typename it_end_utf16>
#endif
uaix_always_inline_tmpl
uaix_static it_in_utf16 segment_sentence_rev_utf16(it_in_utf16 first, it_in_utf16 pos, it_end_utf16 last)
{
    // Returns the last sentence boundary before pos, or first if there is none.
    //
    // The rules cannot be applied backward one code point at a time like for words because SB8 - SB11
    // depend on the whole sequence SATerm Close* Sp* before a code point. Instead go back to a point
    // where the state of the forward rules is known: after a paragraph separator, after a code point
    // that ends any such sequence (see segment_sentence_is_plain), or the start of the text.
    // Then apply the forward rules from that point and take the last boundary before pos.
    // If there is none, repeat from that point. Every code point is visited a constant number
    // of times except in long runs of terminators, spaces and closing punctuation.

    it_in_utf16 end = pos;

    while (end != first)
    {
        it_in_utf16 src = end;
        it_in_utf16 restart = first;
        type_codept restart_prop = 0;
        bool restart_plain = false;
        type_codept c = 0; // tag_can_be_uninitialized

        // The code point right before end is never a restart point:
        // a boundary right before it is what we may be looking for.
        src = iter_rev_utf16(first, src, &c, iter_replacement);
        type_codept next_prop = stages_segment_sentence_prop(c);

        while (src != first)
        {
            const it_in_utf16 after = src;
            src = iter_rev_utf16(first, src, &c, iter_replacement);

            const type_codept prop = stages_segment_sentence_prop(c);

            if (prop == prop_SB_CR && next_prop == prop_SB_LF) // SB3
            {
                next_prop = prop;
                continue;
            }
            if (segment_sentence_is_parasep(prop))
            {
                restart = after;
                break;
            }
            if (segment_sentence_is_plain(prop))
            {
                restart = after;
                restart_prop = prop;
                restart_plain = true;
                break;
            }
            next_prop = prop;
        }

        struct impl_segment_sentence_state state = {0,0,0,0,0}; // tag_can_be_uninitialized
        impl_segment_sentence_state_reset(&state);

        // After a paragraph separator or at the start of the text there is always a boundary (SB1, SB4).
        // After a plain code point there is never one, so the state can start right after it.
        it_in_utf16 boundary = restart;
        bool found = !restart_plain;

        if (restart_plain)
        {
            state.state = state_segment_sentence_continue;
            state.prev_cp_prop = restart_prop;
            state.prev_cp1_prop = restart_prop;
        }

        src = restart;
        while (src != end)
        {
            const it_in_utf16 prev = src;
            src = iter_utf16(src, end, &c, iter_replacement);

            if (segment_sentence_utf16(&state, c, src, last))
            {
                boundary = prev;
                found = true;
            }
        }

        if (found)
            return boundary;

        end = restart;
    }

    return first;
}

#ifdef __cplusplus
template<typename it_in_utf16, typename it_end_utf16>
#endif
uaix_static it_in_utf16 impl_segment_sentence_rev_utf16(it_in_utf16 first, it_in_utf16 pos, it_end_utf16 last)
{
    return segment_sentence_rev_utf16(first, pos, last);
}

#ifdef __cplusplus
template<typename it_in_utf16, typename it_end_utf16>
#endif
uaix_always_inline_tmpl
uaix_static it_in_utf16 inline_segment_sentence_rev_utf16(it_in_utf16 first, it_in_utf16 pos, it_end_utf16 last)
{
    return segment_sentence_rev_utf16(first, pos, last);
}

#endif // UNI_ALGO_DOC_GENERATED_UTF16
// END: GENERATED UTF-16 FUNCTIONS

UNI_ALGO_IMPL_NAMESPACE_END

#include "internal_undefs.h"

#endif // UNI_ALGO_IMPL_SEGMENT_SENTENCE_H_UAIH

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

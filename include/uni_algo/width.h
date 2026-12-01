/* C++ Standard Library wrapper for Unicode Algorithms Implementation.
 * License: Public Domain or MIT - choose whatever you want.
 * See notice at the end of this file. */

#ifndef UNI_ALGO_WIDTH_H_UAIH
#define UNI_ALGO_WIDTH_H_UAIH

#ifdef UNI_ALGO_DISABLE_PROP
#error "Display width requires Code Point Properties module that is disabled via define UNI_ALGO_DISABLE_PROP"
#endif
#ifdef UNI_ALGO_DISABLE_SEGMENT_GRAPHEME
#error "Display width requires Grapheme segmentation module that is disabled via define UNI_ALGO_DISABLE_SEGMENT_GRAPHEME"
#endif

#include <string_view>

#include "config.h"
#include "internal/safe_layer.h"

#include "impl/impl_width.h"

namespace una {

// How many columns code points with East_Asian_Width=A (Ambiguous) take.
// Use narrow (1 column) by default, use wide (2 columns) only when the text is shown
// with a legacy East Asian font or a terminal that is set to show ambiguous characters wide.
// https://www.unicode.org/reports/tr11/#Recommendations
enum class ambiguous_width : unsigned char {narrow = 1, wide = 2};

namespace codepoint {

// The number of columns a code point takes in a terminal or in a monospaced font: 0, 1 or 2.
// 0 for: General_Category Mn, Me, Cc, Zl, Zp and Cf (except Prepended_Concatenation_Mark),
//        Default_Ignorable_Code_Point (except SOFT HYPHEN U+00AD that is shown as a hyphen and
//        HANGUL CHOSEONG FILLER U+115F that starts a Hangul syllable) and Hangul jamo vowels and
//        trailing consonants (Hangul_Syllable_Type=V or T) that join the preceding leading consonant
// 2 for: East_Asian_Width=W or F (this includes emoji with Emoji_Presentation=Yes)
// 1 or 2 for: East_Asian_Width=A, see una::ambiguous_width
// 1 for: everything else including unassigned code points
// Note that control characters (TAB, LF etc.) take 0 columns, if your text can contain them
// you need to decide how to show them yourself.
// Note that the width of a code point can differ from the width of a whole character,
// for example an emoji with VARIATION SELECTOR-16 (U+FE0F), use una::display_width_utf8 for strings.
inline uaiw_constexpr std::size_t display_width(char32_t c, una::ambiguous_width ambiguous = una::ambiguous_width::narrow) noexcept
{
    return detail::impl_prop_display_width(c, static_cast<std::size_t>(ambiguous));
}

} // namespace codepoint

namespace detail {

#if defined(UNI_ALGO_FORCE_CPP_ITERATORS)
template<typename Src, std::size_t(*FnWidth)(typename Src::const_iterator, typename Src::const_iterator, std::size_t)>
#elif defined(UNI_ALGO_FORCE_C_POINTERS)
template<typename Src, std::size_t(*FnWidth)(typename Src::const_pointer, typename Src::const_pointer, std::size_t)>
#else // Safe layer
template<typename Src, std::size_t(*FnWidth)(safe::in<typename Src::const_pointer>, safe::end<typename Src::const_pointer>, std::size_t)>
#endif
uaiw_constexpr std::size_t t_width(const Src& src, una::ambiguous_width ambiguous)
{
#if defined(UNI_ALGO_FORCE_CPP_ITERATORS)
    return FnWidth(src.cbegin(), src.cend(), static_cast<std::size_t>(ambiguous));
#elif defined(UNI_ALGO_FORCE_C_POINTERS)
    return FnWidth(src.data(), src.data() + src.size(), static_cast<std::size_t>(ambiguous));
#else // Safe layer
    return FnWidth(safe::in{src.data(), src.size()}, safe::end{src.data() + src.size()}, static_cast<std::size_t>(ambiguous));
#endif
}

} // namespace detail

// The number of columns a string takes in a terminal or in a monospaced font.
// The string is split into extended grapheme clusters (UAX #29) and a cluster takes
// the sum of the widths of its code points (see una::codepoint::display_width) except:
// - a cluster that starts with an Emoji=Yes code point and contains VARIATION SELECTOR-16 (U+FE0F)
//   takes 2 columns (emoji presentation), for example U+2764 U+FE0F or keycap sequences
// - a cluster that starts with an Emoji=Yes code point and contains VARIATION SELECTOR-15 (U+FE0E)
//   takes 1 column (text presentation)
// - a cluster that starts with an Extended_Pictographic code point takes the width of its widest
//   code point, so emoji ZWJ sequences, emoji with skin tone modifiers and tag sequences take 2 columns
// - a pair of Regional_Indicator code points (a flag) takes 2 columns
// Ill-formed sequences are treated as U+FFFD that takes 1 column (or 2 with una::ambiguous_width::wide).
// The result is the same as summing una::codepoint::display_width for text without emoji sequences.
template<typename UTF8>
uaiw_constexpr std::size_t display_width_utf8(std::basic_string_view<UTF8> source,
                                              una::ambiguous_width ambiguous = una::ambiguous_width::narrow)
{
    static_assert(std::is_integral_v<UTF8>);

    return detail::t_width<std::basic_string_view<UTF8>, detail::impl_display_width_utf8>(source, ambiguous);
}

template<typename UTF16>
uaiw_constexpr std::size_t display_width_utf16(std::basic_string_view<UTF16> source,
                                               una::ambiguous_width ambiguous = una::ambiguous_width::narrow)
{
    static_assert(std::is_integral_v<UTF16> && sizeof(UTF16) >= sizeof(char16_t));

    return detail::t_width<std::basic_string_view<UTF16>, detail::impl_display_width_utf16>(source, ambiguous);
}

inline uaiw_constexpr std::size_t display_width_utf8(std::string_view source,
                                                     una::ambiguous_width ambiguous = una::ambiguous_width::narrow)
{
    return display_width_utf8<char>(source, ambiguous);
}

inline uaiw_constexpr std::size_t display_width_utf16(std::u16string_view source,
                                                      una::ambiguous_width ambiguous = una::ambiguous_width::narrow)
{
    return display_width_utf16<char16_t>(source, ambiguous);
}

#ifdef __cpp_lib_char8_t
inline uaiw_constexpr std::size_t display_width_utf8(std::u8string_view source,
                                                     una::ambiguous_width ambiguous = una::ambiguous_width::narrow)
{
    return display_width_utf8<char8_t>(source, ambiguous);
}
#endif // __cpp_lib_char8_t

} // namespace una

#endif // UNI_ALGO_WIDTH_H_UAIH

/* Public Domain License:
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
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN
 * ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION
 * WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
 *
 * MIT License:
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
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */

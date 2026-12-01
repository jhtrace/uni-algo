/* Test for Unicode Algorithms Implementation.
 * License: Public Domain or MIT - choose whatever you want.
 * See LICENSE.md */

// Properties that must hold for any input, including ill-formed UTF-8 and UTF-16.
// Used by the fuzz targets in this folder and by the random tests in test/test_random.h.
// No reference implementation is needed: the checks compare the library with itself
// (UTF-8 vs UTF-16, forward vs reverse vs cursor, functions vs ranges, f(f(x)) vs f(x)).

#ifndef UNI_ALGO_TEST_FUZZ_INVARIANTS_H
#define UNI_ALGO_TEST_FUZZ_INVARIANTS_H

#include "../../include/uni_algo/conv.h"
#include "../../include/uni_algo/case.h"
#include "../../include/uni_algo/norm.h"
#include "../../include/uni_algo/width.h"
#include "../../include/uni_algo/ranges.h"
#include "../../include/uni_algo/ranges_conv.h"
#include "../../include/uni_algo/ranges_norm.h"
#include "../../include/uni_algo/ranges_grapheme.h"
#include "../../include/uni_algo/ranges_word.h"
#include "../../include/uni_algo/ranges_sentence.h"
#include "../../include/uni_algo/ranges_line_break.h"

#include <cstdio>
#include <cstdlib>
#include <string>
#include <string_view>
#include <vector>

#define INVARIANT(x) do { if (!(x)) { std::fprintf(stderr, "INVARIANT FAILED: %s:%d: %s\n", \
    __FILE__, __LINE__, #x); std::abort(); } } while (0)

namespace invariants {

// Boundaries of a segmentation view going forward, including 0 and the size.
// Also checks that going backward and placing a cursor at every position give the same boundaries.
template<class View, class String>
std::vector<std::size_t> segment(const String& str)
{
    auto view = View{str};

    std::vector<std::size_t> fwd;
    for (auto it = view.begin(); it != view.end(); ++it)
    {
        const auto b = static_cast<std::size_t>(it.begin() - str.begin());
        const auto e = static_cast<std::size_t>(it.end() - str.begin());
        INVARIANT(b < e);
        INVARIANT(fwd.empty() ? b == 0 : true);
        fwd.push_back(b);
    }
    fwd.push_back(str.size());
    for (std::size_t i = 1; i < fwd.size(); ++i)
        INVARIANT(fwd[i - 1] < fwd[i] || (str.empty() && fwd.size() == 1));

    std::vector<std::size_t> rev;
    rev.push_back(str.size());
    for (auto it = view.end(); it != view.begin();)
    {
        --it;
        rev.push_back(static_cast<std::size_t>(it.begin() - str.begin()));
    }
    std::vector<std::size_t> rev_sorted(rev.rbegin(), rev.rend());
    INVARIANT(fwd == rev_sorted);

    // A position belongs to the segment that contains the code unit before it
    // (the first position belongs to the first segment)
    std::size_t k = 0;
    for (std::size_t i = 0; i <= str.size(); ++i)
    {
        while (k + 1 < fwd.size() && fwd[k + 1] < i)
            ++k;
        auto it = view.cursor(str.begin() + static_cast<std::ptrdiff_t>(i));
        const auto b = static_cast<std::size_t>(it.begin() - str.begin());
        const auto e = static_cast<std::size_t>(it.end() - str.begin());
        if (str.empty())
            INVARIANT(b == 0 && e == 0);
        else
            INVARIANT(b == fwd[k] && e == fwd[k + 1]);
    }

    return fwd;
}

// Convert every segment to UTF-32 so the results for UTF-8 and UTF-16 can be compared
template<class String, class Conv>
std::vector<std::u32string> pieces(const String& str, const std::vector<std::size_t>& b, Conv conv)
{
    std::vector<std::u32string> result;
    for (std::size_t i = 0; i + 1 < b.size(); ++i)
        result.push_back(conv(str.substr(b[i], b[i + 1] - b[i])));
    return result;
}

inline void check_segmentation(std::string_view s8, std::u16string_view s16)
{
    // s16 is the lenient conversion of s8, so both hold the same code points
    auto c8 = [](std::string_view s) { return una::utf8to32u(s); };
    auto c16 = [](std::u16string_view s) { return una::utf16to32u(s); };

    {
        const auto b8 = segment<una::ranges::grapheme::utf8_view<std::string_view>>(s8);
        const auto b16 = segment<una::ranges::grapheme::utf16_view<std::u16string_view>>(s16);
        INVARIANT(pieces(s8, b8, c8) == pieces(s16, b16, c16));
    }
    {
        const auto b8 = segment<una::ranges::word::utf8_view<std::string_view>>(s8);
        const auto b16 = segment<una::ranges::word::utf16_view<std::u16string_view>>(s16);
        INVARIANT(pieces(s8, b8, c8) == pieces(s16, b16, c16));
    }
    {
        const auto b8 = segment<una::ranges::sentence::utf8_view<std::string_view>>(s8);
        const auto b16 = segment<una::ranges::sentence::utf16_view<std::u16string_view>>(s16);
        INVARIANT(pieces(s8, b8, c8) == pieces(s16, b16, c16));
    }
    {
        const auto b8 = segment<una::ranges::line_break::utf8_view<std::string_view>>(s8);
        const auto b16 = segment<una::ranges::line_break::utf16_view<std::u16string_view>>(s16);
        INVARIANT(pieces(s8, b8, c8) == pieces(s16, b16, c16));

        // Mandatory breaks must agree too
        auto v8 = una::ranges::line_break::utf8_view{s8};
        auto v16 = una::ranges::line_break::utf16_view{s16};
        std::vector<bool> m8, m16;
        for (auto it = v8.begin(); it != v8.end(); ++it) m8.push_back(it.is_mandatory_break());
        for (auto it = v16.begin(); it != v16.end(); ++it) m16.push_back(it.is_mandatory_break());
        INVARIANT(m8 == m16);
    }
}

inline void check_conversion(std::string_view s8)
{
    const std::u16string s16 = una::utf8to16u(s8);
    const std::u32string s32 = una::utf8to32u(s8);
    const std::string clean = una::utf32to8(s32); // Ill-formed sequences replaced with U+FFFD

    INVARIANT(una::utf16to32u(s16) == s32);
    INVARIANT(una::utf16to8(s16) == clean);
    INVARIANT(una::utf32to16u(s32) == s16);
    INVARIANT(una::is_valid_utf8(clean));
    INVARIANT(una::is_valid_utf16(s16));

    // Ranges must give the same result as the functions
    INVARIANT((s8 | una::views::utf8 | una::ranges::to_utf8<std::string>()) == clean);
    INVARIANT((s8 | una::views::utf8 | una::ranges::to_utf16<std::u16string>()) == s16);

    una::error error;
    const std::u16string strict = una::strict::utf8to16u(s8, error);
    INVARIANT(una::is_valid_utf8(s8) == !error);
    if (!error)
    {
        INVARIANT(strict == s16);
        INVARIANT(clean == s8);
    }
    else
    {
        INVARIANT(error.pos() <= s8.size());
        // Everything before the error is valid
        INVARIANT(una::is_valid_utf8(s8.substr(0, error.pos())));
    }

    // Validation reports the same error position as the strict conversion
    // (longer strings go through the vectorized validation, see internal/simd_utf8.h)
    una::error valid_error;
    INVARIANT(una::is_valid_utf8(s8, valid_error) == !error);
    if (error)
        INVARIANT(valid_error.pos() == error.pos());
    // and the same result as the portable validation called directly
    const bool portable = una::detail::t_valid<std::string_view, una::detail::impl_is_valid_utf8>(s8);
    INVARIANT(una::is_valid_utf8(s8) == portable);
}

inline void check_conversion16(std::u16string_view s16)
{
    const std::string s8 = una::utf16to8(s16);
    const std::u32string s32 = una::utf16to32u(s16);
    const std::u16string clean = una::utf32to16u(s32);

    INVARIANT(una::utf8to32u(s8) == s32);
    INVARIANT(una::utf8to16u(s8) == clean);
    INVARIANT(una::is_valid_utf16(clean));

    una::error error;
    (void)una::strict::utf16to8(s16, error);
    INVARIANT(una::is_valid_utf16(s16) == !error);
    if (!error)
        INVARIANT(clean == s16);
}

inline void check_normalization(std::string_view s8, std::u16string_view s16)
{
    namespace n = una::norm;

    const std::string nfc = n::to_nfc_utf8(s8);
    const std::string nfd = n::to_nfd_utf8(s8);
    const std::string nfkc = n::to_nfkc_utf8(s8);
    const std::string nfkd = n::to_nfkd_utf8(s8);

    // Stability and relations between the forms
    INVARIANT(n::to_nfc_utf8(nfc) == nfc);
    INVARIANT(n::to_nfd_utf8(nfd) == nfd);
    INVARIANT(n::to_nfkc_utf8(nfkc) == nfkc);
    INVARIANT(n::to_nfkd_utf8(nfkd) == nfkd);
    INVARIANT(n::to_nfc_utf8(nfd) == nfc);
    INVARIANT(n::to_nfd_utf8(nfc) == nfd);
    INVARIANT(n::to_nfkc_utf8(nfkd) == nfkc);
    INVARIANT(n::to_nfkd_utf8(nfkc) == nfkd);
    INVARIANT(n::to_nfkd_utf8(nfd) == nfkd);
    INVARIANT(n::to_nfkc_utf8(nfc) == nfkc);

    // is_nf* may say false for text that is normalized (Quick_Check=Maybe)
    // but must never say true for text that is not
    if (n::is_nfc_utf8(s8)) INVARIANT(nfc == s8);
    if (n::is_nfd_utf8(s8)) INVARIANT(nfd == s8);
    if (n::is_nfkc_utf8(s8)) INVARIANT(nfkc == s8);
    if (n::is_nfkd_utf8(s8)) INVARIANT(nfkd == s8);
    INVARIANT(n::is_nfd_utf8(nfd));
    INVARIANT(n::is_nfkd_utf8(nfkd));

    // UTF-16 gives the same result
    INVARIANT(n::to_nfc_utf16(s16) == una::utf8to16u(nfc));
    INVARIANT(n::to_nfd_utf16(s16) == una::utf8to16u(nfd));
    INVARIANT(n::to_nfkc_utf16(s16) == una::utf8to16u(nfkc));
    INVARIANT(n::to_nfkd_utf16(s16) == una::utf8to16u(nfkd));
    if (una::is_valid_utf8(s8)) // is_nf* is false for ill-formed text, s16 has U+FFFD instead
    {
        INVARIANT(n::is_nfc_utf16(s16) == n::is_nfc_utf8(s8));
        INVARIANT(n::is_nfd_utf16(s16) == n::is_nfd_utf8(s8));
        INVARIANT(n::is_nfkc_utf16(s16) == n::is_nfkc_utf8(s8));
        INVARIANT(n::is_nfkd_utf16(s16) == n::is_nfkd_utf8(s8));
    }
    else
    {
        INVARIANT(!n::is_nfc_utf8(s8) && !n::is_nfd_utf8(s8) && !n::is_nfkc_utf8(s8) && !n::is_nfkd_utf8(s8));
    }

    // Ranges give the same result as the functions
    INVARIANT((s8 | una::views::utf8 | una::views::norm::nfc | una::ranges::to_utf8<std::string>()) == nfc);
    INVARIANT((s8 | una::views::utf8 | una::views::norm::nfd | una::ranges::to_utf8<std::string>()) == nfd);
    INVARIANT((s8 | una::views::utf8 | una::views::norm::nfkc | una::ranges::to_utf8<std::string>()) == nfkc);
    INVARIANT((s8 | una::views::utf8 | una::views::norm::nfkd | una::ranges::to_utf8<std::string>()) == nfkd);
}

inline void check_case(std::string_view s8, std::u16string_view s16)
{
    namespace c = una::cases;

    const std::string lower = c::to_lowercase_utf8(s8);
    const std::string upper = c::to_uppercase_utf8(s8);
    const std::string fold = c::to_casefold_utf8(s8);
    const std::string title = c::to_titlecase_utf8(s8);

    INVARIANT(c::to_lowercase_utf16(s16) == una::utf8to16u(lower));
    INVARIANT(c::to_uppercase_utf16(s16) == una::utf8to16u(upper));
    INVARIANT(c::to_casefold_utf16(s16) == una::utf8to16u(fold));
    INVARIANT(c::to_titlecase_utf16(s16) == una::utf8to16u(title));

    // Case folding is stable and ignores case
    INVARIANT(c::to_casefold_utf8(fold) == fold);
    INVARIANT(c::to_casefold_utf8(upper) == c::to_casefold_utf8(c::to_casefold_utf8(upper)));

    // Caseless comparison agrees with case folding
    namespace cl = una::caseless;
    namespace cs = una::casesens;
    INVARIANT(cl::compare_utf8(s8, s8) == 0);
    INVARIANT(cl::compare_utf8(s8, fold) == 0);
    INVARIANT(cl::compare_utf16(s16, s16) == 0);
    INVARIANT(cs::compare_utf8(s8, s8) == 0);
    INVARIANT((cl::compare_utf8(s8, upper) == 0) == (fold == c::to_casefold_utf8(upper)));
    INVARIANT(cl::compare_utf8(s8, upper) == -cl::compare_utf8(upper, s8));
    INVARIANT(cs::compare_utf8(s8, upper) == -cs::compare_utf8(upper, s8));

    // Search finds a string in itself at the start
    if (!s8.empty())
    {
        const una::found f1 = cl::find_utf8(s8, s8);
        INVARIANT(f1 && f1.pos() == 0 && f1.end_pos() == s8.size());
        const una::found f2 = cs::find_utf8(s8, s8);
        INVARIANT(f2 && f2.pos() == 0 && f2.end_pos() == s8.size());
    }

#ifndef UNI_ALGO_DISABLE_COLLATE
    // Collation is antisymmetric
    INVARIANT(cs::collate_utf8(s8, s8) == 0);
    INVARIANT(cl::collate_utf8(s8, s8) == 0);
    INVARIANT(cs::collate_utf8(s8, upper) == -cs::collate_utf8(upper, s8));
    INVARIANT(cl::collate_utf8(s8, lower) == -cl::collate_utf8(lower, s8));
#endif
}

inline void check_width(std::string_view s8, std::u16string_view s16)
{
    INVARIANT(una::display_width_utf8(s8) == una::display_width_utf16(s16));
    INVARIANT(una::display_width_utf8(s8, una::ambiguous_width::wide) >= una::display_width_utf8(s8));
}

// Run all checks on bytes taken as UTF-8
inline void check_all_utf8(std::string_view s8)
{
    const std::u16string s16 = una::utf8to16u(s8);
    check_conversion(s8);
    check_normalization(s8, s16);
    check_case(s8, s16);
    check_width(s8, s16);
    check_segmentation(s8, s16);
}

// Run the checks that make sense on raw UTF-16 code units (including lone surrogates)
inline void check_all_utf16(std::u16string_view s16)
{
    check_conversion16(s16);
    const std::string s8 = una::utf16to8(s16);
    // s8 is well-formed, so the UTF-8 view of it and its UTF-16 form must match
    check_segmentation(s8, una::utf8to16u(s8));

    // Segmenting the raw UTF-16 must work too (forward, reverse, cursor)
    segment<una::ranges::grapheme::utf16_view<std::u16string_view>>(s16);
    segment<una::ranges::word::utf16_view<std::u16string_view>>(s16);
    segment<una::ranges::sentence::utf16_view<std::u16string_view>>(s16);
    segment<una::ranges::line_break::utf16_view<std::u16string_view>>(s16);

    (void)una::norm::to_nfc_utf16(s16);
    (void)una::cases::to_uppercase_utf16(s16);
    (void)una::display_width_utf16(s16);
}

} // namespace invariants

#endif // UNI_ALGO_TEST_FUZZ_INVARIANTS_H

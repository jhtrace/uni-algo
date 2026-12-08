/* Test for Unicode Algorithms Implementation.
 * License: Public Domain or MIT - choose whatever you want.
 * See LICENSE.md */

// The second .cpp file of the single header test, see main.cpp
// This file uses uni_algo_ext.h and main.cpp uses uni_algo.h:
// both headers can be used in one program.

#include "uni_algo_ext.h"

#include <string>
#include <string_view>

std::string other_upper(std::string_view s)
{
    return una::cases::to_uppercase_utf8(s);
}

std::string other_nfc(std::string_view s)
{
    return una::norm::to_nfc_utf8(s);
}

std::size_t other_graphemes(std::string_view s)
{
    std::size_t count = 0;
    for (auto g : una::views::grapheme::utf8(s)) { (void)g; ++count; }
    return count;
}

std::string other_translit(std::string_view s)
{
    return unx::translit::japanese_kana_to_romaji_hepburn_utf8(s);
}

const void* other_data_address()
{
    return static_cast<const void*>(&una::detail::stage1_upper);
}

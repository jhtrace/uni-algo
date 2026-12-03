// A program that uses the installed library the way a build without CMake does:
// only the include directory and the library file, no defines from the build.
// It touches the Unicode data of every module so that each data symbol must link.

#include <uni_algo/case.h>
#include <uni_algo/norm.h>
#include <uni_algo/prop.h>
#include <uni_algo/script.h>
#include <uni_algo/width.h>
#include <uni_algo/ranges_grapheme.h>
#include <uni_algo/ranges_word.h>
#include <uni_algo/ranges_sentence.h>
#include <uni_algo/ranges_line_break.h>
#include <uni_algo/version.h>

#include <array>
#include <cstdio>
#include <string_view>
#include <type_traits>

// The data compiled into the library must have the same type whatever NDEBUG and the safe
// layer are in the program, otherwise the program cannot link to it (MSVC) or reads it as
// another type. This file is built with and without NDEBUG.
template<class T> struct is_std_array : std::false_type {};
template<class T, std::size_t N> struct is_std_array<std::array<T, N>> : std::true_type {};
static_assert(is_std_array<std::remove_cv_t<decltype(una::detail::stage1_decomp_nfd)>>::value);
static_assert(is_std_array<std::remove_cv_t<decltype(una::detail::stage3_special_upper)>>::value);
static_assert(is_std_array<std::remove_cv_t<std::remove_reference_t<decltype(una::detail::stage3_special_upper[0])>>>::value);

template<class View>
static int count(View&& view)
{
    int n = 0;
    for (auto it = view.begin(); it != view.end(); ++it)
        ++n;
    return n;
}

int main()
{
    int failed = 0;
    auto check = [&failed](bool ok, const char* what) {
        if (!ok) { std::printf("FAILED: %s\n", what); ++failed; }
    };

    using namespace std::string_view_literals;

    check(una::norm::to_nfc_utf8("e\xCC\x81") == "\xC3\xA9", "norm nfc");
    check(una::norm::to_nfkc_utf8("\xEF\xAC\x81") == "fi", "norm nfkc");
    check(una::cases::to_uppercase_utf8("stra\xC3\x9F" "e") == "STRASSE", "case upper");
    check(una::cases::to_casefold_utf8("\xE1\xBE\x88") == "\xE1\xBC\x80\xCE\xB9", "case fold");
    check(una::codepoint::is_alphabetic(U'A') && !una::codepoint::is_alphabetic(U'1'), "prop");
    check(una::codepoint::get_script(U'Д') == una::locale::script{"Cyrl"}, "script");
    check(una::codepoint::display_width(U'一') == 2 && una::codepoint::display_width(U'a') == 1, "width");
    check(count(una::views::grapheme::utf8("a\xF0\x9F\x91\xA8\xE2\x80\x8D\xF0\x9F\x91\xA9" "b"sv)) == 3, "grapheme");
    check(count(una::views::word::utf8("Hello, world"sv)) == 4, "word");
    check(count(una::views::sentence::utf8("One. Two."sv)) == 2, "sentence");
    check(count(una::views::line_break::utf8("one two"sv)) == 2, "line break");

    std::printf("uni-algo %d.%d.%d, Unicode %d.%d.%d: %s\n",
        una::version::library.major(), una::version::library.minor(), una::version::library.patch(),
        una::version::unicode.major(), una::version::unicode.minor(), una::version::unicode.update(),
        failed ? "FAILED" : "OK");
    return failed ? 1 : 0;
}

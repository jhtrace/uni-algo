/* Test for Unicode Algorithms Implementation.
 * License: Public Domain or MIT - choose whatever you want.
 * See LICENSE.md */

// Build the library with a module disabled (pass -DUNI_ALGO_DISABLE_...) and check
// that everything that stays enabled compiles, links and works.
// See the Disabled modules job in .github/workflows/linux.yml
// With -DTEST_SINGLE_INCLUDE the same checks use the single header (uni_algo.h in the include path),
// see .github/workflows/single-include.yml

#ifdef TEST_SINGLE_INCLUDE
#include "uni_algo.h"
#else
#include "../../include/uni_algo/all.h"
#endif

#include <cstdlib>
#include <iostream>

// A disabled module must leave out its code and its Unicode data
#if defined(UNI_ALGO_DISABLE_CASE) && defined(UNI_ALGO_IMPL_CASE_H_UAIH)
#error "UNI_ALGO_DISABLE_CASE did not leave out the Case module"
#endif
#if defined(UNI_ALGO_DISABLE_NORM) && defined(UNI_ALGO_IMPL_NORM_H_UAIH)
#error "UNI_ALGO_DISABLE_NORM did not leave out the Normalization module"
#endif
#if defined(UNI_ALGO_DISABLE_PROP) && defined(UNI_ALGO_IMPL_PROP_H_UAIH)
#error "UNI_ALGO_DISABLE_PROP did not leave out the Code Point Properties module"
#endif
#if defined(UNI_ALGO_DISABLE_SCRIPT) && defined(UNI_ALGO_IMPL_SCRIPT_H_UAIH)
#error "UNI_ALGO_DISABLE_SCRIPT did not leave out the Script module"
#endif
#if defined(UNI_ALGO_DISABLE_SEGMENT_GRAPHEME) && defined(UNI_ALGO_SEGMENT_GRAPHEME_H_UAIH) // impl_segment_grapheme.h
#error "UNI_ALGO_DISABLE_SEGMENT_GRAPHEME did not leave out the Grapheme segmentation module"
#endif
#if defined(UNI_ALGO_DISABLE_SEGMENT_WORD) && defined(UNI_ALGO_IMPL_SEGMENT_WORD_H_UAIH)
#error "UNI_ALGO_DISABLE_SEGMENT_WORD did not leave out the Word segmentation module"
#endif
#if defined(UNI_ALGO_DISABLE_SEGMENT_SENTENCE) && defined(UNI_ALGO_IMPL_SEGMENT_SENTENCE_H_UAIH)
#error "UNI_ALGO_DISABLE_SEGMENT_SENTENCE did not leave out the Sentence segmentation module"
#endif
#if defined(UNI_ALGO_DISABLE_SEGMENT_LINE_BREAK) && defined(UNI_ALGO_IMPL_SEGMENT_LINE_BREAK_H_UAIH)
#error "UNI_ALGO_DISABLE_SEGMENT_LINE_BREAK did not leave out the Line breaking module"
#endif

#define CHECK(x) do { if (!(x)) { std::cout << "FAILED: " << __LINE__ << '\n'; return EXIT_FAILURE; } } while (0)

int main()
{
    CHECK(una::utf8to16u("abc") == u"abc");
    CHECK(una::is_valid_utf8("\xE4\xB8\x80"));

#ifndef UNI_ALGO_DISABLE_CASE
#ifndef UNI_ALGO_DISABLE_FULL_CASE
    CHECK(una::cases::to_uppercase_utf8("stra\xC3\x9F" "e") == "STRASSE");
#else
    CHECK(una::cases::to_uppercase_utf8("stra\xC3\x9F" "e") == "STRA\xC3\x9F" "E"); // Simple case mapping
#endif
    CHECK(una::caseless::compare_utf8("ABC", "abc") == 0);
#ifndef UNI_ALGO_DISABLE_COLLATE
    CHECK(una::casesens::collate_utf8("a", "b") < 0);
#endif
#ifndef UNI_ALGO_DISABLE_SEGMENT_WORD
    CHECK(una::cases::to_titlecase_utf8("hello world") == "Hello World");
#endif
#endif

#ifndef UNI_ALGO_DISABLE_NORM
    CHECK(una::norm::to_nfc_utf8("e\xCC\x81") == "\xC3\xA9");
    CHECK(una::norm::to_nfd_utf8("\xC3\xA9") == "e\xCC\x81");
#ifndef UNI_ALGO_DISABLE_NFKC_NFKD
    CHECK(una::norm::to_nfkc_utf8("\xEF\xAC\x81") == "fi");
#endif
#ifndef UNI_ALGO_DISABLE_PROP
    CHECK(una::norm::to_unaccent_utf8("\xC3\xA9") == "e");
#endif
#endif

#ifndef UNI_ALGO_DISABLE_PROP
    CHECK(una::codepoint::is_alphabetic(U'A'));
    CHECK(una::codepoint::get_general_category(U'1') == una::codepoint::general_category::Nd);
#endif

#ifndef UNI_ALGO_DISABLE_SCRIPT
    CHECK(una::codepoint::get_script(U'A') == una::locale::script{"Latn"});
#endif

#ifndef UNI_ALGO_DISABLE_SEGMENT_GRAPHEME
    {
        std::string_view s = "e\xCC\x81x";
        auto v = una::ranges::grapheme::utf8_view{s};
        CHECK(*v.begin() == "e\xCC\x81");
    }
#endif

#ifndef UNI_ALGO_DISABLE_SEGMENT_WORD
    {
        std::string_view s = "can't stop";
        auto v = una::ranges::word::utf8_view{s};
        CHECK(*v.begin() == "can't");
    }
#endif

#ifndef UNI_ALGO_DISABLE_SEGMENT_SENTENCE
    {
        std::string_view s = "One. Two.";
        auto v = una::ranges::sentence::utf8_view{s};
        CHECK(*v.begin() == "One. ");
    }
#endif

#ifndef UNI_ALGO_DISABLE_SEGMENT_LINE_BREAK
    {
        std::string_view s = "one two";
        auto v = una::ranges::line_break::utf8_view{s};
        CHECK(*v.begin() == "one ");
    }
#endif

#if !defined(UNI_ALGO_DISABLE_PROP) && !defined(UNI_ALGO_DISABLE_SEGMENT_GRAPHEME)
    CHECK(una::display_width_utf8("a\xE4\xB8\x80") == 3);
#endif

    std::cout << "OK" << '\n';
    return EXIT_SUCCESS;
}

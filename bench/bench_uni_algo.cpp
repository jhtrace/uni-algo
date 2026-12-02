/* Benchmark harness for uni-algo and other Unicode libraries.
 * License: Public Domain or MIT - choose whatever you want.
 * See LICENSE.md */

#include "harness.h"

#include "uni_algo/conv.h"
#include "uni_algo/norm.h"
#include "uni_algo/case.h"
#include "uni_algo/ranges_grapheme.h"
#include "uni_algo/ranges_word.h"
// Sentence and line break segmentation and display width are new in 1.4.0;
// skip them when this file is built against an older release (BENCH_UNI_ALGO_BASELINE)
#if __has_include("uni_algo/ranges_sentence.h")
#  include "uni_algo/ranges_sentence.h"
#  define BENCH_HAS_SENTENCE
#endif
#if __has_include("uni_algo/ranges_line_break.h")
#  include "uni_algo/ranges_line_break.h"
#  define BENCH_HAS_LINE_BREAK
#endif
#if __has_include("uni_algo/width.h")
#  include "uni_algo/width.h"
#  define BENCH_HAS_WIDTH
#endif

#ifndef BENCH_LIBRARY_NAME
#define BENCH_LIBRARY_NAME "uni-algo"
#endif

#include <cstdlib>

int main(int argc, char** argv)
{
#ifdef UNI_ALGO_INTERNAL_SIMD_GRAPHEME
    // BENCH_GRAPHEME_LEVEL=1 measures grapheme segmentation as on a CPU with AVX2 but without AVX-512,
    // 0 as on a CPU without AVX2 (x86 only; a level the CPU does not have is ignored)
    if (const char* level = std::getenv("BENCH_GRAPHEME_LEVEL"))
        una::detail::simd::grapheme_test_level = std::atoi(level);
#endif
    bench::runner b(BENCH_LIBRARY_NAME, argc, argv);
    using bench::input;

    b.run("validate", input::nfc, [](const std::string& s) {
        return static_cast<std::size_t>(una::is_valid_utf8(s));
    });
    b.run("utf8to16", input::nfc, [](const std::string& s) { return una::utf8to16u(s).size(); });
    b.run("utf8to32", input::nfc, [](const std::string& s) { return una::utf8to32u(s).size(); });
    b.run("nfc (from nfd)", input::nfd, [](const std::string& s) { return una::norm::to_nfc_utf8(s).size(); });
    b.run("nfc (already nfc)", input::nfc, [](const std::string& s) { return una::norm::to_nfc_utf8(s).size(); });
    b.run("nfd", input::nfc, [](const std::string& s) { return una::norm::to_nfd_utf8(s).size(); });
    b.run("casefold", input::nfc, [](const std::string& s) { return una::cases::to_casefold_utf8(s).size(); });
    b.run("uppercase", input::nfc, [](const std::string& s) { return una::cases::to_uppercase_utf8(s).size(); });
    b.run("grapheme count", input::nfc, [](const std::string& s) {
        std::size_t n = 0;
        for (auto g : una::views::grapheme::utf8(s)) { (void)g; ++n; }
        return n;
    });
    b.run("word boundaries", input::nfc, [](const std::string& s) {
        std::size_t n = 0;
        auto v = una::views::word::utf8(s);
        for (auto it = v.begin(); it != v.end(); ++it) ++n;
        return n;
    });
#ifdef BENCH_HAS_SENTENCE
    b.run("sentence boundaries", input::nfc, [](const std::string& s) {
        std::size_t n = 0;
        auto v = una::views::sentence::utf8(s);
        for (auto it = v.begin(); it != v.end(); ++it) ++n;
        return n;
    });
#endif
#ifdef BENCH_HAS_LINE_BREAK
    b.run("line breaks", input::nfc, [](const std::string& s) {
        std::size_t n = 0;
        auto v = una::views::line_break::utf8(s);
        for (auto it = v.begin(); it != v.end(); ++it) ++n;
        return n;
    });
#endif
#ifdef BENCH_HAS_WIDTH
    b.run("display width", input::nfc, [](const std::string& s) { return una::display_width_utf8(s); });
#endif
}

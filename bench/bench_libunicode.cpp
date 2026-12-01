/* Benchmark harness for uni-algo and other Unicode libraries.
 * License: Public Domain or MIT - choose whatever you want.
 * See LICENSE.md */

#include "harness.h"

#include <libunicode/case_mapping.h>
#include <libunicode/convert.h>
#include <libunicode/grapheme_segmenter.h>
#include <libunicode/normalization.h>
#include <libunicode/width.h>
#include <libunicode/word_segmenter.h>

static std::u32string decode(const std::string& s) { return unicode::convert_to<char32_t>(std::string_view(s)); }
static std::string encode(const std::u32string& s) { return unicode::convert_to<char>(std::u32string_view(s)); }

// libunicode exposes full case mapping per code point; build the string from it
template<class F>
static std::size_t map_case(const std::string& s, F f)
{
    auto u = decode(s);
    std::u32string o;
    o.reserve(u.size());
    for (char32_t c : u)
    {
        auto r = f(c);
        if (r.is_identity()) o.push_back(c);
        else o.append(r.view());
    }
    return encode(o).size();
}

int main(int argc, char** argv)
{
    bench::runner b("libunicode", argc, argv);
    using bench::input;

    b.run("utf8to16", input::nfc, [](const std::string& s) { return unicode::convert_to<char16_t>(std::string_view(s)).size(); });
    b.run("utf8to32", input::nfc, [](const std::string& s) { return decode(s).size(); });
    b.run("nfc (from nfd)", input::nfd, [](const std::string& s) { return unicode::to_nfc(std::string_view(s)).size(); });
    b.run("nfc (already nfc)", input::nfc, [](const std::string& s) { return unicode::to_nfc(std::string_view(s)).size(); });
    b.run("nfd", input::nfc, [](const std::string& s) { return unicode::to_nfd(std::string_view(s)).size(); });
    b.run("casefold", input::nfc, [](const std::string& s) { return map_case(s, unicode::full_casefold); });
    b.run("uppercase", input::nfc, [](const std::string& s) { return map_case(s, unicode::full_uppercase); });
    b.run("grapheme count", input::nfc, [](const std::string& s) {
        auto u = decode(s);
        std::size_t n = 0;
        for (unicode::grapheme_segmenter g(u); !(*g).empty(); ++g) ++n;
        return n;
    });
    b.run("word boundaries", input::nfc, [](const std::string& s) {
        auto u = decode(s);
        std::size_t n = 0;
        for (unicode::word_segmenter g(u); !g.empty(); ++g) ++n;
        return n;
    });
    b.run("display width", input::nfc, [](const std::string& s) {
        return static_cast<std::size_t>(unicode::grapheme_cluster_width(std::string_view(s)));
    });
}

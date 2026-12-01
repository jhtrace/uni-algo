/* Benchmark harness for uni-algo and other Unicode libraries.
 * License: Public Domain or MIT - choose whatever you want.
 * See LICENSE.md */

#include "harness.h"

#include "unicodelib.h"
#include "unicodelib_encodings.h"

// cpp-unicodelib works on UTF-32, so every operation includes the conversion
// from UTF-8 and back. That is the real cost for a UTF-8 caller.
static std::u32string decode(const std::string& s)
{
    std::u32string o;
    unicode::utf8::decode(s.data(), s.size(), o);
    return o;
}

static std::string encode(const std::u32string& s)
{
    std::string o;
    unicode::utf8::encode(s.data(), s.size(), o);
    return o;
}

int main(int argc, char** argv)
{
    bench::runner b("cpp-unicodelib", argc, argv);
    using bench::input;

    b.run("utf8to16", input::nfc, [](const std::string& s) {
        auto u = decode(s);
        std::u16string o;
        unicode::utf16::encode(u.data(), u.size(), o);
        return o.size();
    });
    b.run("utf8to32", input::nfc, [](const std::string& s) { return decode(s).size(); });
    b.run("nfc (from nfd)", input::nfd, [](const std::string& s) {
        auto u = decode(s);
        return encode(unicode::to_nfc(u.data(), u.size())).size();
    });
    b.run("nfc (already nfc)", input::nfc, [](const std::string& s) {
        auto u = decode(s);
        return encode(unicode::to_nfc(u.data(), u.size())).size();
    });
    b.run("nfd", input::nfc, [](const std::string& s) {
        auto u = decode(s);
        return encode(unicode::to_nfd(u.data(), u.size())).size();
    });
    b.run("casefold", input::nfc, [](const std::string& s) {
        auto u = decode(s);
        return encode(unicode::to_case_fold(u.data(), u.size())).size();
    });
    b.run("uppercase", input::nfc, [](const std::string& s) {
        auto u = decode(s);
        return encode(unicode::to_uppercase(u.data(), u.size())).size();
    });
    b.run("grapheme count", input::nfc, [](const std::string& s) {
        auto u = decode(s);
        return unicode::grapheme_count(u.data(), u.size());
    });
    b.run("word boundaries", input::nfc, [](const std::string& s) {
        auto u = decode(s);
        std::size_t n = 0, i = 0;
        while (i < u.size()) { i += unicode::word_length(u.data() + i, u.size() - i); ++n; }
        return n;
    });
    b.run("sentence boundaries", input::nfc, [](const std::string& s) {
        auto u = decode(s);
        std::size_t n = 0, i = 0;
        while (i < u.size()) { i += unicode::sentence_length(u.data() + i, u.size() - i); ++n; }
        return n;
    });
}

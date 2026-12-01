/* Benchmark harness for uni-algo and other Unicode libraries.
 * License: Public Domain or MIT - choose whatever you want.
 * See LICENSE.md */

#include "harness.h"

#include <unicode/brkiter.h>
#include <unicode/bytestream.h>
#include <unicode/normalizer2.h>
#include <unicode/ucasemap.h>
#include <unicode/ustring.h>
#include <unicode/utext.h>
#include <unicode/utf8.h>

#include <memory>

static std::size_t count_breaks(const std::string& s, icu::BreakIterator* bi)
{
    UErrorCode e = U_ZERO_ERROR;
    UText* t = utext_openUTF8(nullptr, s.data(), static_cast<int64_t>(s.size()), &e);
    bi->setText(t, e);
    std::size_t n = 0;
    bi->first();
    while (bi->next() != icu::BreakIterator::DONE) ++n;
    utext_close(t);
    return n;
}

int main(int argc, char** argv)
{
    bench::runner b("ICU", argc, argv);
    using bench::input;

    UErrorCode e = U_ZERO_ERROR;
    const icu::Normalizer2* nfc = icu::Normalizer2::getNFCInstance(e);
    const icu::Normalizer2* nfd = icu::Normalizer2::getNFDInstance(e);
    UCaseMap* cm = ucasemap_open("", 0, &e);
    std::unique_ptr<icu::BreakIterator> gb(icu::BreakIterator::createCharacterInstance(icu::Locale::getRoot(), e));
    std::unique_ptr<icu::BreakIterator> wb(icu::BreakIterator::createWordInstance(icu::Locale::getRoot(), e));
    std::unique_ptr<icu::BreakIterator> sb(icu::BreakIterator::createSentenceInstance(icu::Locale::getRoot(), e));
    std::unique_ptr<icu::BreakIterator> lb(icu::BreakIterator::createLineInstance(icu::Locale::getRoot(), e));
    if (U_FAILURE(e)) { std::fprintf(stderr, "ICU init failed: %s\n", u_errorName(e)); return 1; }

    b.run("validate", input::nfc, [](const std::string& s) {
        int32_t i = 0, l = static_cast<int32_t>(s.size());
        UChar32 c;
        while (i < l) { U8_NEXT(s.data(), i, l, c); if (c < 0) return std::size_t{0}; }
        return std::size_t{1};
    });
    b.run("utf8to16", input::nfc, [](const std::string& s) {
        UErrorCode err = U_ZERO_ERROR;
        int32_t n = 0;
        u_strFromUTF8(nullptr, 0, &n, s.data(), static_cast<int32_t>(s.size()), &err);
        std::u16string o(static_cast<std::size_t>(n), 0);
        err = U_ZERO_ERROR;
        u_strFromUTF8(reinterpret_cast<UChar*>(o.data()), n, &n, s.data(), static_cast<int32_t>(s.size()), &err);
        return static_cast<std::size_t>(n);
    });
    b.run("utf8to32", input::nfc, [](const std::string& s) {
        std::u32string o;
        o.reserve(s.size());
        int32_t i = 0, l = static_cast<int32_t>(s.size());
        UChar32 c;
        while (i < l) { U8_NEXT(s.data(), i, l, c); o.push_back(c < 0 ? 0xFFFD : static_cast<char32_t>(c)); }
        return o.size();
    });
    auto norm = [](const icu::Normalizer2* n) {
        return [n](const std::string& s) {
            std::string o;
            icu::StringByteSink<std::string> sink(&o);
            UErrorCode err = U_ZERO_ERROR;
            n->normalizeUTF8(0, icu::StringPiece(s.data(), static_cast<int32_t>(s.size())), sink, nullptr, err);
            return o.size();
        };
    };
    b.run("nfc (from nfd)", input::nfd, norm(nfc));
    b.run("nfc (already nfc)", input::nfc, norm(nfc));
    b.run("nfd", input::nfc, norm(nfd));
    // Output buffers are sized for the worst case so a single call is enough
    b.run("casefold", input::nfc, [cm](const std::string& s) {
        std::string o(s.size() * 3 + 16, 0);
        UErrorCode err = U_ZERO_ERROR;
        int32_t n = ucasemap_utf8FoldCase(cm, o.data(), static_cast<int32_t>(o.size()), s.data(), static_cast<int32_t>(s.size()), &err);
        o.resize(static_cast<std::size_t>(n));
        return o.size();
    });
    b.run("uppercase", input::nfc, [cm](const std::string& s) {
        std::string o(s.size() * 3 + 16, 0);
        UErrorCode err = U_ZERO_ERROR;
        int32_t n = ucasemap_utf8ToUpper(cm, o.data(), static_cast<int32_t>(o.size()), s.data(), static_cast<int32_t>(s.size()), &err);
        o.resize(static_cast<std::size_t>(n));
        return o.size();
    });
    b.run("grapheme count", input::nfc, [&gb](const std::string& s) { return count_breaks(s, gb.get()); });
    // Note: ICU word breaking uses dictionaries for Thai, Chinese and Japanese,
    // so for those texts it does much more work than plain UAX #29.
    b.run("word boundaries", input::nfc, [&wb](const std::string& s) { return count_breaks(s, wb.get()); });
    b.run("sentence boundaries", input::nfc, [&sb](const std::string& s) { return count_breaks(s, sb.get()); });
    // Note: ICU line breaking uses dictionaries for Thai, so for that text it does more work than plain UAX #14.
    b.run("line breaks", input::nfc, [&lb](const std::string& s) { return count_breaks(s, lb.get()); });

    ucasemap_close(cm);
}

/* Benchmark harness for uni-algo and other Unicode libraries.
 * License: Public Domain or MIT - choose whatever you want.
 * See LICENSE.md */

// Minimal program for the binary size comparison:
// read a file, normalize it to NFC, count grapheme clusters, print the counts.

#include "harness.h"
#include <unicode/brkiter.h>
#include <unicode/bytestream.h>
#include <unicode/normalizer2.h>
#include <unicode/utext.h>
#include <memory>

int main(int argc, char** argv)
{
    if (argc < 2) return 1;
    const std::string in = bench::load_file(argv[1]);
    UErrorCode e = U_ZERO_ERROR;
    std::string nfc;
    icu::StringByteSink<std::string> sink(&nfc);
    icu::Normalizer2::getNFCInstance(e)->normalizeUTF8(0, icu::StringPiece(in.data(), static_cast<int32_t>(in.size())), sink, nullptr, e);
    std::unique_ptr<icu::BreakIterator> bi(icu::BreakIterator::createCharacterInstance(icu::Locale::getRoot(), e));
    UText* t = utext_openUTF8(nullptr, nfc.data(), static_cast<int64_t>(nfc.size()), &e);
    bi->setText(t, e);
    std::size_t n = 0;
    bi->first();
    while (bi->next() != icu::BreakIterator::DONE) ++n;
    utext_close(t);
    if (U_FAILURE(e)) return 1;
    std::printf("%zu %zu\n", nfc.size(), n);
}

/* Benchmark harness for uni-algo and other Unicode libraries.
 * License: Public Domain or MIT - choose whatever you want.
 * See LICENSE.md */

// Minimal program for the binary size comparison:
// read a file, normalize it to NFC, count grapheme clusters, print the counts.

#include "harness.h"
#include "unicodelib.h"
#include "unicodelib_encodings.h"

int main(int argc, char** argv)
{
    if (argc < 2) return 1;
    const std::string in = bench::load_file(argv[1]);
    std::u32string u;
    unicode::utf8::decode(in.data(), in.size(), u);
    const std::u32string nfc = unicode::to_nfc(u.data(), u.size());
    std::string out;
    unicode::utf8::encode(nfc.data(), nfc.size(), out);
    std::printf("%zu %zu\n", out.size(), unicode::grapheme_count(nfc.data(), nfc.size()));
}

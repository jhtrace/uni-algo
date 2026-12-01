/* Benchmark harness for uni-algo and other Unicode libraries.
 * License: Public Domain or MIT - choose whatever you want.
 * See LICENSE.md */

// Minimal program for the binary size comparison:
// read a file, normalize it to NFC, count grapheme clusters, print the counts.

#include "harness.h"
#include <libunicode/convert.h>
#include <libunicode/grapheme_segmenter.h>
#include <libunicode/normalization.h>

int main(int argc, char** argv)
{
    if (argc < 2) return 1;
    const std::string nfc = unicode::to_nfc(std::string_view(bench::load_file(argv[1])));
    const std::u32string u = unicode::convert_to<char32_t>(std::string_view(nfc));
    std::size_t n = 0;
    for (unicode::grapheme_segmenter g(u); !(*g).empty(); ++g) ++n;
    std::printf("%zu %zu\n", nfc.size(), n);
}

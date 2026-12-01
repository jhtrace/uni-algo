/* Benchmark harness for uni-algo and other Unicode libraries.
 * License: Public Domain or MIT - choose whatever you want.
 * See LICENSE.md */

// Minimal program for the binary size comparison:
// read a file, normalize it to NFC, count grapheme clusters, print the counts.

#include "harness.h"
#include "uni_algo/norm.h"
#include "uni_algo/ranges_grapheme.h"

int main(int argc, char** argv)
{
    if (argc < 2) return 1;
    const std::string nfc = una::norm::to_nfc_utf8(bench::load_file(argv[1]));
    std::size_t n = 0;
    for (auto g : una::views::grapheme::utf8(nfc)) { (void)g; ++n; }
    std::printf("%zu %zu\n", nfc.size(), n);
}

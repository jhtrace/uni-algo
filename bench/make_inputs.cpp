/* Benchmark harness for uni-algo and other Unicode libraries.
 * License: Public Domain or MIT - choose whatever you want.
 * See LICENSE.md */

// Writes X.nfc and X.nfd next to every input file X. The benchmarks read these
// instead of X, so "already NFC" input really is in NFC.

#include "harness.h"

#include "uni_algo/norm.h"

int main(int argc, char** argv)
{
    for (int i = 1; i < argc; ++i)
    {
        const std::string text = bench::load_file(argv[i]);
        const std::string nfc = una::norm::to_nfc_utf8(text);
        std::ofstream(std::string(argv[i]) + ".nfc", std::ios::binary) << nfc;
        std::ofstream(std::string(argv[i]) + ".nfd", std::ios::binary) << una::norm::to_nfd_utf8(text);
        std::printf("%s: %zu bytes%s\n", argv[i], text.size(),
                    nfc == text ? "" : " (not in NFC, normalized first)");
    }
}

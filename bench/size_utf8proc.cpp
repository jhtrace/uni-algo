/* Benchmark harness for uni-algo and other Unicode libraries.
 * License: Public Domain or MIT - choose whatever you want.
 * See LICENSE.md */

// Minimal program for the binary size comparison:
// read a file, normalize it to NFC, count grapheme clusters, print the counts.

#include "harness.h"
#include "utf8proc.h"

int main(int argc, char** argv)
{
    if (argc < 2) return 1;
    const std::string in = bench::load_file(argv[1]);
    utf8proc_uint8_t* out = nullptr;
    const auto len = utf8proc_map(reinterpret_cast<const utf8proc_uint8_t*>(in.data()),
        static_cast<utf8proc_ssize_t>(in.size()), &out, static_cast<utf8proc_option_t>(UTF8PROC_STABLE | UTF8PROC_COMPOSE));
    if (len < 0) return 1;
    utf8proc_ssize_t i = 0;
    utf8proc_int32_t c, prev = -1, state = 0;
    std::size_t n = 0;
    while (i < len)
    {
        const auto r = utf8proc_iterate(out + i, len - i, &c);
        if (r < 0) break;
        i += r;
        if (prev < 0 || utf8proc_grapheme_break_stateful(prev, c, &state)) ++n;
        prev = c;
    }
    std::printf("%zu %zu\n", static_cast<std::size_t>(len), n);
    std::free(out);
}

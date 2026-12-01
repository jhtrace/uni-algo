/* Benchmark harness for uni-algo and other Unicode libraries.
 * License: Public Domain or MIT - choose whatever you want.
 * See LICENSE.md */

#include "harness.h"

#include "simdutf.h"

int main(int argc, char** argv)
{
    bench::runner b("simdutf", argc, argv);
    using bench::input;

    b.run("validate", input::nfc, [](const std::string& s) {
        return static_cast<std::size_t>(simdutf::validate_utf8(s.data(), s.size()));
    });
    b.run("utf8to16", input::nfc, [](const std::string& s) {
        std::u16string o(simdutf::utf16_length_from_utf8(s.data(), s.size()), 0);
        return simdutf::convert_utf8_to_utf16le(s.data(), s.size(), o.data());
    });
    b.run("utf8to32", input::nfc, [](const std::string& s) {
        std::u32string o(simdutf::utf32_length_from_utf8(s.data(), s.size()), 0);
        return simdutf::convert_utf8_to_utf32(s.data(), s.size(), o.data());
    });
}

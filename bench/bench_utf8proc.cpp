/* Benchmark harness for uni-algo and other Unicode libraries.
 * License: Public Domain or MIT - choose whatever you want.
 * See LICENSE.md */

#include "harness.h"

#include "utf8proc.h"

static std::size_t map(const std::string& s, int options)
{
    utf8proc_uint8_t* out = nullptr;
    const utf8proc_ssize_t n = utf8proc_map(reinterpret_cast<const utf8proc_uint8_t*>(s.data()),
        static_cast<utf8proc_ssize_t>(s.size()), &out, static_cast<utf8proc_option_t>(options));
    std::free(out);
    return n < 0 ? 0 : static_cast<std::size_t>(n);
}

int main(int argc, char** argv)
{
    bench::runner b("utf8proc", argc, argv);
    using bench::input;

    b.run("validate", input::nfc, [](const std::string& s) {
        const auto* p = reinterpret_cast<const utf8proc_uint8_t*>(s.data());
        const auto l = static_cast<utf8proc_ssize_t>(s.size());
        utf8proc_ssize_t i = 0;
        utf8proc_int32_t c;
        while (i < l) { const auto r = utf8proc_iterate(p + i, l - i, &c); if (r < 0) return std::size_t{0}; i += r; }
        return std::size_t{1};
    });
    b.run("utf8to32", input::nfc, [](const std::string& s) {
        std::u32string o;
        o.reserve(s.size());
        const auto* p = reinterpret_cast<const utf8proc_uint8_t*>(s.data());
        const auto l = static_cast<utf8proc_ssize_t>(s.size());
        utf8proc_ssize_t i = 0;
        utf8proc_int32_t c;
        while (i < l) { const auto r = utf8proc_iterate(p + i, l - i, &c); if (r < 0) break; o.push_back(static_cast<char32_t>(c)); i += r; }
        return o.size();
    });
    b.run("nfc (from nfd)", input::nfd, [](const std::string& s) { return map(s, UTF8PROC_STABLE | UTF8PROC_COMPOSE); });
    b.run("nfc (already nfc)", input::nfc, [](const std::string& s) { return map(s, UTF8PROC_STABLE | UTF8PROC_COMPOSE); });
    b.run("nfd", input::nfc, [](const std::string& s) { return map(s, UTF8PROC_STABLE | UTF8PROC_DECOMPOSE); });
    b.run("casefold", input::nfc, [](const std::string& s) { return map(s, UTF8PROC_CASEFOLD); });
    // utf8proc has no full (SpecialCasing) uppercase for strings; this is per code point simple mapping
    b.run("uppercase (simple)", input::nfc, [](const std::string& s) {
        std::string o;
        o.reserve(s.size());
        const auto* p = reinterpret_cast<const utf8proc_uint8_t*>(s.data());
        const auto l = static_cast<utf8proc_ssize_t>(s.size());
        utf8proc_ssize_t i = 0;
        utf8proc_int32_t c;
        utf8proc_uint8_t buf[4];
        while (i < l)
        {
            const auto r = utf8proc_iterate(p + i, l - i, &c);
            if (r < 0) break;
            i += r;
            const auto k = utf8proc_encode_char(utf8proc_toupper(c), buf);
            o.append(reinterpret_cast<const char*>(buf), static_cast<std::size_t>(k));
        }
        return o.size();
    });
    b.run("grapheme count", input::nfc, [](const std::string& s) {
        const auto* p = reinterpret_cast<const utf8proc_uint8_t*>(s.data());
        const auto l = static_cast<utf8proc_ssize_t>(s.size());
        utf8proc_ssize_t i = 0;
        utf8proc_int32_t c, prev = -1, state = 0;
        std::size_t n = 0;
        while (i < l)
        {
            const auto r = utf8proc_iterate(p + i, l - i, &c);
            if (r < 0) break;
            i += r;
            if (prev < 0 || utf8proc_grapheme_break_stateful(prev, c, &state)) ++n;
            prev = c;
        }
        return n;
    });
    // utf8proc measures code points only, it does not handle grapheme clusters (emoji sequences)
    b.run("display width", input::nfc, [](const std::string& s) {
        const auto* p = reinterpret_cast<const utf8proc_uint8_t*>(s.data());
        const auto l = static_cast<utf8proc_ssize_t>(s.size());
        utf8proc_ssize_t i = 0;
        utf8proc_int32_t c;
        std::size_t w = 0;
        while (i < l)
        {
            const auto r = utf8proc_iterate(p + i, l - i, &c);
            if (r < 0) break;
            i += r;
            w += static_cast<std::size_t>(utf8proc_charwidth(c));
        }
        return w;
    });
}

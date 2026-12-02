/* Test for Unicode Algorithms Implementation.
 * License: Public Domain or MIT - choose whatever you want.
 * See LICENSE.md */

// Tests for the vectorized UTF-8 validation (include/uni_algo/internal/simd_utf8.h).
// una::is_valid_utf8 uses it for strings of 32 bytes and longer when the CPU supports it,
// so every result here is compared with the portable code called directly.
// The strings are long enough to go through the 64-byte blocks, the ASCII blocks
// and the zero-padded tail, and every ill-formed sequence is put at every position
// around the block boundaries.

#include <cstring>
#include <iterator>

#ifndef TEST_MODE_CONSTEXPR

inline bool test_simd_utf8_reference(std::string_view s, std::size_t& pos)
{
    una::error error;
    const bool valid = una::detail::t_valid<std::string_view, una::detail::impl_is_valid_utf8>(s, error);
    pos = error ? error.pos() : una::detail::impl_npos;
    return valid;
}

// Checks una::is_valid_utf8 (both overloads and char8_t-like types) against the portable code
inline bool test_simd_utf8_check(std::string_view s)
{
    std::size_t ref_pos = 0;
    const bool ref = test_simd_utf8_reference(s, ref_pos);

    una::error error;
    if (una::is_valid_utf8(s) != ref)
        return false;
    if (una::is_valid_utf8(s, error) != ref || static_cast<bool>(error) == ref)
        return false;
    if (!ref && error.pos() != ref_pos)
        return false;

#ifdef __cpp_char8_t
    // Another 1-byte character type (std::char_traits<unsigned char> is deprecated in libc++)
    std::u8string u(s.size(), u8'\0');
    for (std::size_t i = 0; i < s.size(); ++i)
        u[i] = static_cast<char8_t>(s[i]);
    if (una::is_valid_utf8(std::u8string_view{u}) != ref)
        return false;
#endif

    return true;
}

bool test_simd_utf8_sequences()
{
    // Well-formed sequences, every boundary value of Table 3-7 in The Unicode Standard
    const char* const good[] = {
        "\x00", "\x7F", "\xC2\x80", "\xDF\xBF", "\xE0\xA0\x80", "\xE0\xBF\xBF", "\xE1\x80\x80", "\xEC\xBF\xBF",
        "\xED\x80\x80", "\xED\x9F\xBF", "\xEE\x80\x80", "\xEF\xBF\xBF", "\xF0\x90\x80\x80", "\xF0\xBF\xBF\xBF",
        "\xF1\x80\x80\x80", "\xF3\xBF\xBF\xBF", "\xF4\x80\x80\x80", "\xF4\x8F\xBF\xBF"};
    // Ill-formed sequences: one of each error kind
    const char* const bad[] = {
        "\x80", "\xBF", "\xC0\x80", "\xC1\xBF", "\xC2", "\xC2\x41", "\xC2\xC2\x80", "\xE0\x80\x80", "\xE0\x9F\xBF",
        "\xE0\xA0", "\xE1\x80", "\xE1\x41\x80", "\xED\xA0\x80", "\xED\xBF\xBF", "\xEF\xBF", "\xF0\x80\x80\x80",
        "\xF0\x8F\xBF\xBF", "\xF0\x90\x80", "\xF4\x90\x80\x80", "\xF4\xBF\xBF\xBF", "\xF5\x80\x80\x80", "\xF8",
        "\xFE", "\xFF", "\xC2\x80\x80", "\xE1\x80\x80\x80", "\xF1\x80\x80\x80\x80", "\xF1\x80\x80\x41"};

    // Fillers: ASCII and 2-, 3- and 4-byte characters, so blocks are ASCII-only or not
    const char* const fillers[] = {"a", "\xD0\x96", "\xE4\xB8\xAD", "\xF0\x9F\x98\x80"};

    for (const char* filler : fillers)
    {
        for (std::size_t length : {32u, 33u, 63u, 64u, 65u, 96u, 127u, 128u, 129u, 200u})
        {
            for (std::size_t at = 0; at <= length; ++at)
            {
                for (const char* const* list : {good, bad})
                {
                    const std::size_t count = (list == good) ? std::size(good) : std::size(bad);
                    for (std::size_t i = 0; i < count; ++i)
                    {
                        // The empty "\x00" literal has length 0, so use 1 for it
                        const std::string_view seq{list[i], (list[i][0] == 0) ? 1 : std::strlen(list[i])};

                        // Fill up to `at` with whole filler characters, then the sequence, then fill up to `length`
                        std::string s;
                        while (s.size() + std::strlen(filler) <= at)
                            s += filler;
                        s.append(at - s.size(), 'b');
                        s += seq;
                        while (s.size() + std::strlen(filler) <= length)
                            s += filler;
                        s.append(length > s.size() ? length - s.size() : 0, 'c');

                        TESTX(test_simd_utf8_check(s));

                        // And the sequence at the very end of the text
                        TESTX(test_simd_utf8_check(s.substr(0, at) + std::string{seq}));
                    }
                }
            }
        }
    }

    return true;
}

bool test_simd_utf8_all_pairs()
{
    // Every pair and every triple with interesting third bytes, at every position of a 64-byte block
    // and across the boundary between two blocks
    const unsigned char thirds[] = {0x00, 0x41, 0x7F, 0x80, 0x8F, 0x90, 0x9F, 0xA0, 0xBF, 0xC0, 0xC2, 0xE0, 0xED, 0xF0, 0xF4, 0xFF};

    std::string s(96, 'a');
    for (std::size_t at : {0u, 15u, 30u, 31u, 32u, 62u, 63u, 64u, 93u})
    {
        for (unsigned a = 0x80; a < 0x100; ++a)
        {
            for (unsigned b = 0; b < 0x100; ++b)
            {
                for (unsigned char c : thirds)
                {
                    std::string t = s;
                    t[at] = static_cast<char>(a);
                    if (at + 1 < t.size()) t[at + 1] = static_cast<char>(b);
                    if (at + 2 < t.size()) t[at + 2] = static_cast<char>(c);
                    TESTX(test_simd_utf8_check(t));
                    TESTX(test_simd_utf8_check(std::string_view{t}.substr(0, at + 2)));
                }
            }
        }
    }

    return true;
}

bool test_simd_utf8_random()
{
    const std::uint64_t seed = test_random_env("UNI_ALGO_TEST_RANDOM_SEED", 20261201);
    const std::uint64_t count = test_random_env("UNI_ALGO_TEST_RANDOM_COUNT", 3000) * 30;

    std::mt19937_64 gen{seed};
    const char* const pieces[] = {"a", " ", "\xC3\xA9", "\xD0\x96", "\xE4\xB8\xAD", "\xED\x9F\xBF", "\xEF\xBF\xBF",
                                  "\xE0\xA0\x80", "\xF0\x9F\x98\x80", "\xF4\x8F\xBF\xBF"};

    for (std::uint64_t i = 0; i < count; ++i)
    {
        std::string s;
        const std::size_t n = static_cast<std::size_t>(gen() % 150);
        const std::size_t kinds = 1 + static_cast<std::size_t>(gen() % std::size(pieces)); // Sometimes mostly ASCII
        for (std::size_t k = 0; k < n; ++k)
            s += pieces[gen() % kinds];

        if (i % 2 == 0 && !s.empty())
        {
            // Break the text in 1 to 3 places
            for (std::uint64_t m = 1 + gen() % 3; m > 0 && !s.empty(); --m)
            {
                const std::size_t p = static_cast<std::size_t>(gen() % s.size());
                switch (gen() % 4)
                {
                case 0: s[p] = static_cast<char>(gen() & 0xFF); break;
                case 1: s.erase(p, 1); break;
                case 2: s.insert(p, 1, static_cast<char>(0x80 | (gen() & 0x3F))); break;
                default: s.insert(p, 1, static_cast<char>(0xC0 | (gen() & 0x3F))); break;
                }
            }
        }

        TESTX(test_simd_utf8_check(s));
    }

    return true;
}

#endif // TEST_MODE_CONSTEXPR

test_constexpr bool test_simd_utf8_long()
{
    // Long strings in constexpr mode use the portable code, at run time the vectorized code
    una::error error;

    TESTX(una::is_valid_utf8("0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef0123"));
    TESTX(una::is_valid_utf8("\xD0\x90\xD0\x91\xD0\x92\xD0\x90\xD0\x91\xD0\x92\xD0\x90\xD0\x91\xD0\x92\xD0\x90\xD0\x91\xD0\x92"
                             "\xE4\xB8\xAD\xE4\xB8\xAD\xE4\xB8\xAD\xF0\x9F\x98\x80\xF0\x9F\x98\x80", error) && !error);
    TESTX(!una::is_valid_utf8("0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcde\xE4\xB8"));
    TESTX(!una::is_valid_utf8("0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcde\xE4\xB8", error) &&
          error && error.pos() == 63);
    TESTX(!una::is_valid_utf8("0123456789abcdef0123456789abcdef\xED\xA0\x80" "0123456789abcdef", error) &&
          error && error.pos() == 32);

    return true;
}

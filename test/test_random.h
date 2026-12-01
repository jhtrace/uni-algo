/* Test for Unicode Algorithms Implementation.
 * License: Public Domain or MIT - choose whatever you want.
 * See LICENSE.md */

// Random strings built from code points that the algorithms treat in special ways,
// mixed with ill-formed code units, checked with the invariants in fuzz/invariants.h.
// The seed is fixed so a failure can be reproduced; set UNI_ALGO_TEST_RANDOM_SEED
// and UNI_ALGO_TEST_RANDOM_COUNT in the environment to run other or more strings.

#include "fuzz/invariants.h"

#include <cstdint>

class test_random_text
{
public:
    explicit test_random_text(std::uint64_t seed) : gen{seed} {}

    char32_t code_point()
    {
        // Code points grouped by what they test
        static const std::vector<std::vector<char32_t>> pools = {
            // ASCII letters, digits, punctuation and spaces
            {U'a', U'b', U'Z', U'0', U'9', U' ', U'.', U',', U'?', U'!', U'\'', U'"', U'(', U')', U'-', U':', U';', U'$', U'%', U'/'},
            // Line and paragraph separators
            {U'\r', U'\n', 0x0B, 0x0C, 0x85, 0x2028, 0x2029, U'\t'},
            // Latin with combining marks and characters with case special cases
            {0x00C0, 0x00E9, 0x0300, 0x0301, 0x0323, 0x0345, 0x00DF, 0x0130, 0x0131, 0x03A3, 0x03C2, 0x1E9E, 0xFB00, 0x01C5, 0x0149, 0x1F80, 0x0390},
            // Hangul jamo and syllables
            {0x1100, 0x1161, 0x11A8, 0xAC00, 0xAC01, 0xD7A3, 0x3131},
            // Devanagari and Bengali with virama (GB9c), Thai, Khmer
            {0x0915, 0x094D, 0x0937, 0x093F, 0x0995, 0x09CD, 0x0E01, 0x0E31, 0x0E40, 0x1780, 0x17D2},
            // Emoji with ZWJ, modifiers, variation selectors and regional indicators
            {0x1F600, 0x1F468, 0x200D, 0x1F469, 0x1F3FB, 0xFE0F, 0xFE0E, 0x2764, 0x1F1E6, 0x1F1E8, 0x1F1FA, 0x00A9, 0x1FAF8},
            // CJK, kana, full width forms, ideographic punctuation
            {0x4E00, 0x3042, 0x30A2, 0x30FC, 0xFF21, 0xFF01, 0x3001, 0x3002, 0x300C, 0x300D, 0x20000},
            // Hebrew, Arabic, quotes, dashes, number separators
            {0x05D0, 0x05F3, 0x0627, 0x064B, 0x201C, 0x201D, 0x2018, 0x2019, 0x00AB, 0x00BB, 0x2014, 0x2010, 0x00A0, 0x202F, 0x2060, 0x00B7, 0x25CC},
            // Long chains of non-starters and composition with supplementary characters
            {0x16D40, 0x16D41, 0x16D42, 0x16D67, 0x16D68, 0x16121, 0x16122, 0x1611E, 0x0F73, 0x0F75, 0x0F81, 0x11131, 0x11127, 0x1D15E, 0x1D165},
            // Unassigned, noncharacters, private use, specials
            {0x0378, 0xFFFE, 0xFFFF, 0xE000, 0x10FFFF, 0xFFFD, 0xFEFF, 0x1F02C, 0xE0001, 0xE0020}};

        const std::size_t kind = next(16);
        if (kind < 2)
            return random_scalar();
        if (kind < 6)
            return pools[0][next(pools[0].size())];
        const auto& pool = pools[1 + next(pools.size() - 1)];
        return pool[next(pool.size())];
    }

    char32_t random_scalar()
    {
        for (;;)
        {
            const char32_t c = static_cast<char32_t>(next(0x110000));
            if (c < 0xD800 || c > 0xDFFF)
                return c;
        }
    }

    // UTF-8 with some ill-formed sequences
    std::string utf8(std::size_t max_len)
    {
        static const std::vector<std::string> bad = {
            "\x80", "\xBF", "\xC0\xAF", "\xC2", "\xE0\x80\x80", "\xE1\x80", "\xED\xA0\x80", "\xED\xBF\xBF",
            "\xF0\x90\x80", "\xF4\x90\x80\x80", "\xF5", "\xFF", "\xFE", "\xF0\x9F\x98", "\xE2\x82"};

        std::string s;
        const std::size_t len = next(max_len + 1);
        const bool ill_formed = next(4) == 0;
        while (s.size() < len)
        {
            if (ill_formed && next(6) == 0)
                s += bad[next(bad.size())];
            else
                s += una::utf32to8(std::u32string(1, code_point()));
        }
        return s;
    }

    // UTF-16 with some lone surrogates
    std::u16string utf16(std::size_t max_len)
    {
        std::u16string s;
        const std::size_t len = next(max_len + 1);
        const bool ill_formed = next(4) == 0;
        while (s.size() < len)
        {
            if (ill_formed && next(6) == 0)
                s += static_cast<char16_t>(0xD800 + next(0x800));
            else
                s += una::utf32to16u(std::u32string(1, code_point()));
        }
        return s;
    }

private:
    std::mt19937_64 gen;

    std::size_t next(std::size_t n)
    {
        return static_cast<std::size_t>(gen() % n);
    }
};

inline std::uint64_t test_random_env(const char* name, std::uint64_t def)
{
#ifdef _MSC_VER
#pragma warning(push)
#pragma warning(disable: 4996) // getenv is fine here
#endif
    const char* v = std::getenv(name); // NOLINT(concurrency-mt-unsafe)
#ifdef _MSC_VER
#pragma warning(pop)
#endif
    return v ? std::strtoull(v, nullptr, 10) : def;
}

bool test_random()
{
    const std::uint64_t seed = test_random_env("UNI_ALGO_TEST_RANDOM_SEED", 20261201);
    const std::uint64_t count = test_random_env("UNI_ALGO_TEST_RANDOM_COUNT", 3000);

    test_random_text text{seed};
    for (std::uint64_t i = 0; i < count; ++i)
    {
        invariants::check_all_utf8(text.utf8(i % 4 == 0 ? 200 : 24));
        invariants::check_all_utf16(text.utf16(i % 4 == 0 ? 120 : 16));
    }

    return true;
}

/* Test for Unicode Algorithms Implementation.
 * License: Public Domain or MIT - choose whatever you want.
 * See LICENSE.md */

// Tests for the vectorized grapheme cluster boundaries (include/uni_algo/internal/simd_grapheme.h).
// The forward UTF-8 grapheme view uses them for contiguous ranges when the CPU supports it.
// Every result is compared with the portable rules called directly, one code point at a time,
// for every level of the vectorized code that this CPU supports (and with the portable code only).
// The texts are long enough for many 64-byte windows and every input is also tried
// shifted by 0..63 bytes, so every code point is at every position of a window.

#ifndef TEST_MODE_CONSTEXPR

#include "../gen/simd_grapheme/class.h"

// Boundaries by the portable rules, in the same way as the iterator worked before the vectorized code
inline std::vector<std::size_t> test_simd_grapheme_reference(std::string_view s)
{
    std::vector<std::size_t> result;
    una::detail::impl_segment_grapheme_state state{};
    una::detail::impl_segment_grapheme_state_reset(&state);

    auto it = s.begin();
    while (it != s.end())
    {
        const auto pos = it;
        una::detail::type_codept c = 0;
        it = una::detail::inline_iter_utf8(it, s.end(), &c, una::detail::impl_iter_replacement);
        if (una::detail::inline_segment_grapheme(&state, c))
            result.push_back(static_cast<std::size_t>(pos - s.begin()));
    }
    return result;
}

// Boundaries by the view (the start of every grapheme except the first one)
template<class Range>
std::vector<std::size_t> test_simd_grapheme_view(const Range& r)
{
    std::vector<std::size_t> result;
    auto view = una::ranges::grapheme::utf8_view{r};
    for (auto it = view.begin(); it != view.end(); ++it)
    {
        if (it.begin() != std::begin(r))
            result.push_back(static_cast<std::size_t>(it.begin() - std::begin(r)));
    }
    return result;
}

// The levels of the vectorized code to test on this CPU
inline std::vector<int> test_simd_grapheme_levels()
{
    std::vector<int> levels = {0};
#ifdef UNI_ALGO_INTERNAL_SIMD_GRAPHEME
    una::detail::simd::grapheme_test_level = -1;
    for (int level = 1; level <= una::detail::simd::grapheme_simd_level(); ++level)
        levels.push_back(level);
#endif
    return levels;
}

inline void test_simd_grapheme_set_level([[maybe_unused]] int level)
{
#ifdef UNI_ALGO_INTERNAL_SIMD_GRAPHEME
    una::detail::simd::grapheme_test_level = level;
#endif
}

inline bool test_simd_grapheme_check(std::string_view s)
{
    const std::vector<std::size_t> expected = test_simd_grapheme_reference(s);

    for (const int level : test_simd_grapheme_levels())
    {
        test_simd_grapheme_set_level(level);

        // std::string_view, std::string and std::vector<char> are contiguous
        if (test_simd_grapheme_view(s) != expected)
        {
            std::cout << "Grapheme boundaries differ, level " << level << ", size " << s.size() << '\n';
            test_simd_grapheme_set_level(-1);
            TESTX(false);
        }
        const std::string str{s};
        TESTX(test_simd_grapheme_view(str) == expected);
        const std::vector<char> vec{s.begin(), s.end()};
        TESTX(test_simd_grapheme_view(vec) == expected);
    }
    test_simd_grapheme_set_level(-1);

    return true;
}

// Every code point gets the class made from the grapheme data of the library
bool test_simd_grapheme_table()
{
#ifdef UNI_ALGO_INTERNAL_SIMD_GRAPHEME
    for (char32_t c = 0; c <= 0x10FFFF; ++c)
    {
        if (c >= 0xD800 && c <= 0xDFFF)
            continue;
        if (una::detail::simd::grapheme_class(c) != gen_simd_grapheme_class(c))
        {
            std::cout << "simd_grapheme_data.h is out of date (U+" << std::hex << static_cast<std::uint32_t>(c) << std::dec
                      << "), run gen/simd_grapheme/main.cpp" << '\n';
            TESTX(false);
        }
    }
#endif
    return true;
}

inline void test_simd_grapheme_append(std::string& s, char32_t c)
{
    s += una::utf32to8(std::u32string_view{&c, 1});
}

// Code points from every class and the interesting places of the rules
inline const std::vector<char32_t>& test_simd_grapheme_pool()
{
    static const std::vector<char32_t> pool = {
        'a', 'Z', ' ', '.', '\n', '\r', '\t', 0x7F, 0x85, 0xAD, 0x2028, 0xFEFF,  // ASCII, controls
        0x0301, 0x0308, 0x200C, 0xFE0F, 0x1F3FB, 0xE0020, 0x0E33, 0x0903, 0x093F, // Extend, SpacingMark
        0x200D,                                                                    // ZWJ
        0x0600, 0x110BD, 0x0D4E,                                                   // Prepend
        0x1F1E6, 0x1F1EF,                                                          // Regional_Indicator
        0x00A9, 0x2764, 0x1F600, 0x1F468, 0x1F9D1,                                 // Extended_Pictographic
        0x0915, 0x0924, 0x0995, 0x0A95,                                            // InCB=Consonant
        0x094D, 0x09CD, 0x0ACD,                                                    // InCB=Linker
        0x093C, 0x0951,                                                            // InCB=Extend
        0x1100, 0xA960, 0x1161, 0xD7B0, 0x11A8, 0xD7CB, 0xAC00, 0xAC01, 0xD7A3,  // Hangul
        0x00E9, 0x0416, 0x05D0, 0x0627, 0x064B, 0x0E01, 0x3042, 0x30A2, 0x4E2D,  // letters
        0xFFFD, 0x10FFFF, 0x1F00};
    return pool;
}

bool test_simd_grapheme_random()
{
    const std::uint64_t seed = test_random_env("UNI_ALGO_TEST_RANDOM_SEED", 20261202);
    const std::uint64_t count = test_random_env("UNI_ALGO_TEST_RANDOM_COUNT", 3000) * 4;

    std::mt19937_64 gen{seed};
    const std::vector<char32_t>& pool = test_simd_grapheme_pool();

    for (std::uint64_t i = 0; i < count; ++i)
    {
        std::string s;
        const std::size_t n = static_cast<std::size_t>(gen() % 400);
        const std::uint64_t mix = gen() % 4; // Sometimes mostly ASCII, sometimes mostly one class
        const char32_t fixed = pool[static_cast<std::size_t>(gen() % pool.size())];
        for (std::size_t k = 0; k < n; ++k)
        {
            const std::uint64_t r = gen() % 10;
            char32_t c = 0;
            if (r < mix * 2)
                c = static_cast<char32_t>(0x20 + gen() % 0x5F);
            else if (r == 9)
                c = static_cast<char32_t>(gen() % 0x110000); // anything
            else if (r == 8)
                c = fixed;
            else
                c = pool[static_cast<std::size_t>(gen() % pool.size())];
            if (c >= 0xD800 && c <= 0xDFFF)
                c = 0xFFFD;
            test_simd_grapheme_append(s, c);
        }

        if (i % 3 == 0 && !s.empty())
        {
            // Ill-formed UTF-8 in 1 to 3 places: the portable iterator decides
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

        TESTX(test_simd_grapheme_check(s));
    }

    return true;
}

// Every ill-formed sequence and every code point of the pool at every position of a window
bool test_simd_grapheme_positions()
{
    const char* const bad[] = {
        "\x80", "\xBF", "\xC0\x80", "\xC1\xBF", "\xC2", "\xC2\x41", "\xE0\x80\x80", "\xE0\x9F\xBF", "\xE0\xA0",
        "\xED\xA0\x80", "\xED\xBF\xBF", "\xF0\x80\x80\x80", "\xF0\x8F\xBF\xBF", "\xF4\x90\x80\x80", "\xF5\x80\x80\x80",
        "\xF8", "\xFF", "\xF0\x9F\x98", "\xE4\xB8"};

    std::vector<std::string> pieces;
    for (const char* b : bad)
        pieces.emplace_back(b);
    for (const char32_t c : test_simd_grapheme_pool())
    {
        std::string s;
        test_simd_grapheme_append(s, c);
        pieces.push_back(s);
        pieces.push_back(s + s);
    }
    pieces.emplace_back("\r\n");

    // The piece between texts that use every window: ASCII, CJK and Devanagari with conjuncts
    const std::string fills[] = {
        std::string(100, 'x'),
        "\xE4\xB8\xAD\xE6\x96\x87\xE4\xB8\xAD\xE6\x96\x87\xE4\xB8\xAD\xE6\x96\x87\xE4\xB8\xAD\xE6\x96\x87"
        "\xE4\xB8\xAD\xE6\x96\x87\xE4\xB8\xAD\xE6\x96\x87\xE4\xB8\xAD\xE6\x96\x87\xE4\xB8\xAD\xE6\x96\x87",
        "\xE0\xA4\x95\xE0\xA5\x8D\xE0\xA4\xB7\xE0\xA4\xBF \xE0\xA4\xA4\xE0\xA5\x8D\xE0\xA4\xB0 "
        "\xE0\xA4\x95\xE0\xA5\x8D\xE0\xA4\xB7\xE0\xA4\xBF \xE0\xA4\xA4\xE0\xA5\x8D\xE0\xA4\xB0 "};

    for (const std::string& fill : fills)
    {
        for (const std::string& piece : pieces)
        {
            for (std::size_t shift = 0; shift < 64; ++shift)
            {
                const std::string s = std::string(shift, 'a') + fill + piece + fill + piece + piece + fill;
                TESTX(test_simd_grapheme_check(s));
            }
        }
    }

    return true;
}

// Moving forward, back and from a cursor in the same view
bool test_simd_grapheme_mixed()
{
    std::mt19937_64 gen{test_random_env("UNI_ALGO_TEST_RANDOM_SEED", 20261202)};
    const std::vector<char32_t>& pool = test_simd_grapheme_pool();

    std::string s;
    for (std::size_t k = 0; k < 5000; ++k)
        test_simd_grapheme_append(s, (k % 3 == 0) ? pool[static_cast<std::size_t>(gen() % pool.size())] :
                                                    static_cast<char32_t>(0x4E00 + gen() % 0x100));

    std::vector<std::size_t> starts(1, 0);
    for (const std::size_t b : test_simd_grapheme_reference(s))
        starts.push_back(b);

    for (const int level : test_simd_grapheme_levels())
    {
        test_simd_grapheme_set_level(level);

        auto view = una::ranges::grapheme::utf8_view{s};
        auto it = view.begin();
        std::size_t index = 0;
        for (int step = 0; step < 20000; ++step)
        {
            const bool back = index > 0 && gen() % 3 == 0;
            if (back)
            {
                --it;
                --index;
            }
            else if (index + 1 < starts.size())
            {
                ++it;
                ++index;
            }
            TESTX(static_cast<std::size_t>(it.begin() - s.begin()) == starts[index]);
        }

    }

    // A cursor goes back to a boundary with the reverse rules first, so near some sequences it can stop
    // at another place than the forward iteration: compare with the portable code instead of the boundaries
    std::vector<std::size_t> cursor_starts;
    std::vector<std::size_t> expected;
    for (int k = 0; k < 300; ++k)
        cursor_starts.push_back(static_cast<std::size_t>(gen() % s.size()));

    for (const int level : test_simd_grapheme_levels())
    {
        test_simd_grapheme_set_level(level);

        auto view = una::ranges::grapheme::utf8_view{s};
        std::vector<std::size_t> result;
        for (const std::size_t start : cursor_starts)
        {
            auto c = view.cursor(s.begin() + static_cast<std::ptrdiff_t>(start));
            for (int j = 0; j < 100 && c != view.end(); ++j, ++c)
                result.push_back(static_cast<std::size_t>(c.begin() - s.begin()));
        }
        if (level == 0)
            expected = result;
        TESTX(result == expected);
    }
    test_simd_grapheme_set_level(-1);

    return true;
}

// All test cases of GraphemeBreakTest.txt joined in one long text
bool test_simd_grapheme_test_file()
{
#ifndef TEST_MODE_WITHOUT_UNICODE_TEST_FILES
    std::ifstream input("GraphemeBreakTest.txt", std::ios::binary);
    TESTX(input.is_open());

    std::string all;
    std::string line;
    while (std::getline(input, line))
    {
        if (line.empty() || line[0] == '#' || line[0] == '@')
            continue;
        line = line.substr(0, line.find('#'));
        std::size_t pos = 0;
        while (pos < line.size())
        {
            const std::size_t hex = line.find_first_of("0123456789ABCDEF", pos);
            if (hex == std::string::npos)
                break;
            const std::size_t end = line.find_first_not_of("0123456789ABCDEF", hex);
            const auto c = static_cast<char32_t>(std::stoul(line.substr(hex, end - hex), nullptr, 16));
            if (c < 0xD800 || c > 0xDFFF)
                test_simd_grapheme_append(all, c);
            pos = end;
        }
    }

    TESTX(all.size() > 1000);
    TESTX(test_simd_grapheme_check(all));
#endif
    return true;
}

#endif // TEST_MODE_CONSTEXPR

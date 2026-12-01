/* Test for Unicode Algorithms Implementation.
 * License: Public Domain or MIT - choose whatever you want.
 * See LICENSE.md */

// Test functions that use fast ASCII optimization
// with strings that can be divided by 4 with no remainder (strings below that start with 0)
// and just in case with a remainder (strings below that start with 1 and end with a remainder)
// to make sure the optimization doesn't break something.

test_constexpr bool test_fast_ascii_utf8to16()
{
    TESTX(una::utf8to16u("0123") == u"0123");
    TESTX(una::utf8to16u("01230123") == u"01230123");
    TESTX(una::utf8to16u("012301230123") == u"012301230123");

    TESTX(una::utf8to16u("123") == u"123");
    TESTX(una::utf8to16u("12301") == u"12301");
    TESTX(una::utf8to16u("1230123012") == u"1230123012");

    return true;
}

test_constexpr bool test_fast_ascii_utf8to32()
{
    TESTX(una::utf8to32u("0123") == U"0123");
    TESTX(una::utf8to32u("01230123") == U"01230123");
    TESTX(una::utf8to32u("012301230123") == U"012301230123");

    TESTX(una::utf8to32u("123") == U"123");
    TESTX(una::utf8to32u("12301") == U"12301");
    TESTX(una::utf8to32u("1230123012") == U"1230123012");

    return true;
}

// The following functions test ASCII runs of different lengths (around 4 and 8 bytes)
// followed by different non-ASCII or ill-formed sequences at different positions.
// They are too big for constexpr tests so test_fast_ascii_short is used for them.

test_constexpr bool test_fast_ascii_short()
{
    TESTX(una::is_valid_utf8("0123456789abcdef\xC3\xA9" "0123456789abcdef"));
    TESTX(!una::is_valid_utf8("0123456789abc\xFF" "0123456789abcdef"));
    TESTX(una::utf8to32u("0123456789abc\xC3\xA9" "0123456789abcdef") == U"0123456789abc\x00E9" U"0123456789abcdef");
    TESTX(una::cases::to_lowercase_utf8("Hello World ABCDEFGHIJKLMNOPQRSTUVWXYZ \xC3\x89 @[`{") == "hello world abcdefghijklmnopqrstuvwxyz \xC3\xA9 @[`{");
    TESTX(una::cases::to_uppercase_utf8("Hello World abcdefghijklmnopqrstuvwxyz \xC3\xA9 @[`{") == "HELLO WORLD ABCDEFGHIJKLMNOPQRSTUVWXYZ \xC3\x89 @[`{");
    TESTX(una::cases::to_casefold_utf8("Hello World ABCDEFGHIJKLMNOPQRSTUVWXYZ \xC3\x9F @[`{") == "hello world abcdefghijklmnopqrstuvwxyz ss @[`{");
    TESTX(una::caseless::compare_utf8("Hello World \xC3\x89", "HELLO world \xC3\xA9") == 0);
    TESTX(una::caseless::compare_utf8("Hello World A", "HELLO world b") == -1);

    return true;
}

bool test_fast_ascii_valid_utf8()
{
    const char* const tails[] = {"\xC3\xA9", "\xE2\x82\xAC", "\xF0\x9F\x98\x80", "\xFF", "\xC3", "\xE0\x80\x80", "\xED\xA0\x80"};
    const bool tails_valid[]  = {true,       true,           true,               false,  false,  false,          false};

    for (std::size_t t = 0; t < 7; ++t)
    {
        for (std::size_t n = 0; n < 20; ++n)
        {
            for (std::size_t m = 0; m < 12; ++m)
            {
                const std::string str = std::string(n, 'a') + tails[t] + std::string(m, 'z');

                una::error error;
                TESTX(una::is_valid_utf8(str) == tails_valid[t]);
                TESTX(una::is_valid_utf8(str, error) == tails_valid[t]);
                TESTX(tails_valid[t] ? !error : (error && error.pos() == n));

                // UTF-8 to UTF-16 conversion doesn't use the same fast path so use it as a reference
                TESTX(una::utf8to32u(str) == una::utf16to32u(una::utf8to16u(str)));

                una::error error32;
                una::error error16;
                const std::u32string str32 = una::strict::utf8to32u(str, error32);
                const std::u16string str16 = una::strict::utf8to16u(str, error16);
                TESTX(str32 == una::utf16to32u(str16));
                TESTX((bool)error32 == (bool)error16);
                TESTX(!error32 || error32.pos() == error16.pos());
                TESTX(!error32 || error32.pos() == n);
            }
        }
    }

    return true;
}

bool test_fast_ascii_case()
{
    // Use code point functions that map one code point as a reference
    // Final sigma is not used here because it depends on context

    std::u32string ascii;
    for (char32_t c = 0; c <= 0x7F; ++c)
        ascii.push_back(c);

    const char32_t others[] = {0x00E9, 0x00DF, 0x0130, 0x0416, 0x1E9E, 0x212A, 0xFB00, 0x1F600, 0x10400};

    for (std::size_t o = 0; o < 9; ++o)
    {
        for (std::size_t pos = 0; pos <= ascii.size(); pos += 3)
        {
            std::u32string str = ascii;
            str.insert(pos, 1, others[o]);
            str += ascii.substr(0, pos % 13);

            std::u32string lower, upper, fold;
            for (const char32_t c : str)
            {
                lower += una::codepoint::to_lowercase_u32(c);
                upper += una::codepoint::to_uppercase_u32(c);
                fold += una::codepoint::to_casefold_u32(c);
            }

            const std::string str8 = una::utf32to8(str);
            const std::u16string str16 = una::utf32to16u(str);

            TESTX(una::cases::to_lowercase_utf8(str8) == una::utf32to8(lower));
            TESTX(una::cases::to_uppercase_utf8(str8) == una::utf32to8(upper));
            TESTX(una::cases::to_casefold_utf8(str8) == una::utf32to8(fold));
            TESTX(una::cases::to_lowercase_utf16(str16) == una::utf32to16u(lower));
            TESTX(una::cases::to_uppercase_utf16(str16) == una::utf32to16u(upper));
            TESTX(una::cases::to_casefold_utf16(str16) == una::utf32to16u(fold));

            TESTX(una::caseless::compare_utf8(str8, una::utf32to8(upper)) == 0);
            TESTX(una::caseless::compare_utf8(una::utf32to8(lower), str8) == 0);
            TESTX(una::caseless::compare_utf16(str16, una::utf32to16u(upper)) == 0);
            TESTX(una::caseless::compare_utf16(una::utf32to16u(lower), str16) == 0);

            // Change one ASCII code point and compare with the result for case folded strings
            for (std::size_t i = 0; i < str.size(); i += 7)
            {
                if (str[i] > 0x7F)
                    continue;

                std::u32string str2 = str;
                str2[i] = (str2[i] + 0x25) & 0x7F;
                std::u32string fold2;
                for (const char32_t c : str2)
                    fold2 += una::codepoint::to_casefold_u32(c);

                const int expected = una::casesens::compare_utf8(una::utf32to8(fold), una::utf32to8(fold2));
                TESTX(una::caseless::compare_utf8(str8, una::utf32to8(str2)) == expected);
                TESTX(una::caseless::compare_utf16(str16, una::utf32to16u(str2)) == expected);
            }
        }
    }

    return true;
}

bool test_fast_ascii_segment_grapheme()
{
    // ASCII code points use a fast route in grapheme cluster rules, test them next to
    // the code points that change the result: Prepend, Extend, ZWJ, SpacingMark, RI, ExtPict, Hangul, InCB
    // Expected results are from GraphemeBreakTest.txt rules (GB3, GB4, GB5, GB9, GB9a, GB9b)

    const char32_t others[] = {0x0600, 0x0301, 0x200D, 0x0903, 0x1F1E6, 0x1F600, 0x1100, 0xAC00, 0x0915, 0x094D};

    const char32_t ascii[] = {U'a', U' ', U'\r', U'\n', 0x00, 0x1F, 0x7F, U'~'};

    for (const char32_t o : others)
    {
        for (const char32_t a : ascii)
        {
            for (const char32_t b : ascii)
            {
                const std::u32string strs[] = {
                    {a, o}, {o, a}, {a, o, b}, {o, a, b}, {a, b, o}, {o, o, a, o, b, a},
                };
                for (const std::u32string& str : strs)
                {
                    const std::string str8 = una::utf32to8(str);
                    const std::u16string str16 = una::utf32to16u(str);

                    // Forward and backward must give the same boundaries for UTF-8 and UTF-16
                    std::u32string fwd8, fwd16, rev8, rev16;
                    for (auto g : una::views::grapheme::utf8(str8))
                        fwd8 += una::utf8to32u(g) + U'|';
                    for (auto g : una::views::grapheme::utf16(str16))
                        fwd16 += una::utf16to32u(g) + U'|';
                    for (auto g : una::views::reverse(una::views::grapheme::utf8(str8)))
                        rev8.insert(0, una::utf8to32u(g) + U'|');
                    for (auto g : una::views::reverse(una::views::grapheme::utf16(str16)))
                        rev16.insert(0, una::utf16to32u(g) + U'|');

                    TESTX(fwd8 == fwd16);
                    TESTX(fwd8 == rev8);
                    TESTX(fwd8 == rev16);
                }

                // Two code points: break or not
                const bool o_ascii_break = !(o == 0x0301 || o == 0x200D || o == 0x0903 || o == 0x094D) || a == U'\r' || a == U'\n' || a < 0x20 || a == 0x7F;
                const bool ascii_o_break = o != 0x0600 || a == U'\r' || a == U'\n' || a < 0x20 || a == 0x7F;
                std::size_t count = 0;
                for (auto g : una::views::grapheme::utf8(una::utf32to8(std::u32string{a, o}))) { (void)g; ++count; }
                TESTX(count == (o_ascii_break ? 2u : 1u));
                count = 0;
                for (auto g : una::views::grapheme::utf8(una::utf32to8(std::u32string{o, a}))) { (void)g; ++count; }
                TESTX(count == (ascii_o_break ? 2u : 1u));
            }
        }
    }

    // GB3, GB4, GB5
    TESTX(una::utf8to32u(*una::views::grapheme::utf8(std::string_view{"\r\nab"}).begin()) == U"\r\n");
    TESTX(una::utf8to32u(*una::views::grapheme::utf8(std::string_view{"\n\rab"}).begin()) == U"\n");
    TESTX(una::utf8to32u(*una::views::grapheme::utf8(std::string_view{"a\r\n"}).begin()) == U"a");

    return true;
}

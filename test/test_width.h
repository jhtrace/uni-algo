/* Test for Unicode Algorithms Implementation.
 * License: Public Domain or MIT - choose whatever you want.
 * See LICENSE.md */

#ifndef TEST_MODE_WITHOUT_UNICODE_TEST_FILES

// Parse a Unicode data file with lines like "0000..001F ; Value # Comment"
// and call func(first, last, value) for every line
template<class Func>
void test_width_parse_file(const char* file, Func func)
{
    std::ifstream input(file, std::ios::binary);
    TESTX(input.is_open());

    std::string line;
    while (std::getline(input, line))
    {
        const std::size_t hash = line.find('#');
        if (hash != std::string::npos)
            line.erase(hash);
        const std::size_t semicolon = line.find(';');
        if (semicolon == std::string::npos)
            continue;

        std::string value = line.substr(semicolon + 1);
        value.erase(0, value.find_first_not_of(" \t"));
        value.erase(value.find_last_not_of(" \t\r") + 1);

        const char32_t first = static_cast<char32_t>(std::strtoul(line.c_str(), nullptr, 16));
        char32_t last = first;
        const std::size_t dots = line.find("..");
        if (dots != std::string::npos && dots < semicolon)
            last = static_cast<char32_t>(std::strtoul(line.c_str() + dots + 2, nullptr, 16));

        func(first, last, value);
    }
}

bool test_width_unicode_files()
{
    // EastAsianWidth.txt
    // All code points that are not listed are N except the ranges that default to W, see the header of the file
    std::vector<una::codepoint::east_asian_width> eaw(0x110000, una::codepoint::east_asian_width::N);
    for (char32_t c = 0x3400; c <= 0x4DBF; ++c) eaw[c] = una::codepoint::east_asian_width::W;
    for (char32_t c = 0x4E00; c <= 0x9FFF; ++c) eaw[c] = una::codepoint::east_asian_width::W;
    for (char32_t c = 0xF900; c <= 0xFAFF; ++c) eaw[c] = una::codepoint::east_asian_width::W;
    for (char32_t c = 0x20000; c <= 0x2FFFD; ++c) eaw[c] = una::codepoint::east_asian_width::W;
    for (char32_t c = 0x30000; c <= 0x3FFFD; ++c) eaw[c] = una::codepoint::east_asian_width::W;

    std::size_t count_lines = 0;
    test_width_parse_file("EastAsianWidth.txt", [&](char32_t first, char32_t last, const std::string& value) {
        una::codepoint::east_asian_width v = una::codepoint::east_asian_width::N;
        if      (value == "N")  v = una::codepoint::east_asian_width::N;
        else if (value == "A")  v = una::codepoint::east_asian_width::A;
        else if (value == "H")  v = una::codepoint::east_asian_width::H;
        else if (value == "W")  v = una::codepoint::east_asian_width::W;
        else if (value == "F")  v = una::codepoint::east_asian_width::F;
        else if (value == "Na") v = una::codepoint::east_asian_width::Na;
        else TESTX(false);
        for (char32_t c = first; c <= last; ++c)
            eaw[c] = v;
        ++count_lines;
    });
    TESTX(count_lines > 1000);

    // Binary properties
    enum : std::size_t {Emoji, Emoji_Presentation, Emoji_Modifier, Emoji_Modifier_Base, Emoji_Component,
                        Extended_Pictographic, Default_Ignorable_Code_Point, Math, Ideographic, Dash,
                        Quotation_Mark, Hex_Digit, Prepended_Concatenation_Mark, Hangul_V_T, count_props};
    std::vector<std::array<bool, count_props>> props(0x110000, std::array<bool, count_props>{});

    auto parse = [&](const char* file, const char* name, std::size_t prop) {
        std::size_t count = 0;
        test_width_parse_file(file, [&](char32_t first, char32_t last, const std::string& value) {
            if (value != name)
                return;
            for (char32_t c = first; c <= last; ++c)
                props[c][prop] = true;
            ++count;
        });
        TESTX(count > 0);
    };

    parse("emoji-data.txt", "Emoji", Emoji);
    parse("emoji-data.txt", "Emoji_Presentation", Emoji_Presentation);
    parse("emoji-data.txt", "Emoji_Modifier", Emoji_Modifier);
    parse("emoji-data.txt", "Emoji_Modifier_Base", Emoji_Modifier_Base);
    parse("emoji-data.txt", "Emoji_Component", Emoji_Component);
    parse("emoji-data.txt", "Extended_Pictographic", Extended_Pictographic);
    parse("DerivedCoreProperties.txt", "Default_Ignorable_Code_Point", Default_Ignorable_Code_Point);
    parse("DerivedCoreProperties.txt", "Math", Math);
    parse("PropList.txt", "Ideographic", Ideographic);
    parse("PropList.txt", "Dash", Dash);
    parse("PropList.txt", "Quotation_Mark", Quotation_Mark);
    parse("PropList.txt", "Hex_Digit", Hex_Digit);
    parse("PropList.txt", "Prepended_Concatenation_Mark", Prepended_Concatenation_Mark);
    parse("HangulSyllableType.txt", "V", Hangul_V_T);
    parse("HangulSyllableType.txt", "T", Hangul_V_T);

    for (char32_t c = 0; c <= 0x10FFFF; ++c)
    {
        TESTX(una::codepoint::get_east_asian_width(c) == eaw[c]);

        TESTX(una::codepoint::is_emoji(c)                 == props[c][Emoji]);
        TESTX(una::codepoint::is_emoji_presentation(c)    == props[c][Emoji_Presentation]);
        TESTX(una::codepoint::is_emoji_modifier(c)        == props[c][Emoji_Modifier]);
        TESTX(una::codepoint::is_emoji_modifier_base(c)   == props[c][Emoji_Modifier_Base]);
        TESTX(una::codepoint::is_emoji_component(c)       == props[c][Emoji_Component]);
        TESTX(una::codepoint::is_extended_pictographic(c) == props[c][Extended_Pictographic]);
        TESTX(una::codepoint::is_default_ignorable(c)     == props[c][Default_Ignorable_Code_Point]);
        TESTX(una::codepoint::is_math(c)                  == props[c][Math]);
        TESTX(una::codepoint::is_ideographic(c)           == props[c][Ideographic]);
        TESTX(una::codepoint::is_dash(c)                  == props[c][Dash]);
        TESTX(una::codepoint::is_quotation_mark(c)        == props[c][Quotation_Mark]);
        TESTX(una::codepoint::is_hex_digit(c)             == props[c][Hex_Digit]);

        // Display width rules, see una::codepoint::display_width
        const una::codepoint::general_category gc = una::codepoint::get_general_category(c);
        std::size_t width = 1;
        if (c == 0x00AD)
            width = 1; // Ambiguous, see below
        else if (c == 0x115F) // HANGUL CHOSEONG FILLER
            width = 2;
        else if (gc == una::codepoint::general_category::Mn ||
                 gc == una::codepoint::general_category::Me ||
                 gc == una::codepoint::general_category::Cc ||
                 gc == una::codepoint::general_category::Zl ||
                 gc == una::codepoint::general_category::Zp ||
                 (gc == una::codepoint::general_category::Cf && !props[c][Prepended_Concatenation_Mark]) ||
                 props[c][Default_Ignorable_Code_Point] || props[c][Hangul_V_T])
            width = 0;
        else if (eaw[c] == una::codepoint::east_asian_width::W || eaw[c] == una::codepoint::east_asian_width::F)
            width = 2;

        std::size_t width_wide = width;
        if (width == 1 && eaw[c] == una::codepoint::east_asian_width::A)
            width_wide = 2;

        TESTX(una::codepoint::display_width(c) == width);
        TESTX(una::codepoint::display_width(c, una::ambiguous_width::narrow) == width);
        TESTX(una::codepoint::display_width(c, una::ambiguous_width::wide) == width_wide);

        // Every Emoji_Presentation code point except Regional_Indicator is wide
        if (props[c][Emoji_Presentation] && !(c >= 0x1F1E6 && c <= 0x1F1FF))
            TESTX(width == 2);
    }

    // Invalid code points are treated as U+FFFD
    TESTX(una::codepoint::get_east_asian_width(0x110000) == una::codepoint::east_asian_width::A);
    TESTX(una::codepoint::display_width(0x110000) == 1);
    TESTX(una::codepoint::display_width(0xFFFFFFFF, una::ambiguous_width::wide) == 2);

    return true;
}

bool test_width_emoji_test_file()
{
    // emoji-test.txt lists all emoji sequences, every fully-qualified and minimally-qualified
    // emoji and every component (skin tones, hair styles) must take 2 columns
    std::ifstream input("emoji-test.txt", std::ios::binary);
    TESTX(input.is_open());

    std::size_t count = 0;
    std::string line;
    while (std::getline(input, line))
    {
        if (line.empty() || line[0] == '#')
            continue;

        const std::size_t semicolon = line.find(';');
        if (semicolon == std::string::npos)
            continue;

        const std::string status = line.substr(semicolon + 1, line.find('#') - semicolon - 1);
        if (status.find("fully-qualified") == std::string::npos &&
            status.find("minimally-qualified") == std::string::npos &&
            status.find("component") == std::string::npos)
            continue;

        std::u32string seq;
        const char* p = line.c_str();
        const char* end = line.c_str() + semicolon;
        while (p < end)
        {
            char* next = nullptr;
            const unsigned long c = std::strtoul(p, &next, 16);
            if (next == p)
                break;
            seq.push_back(static_cast<char32_t>(c));
            p = next;
        }
        TESTX(!seq.empty());

        TESTX(una::display_width_utf8(una::utf32to8(seq)) == 2);
        TESTX(una::display_width_utf16(una::utf32to16u(seq)) == 2);
        ++count;
    }
    TESTX(count > 4000);

    return true;
}

#endif // TEST_MODE_WITHOUT_UNICODE_TEST_FILES

test_constexpr bool test_width_prop()
{
    // East_Asian_Width
    TESTX(una::codepoint::get_east_asian_width(U'a')     == una::codepoint::east_asian_width::Na);
    TESTX(una::codepoint::get_east_asian_width(0x00A9)   == una::codepoint::east_asian_width::N);  // COPYRIGHT SIGN
    TESTX(una::codepoint::get_east_asian_width(0x00B1)   == una::codepoint::east_asian_width::A);  // PLUS-MINUS SIGN
    TESTX(una::codepoint::get_east_asian_width(0xFF61)   == una::codepoint::east_asian_width::H);  // HALFWIDTH IDEOGRAPHIC FULL STOP
    TESTX(una::codepoint::get_east_asian_width(0xAC00)   == una::codepoint::east_asian_width::W);  // HANGUL SYLLABLE GA
    TESTX(una::codepoint::get_east_asian_width(0xFF21)   == una::codepoint::east_asian_width::F);  // FULLWIDTH LATIN CAPITAL LETTER A
    TESTX(una::codepoint::get_east_asian_width(0x9FFF)   == una::codepoint::east_asian_width::W);  // Unassigned in CJK block
    TESTX(una::codepoint::get_east_asian_width(0x2FFFD)  == una::codepoint::east_asian_width::W);  // Unassigned in Plane 2
    TESTX(una::codepoint::get_east_asian_width(0xE0000)  == una::codepoint::east_asian_width::N);  // Unassigned
    TESTX(una::codepoint::get_east_asian_width(0x10FFFD) == una::codepoint::east_asian_width::A);  // Private use

    // Emoji properties
    TESTX(una::codepoint::is_emoji(U'#') && !una::codepoint::is_emoji_presentation(U'#'));
    TESTX(una::codepoint::is_emoji(0x2764) && !una::codepoint::is_emoji_presentation(0x2764)); // HEAVY BLACK HEART
    TESTX(una::codepoint::is_emoji(0x1F600) && una::codepoint::is_emoji_presentation(0x1F600)); // GRINNING FACE
    TESTX(una::codepoint::is_emoji_modifier(0x1F3FB) && una::codepoint::is_emoji_component(0x1F3FB));
    TESTX(una::codepoint::is_emoji_modifier_base(0x1F44D)); // THUMBS UP SIGN
    TESTX(una::codepoint::is_emoji_component(0x200D)); // ZERO WIDTH JOINER
    TESTX(!una::codepoint::is_emoji(0x200D));
    TESTX(una::codepoint::is_extended_pictographic(0x00A9) && una::codepoint::is_extended_pictographic(0x1FFFD));
    TESTX(!una::codepoint::is_extended_pictographic(U'a'));

    // Other properties
    TESTX(una::codepoint::is_default_ignorable(0x200B) && una::codepoint::is_default_ignorable(0x00AD));
    TESTX(!una::codepoint::is_default_ignorable(U' '));
    TESTX(una::codepoint::is_math(U'+') && una::codepoint::is_math(0x2211) && !una::codepoint::is_math(U'-'));
    TESTX(una::codepoint::is_ideographic(0x4E00) && una::codepoint::is_ideographic(0x3007) && !una::codepoint::is_ideographic(0x3042));
    TESTX(una::codepoint::is_dash(U'-') && una::codepoint::is_dash(0x2014) && !una::codepoint::is_dash(U'_'));
    TESTX(una::codepoint::is_quotation_mark(U'"') && una::codepoint::is_quotation_mark(0x00AB) && !una::codepoint::is_quotation_mark(U'`'));
    TESTX(una::codepoint::is_hex_digit(U'F') && una::codepoint::is_hex_digit(0xFF46) && !una::codepoint::is_hex_digit(U'G'));

    // Display width of code points
    TESTX(una::codepoint::display_width(U'a') == 1);
    TESTX(una::codepoint::display_width(0x0000) == 0);
    TESTX(una::codepoint::display_width(U'\t') == 0);
    TESTX(una::codepoint::display_width(0x0301) == 0); // COMBINING ACUTE ACCENT
    TESTX(una::codepoint::display_width(0x200B) == 0); // ZERO WIDTH SPACE
    TESTX(una::codepoint::display_width(0x200D) == 0); // ZERO WIDTH JOINER
    TESTX(una::codepoint::display_width(0xFE0F) == 0); // VARIATION SELECTOR-16
    TESTX(una::codepoint::display_width(0x00AD) == 1); // SOFT HYPHEN
    TESTX(una::codepoint::display_width(0x0600) == 1); // ARABIC NUMBER SIGN (Prepended_Concatenation_Mark)
    TESTX(una::codepoint::display_width(0x1160) == 0); // HANGUL JUNGSEONG FILLER
    TESTX(una::codepoint::display_width(0x115F) == 2); // HANGUL CHOSEONG FILLER
    TESTX(una::codepoint::display_width(0x3164) == 0); // HANGUL FILLER
    TESTX(una::codepoint::display_width(0x0903) == 1); // DEVANAGARI SIGN VISARGA (Mc)
    TESTX(una::codepoint::display_width(0x11A8) == 0); // HANGUL JONGSEONG KIYEOK
    TESTX(una::codepoint::display_width(0xD7C7) == 1); // Unassigned between Hangul jamo
    TESTX(una::codepoint::display_width(0x1100) == 2); // HANGUL CHOSEONG KIYEOK
    TESTX(una::codepoint::display_width(0xAC00) == 2); // HANGUL SYLLABLE GA
    TESTX(una::codepoint::display_width(0x4E00) == 2);
    TESTX(una::codepoint::display_width(0x1F600) == 2); // GRINNING FACE
    TESTX(una::codepoint::display_width(0x2764) == 1); // HEAVY BLACK HEART
    TESTX(una::codepoint::display_width(0x1F1F0) == 1); // REGIONAL INDICATOR SYMBOL LETTER K
    TESTX(una::codepoint::display_width(0x00B1) == 1);
    TESTX(una::codepoint::display_width(0x00B1, una::ambiguous_width::wide) == 2);
    TESTX(una::codepoint::display_width(0x0301, una::ambiguous_width::wide) == 0); // Ambiguous but nonspacing

    return true;
}

test_constexpr bool test_width_string()
{
    TESTX(una::display_width_utf8("") == 0);
    TESTX(una::display_width_utf8("Hello, World!") == 13);
    TESTX(una::display_width_utf8("\xED\x95\x9C\xEA\xB5\xAD\xEC\x96\xB4") == 6); // Korean
    TESTX(una::display_width_utf8("\xE6\x97\xA5\xE6\x9C\xAC") == 4); // Japanese
    TESTX(una::display_width_utf8("e\xCC\x81") == 1); // e + COMBINING ACUTE ACCENT
    TESTX(una::display_width_utf8("\xCC\x81") == 0); // COMBINING ACUTE ACCENT alone
    TESTX(una::display_width_utf8("a\tb\r\n") == 2); // Control characters
    TESTX(una::display_width_utf8("\xE1\x84\x80\xE1\x85\xA1\xE1\x86\xA8") == 2); // Conjoining jamo L V T
    TESTX(una::display_width_utf8("\xE1\x85\x9F\xE1\x85\xA1") == 2); // HANGUL CHOSEONG FILLER + V
    TESTX(una::display_width_utf8("\xE0\xA4\x95\xE0\xA4\xBF") == 2); // DEVANAGARI KA + VOWEL SIGN I (Mc)
    TESTX(una::display_width_utf8("\xE0\xA4\x97\xE0\xA5\x8D\xE0\xA4\xB0") == 2); // DEVANAGARI GA + VIRAMA + RA
    TESTX(una::display_width_utf8("\xE0\xB8\x99\xE0\xB8\xB3") == 2); // THAI NO NU + SARA AM
    TESTX(una::display_width_utf8("\xE2\x9D\xA4") == 1); // HEAVY BLACK HEART
    TESTX(una::display_width_utf8("\xE2\x9D\xA4\xEF\xB8\x8F") == 2); // HEAVY BLACK HEART + VS16
    TESTX(una::display_width_utf8("\xE2\x8C\x9A") == 2); // WATCH
    TESTX(una::display_width_utf8("\xE2\x8C\x9A\xEF\xB8\x8E") == 1); // WATCH + VS15
    TESTX(una::display_width_utf8("1\xEF\xB8\x8F\xE2\x83\xA3") == 2); // Keycap one
    TESTX(una::display_width_utf8("1\xE2\x83\xA3") == 1); // Keycap one without VS16
    TESTX(una::display_width_utf8("\xE4\xB8\x80\xEF\xB8\x8E") == 2); // VS15 after non-emoji does nothing
    TESTX(una::display_width_utf8("\xF0\x9F\x91\x8D\xF0\x9F\x8F\xBD") == 2); // Thumbs up + skin tone
    TESTX(una::display_width_utf8("\xF0\x9F\x8F\xBD") == 2); // Skin tone alone
    TESTX(una::display_width_utf8("\xF0\x9F\x87\xB0\xF0\x9F\x87\xB7") == 2); // Flag KR
    TESTX(una::display_width_utf8("\xF0\x9F\x87\xB0") == 1); // Single Regional_Indicator
    TESTX(una::display_width_utf8("\xF0\x9F\x87\xB0\xF0\x9F\x87\xB7\xF0\x9F\x87\xAF") == 3); // Flag + single RI
    // Family: MAN ZWJ WOMAN ZWJ GIRL
    TESTX(una::display_width_utf8("\xF0\x9F\x91\xA8\xE2\x80\x8D\xF0\x9F\x91\xA9\xE2\x80\x8D\xF0\x9F\x91\xA7") == 2);
    // Rainbow flag: WAVING WHITE FLAG VS16 ZWJ RAINBOW
    TESTX(una::display_width_utf8("\xF0\x9F\x8F\xB3\xEF\xB8\x8F\xE2\x80\x8D\xF0\x9F\x8C\x88") == 2);
    TESTX(una::display_width_utf8("\xC2\xB1") == 1);
    TESTX(una::display_width_utf8("\xC2\xB1", una::ambiguous_width::wide) == 2);
    TESTX(una::display_width_utf8("\xC2\xAD") == 1); // SOFT HYPHEN
    TESTX(una::display_width_utf8("a\xE2\x80\x8B" "b") == 2); // ZERO WIDTH SPACE
    TESTX(una::display_width_utf8("\xD8\x80" "123") == 4); // ARABIC NUMBER SIGN (Prepended_Concatenation_Mark) + digits
    // Ill-formed UTF-8 is U+FFFD (1 column for every replacement)
    TESTX(una::display_width_utf8("\xFF" "a\x80") == 3);
    TESTX(una::display_width_utf8("\xE4\xB8") == 1);

    // UTF-16
    TESTX(una::display_width_utf16(u"") == 0);
    TESTX(una::display_width_utf16(u"Hello") == 5);
    TESTX(una::display_width_utf16(u"\xD55C\xAD6D\xC5B4") == 6);
    TESTX(una::display_width_utf16(u"\x2764\xFE0F") == 2);
    TESTX(una::display_width_utf16(u"\xD83D\xDC4D\xD83C\xDFFD") == 2);
    TESTX(una::display_width_utf16(u"\xD83C\xDDF0\xD83C\xDDF7") == 2);
    TESTX(una::display_width_utf16(u"\x00B1", una::ambiguous_width::wide) == 2);
    TESTX(una::display_width_utf16(u"\xD800" "a") == 2); // Lone surrogate is U+FFFD

#ifdef __cpp_lib_char8_t
    TESTX(una::display_width_utf8(u8"一二") == 4);
#endif

    return true;
}

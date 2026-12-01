/* Test for Unicode Algorithms Implementation.
 * License: Public Domain or MIT - choose whatever you want.
 * See LICENSE.md */

// Collect line break opportunities going forward, going backward and with a cursor at every position
// and check that all of them are the same. The result is the boundaries including 0 and the size.
template<class View, class String>
bool test_segment_line_break_breaks(const String& str, std::vector<std::size_t>& vec)
{
    auto view = View{str};

    // FORWARD
    vec.clear();
    for (auto it = view.begin(); it != view.end(); ++it)
        vec.push_back(static_cast<std::size_t>(it.begin() - str.begin()));
    vec.push_back(str.size());

    // REVERSE
    std::vector<std::size_t> rev;
    rev.push_back(str.size());
    for (auto it = view.end(); it != view.begin();)
    {
        --it;
        rev.push_back(static_cast<std::size_t>(it.begin() - str.begin()));
    }
    std::reverse(rev.begin(), rev.end());

    TESTX(vec == rev);

    // CURSOR: a position belongs to the segment that contains the code point before it
    for (std::size_t i = 0; i <= str.size(); ++i)
    {
        auto it = view.cursor(str.begin() + static_cast<std::ptrdiff_t>(i));
        const std::size_t b = static_cast<std::size_t>(it.begin() - str.begin());
        const std::size_t e = static_cast<std::size_t>(it.end() - str.begin());

        std::size_t k = 0;
        while (k + 1 < vec.size() && vec[k + 1] < i)
            ++k;
        if (str.empty())
            TESTX(b == 0 && e == 0);
        else
            TESTX(b == vec[k] && e == vec[k + 1]);
    }

    return true;
}

bool test_segment_line_break()
{
    std::ifstream input("LineBreakTest.txt", std::ios::binary);
    TESTX(input.is_open());
    // Latest version:
    // https://www.unicode.org/Public/UNIDATA/auxiliary/LineBreakTest.txt

    std::string line;
    while (std::getline(input, line))
    {
        if (line.empty() || line[0] == '#' || line[0] == '@')
            continue;

        std::u32string line32 = una::utf8to32u(line);

        std::u32string string_without_breaks, string_with_breaks;

        for (size_t i = 0; i < line32.size(); i++)
        {
            if (i == 0 || line32[i] == 0x00D7 || line32[i] == 0x00F7 || line32[i] == '#')
            {
                if (line32[i] == '#')
                    break;

                if (line32[i] == 0x00F7)
                    string_with_breaks += std::u32string{0x00F7};

                if (line32[i] == 0x00D7 || line32[i] == 0x00F7)
                    i++;

                // Note that U+0000 is a valid code point in the test files so check
                // that a number was parsed instead of checking the result for 0
                const std::string str = una::utf32to8(line32.c_str()+i);
                char* end = nullptr;
                uint32_t c = (uint32_t)strtoul(str.c_str(), &end, 16);

                if (end != str.c_str())
                {
                    string_without_breaks += std::u32string{c};
                    string_with_breaks += std::u32string{c};
                }
            }
        }

        // UTF-8
        {
            std::string str = una::utf32to8(string_without_breaks);
            std::vector<std::size_t> vec;
            TESTX((test_segment_line_break_breaks<una::ranges::line_break::utf8_view<std::string_view>>(std::string_view{str}, vec)));

            // LineBreakTest.txt has no break at the start of the text (LB2) so skip the boundary 0
            for (std::size_t i = 1, expand = 0; i < vec.size(); ++i, expand += 2)
                str.insert(vec[i] + expand, "\xC3\xB7");

            TESTX(str == una::utf32to8(string_with_breaks));
        }
        // UTF-16
        {
            std::u16string str = una::utf32to16u(string_without_breaks);
            std::vector<std::size_t> vec;
            TESTX((test_segment_line_break_breaks<una::ranges::line_break::utf16_view<std::u16string_view>>(std::u16string_view{str}, vec)));

            for (std::size_t i = 1, expand = 0; i < vec.size(); ++i, expand += 1)
                str.insert(vec[i] + expand, 1, 0x00F7);

            TESTX(str == una::utf32to16u(string_with_breaks));
        }
    }

    return true;
}

test_constexpr std::size_t test_segment_count_line_breaks(std::string_view str)
{
    auto view = una::ranges::line_break::utf8_view{str};

    return static_cast<std::size_t>(std::distance(view.begin(), view.end()));
}

test_constexpr std::size_t test_segment_count_line_breaks16(std::u16string_view str)
{
    auto view = una::ranges::line_break::utf16_view{str};

    return static_cast<std::size_t>(std::distance(view.begin(), view.end()));
}

test_constexpr std::size_t test_segment_count_line_breaks_rev(std::string_view str)
{
    auto view = una::ranges::line_break::utf8_view{str};

    std::size_t count = 0;
    for (auto it = view.end(); it != view.begin(); --it)
        ++count;

    return count;
}

test_constexpr std::size_t test_segment_count_mandatory_breaks(std::string_view str)
{
    auto view = una::ranges::line_break::utf8_view{str};

    std::size_t count = 0;
    for (auto it = view.begin(); it != view.end(); ++it)
    {
        if (it.is_mandatory_break())
            ++count;
    }

    return count;
}

test_constexpr bool test_segment_line_break_cases()
{
    TESTX(test_segment_count_line_breaks("") == 0);
    TESTX(test_segment_count_line_breaks("Hello") == 1);
    TESTX(test_segment_count_line_breaks("Hello world") == 2);
    TESTX(test_segment_count_line_breaks("Hello   world") == 2); // LB7, LB18: spaces stay at the end of a line
    TESTX(test_segment_count_line_breaks("one-two") == 2); // LB21: break after a hyphen
    TESTX(test_segment_count_line_breaks("-5") == 1); // LB25
    TESTX(test_segment_count_line_breaks("$(12.50)") == 1); // LB25
    TESTX(test_segment_count_line_breaks("(Hello) world!") == 2); // LB13, LB14, LB30
    TESTX(test_segment_count_line_breaks("Hi \"there\" you") == 3); // LB19
    TESTX(test_segment_count_line_breaks("a\xC2\xA0" "b") == 1); // LB12: no-break space
    TESTX(test_segment_count_line_breaks("a\xE2\x80\x8B" "b") == 2); // LB8: zero width space
    // Mandatory breaks (LB4, LB5)
    TESTX(test_segment_count_line_breaks("One\nTwo\r\nThree") == 3);
    TESTX(test_segment_count_mandatory_breaks("One\nTwo\r\nThree") == 2);
    TESTX(test_segment_count_mandatory_breaks("One two\n") == 1);
    TESTX(test_segment_count_line_breaks("\n\n") == 2);
    TESTX(test_segment_count_line_breaks("\r\n") == 1);
    TESTX(test_segment_count_line_breaks_rev("One\nTwo\r\nThree") == 3);
    // CJK: a break opportunity between ideographs but not before closing punctuation (LB13) or small kana (LB21)
    TESTX(test_segment_count_line_breaks("\xE4\xBD\xA0\xE5\xA5\xBD\xE4\xB8\x96\xE7\x95\x8C") == 4);
    TESTX(test_segment_count_line_breaks("\xE4\xBD\xA0\xE5\xA5\xBD\xE3\x80\x82") == 2);
    TESTX(test_segment_count_line_breaks("\xE3\x82\xA6\xE3\x82\xA7") == 1);
    // Korean: the default rules allow a break between Hangul syllables like between ideographs,
    // only conjoining jamo stay together (LB26)
    TESTX(test_segment_count_line_breaks("\xEC\x95\x88\xEB\x85\x95\xED\x95\x98\xEC\x84\xB8\xEC\x9A\x94 \xEC\x84\xB8\xEA\xB3\x84") == 7);
    TESTX(test_segment_count_line_breaks("\xE1\x84\x92\xE1\x85\xA1\xE1\x86\xAB") == 1);
    // Emoji: flags are pairs of regional indicators (LB30a), emoji modifier (LB30b), ZWJ sequence (LB8a)
    TESTX(test_segment_count_line_breaks("\U0001F1F0\U0001F1F7\U0001F1EF\U0001F1F5") == 2);
    TESTX(test_segment_count_line_breaks_rev("\U0001F1F0\U0001F1F7\U0001F1EF\U0001F1F5\U0001F1FA") == 3);
    TESTX(test_segment_count_line_breaks("\U0001F44D\U0001F3FD") == 1);
    TESTX(test_segment_count_line_breaks("\U0001F468‍\U0001F469‍\U0001F467") == 1);
    // Thai has no spaces between words and dictionary based breaking is not a part of the default rules
    TESTX(test_segment_count_line_breaks("\xE0\xB8\xAA\xE0\xB8\xA7\xE0\xB8\xB1\xE0\xB8\xAA\xE0\xB8\x94\xE0\xB8\xB5") == 1);
    // Ill-formed UTF-8 is handled as U+FFFD that is AI, so AL (LB1)
    TESTX(test_segment_count_line_breaks("a \x80 b") == 3);
    TESTX(test_segment_count_line_breaks_rev("a \x80 b") == 3);

    TESTX(test_segment_count_line_breaks16(u"Hello world") == 2);
    TESTX(test_segment_count_line_breaks16(u"a \xD800 b") == 3);

    return true;
}

test_constexpr bool test_segment_cursor_line_break()
{
    // Segments: "Hi |you-|ok?\n|\U0001F600"
    std::string_view    str   =  "Hi you-ok?\n\U0001F600";
    std::u16string_view str16 = u"Hi you-ok?\n\U0001F600";

    // UTF-8

    auto range = una::ranges::line_break::utf8_view{str};

    std::string result;
    for (std::size_t i = 0; i <= str.size(); ++i)
    {
        result += *range.cursor(str.begin() + static_cast<std::ptrdiff_t>(i));
        result += '|';
    }

    TESTX(result ==
        "Hi |Hi |Hi |Hi |"
        "you-|you-|you-|you-|"
        "ok?\n|ok?\n|ok?\n|ok?\n|"
        "\U0001F600|\U0001F600|\U0001F600|\U0001F600|");

    // UTF-16

    auto range16 = una::ranges::line_break::utf16_view{str16};

    std::u16string result16;
    for (std::size_t i = 0; i <= str16.size(); ++i)
    {
        result16 += *range16.cursor(str16.begin() + static_cast<std::ptrdiff_t>(i));
        result16 += '|';
    }

    TESTX(result16 ==
        u"Hi |Hi |Hi |Hi |"
        u"you-|you-|you-|you-|"
        u"ok?\n|ok?\n|ok?\n|ok?\n|"
        u"\U0001F600|\U0001F600|");

    // A stray continuation byte or low surrogate is U+FFFD on its own, the position before it is a boundary
    std::string_view    ill   =  "a \x80" "b";
    std::u16string_view ill16 = u"a \xDC00" u"b";
    auto range_ill = una::ranges::line_break::utf8_view{ill};
    auto range_ill16 = una::ranges::line_break::utf16_view{ill16};
    TESTX(*range_ill.cursor(ill.begin() + 2) == "a ");
    TESTX(*range_ill.cursor(ill.begin() + 3) == "\x80" "b");
    TESTX(*range_ill16.cursor(ill16.begin() + 2) == u"a ");
    TESTX(*range_ill16.cursor(ill16.begin() + 3) == u"\xDC00" u"b");
    // Inside a well-formed code point the cursor moves to the end of it
    std::string_view emoji = "a \U0001F600";
    auto range_emoji = una::ranges::line_break::utf8_view{emoji};
    TESTX(*range_emoji.cursor(emoji.begin() + 3) == "\U0001F600");
    TESTX(*range_emoji.cursor(emoji.begin() + 2) == "a ");

    // Going back and forth must give the same segments
    auto it = range.begin();
    ++it; ++it;
    TESTX(*it == "ok?\n");
    TESTX(it.is_mandatory_break());
    --it;
    TESTX(*it == "you-");
    TESTX(!it.is_mandatory_break());
    --it;
    TESTX(*it == "Hi ");
    ++it;
    TESTX(*it == "you-");

    return true;
}

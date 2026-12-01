/* Test for Unicode Algorithms Implementation.
 * License: Public Domain or MIT - choose whatever you want.
 * See LICENSE.md */

// Collect sentence boundaries going forward, going backward and with a cursor at every position
// and check that all of them are the same. The result is the boundaries including 0 and the size.
template<class View, class String>
bool test_segment_sentence_breaks(const String& str, std::vector<std::size_t>& vec)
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

    // CURSOR: a position belongs to the sentence that contains the code point before it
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

bool test_segment_sentence()
{
    std::ifstream input("SentenceBreakTest.txt", std::ios::binary);
    TESTX(input.is_open());
    // Latest version:
    // https://www.unicode.org/Public/UNIDATA/auxiliary/SentenceBreakTest.txt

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
            TESTX((test_segment_sentence_breaks<una::ranges::sentence::utf8_view<std::string_view>>(std::string_view{str}, vec)));

            for (std::size_t i = 0, expand = 0; i < vec.size(); ++i, expand += 2)
                str.insert(vec[i] + expand, "\xC3\xB7");

            TESTX(str == una::utf32to8(string_with_breaks));
        }
        // UTF-16
        {
            std::u16string str = una::utf32to16u(string_without_breaks);
            std::vector<std::size_t> vec;
            TESTX((test_segment_sentence_breaks<una::ranges::sentence::utf16_view<std::u16string_view>>(std::u16string_view{str}, vec)));

            for (std::size_t i = 0, expand = 0; i < vec.size(); ++i, expand += 1)
                str.insert(vec[i] + expand, 1, 0x00F7);

            TESTX(str == una::utf32to16u(string_with_breaks));
        }
    }

    return true;
}

test_constexpr std::size_t test_segment_count_sentences(std::string_view str)
{
    auto view = una::ranges::sentence::utf8_view{str};

    return static_cast<std::size_t>(std::distance(view.begin(), view.end()));
}

test_constexpr std::size_t test_segment_count_sentences16(std::u16string_view str)
{
    auto view = una::ranges::sentence::utf16_view{str};

    return static_cast<std::size_t>(std::distance(view.begin(), view.end()));
}

test_constexpr std::size_t test_segment_count_sentences_rev(std::string_view str)
{
    auto view = una::ranges::sentence::utf8_view{str};

    std::size_t count = 0;
    for (auto it = view.end(); it != view.begin(); --it)
        ++count;

    return count;
}

test_constexpr bool test_segment_sentence_cases()
{
    TESTX(test_segment_count_sentences("") == 0);
    TESTX(test_segment_count_sentences("Hello.") == 1);
    TESTX(test_segment_count_sentences("Hello. World.") == 2);
    TESTX(test_segment_count_sentences("Hello world. How are you? Fine!") == 3);
    // SB6, SB7, SB8: these do not end a sentence
    TESTX(test_segment_count_sentences("Version 3.4 is out.") == 1);
    TESTX(test_segment_count_sentences("U.S.A. is big.") == 1);
    TESTX(test_segment_count_sentences("etc. and so on.") == 1);
    TESTX(test_segment_count_sentences("He said \"Stop.\" Then he left.") == 2);
    // SB8a
    TESTX(test_segment_count_sentences("Really?! Yes...") == 2);
    // SB4: paragraph separators always end a sentence
    TESTX(test_segment_count_sentences("One\nTwo\r\nThree") == 3);
    TESTX(test_segment_count_sentences("\n\n") == 2);
    // Closing punctuation after spaces starts a new sentence (SB11)
    TESTX(test_segment_count_sentences(". ) . ) . )") == 4);
    TESTX(test_segment_count_sentences_rev(". ) . ) . )") == 4);
    // CJK
    TESTX(test_segment_count_sentences("\xE4\xBD\xA0\xE5\xA5\xBD\xE3\x80\x82\xE5\x86\x8D\xE8\xA7\x81\xE3\x80\x82") == 2);
    // Korean
    TESTX(test_segment_count_sentences("\xEC\x95\x88\xEB\x85\x95\xED\x95\x98\xEC\x84\xB8\xEC\x9A\x94. \xEB\xB0\x98\xEA\xB0\x91\xEC\x8A\xB5\xEB\x8B\x88\xEB\x8B\xA4.") == 2);
    // Ill-formed UTF-8 is handled as U+FFFD
    TESTX(test_segment_count_sentences("A.\x80 B.") == 2);
    TESTX(test_segment_count_sentences("A. \x80\xFF B. C") == 3);
    TESTX(test_segment_count_sentences_rev("A. \x80\xFF B. C") == 3);

    TESTX(test_segment_count_sentences16(u"Hello. World.") == 2);
    TESTX(test_segment_count_sentences16(u"\xD800. A") == 2);

    return true;
}

test_constexpr bool test_segment_cursor_sentence()
{
    // Sentences: "Hi. |Ok?\n|\U0001F600 x"
    std::string_view    str   =  "Hi. Ok?\n\U0001F600 x";
    std::u16string_view str16 = u"Hi. Ok?\n\U0001F600 x";

    // UTF-8

    auto range = una::ranges::sentence::utf8_view{str};

    std::string result;
    for (std::size_t i = 0; i <= str.size(); ++i)
    {
        result += *range.cursor(str.begin() + static_cast<std::ptrdiff_t>(i));
        result += '|';
    }

    TESTX(result ==
        "Hi. |Hi. |Hi. |Hi. |Hi. |"
        "Ok?\n|Ok?\n|Ok?\n|Ok?\n|"
        "\U0001F600 x|\U0001F600 x|\U0001F600 x|\U0001F600 x|\U0001F600 x|\U0001F600 x|");

    // UTF-16

    auto range16 = una::ranges::sentence::utf16_view{str16};

    std::u16string result16;
    for (std::size_t i = 0; i <= str16.size(); ++i)
    {
        result16 += *range16.cursor(str16.begin() + static_cast<std::ptrdiff_t>(i));
        result16 += '|';
    }

    TESTX(result16 ==
        u"Hi. |Hi. |Hi. |Hi. |Hi. |"
        u"Ok?\n|Ok?\n|Ok?\n|Ok?\n|"
        u"\U0001F600 x|\U0001F600 x|\U0001F600 x|\U0001F600 x|");

    // Going back and forth must give the same sentences
    auto it = range.begin();
    ++it; ++it;
    TESTX(*it == "\U0001F600 x");
    --it;
    TESTX(*it == "Ok?\n");
    --it;
    TESTX(*it == "Hi. ");
    ++it;
    TESTX(*it == "Ok?\n");

    return true;
}

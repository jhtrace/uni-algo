/* Test for Unicode Algorithms Implementation.
 * License: Public Domain or MIT - choose whatever you want.
 * See LICENSE.md */

// Check the generated data tables against the Unicode Character Database files
// for every code point. The official conformance test files only cover a sample
// of code points, so a table that is wrong for a few code points can pass them.

#ifndef TEST_MODE_WITHOUT_UNICODE_TEST_FILES

// Split "a b c" into words
inline std::vector<std::string> test_ucd_split(const std::string& s)
{
    std::vector<std::string> result;
    std::size_t i = 0;
    while (i < s.size())
    {
        while (i < s.size() && (s[i] == ' ' || s[i] == '\t'))
            ++i;
        std::size_t j = i;
        while (j < s.size() && s[j] != ' ' && s[j] != '\t')
            ++j;
        if (j > i)
            result.push_back(s.substr(i, j - i));
        i = j;
    }
    return result;
}

// Parse "0041 0301" into a UTF-32 string
inline std::u32string test_ucd_hex_list(const std::string& s)
{
    std::u32string result;
    for (const std::string& w : test_ucd_split(s))
        result.push_back(static_cast<char32_t>(std::strtoul(w.c_str(), nullptr, 16)));
    return result;
}

// Read UnicodeData.txt into one vector of fields per code point (ranges expanded)
inline std::vector<std::vector<std::string>> test_ucd_unicode_data()
{
    std::vector<std::vector<std::string>> data(0x110000);

    std::ifstream input("UnicodeData.txt", std::ios::binary);
    TESTX(input.is_open());

    std::string line;
    char32_t range_first = 0;
    while (std::getline(input, line))
    {
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        if (line.empty())
            continue;

        std::vector<std::string> fields;
        std::size_t start = 0;
        for (;;)
        {
            const std::size_t semicolon = line.find(';', start);
            fields.push_back(line.substr(start, semicolon - start));
            if (semicolon == std::string::npos)
                break;
            start = semicolon + 1;
        }
        TESTX(fields.size() == 15);

        const char32_t c = static_cast<char32_t>(std::strtoul(fields[0].c_str(), nullptr, 16));
        if (fields[1].find(", First>") != std::string::npos)
        {
            range_first = c;
            continue;
        }
        if (fields[1].find(", Last>") != std::string::npos)
        {
            for (char32_t i = range_first; i <= c; ++i)
                data[i] = fields;
            continue;
        }
        data[c] = fields;
    }

    return data;
}

// Read a binary property from a file with lines like "0000..001F ; Property # Comment"
inline std::vector<bool> test_ucd_binary_prop(const char* file, const std::string& prop)
{
    std::vector<bool> result(0x110000, false);
    std::size_t count = 0;
    test_width_parse_file(file, [&](char32_t first, char32_t last, const std::string& value) {
        if (value != prop)
            return;
        for (char32_t c = first; c <= last; ++c)
            result[c] = true;
        ++count;
    });
    TESTX(count > 0);
    return result;
}

bool test_ucd_general_category_and_props()
{
    const std::vector<std::vector<std::string>> ucd = test_ucd_unicode_data();

    const std::vector<bool> White_Space = test_ucd_binary_prop("PropList.txt", "White_Space");
    const std::vector<bool> Noncharacter = test_ucd_binary_prop("PropList.txt", "Noncharacter_Code_Point");
    const std::vector<bool> Alphabetic = test_ucd_binary_prop("DerivedCoreProperties.txt", "Alphabetic");
    const std::vector<bool> Lowercase = test_ucd_binary_prop("DerivedCoreProperties.txt", "Lowercase");
    const std::vector<bool> Uppercase = test_ucd_binary_prop("DerivedCoreProperties.txt", "Uppercase");
    const std::vector<bool> Cased = test_ucd_binary_prop("DerivedCoreProperties.txt", "Cased");
    const std::vector<bool> Case_Ignorable = test_ucd_binary_prop("DerivedCoreProperties.txt", "Case_Ignorable");
    const std::vector<bool> Soft_Dotted = test_ucd_binary_prop("PropList.txt", "Soft_Dotted");

    using gc = una::codepoint::general_category;
    const std::vector<std::pair<std::string, gc>> gc_names = {
        {"Lu", gc::Lu}, {"Ll", gc::Ll}, {"Lt", gc::Lt}, {"Lm", gc::Lm}, {"Lo", gc::Lo},
        {"Mn", gc::Mn}, {"Mc", gc::Mc}, {"Me", gc::Me},
        {"Nd", gc::Nd}, {"Nl", gc::Nl}, {"No", gc::No},
        {"Pc", gc::Pc}, {"Pd", gc::Pd}, {"Ps", gc::Ps}, {"Pe", gc::Pe},
        {"Pi", gc::Pi}, {"Pf", gc::Pf}, {"Po", gc::Po},
        {"Sm", gc::Sm}, {"Sc", gc::Sc}, {"Sk", gc::Sk}, {"So", gc::So},
        {"Zs", gc::Zs}, {"Zl", gc::Zl}, {"Zp", gc::Zp},
        {"Cc", gc::Cc}, {"Cf", gc::Cf}, {"Cs", gc::Cs}, {"Co", gc::Co}, {"Cn", gc::Cn}};

    for (char32_t c = 0; c <= 0x10FFFF; ++c)
    {
        const std::string name = ucd[c].empty() ? "Cn" : ucd[c][2];
        const una::codepoint::prop p{c};

        bool found = false;
        for (const auto& n : gc_names)
        {
            if (n.first == name)
            {
                found = true;
                TESTX(una::codepoint::get_general_category(c) == n.second);
            }
        }
        TESTX(found);

        const char major = name[0];

        // https://www.unicode.org/glossary/#graphic_character
        const bool graphic = major == 'L' || major == 'M' || major == 'N' || major == 'P' || major == 'S' || name == "Zs";
        // https://www.unicode.org/glossary/#format_character
        const bool format = name == "Cf" || name == "Zl" || name == "Zp";
        // https://www.unicode.org/glossary/#reserved_code_point
        const bool reserved = name == "Cn" && !Noncharacter[c];

        TESTX(p.Graphic() == graphic);
        TESTX(p.Format() == format);
        TESTX(p.Reserved() == reserved);
        TESTX(una::codepoint::is_reserved(c) == reserved);
        TESTX(p.Numeric() == (major == 'N'));
        TESTX(p.White_Space() == White_Space[c]);
        TESTX(p.Noncharacter_Code_Point() == Noncharacter[c]);
        TESTX(p.Alphabetic() == Alphabetic[c]);

#ifndef UNI_ALGO_DISABLE_CASE
        const una::codepoint::prop_case pc{c};
        TESTX(pc.Lowercase() == Lowercase[c]);
        TESTX(pc.Uppercase() == Uppercase[c]);
        TESTX(pc.Cased() == Cased[c]);
        TESTX(pc.Case_Ignorable() == Case_Ignorable[c]);
        TESTX(pc.Soft_Dotted() == Soft_Dotted[c]);
        TESTX(una::codepoint::is_lowercase(c) == Lowercase[c]);
        TESTX(una::codepoint::is_uppercase(c) == Uppercase[c]);
#endif
    }

    return true;
}

#ifndef UNI_ALGO_DISABLE_CASE
bool test_ucd_case_mapping()
{
    const std::vector<std::vector<std::string>> ucd = test_ucd_unicode_data();

    // Simple case mappings from UnicodeData.txt, an empty field maps to itself,
    // an empty titlecase field maps to the uppercase mapping
    std::vector<char32_t> lower(0x110000), upper(0x110000), title(0x110000), fold(0x110000);
    for (char32_t c = 0; c <= 0x10FFFF; ++c)
    {
        lower[c] = upper[c] = fold[c] = c;
        if (ucd[c].empty())
        {
            title[c] = c;
            continue;
        }
        if (!ucd[c][12].empty()) upper[c] = static_cast<char32_t>(std::strtoul(ucd[c][12].c_str(), nullptr, 16));
        if (!ucd[c][13].empty()) lower[c] = static_cast<char32_t>(std::strtoul(ucd[c][13].c_str(), nullptr, 16));
        title[c] = ucd[c][14].empty() ? upper[c] : static_cast<char32_t>(std::strtoul(ucd[c][14].c_str(), nullptr, 16));
    }

    // Full mappings start as the simple ones
    std::vector<std::u32string> full_lower(0x110000), full_upper(0x110000), full_title(0x110000), full_fold(0x110000);
    for (char32_t c = 0; c <= 0x10FFFF; ++c)
    {
        full_lower[c] = std::u32string(1, lower[c]);
        full_upper[c] = std::u32string(1, upper[c]);
        full_title[c] = std::u32string(1, title[c]);
    }

    // CaseFolding.txt: C + S for simple, C + F for full
    {
        std::ifstream input("CaseFolding.txt", std::ios::binary);
        TESTX(input.is_open());
        std::string line;
        while (std::getline(input, line))
        {
            const std::size_t hash = line.find('#');
            if (hash != std::string::npos)
                line.erase(hash);
            std::vector<std::string> f;
            std::size_t start = 0;
            for (std::size_t s = line.find(';'); s != std::string::npos; s = line.find(';', start))
            {
                f.push_back(line.substr(start, s - start));
                start = s + 1;
            }
            if (f.size() < 3)
                continue;
            const char32_t c = static_cast<char32_t>(std::strtoul(f[0].c_str(), nullptr, 16));
            const std::string status = test_ucd_split(f[1]).at(0);
            const std::u32string mapping = test_ucd_hex_list(f[2]);
            if (status == "C" || status == "S")
                fold[c] = mapping.at(0);
            if (status == "C" || status == "F")
                full_fold[c] = mapping;
        }
    }
    for (char32_t c = 0; c <= 0x10FFFF; ++c)
        if (full_fold[c].empty())
            full_fold[c] = std::u32string(1, fold[c]);

    // The library maps surrogates to U+FFFD like any other invalid input
    for (char32_t c = 0xD800; c <= 0xDFFF; ++c)
    {
        lower[c] = upper[c] = title[c] = fold[c] = 0xFFFD;
        full_lower[c] = full_upper[c] = full_title[c] = full_fold[c] = std::u32string(1, 0xFFFD);
    }

    // SpecialCasing.txt: only unconditional mappings, conditional ones depend on context or locale
    {
        std::ifstream input("SpecialCasing.txt", std::ios::binary);
        TESTX(input.is_open());
        std::string line;
        while (std::getline(input, line))
        {
            const std::size_t hash = line.find('#');
            if (hash != std::string::npos)
                line.erase(hash);
            std::vector<std::string> f;
            std::size_t start = 0;
            for (std::size_t s = line.find(';'); s != std::string::npos; s = line.find(';', start))
            {
                f.push_back(line.substr(start, s - start));
                start = s + 1;
            }
            if (f.size() < 4)
                continue;
            if (f.size() >= 5 && !test_ucd_split(f[4]).empty())
                continue; // Conditional mapping
            const char32_t c = static_cast<char32_t>(std::strtoul(f[0].c_str(), nullptr, 16));
            full_lower[c] = test_ucd_hex_list(f[1]);
            full_title[c] = test_ucd_hex_list(f[2]);
            full_upper[c] = test_ucd_hex_list(f[3]);
        }
    }

    for (char32_t c = 0; c <= 0x10FFFF; ++c)
    {
        TESTX(una::codepoint::to_simple_lowercase(c) == lower[c]);
        TESTX(una::codepoint::to_simple_uppercase(c) == upper[c]);
        TESTX(una::codepoint::to_simple_casefold(c) == fold[c]);
#ifndef UNI_ALGO_DISABLE_SEGMENT_WORD
        TESTX(una::codepoint::to_simple_titlecase(c) == title[c]);
#endif
#ifndef UNI_ALGO_DISABLE_FULL_CASE
        TESTX(una::codepoint::to_lowercase_u32(c) == full_lower[c]);
        TESTX(una::codepoint::to_uppercase_u32(c) == full_upper[c]);
        TESTX(una::codepoint::to_casefold_u32(c) == full_fold[c]);
#ifndef UNI_ALGO_DISABLE_SEGMENT_WORD
        TESTX(una::codepoint::to_titlecase_u32(c) == full_title[c]);
#endif
#endif
        // The string functions must agree with the code point functions
        // (skip U+03A3 because lowercase depends on the context, see Final_Sigma)
        if (!una::codepoint::is_surrogate(c) && c != 0x03A3)
        {
            const std::u32string s(1, c);
            const std::string s8 = una::utf32to8(s);
            const std::u16string s16 = una::utf32to16u(s);
#ifndef UNI_ALGO_DISABLE_FULL_CASE
            TESTX(una::cases::to_lowercase_utf8(s8) == una::utf32to8(full_lower[c]));
            TESTX(una::cases::to_uppercase_utf8(s8) == una::utf32to8(full_upper[c]));
            TESTX(una::cases::to_casefold_utf8(s8) == una::utf32to8(full_fold[c]));
            TESTX(una::cases::to_lowercase_utf16(s16) == una::utf32to16u(full_lower[c]));
            TESTX(una::cases::to_uppercase_utf16(s16) == una::utf32to16u(full_upper[c]));
            TESTX(una::cases::to_casefold_utf16(s16) == una::utf32to16u(full_fold[c]));
#endif
        }
    }

    return true;
}
#endif // UNI_ALGO_DISABLE_CASE

#ifndef UNI_ALGO_DISABLE_SCRIPT
bool test_ucd_script()
{
    // Map long script names (Scripts.txt) to short ones (ISO 15924 codes)
    std::vector<std::pair<std::string, std::string>> aliases;
    {
        std::ifstream input("PropertyValueAliases.txt", std::ios::binary);
        TESTX(input.is_open());
        std::string line;
        while (std::getline(input, line))
        {
            if (line.compare(0, 3, "sc ") != 0)
                continue;
            const std::size_t hash = line.find('#');
            if (hash != std::string::npos)
                line.erase(hash);
            std::vector<std::string> f;
            std::size_t start = 0;
            for (;;)
            {
                const std::size_t s = line.find(';', start);
                const std::vector<std::string> w = test_ucd_split(line.substr(start, s - start));
                f.push_back(w.empty() ? std::string{} : w[0]);
                if (s == std::string::npos)
                    break;
                start = s + 1;
            }
            TESTX(f.size() >= 3);
            aliases.emplace_back(f[2], f[1]); // long name, short name
        }
    }
    auto short_name = [&](const std::string& long_name) -> std::string {
        for (const auto& a : aliases)
            if (a.first == long_name)
                return a.second;
        TESTX(false);
        return {};
    };

    // Unlisted code points are Unknown (Zzzz)
    std::vector<std::string> sc(0x110000, "Zzzz");
    test_width_parse_file("Scripts.txt", [&](char32_t first, char32_t last, const std::string& value) {
        const std::string s = short_name(value);
        for (char32_t c = first; c <= last; ++c)
            sc[c] = s;
    });

    // Script_Extensions defaults to Script, ScriptExtensions.txt uses short names
    std::vector<std::vector<std::string>> scx(0x110000);
    for (char32_t c = 0; c <= 0x10FFFF; ++c)
        scx[c].push_back(sc[c]);
    test_width_parse_file("ScriptExtensions.txt", [&](char32_t first, char32_t last, const std::string& value) {
        for (char32_t c = first; c <= last; ++c)
            scx[c] = test_ucd_split(value);
    });

    // has_script() is true for the Script_Extensions values and for the Script value,
    // so for example has_script(U+0300, Zinh) is true as well as has_script(U+0300, Latn)
    const std::vector<std::string> extra = {"Latn", "Arab", "Hani", "Deva", "Zyyy", "Zinh", "Zzzz"};

    for (char32_t c = 0; c <= 0x10FFFF; ++c)
    {
        TESTX(una::codepoint::get_script(c) == una::locale::script{sc[c]});

        std::vector<std::string> expected = scx[c];
        expected.push_back(sc[c]);

        for (const std::string& s : expected)
            TESTX(una::codepoint::has_script(c, una::locale::script{s}));

        for (const std::string& s : extra)
        {
            if (std::find(expected.begin(), expected.end(), s) == expected.end())
                TESTX(!una::codepoint::has_script(c, una::locale::script{s}));
        }
    }

    return true;
}
#endif // UNI_ALGO_DISABLE_SCRIPT

#ifndef UNI_ALGO_DISABLE_NORM
bool test_ucd_norm_quick_check()
{
    // Quick_Check=No means the code point can never occur in that form,
    // so the is_nf* functions must return false for it alone.
    // Quick_Check=Yes for a starter means the code point alone is in that form.
    // Lines look like "0340..0341    ; NFC_QC; N # Mn   [2] ..."
    auto qc2 = [](const char* name) {
        std::vector<char> result(0x110000, 'Y');
        std::ifstream input("DerivedNormalizationProps.txt", std::ios::binary);
        TESTX(input.is_open());
        std::string line;
        while (std::getline(input, line))
        {
            const std::size_t hash = line.find('#');
            if (hash != std::string::npos)
                line.erase(hash);
            std::vector<std::string> f;
            std::size_t start = 0;
            for (;;)
            {
                const std::size_t s = line.find(';', start);
                const std::vector<std::string> w = test_ucd_split(line.substr(start, s - start));
                f.push_back(w.empty() ? std::string{} : w[0]);
                if (s == std::string::npos)
                    break;
                start = s + 1;
            }
            if (f.size() < 3 || f[1] != name)
                continue;
            const char32_t first = static_cast<char32_t>(std::strtoul(f[0].c_str(), nullptr, 16));
            char32_t last = first;
            const std::size_t dots = f[0].find("..");
            if (dots != std::string::npos)
                last = static_cast<char32_t>(std::strtoul(f[0].c_str() + dots + 2, nullptr, 16));
            for (char32_t c = first; c <= last; ++c)
                result[c] = f[2][0];
        }
        return result;
    };
    const std::vector<char> nfc = qc2("NFC_QC");
    const std::vector<char> nfd = qc2("NFD_QC");
#ifndef UNI_ALGO_DISABLE_NFKC_NFKD
    const std::vector<char> nfkc = qc2("NFKC_QC");
    const std::vector<char> nfkd = qc2("NFKD_QC");
#endif

    std::size_t count_no = 0;
    for (char32_t c = 0; c <= 0x10FFFF; ++c)
    {
        if (una::codepoint::is_surrogate(c))
            continue;

        const std::string s = una::utf32to8(std::u32string(1, c));

        if (nfc[c] == 'N') { TESTX(!una::norm::is_nfc_utf8(s)); ++count_no; }
        if (nfd[c] == 'N') TESTX(!una::norm::is_nfd_utf8(s));
        if (nfd[c] == 'Y') TESTX(una::norm::is_nfd_utf8(s));
#ifndef UNI_ALGO_DISABLE_NFKC_NFKD
        if (nfkc[c] == 'N') TESTX(!una::norm::is_nfkc_utf8(s));
        if (nfkd[c] == 'N') TESTX(!una::norm::is_nfkd_utf8(s));
        if (nfkd[c] == 'Y') TESTX(una::norm::is_nfkd_utf8(s));
#endif
        // A code point alone with Quick_Check=Yes is in that form whatever its combining class
        if (nfc[c] == 'Y') TESTX(una::norm::is_nfc_utf8(s));
#ifndef UNI_ALGO_DISABLE_NFKC_NFKD
        if (nfkc[c] == 'Y') TESTX(una::norm::is_nfkc_utf8(s));
#endif
    }
    TESTX(count_no > 1000);

    return true;
}
#endif // UNI_ALGO_DISABLE_NORM

// Read a property with several values from a file with lines like "0000..001F ; Value # Comment",
// code points that are not listed get the default value 0
inline std::vector<std::uint32_t> test_ucd_enum_prop(const char* file,
    const std::vector<std::pair<std::string, std::uint32_t>>& values)
{
    std::vector<std::uint32_t> result(0x110000, 0);
    test_width_parse_file(file, [&](char32_t first, char32_t last, const std::string& value) {
        for (const auto& v : values)
        {
            if (v.first == value)
            {
                for (char32_t c = first; c <= last; ++c)
                    result[c] = v.second;
                return;
            }
        }
        // A value that the library does not know about means the data is newer than the code
        std::cout << "Unknown value in " << file << ": " << value << '\n';
        TESTX(false);
    });
    return result;
}

#ifndef UNI_ALGO_DISABLE_SEGMENT_GRAPHEME
bool test_ucd_segment_grapheme_prop()
{
    std::vector<std::uint32_t> expected = test_ucd_enum_prop("GraphemeBreakProperty.txt", {
        {"Prepend", 1}, {"CR", 2}, {"LF", 3}, {"Control", 4}, {"Extend", 5}, {"Regional_Indicator", 6},
        {"SpacingMark", 7}, {"L", 8}, {"V", 9}, {"T", 10}, {"LV", 11}, {"LVT", 12}, {"ZWJ", 13}});
    const std::vector<bool> ep = test_ucd_binary_prop("emoji-data.txt", "Extended_Pictographic");
    for (char32_t c = 0; c <= 0x10FFFF; ++c)
    {
        if (ep[c])
        {
            TESTX(expected[c] == 0); // Extended_Pictographic never overlaps Grapheme_Cluster_Break values
            expected[c] = 14;
        }
    }

    // InCB values are in DerivedCoreProperties.txt as "0915..0939 ; InCB; Consonant"
    std::vector<std::uint32_t> incb(0x110000, 0);
    std::size_t count_incb = 0;
    test_width_parse_file("DerivedCoreProperties.txt", [&](char32_t first, char32_t last, const std::string& value) {
        const std::vector<std::string> w = test_ucd_split(value);
        if (w.size() != 2 || w[0] != "InCB;")
            return;
        std::uint32_t v = 0;
        if      (w[1] == "Linker")    v = 1;
        else if (w[1] == "Consonant") v = 2;
        else if (w[1] == "Extend")    v = 3;
        else TESTX(false);
        for (char32_t c = first; c <= last; ++c)
            incb[c] = v;
        ++count_incb;
    });
    TESTX(count_incb > 0);

    using namespace una::detail;
    for (char32_t c = 0; c <= 0x10FFFF; ++c)
    {
        const type_codept raw = stages_segment_grapheme_prop(c);
        TESTX(segment_grapheme_prop(raw) == expected[c]);
        TESTX(segment_grapheme_prop_inCB(raw) == incb[c]);
    }

    return true;
}
#endif // UNI_ALGO_DISABLE_SEGMENT_GRAPHEME

#ifndef UNI_ALGO_DISABLE_SEGMENT_WORD
bool test_ucd_segment_word_prop()
{
    std::vector<std::uint32_t> expected = test_ucd_enum_prop("WordBreakProperty.txt", {
        {"CR", 1}, {"LF", 2}, {"Newline", 3}, {"Extend", 4}, {"ZWJ", 5}, {"Format", 6},
        {"Single_Quote", 7}, {"Double_Quote", 8}, {"MidNumLet", 9}, {"MidLetter", 10}, {"MidNum", 11},
        {"ExtendNumLet", 12}, {"WSegSpace", 13}, {"Numeric", 14}, {"ALetter", 15}, {"Hebrew_Letter", 16},
        {"Katakana", 18}, {"Regional_Indicator", 21}});

    // The library adds word kinds for code points that are Other in WordBreakProperty.txt,
    // in this order: Ideographic, then Hiragana script, then Alphabetic
    const std::vector<bool> ideographic = test_ucd_binary_prop("PropList.txt", "Ideographic");
    const std::vector<bool> hiragana = test_ucd_binary_prop("Scripts.txt", "Hiragana");
    const std::vector<bool> alphabetic = test_ucd_binary_prop("DerivedCoreProperties.txt", "Alphabetic");
    const std::vector<bool> ep = test_ucd_binary_prop("emoji-data.txt", "Extended_Pictographic");
    for (char32_t c = 0; c <= 0x10FFFF; ++c)
    {
        if (expected[c] == 0 && ideographic[c]) expected[c] = 20;
        if (expected[c] == 0 && hiragana[c])    expected[c] = 19;
        if (expected[c] == 0 && alphabetic[c])  expected[c] = 17;
    }

    using namespace una::detail;
    for (char32_t c = 0; c <= 0x10FFFF; ++c)
    {
        const type_codept raw = stages_segment_word_prop(c);
        TESTX(segment_word_prop(raw) == expected[c]);
        TESTX(segment_word_prop_ext_pic(raw) == ep[c]);
    }

    return true;
}
#endif // UNI_ALGO_DISABLE_SEGMENT_WORD

#ifndef UNI_ALGO_DISABLE_SEGMENT_SENTENCE
bool test_ucd_segment_sentence_prop()
{
    const std::vector<std::uint32_t> expected = test_ucd_enum_prop("SentenceBreakProperty.txt", {
        {"CR", 1}, {"LF", 2}, {"Sep", 3}, {"Extend", 4}, {"Format", 5}, {"Sp", 6}, {"Lower", 7},
        {"Upper", 8}, {"OLetter", 9}, {"Numeric", 10}, {"ATerm", 11}, {"SContinue", 12},
        {"STerm", 13}, {"Close", 14}});

    for (char32_t c = 0; c <= 0x10FFFF; ++c)
        TESTX(una::detail::stages_segment_sentence_prop(c) == expected[c]);

    return true;
}
#endif // UNI_ALGO_DISABLE_SEGMENT_SENTENCE

#ifndef UNI_ALGO_DISABLE_SEGMENT_LINE_BREAK
bool test_ucd_segment_line_break_prop()
{
    // Values after the default resolution of LB1 (AI, SG, XX -> AL; CJ -> NS; SA -> CM or AL),
    // SA and QU are resolved below because they depend on General_Category
    const std::uint32_t SA = 100;
    const std::uint32_t QU = 101;
    const std::vector<std::uint32_t> lb = test_ucd_enum_prop("LineBreak.txt", {
        {"AL", 0}, {"AI", 0}, {"SG", 0}, {"XX", 0}, {"SA", SA}, {"BK", 1}, {"CR", 2}, {"LF", 3}, {"NL", 4},
        {"SP", 5}, {"ZW", 6}, {"CM", 7}, {"ZWJ", 8}, {"WJ", 9}, {"GL", 10}, {"EX", 11}, {"CL", 12},
        {"CP", 13}, {"SY", 14}, {"OP", 15}, {"QU", QU}, {"IS", 19}, {"NS", 20}, {"CJ", 20}, {"B2", 21},
        {"CB", 22}, {"HY", 23}, {"HH", 24}, {"BA", 25}, {"BB", 26}, {"HL", 27}, {"IN", 28}, {"NU", 29},
        {"PR", 30}, {"PO", 31}, {"ID", 32}, {"EB", 33}, {"EM", 34}, {"JL", 35}, {"JV", 36}, {"JT", 37},
        {"H2", 38}, {"H3", 39}, {"AK", 40}, {"AP", 41}, {"AS", 42}, {"VF", 43}, {"VI", 44}, {"RI", 45}});

    const std::vector<bool> ep = test_ucd_binary_prop("emoji-data.txt", "Extended_Pictographic");

    // East_Asian_Width F, W, H including the ranges that default to W
    std::vector<bool> east_asian(0x110000, false);
    for (char32_t c = 0x3400; c <= 0x4DBF; ++c) east_asian[c] = true;
    for (char32_t c = 0x4E00; c <= 0x9FFF; ++c) east_asian[c] = true;
    for (char32_t c = 0xF900; c <= 0xFAFF; ++c) east_asian[c] = true;
    for (char32_t c = 0x20000; c <= 0x2FFFD; ++c) east_asian[c] = true;
    for (char32_t c = 0x30000; c <= 0x3FFFD; ++c) east_asian[c] = true;
    test_width_parse_file("EastAsianWidth.txt", [&](char32_t first, char32_t last, const std::string& value) {
        for (char32_t c = first; c <= last; ++c)
            east_asian[c] = (value == "F" || value == "W" || value == "H");
    });

    using gc = una::codepoint::general_category;
    for (char32_t c = 0; c <= 0x10FFFF; ++c)
    {
        const gc g = una::codepoint::get_general_category(c);

        std::uint32_t expected = lb[c];
        if (expected == SA)
            expected = (g == gc::Mn || g == gc::Mc) ? 7 : 0;
        else if (expected == QU)
            expected = (g == gc::Pi) ? 17 : (g == gc::Pf) ? 18 : 16;

        if (east_asian[c])
            expected |= 0x40;
        if (ep[c] && g == gc::Cn)
            expected |= 0x80;
        if (c == 0x25CC)
            expected |= 0x100; // Added at runtime for LB28a

        TESTX(una::detail::segment_line_break_prop(c) == expected);
    }

    return true;
}
#endif // UNI_ALGO_DISABLE_SEGMENT_LINE_BREAK

#endif // TEST_MODE_WITHOUT_UNICODE_TEST_FILES

## API Reference

The uni-algo library API consists of the following parts:
- **[src/data.cpp](#anchor-data)**
- **[uni_algo/all.h](#anchor-all)**
- **[uni_algo/version.h](#anchor-version)** - version
- **[uni_algo/config.h](#anchor-config)** - configuration
- **[uni_algo/conv.h](#anchor-conv)** - conversion functions
- **[uni_algo/case.h](#anchor-case)** - case functions
- **[uni_algo/locale.h](#anchor-locale)** - locale class
- **[uni_algo/norm.h](#anchor-norm)** - normalization functions
- **[uni_algo/ranges.h](#anchor-ranges)** - basic ranges
- **[uni_algo/ranges_conv.h](#anchor-ranges-conv)** - conversion ranges
- **[uni_algo/ranges_norm.h](#anchor-ranges-norm)** - normalization ranges
- **[uni_algo/ranges_grapheme.h](#anchor-ranges-grapheme)** - grapheme ranges
- **[uni_algo/ranges_word.h](#anchor-ranges-word)** - word ranges
- **[uni_algo/ranges_sentence.h](#anchor-ranges-sentence)** - sentence ranges
- **[uni_algo/ranges_line_break.h](#anchor-ranges-line-break)** - line break ranges
- **[uni_algo/script.h](#anchor-script)** - code point script property
- **[uni_algo/prop.h](#anchor-prop)** - code point properties
- **[uni_algo/width.h](#anchor-width)** - display width
- **[other classes](#anchor-other)**

Things that are not listed in this file:
- Functions and ranges that work with UTF end with `utf8` and `utf16` only UTF-8 functions and ranges are listed
- Range views come in pairs for example: `una::ranges::utf8_view` / `una::views::utf8` only second one is listed

---

<a id="anchor-data"></a>
#### `src/data.cpp`

The only file that you need to compile.<br>
Contains Unicode data tables.

If you are using a package manager<br>
or header-only version then ignore this file.

---

<a id="anchor-all"></a>
#### `uni_algo/all.h`

Includes all enabled modules.

---

<a id="anchor-version"></a>
#### `uni_algo/version.h` - version (header-only)

Provides information about the library version and Unicode version.<br>
See comments inside the file for more info.

---

<a id="anchor-config"></a>
#### `uni_algo/config.h` - configuration

See comments inside the file for more info.

---

<a id="anchor-conv"></a>
#### `uni_algo/conv.h` - conversion functions (header-only)

```
una::utf8to16 - convert a string from UTF-8 to UTF-16
una::utf16to8
una::utf8to32
una::utf32to8
una::utf16to32
una::utf32to16

una::is_valid_utf8 - check if UTF-8 string is well-formed
una::is_valid_utf16
una::is_valid_utf32
```

The same functions but when end with `u`<br>
then output `std::u8string` / `std::u16string` / `std::u32string`<br>
instead of `std::string` / `std::wstring`

The same functions but from `una::strict` namespace<br>
then strict conversion instead of lenient.

Validation and strict functions support `una::error` that<br>
can be used to find out the position where an error occured.

`una::is_valid_utf8` checks strings of 32 bytes and longer with SIMD instructions:
AVX2 on x86-64 when the CPU supports it (detected at run time), NEON on AArch64.
Shorter strings, other CPUs and constant evaluation use the portable code. The results,
including the error position, are always the same. Define `UNI_ALGO_DISABLE_SIMD` to use
the portable code only. The method is from J. Keiser and D. Lemire,
[Validating UTF-8 In Less Than One Instruction Per Byte](https://arxiv.org/abs/2010.03090) (2021).

---

<a id="anchor-case"></a>
#### `uni_algo/case.h` - case functions (requeries src/data.cpp)

```
una::cases::to_lowercase_utf8 - convert a string to lower case
una::cases::to_uppercase_utf8 - upper case
una::cases::to_titlecase_utf8 - title case
una::cases::to_casefold_utf8  - case folding

una::caseless::compare_utf8 - case insensitive comparison
una::caseless::collate_utf8 - collation
una::caseless::find_utf8    - search

una::casesens::compare_utf8 - case sensitive comparison
una::casesens::collate_utf8 - collation
una::casesens::find_utf8    - search
```

Lower, upper, title case support `una::locale`<br>
Case folding is always locale-independent and<br>
others are based on Default Case Matching and always locale-independent too.<br>
Find functions return result in `una::found` class.

---

<a id="anchor-locale"></a>
#### `uni_algo/locale.h` - locale class (requeries src/data.cpp)

```
una::locale::system - get system locale (static function)

una::locale class functions:

is_empty     - check if locale is empty
to_string    - output locale to a string
get_language - get language subtag
get_script   - get script subtag
get_region   - get region subtag

subtag classes:

una::locale::language - language subtag
una::locale::script   - script subtag
una::locale::region   - region subtag
```

You can treat subtag classes the same as enum classes with a bit different syntax:<br>
`una::locale::language{"en"}` instead of `una::locale::language::en`<br>
They are constexpr so it's possible to use them in all places<br>
where enum classes can be used for example in switch case.

---

<a id="anchor-norm"></a>
#### `uni_algo/norm.h` - normalization functions (requeries src/data.cpp)

```
una::norm::to_nfc_utf8 - normalize a string to NFC
una::norm::to_nfd_utf8
una::norm::to_nfkc_utf8
una::norm::to_nfkd_utf8
una::norm::is_nfc_utf8 - detect if a string is NFC normalized
una::norm::is_nfd_utf8
una::norm::is_nfkc_utf8
una::norm::is_nfkd_utf8
una::norm::to_unaccent_utf8 - remove all accents and normalize a string to NFC
```

Normalization detection functions support `una::error`<br>
that can be used to get extended error information.

The detection functions are quick checks based on the Quick_Check properties
([UAX #15](https://unicode.org/reports/tr15/#Detecting_Normalization_Forms)), so:
- `true` is always reliable: the string is normalized.
- For `is_nfc` and `is_nfkc`, `false` means "not known to be normalized". A string that contains
a code point with NFC_Quick_Check=Maybe or NFKC_Quick_Check=Maybe (mostly combining marks that can
compose with the character before them, for example `"x\u0301"`) returns `false` even if it is
normalized. If you need an exact answer, compare the string with the result of `to_nfc`/`to_nfkc`,
or just normalize it.
- For `is_nfd` and `is_nfkd` the answer is exact, these forms have no Maybe values.
- All of them return `false` for ill-formed UTF and for text that is not in the Stream-Safe Text Format
(more than 30 non-starters in a row), with `una::error` you can tell these cases apart.

---

<a id="anchor-ranges"></a>
#### `uni_algo/ranges.h` - basic ranges (header-only)

```
una::views::reverse   - always use this instead of std::views::reverse
una::views::filter    - similar to std::views::filter
una::views::transform - similar to std::views::transform
una::views::drop      - similar to std::views::drop
una::views::take      - similar to std::views::take
```

---

<a id="anchor-ranges-conv"></a>
#### `uni_algo/ranges_conv.h` - conversion ranges (header-only)

```
una::views::utf8 - requires integral UTF-8 range produces char32_t range

una::ranges::to_utf8<type>() - requires char32_t range produces type range
una::ranges::to_utf8_reserve<type>(n) - same as previous but with reserve(n) call
```

---

<a id="anchor-ranges-norm"></a>
#### `uni_algo/ranges_norm.h` - normalization ranges (requeries src/data.cpp)

```
una::views::norm::nfc - requires char32_t range produces char32_t NFC normalized range
una::views::norm::nfd
una::views::norm::nfkc
una::views::norm::nfkd
```

---

<a id="anchor-ranges-grapheme"></a>
#### `uni_algo/ranges_grapheme.h` - grapheme ranges (requeries src/data.cpp)

```
una::views::grapheme::utf8 - requires integral UTF-8 range produces UTF-8 std::string_view subranges of graphemes
```

The algorithm uses [UAX #29: Unicode Text Segmentation -> Grapheme Cluster Boundary Rules](https://unicode.org/reports/tr29/#Grapheme_Cluster_Boundaries)<br>
The grapheme range supports cursor. For details see [doc/CURSOR.md](CURSOR.md)

Going forward through a contiguous UTF-8 range (`std::string`, `std::string_view`, `std::vector<char>`
and such) finds the boundaries 64 bytes at a time with SIMD instructions: AVX-512 (VBMI2) or AVX2 on x86-64,
whichever the CPU supports (detected at run time), and NEON on AArch64. The text must be at least 72 bytes
from the current position for this; ill-formed UTF-8, Prepend, Regional_Indicator and Hangul L/V/T characters
and constant evaluation use the portable code. The results are always the same.
Define `UNI_ALGO_DISABLE_SIMD` to use the portable code only.

---

<a id="anchor-ranges-word"></a>
#### `uni_algo/ranges_word.h` - word ranges (requeries src/data.cpp)

```
una::views::word::utf8 - requires integral UTF-8 range produces UTF-8 std::string_view subranges of words
una::views::word_only::utf8

word properties (iterator of word view provides these functions):

is_word             - excludes punctuation, new lines, spaces, and emojis (word_only view uses this property)
is_word_letter      - includes only words that contain letters (excludes kana, ideographic and numbers)
is_word_number      - includes only numbers
is_word_kana        - includes only kana (hiragana and katakana)
is_word_ideographic - includes only ideographic (hanzi, kanji, hanja etc.)
is_emoji            - includes only emojis
is_punctuation      - includes only punctuation
is_segspace         - includes only spaces
is_newline          - includes only new lines
```

The algorithm uses [UAX #29: Unicode Text Segmentation -> Word Boundary Rules](https://unicode.org/reports/tr29/#Word_Boundaries)<br>
`word_only` is a special case of UAX #29 that takes only words and skips all punctuation and such.<br>
The word range supports cursor. For details see [doc/CURSOR.md](CURSOR.md)

---

<a id="anchor-ranges-sentence"></a>
#### `uni_algo/ranges_sentence.h` - sentence ranges (requeries src/data.cpp)

```
una::views::sentence::utf8 - requires integral UTF-8 range produces UTF-8 std::string_view subranges of sentences
```

The algorithm uses [UAX #29: Unicode Text Segmentation -> Sentence Boundary Rules](https://unicode.org/reports/tr29/#Sentence_Boundaries)
without tailoring, so the results are the same as other implementations of the default rules
(it passes SentenceBreakTest.txt in both directions).<br>
A sentence includes the spaces and the line break after it, for example `"Hello. World.\n"` is `"Hello. "` and `"World.\n"`.<br>
Note that the default rules do not know about abbreviations: `"Mr. Smith"` is two sentences
because a full stop followed by a space and an uppercase letter always ends a sentence,
while `"etc. and"` is one sentence because the next word starts with a lowercase letter.<br>
The sentence range supports cursor. For details see [doc/CURSOR.md](CURSOR.md)

---

<a id="anchor-ranges-line-break"></a>
#### `uni_algo/ranges_line_break.h` - line break ranges (requeries src/data.cpp)

```
una::views::line_break::utf8 - requires integral UTF-8 range produces UTF-8 std::string_view subranges between line break opportunities
una::views::line_break::utf16 - requires integral UTF-16 range produces UTF-16 std::u16string_view subranges between line break opportunities
```

The iterator of the range has the function `is_mandatory_break()` that returns true
if the segment ends with a mandatory break, that is with a line break character (BK, CR, LF, CR LF, NL in UAX #14).
The last segment of the text returns false unless it ends with such character.

The algorithm uses [UAX #14: Unicode Line Breaking Algorithm](https://unicode.org/reports/tr14/)
with the default behaviour and without tailoring, so the results are the same as other implementations
of the default algorithm (it passes LineBreakTest.txt in both directions and with a cursor at every position).<br>
A segment includes the spaces after it, so `"Hello world"` is `"Hello "` and `"world"`.
Spaces never start a segment because the algorithm never breaks before a space.<br>
The tailorable parts of UAX #14 use their default behaviour:
- LB1: AI, SG and XX are treated as AL, CJ (small kana and similar) as NS (the "normal" style of
Japanese and Chinese line breaking, not the "strict" one), SA (Thai, Lao, Khmer, Myanmar and other scripts
that are written without spaces) as CM if General_Category is Mn or Mc and as AL otherwise.
- Dictionary or other language-specific breaking inside words is not implemented, as in the default
algorithm, so text in Thai, Lao, Khmer or Myanmar breaks only at spaces and other punctuation.
ICU uses dictionaries for these scripts, so its results differ there.
- Korean breaks between any two Hangul syllables like Chinese and Japanese ideographs because
that is the default. If you need to break Korean text only at spaces ("keep-all" style),
use segments from this range and join the segments that end with a Hangul syllable and start with another one.
- No tailoring for numbers, URLs, e-mail addresses, hyphenation and so on.

The line break range supports cursor. For details see [doc/CURSOR.md](CURSOR.md)

---

<a id="anchor-script"></a>
#### `uni_algo/script.h` - code point script property (requeries src/data.cpp)

```
una::codepoint::get_script - get code point script property
una::codepoint::has_script - check if a code point has script extensions property
```
The functions use `una::locale::script` class for script property and `char32_t` for code point.<br>
Example: `assert(una::codepoint::get_script(U'W') == una::locale::script{"Latn"})`<br>
The algorithm uses [UAX #24: Unicode Script Property](https://www.unicode.org/reports/tr24)<br>
List of all scripts: https://en.wikipedia.org/wiki/Script_(Unicode)#List_of_scripts_in_Unicode

---

<a id="anchor-prop"></a>
#### `uni_algo/prop.h` - code point properties (requeries src/data.cpp)

The documentation contains links to:<br>
Unicode character database: https://www.unicode.org/reports/tr44 <br>
and Unicode glossary: https://www.unicode.org/glossary <br>
for better understanding what these functions do.<br>
All these functions work with code point `char32_t` <br>
functions that end with `u32` return result in `std::u32string`

<pre><code>una::codepoint::max_value        - the last possible code point U+10FFFF
una::codepoint::total_number     - total number of code points 0x110000
una::codepoint::replacement_char - REPLACEMENT CHARACTER U+FFFD

una::codepoint::is_valid         - check if valid <a href="https://www.unicode.org/glossary/#code_point">code point</a>
una::codepoint::is_valid_scalar  - check if valid <a href="https://www.unicode.org/glossary/#unicode_scalar_value">scalar value</a>

una::codepoint::is_alphabetic    - <a href="https://www.unicode.org/reports/tr44/#Alphabetic">Alphabetic</a>
una::codepoint::is_numeric       - <a href="https://www.unicode.org/reports/tr44/#General_Category_Values">General_Category</a>=Number
una::codepoint::is_alphanumeric  - <a href="https://www.unicode.org/reports/tr44/#Alphabetic">Alphabetic</a> or <a href="https://www.unicode.org/reports/tr44/#General_Category_Values">General_Category</a>=Number
una::codepoint::is_whitespace    - <a href="https://www.unicode.org/reports/tr44/#White_Space">White_Space</a>

una::codepoint::is_reserved      - <a href="https://www.unicode.org/glossary/#reserved_code_point">reserved code point</a>
una::codepoint::is_noncharacter  - <a href="https://www.unicode.org/glossary/#noncharacter">noncharacter</a>
una::codepoint::is_control       - <a href="https://www.unicode.org/glossary/#control_codes">control codes</a>
una::codepoint::is_surrogate     - <a href="https://www.unicode.org/glossary/#surrogate_code_point">surrogate code point</a>
una::codepoint::is_supplementary - <a href="https://www.unicode.org/glossary/#supplementary_code_point">supplementary code point</a>
una::codepoint::is_private_use   - <a href="https://www.unicode.org/glossary/#private_use_code_point">private use code point</a>

class una::codepoint::prop       - provides <a href="https://www.unicode.org/reports/tr44/#General_Category_Values">General_Category</a> and <a href="https://www.unicode.org/glossary/#code_point_type">code point type</a> functions

enum una::codepoint::general_category - provides <a href="https://www.unicode.org/reports/tr44/#General_Category_Values">General_Category</a> values
una::codepoint::get_general_category  - get <a href="https://www.unicode.org/reports/tr44/#General_Category_Values">General_Category</a> value

enum una::codepoint::east_asian_width - provides <a href="https://www.unicode.org/reports/tr11/#ED1">East_Asian_Width</a> values (N, A, H, W, F, Na)
una::codepoint::get_east_asian_width  - get <a href="https://www.unicode.org/reports/tr11/#ED1">East_Asian_Width</a> value

una::codepoint::is_emoji                 - <a href="https://www.unicode.org/reports/tr51/#Emoji_Properties">Emoji</a>
una::codepoint::is_emoji_presentation    - <a href="https://www.unicode.org/reports/tr51/#Emoji_Properties">Emoji_Presentation</a>
una::codepoint::is_emoji_modifier        - <a href="https://www.unicode.org/reports/tr51/#Emoji_Properties">Emoji_Modifier</a>
una::codepoint::is_emoji_modifier_base   - <a href="https://www.unicode.org/reports/tr51/#Emoji_Properties">Emoji_Modifier_Base</a>
una::codepoint::is_emoji_component       - <a href="https://www.unicode.org/reports/tr51/#Emoji_Properties">Emoji_Component</a>
una::codepoint::is_extended_pictographic - <a href="https://www.unicode.org/reports/tr51/#Emoji_Properties">Extended_Pictographic</a>

una::codepoint::is_default_ignorable - <a href="https://www.unicode.org/reports/tr44/#Default_Ignorable_Code_Point">Default_Ignorable_Code_Point</a>
una::codepoint::is_math              - <a href="https://www.unicode.org/reports/tr44/#Math">Math</a>
una::codepoint::is_ideographic       - <a href="https://www.unicode.org/reports/tr44/#Ideographic">Ideographic</a>
una::codepoint::is_dash              - <a href="https://www.unicode.org/reports/tr44/#Dash">Dash</a>
una::codepoint::is_quotation_mark    - <a href="https://www.unicode.org/reports/tr44/#Quotation_Mark">Quotation_Mark</a>
una::codepoint::is_hex_digit         - <a href="https://www.unicode.org/reports/tr44/#Hex_Digit">Hex_Digit</a> (includes fullwidth forms)

<i>other modules can provide more properties they are listed below</i>

<b>uni_algo/case.h</b>

una::codepoint::is_lowercase        - <a href="https://www.unicode.org/reports/tr44/#Lowercase">Lowercase</a>
una::codepoint::is_uppercase        - <a href="https://www.unicode.org/reports/tr44/#Uppercase">Uppercase</a>

una::codepoint::to_simple_lowercase - performs <a href="https://unicode.org/reports/tr44/#Simple_Lowercase_Mapping">Simple_Lowercase_Mapping</a> on a code point
una::codepoint::to_simple_uppercase - <a href="https://www.unicode.org/reports/tr44/#Simple_Uppercase_Mapping">Simple_Uppercase_Mapping</a>
una::codepoint::to_simple_titlecase - <a href="https://www.unicode.org/reports/tr44/#Simple_Titlecase_Mapping">Simple_Titlecase_Mapping</a>
una::codepoint::to_simple_casefold  - <a href="https://www.unicode.org/reports/tr44/#Simple_Case_Folding">Simple_Case_Folding</a>

una::codepoint::to_lowercase_u32    - performs full <a href="https://unicode.org/reports/tr44/#Lowercase_Mapping">Lowercase_Mapping</a> on a code point
una::codepoint::to_uppercase_u32    - <a href="https://www.unicode.org/reports/tr44/#Uppercase_Mapping">Uppercase_Mapping</a>
una::codepoint::to_titlecase_u32    - <a href="https://www.unicode.org/reports/tr44/#Titlecase_Mapping">Titlecase_Mapping</a>
una::codepoint::to_casefold_u32     - <a href="https://www.unicode.org/reports/tr44/#Case_Folding">Case_Folding</a>

class una::codepoint::prop_case     - provides <a href="https://www.unicode.org/reports/tr44/#Cased">Cased</a>, <a href="https://www.unicode.org/reports/tr44/#Case_Ignorable">Case_Ignorable</a> and <a href="https://www.unicode.org/reports/tr44/#Soft_Dotted">Soft_Dotted</a> functions

<b>uni_algo/norm.h</b>

una::codepoint::to_decompose_u32        - full canonical decomposition
una::codepoint::to_decompose_compat_u32 - full compatibility decomposition

una::codepoint::to_compose              - composes two code points

class una::codepoint::prop_norm         - provides <a href="https://www.unicode.org/reports/tr44/#Canonical_Combining_Class_Values">Canonical_Combining_Class</a> and <a href="https://www.unicode.org/reports/tr44/#QC_Values_Table">Quick_Check</a> functions
</code></pre>

---

<a id="anchor-width"></a>
#### `uni_algo/width.h` - display width (requeries src/data.cpp)

Requires Code Point Properties and Grapheme segmentation modules.

```
una::display_width_utf8      - the number of columns a string takes in a terminal or in a monospaced font
una::codepoint::display_width - the number of columns a code point takes: 0, 1 or 2

enum una::ambiguous_width     - narrow (default) or wide, how many columns East_Asian_Width=A code points take
```

Libraries and terminals do not agree on display width, so these are the exact rules.

A code point takes:
- 0 columns: General_Category Mn, Me, Cc, Zl, Zp and Cf (except
  [Prepended_Concatenation_Mark](https://www.unicode.org/reports/tr44/#Prepended_Concatenation_Mark) such as U+0600),
  [Default_Ignorable_Code_Point](https://www.unicode.org/reports/tr44/#Default_Ignorable_Code_Point)
  (except SOFT HYPHEN U+00AD and HANGUL CHOSEONG FILLER U+115F), and Hangul jamo vowels and trailing consonants
  (Hangul_Syllable_Type V and T, they join the preceding leading consonant)
- 2 columns: [East_Asian_Width](https://www.unicode.org/reports/tr11/) W or F, this includes CJK, Hangul syllables,
  fullwidth forms and emoji with Emoji_Presentation=Yes
- 1 or 2 columns: East_Asian_Width A (ambiguous), 1 by default, 2 with `una::ambiguous_width::wide`
  for legacy East Asian fonts and terminals that are set to show them wide
- 1 column: everything else, including spacing marks (Mc) and unassigned code points.
  Unassigned code points in the CJK blocks and in planes 2 and 3 take 2 columns (EastAsianWidth.txt defaults)

Control characters (TAB, LF etc.) take 0 columns. If your text can contain them, decide how to show them first.

A string is split into extended grapheme clusters ([UAX #29](https://unicode.org/reports/tr29/#Grapheme_Cluster_Boundaries))
and a cluster takes the sum of the widths of its code points, except for emoji
([UTS #51](https://www.unicode.org/reports/tr51/)):
- a cluster that starts with an Emoji=Yes code point and contains VARIATION SELECTOR-16 (U+FE0F)
  takes 2 columns (U+2764 U+FE0F, keycaps like U+0031 U+FE0F U+20E3)
- a cluster that starts with an Emoji=Yes code point and contains VARIATION SELECTOR-15 (U+FE0E)
  takes 1 column (text presentation)
- a cluster that starts with an Extended_Pictographic code point takes the width of its widest code point,
  so emoji ZWJ sequences, emoji with skin tone modifiers and tag sequences take 2 columns
- a pair of Regional_Indicator code points (a flag) takes 2 columns, a single one takes 1 column

Ill-formed UTF-8 or UTF-16 is treated as U+FFFD that takes 1 column (it is East_Asian_Width A, so 2 with `wide`).

Every fully-qualified and minimally-qualified emoji in emoji-test.txt takes 2 columns.
The width of a code point is the same as `wcwidth()` of the Python [wcwidth](https://github.com/jquast/wcwidth) package
(0.9.5, Unicode 18.0.0) except for control characters (-1 there), surrogates (0 there), spacing marks (0 there),
single Regional_Indicator (2 there) and 8 unassigned code points in the Hangul Jamo Extended-B block (0 there).
For strings the result matches `wcwidth.width()` for 99.95% of the grapheme clusters in the benchmark texts,
the difference is that wcwidth counts an Indic conjunct of three or more consonants as 2 columns.

Example:
```cpp
assert(una::display_width_utf8("Hello") == 5);
assert(una::display_width_utf8("\u4E16\u754C") == 4); // CJK
assert(una::display_width_utf8("e\u0301") == 1); // e + COMBINING ACUTE ACCENT
assert(una::display_width_utf8("\U0001F468\u200D\U0001F469\u200D\U0001F467") == 2); // Family emoji
assert(una::display_width_utf8("\u00B1") == 1);
assert(una::display_width_utf8("\u00B1", una::ambiguous_width::wide) == 2);
```

---

<a id="anchor-other"></a>
#### `other classes`

```
class una::error    - error status, used by validation functions
class una::found    - search result, used by find functions
class una::sentinel - sentinel, used by ranges
```

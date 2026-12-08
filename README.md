<h1 align="center">uni-algo</h1>

<p align="center">
<b>Fast, safe Unicode for C++17, with no dependencies.</b><br>
Conversion, normalization, case mapping, text segmentation and display width, all in one small library.
</p>

<p align="center">
<a href="https://github.com/jhtrace/uni-algo/releases/tag/v1.7.0"><img alt="Version" src="https://img.shields.io/badge/Version-1.7.0-blue"></a>
<a href="https://www.unicode.org/versions/Unicode18.0.0/"><img alt="Unicode" src="https://img.shields.io/badge/Unicode-18.0.0-blue"></a>
<a href="https://en.wikipedia.org/wiki/C%2B%2B#Standardization"><img alt="Language" src="https://img.shields.io/badge/C%2B%2B-17/20/23-blue.svg"></a>
<a href="https://opensource.org/licenses/MIT"><img alt="License" src="https://img.shields.io/badge/License-Unlicense/MIT-darkorchid.svg"></a>
<a href="https://github.com/jhtrace/uni-algo/actions/workflows/linux.yml"><img alt="Linux" src="https://github.com/jhtrace/uni-algo/actions/workflows/linux.yml/badge.svg?branch=main"></a>
<a href="https://github.com/jhtrace/uni-algo/actions/workflows/windows.yml"><img alt="Windows" src="https://github.com/jhtrace/uni-algo/actions/workflows/windows.yml/badge.svg?branch=main"></a>
<a href="https://github.com/jhtrace/uni-algo/actions/workflows/macos.yml"><img alt="macOS" src="https://github.com/jhtrace/uni-algo/actions/workflows/macos.yml/badge.svg?branch=main"></a>
</p>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="bench/results/charts/overview-dark.svg">
  <img alt="How much faster uni-algo is than ICU, simdutf, utf8proc, cpp-unicodelib and libunicode for each operation (blue: uni-algo faster, orange: the other library faster)" src="bench/results/charts/overview.svg">
</picture>

<sub>One run on a 4-core Xeon 2.3 GHz VM (AVX-512), GCC 13.3 -O3, 12 texts. Raw data, machine details, a second run
and how to reproduce: [Checking these numbers](bench/README.md#checking-these-numbers).</sub>

## Why uni-algo

- **Fast**: the fastest of the six libraries we measured at case mapping, segmentation and display width,
  for example 3x-4x faster than ICU at case mapping and word segmentation and 10x at grapheme clusters.
  ICU is faster at normalizing text that is already NFC (1.65x) and at NFD (1.1x), and simdutf at UTF-8 conversion.
  UTF-8 validation and grapheme clusters use SIMD (AVX2/AVX-512/NEON, chosen at run time): validation is close
  to simdutf (simdutf 1.03x-1.19x faster in three runs), and grapheme clusters are 2.3x faster than 1.5.0
  with AVX-512 and 1.8x with AVX2.
  [Benchmarks](bench/README.md)
- **Safe**: never produces ill-formed UTF-8/16/32 from any input, and follows the Unicode Standard exactly
  (Unicode 18.0, checked with the official test files).
- **Small**: only the C++ standard library; 228 KB for a program that normalizes and counts grapheme clusters.
- **Complete**: UTF-8/16/32 conversion, NFC/NFD/NFKC/NFKD, full case mapping and folding,
  grapheme / word / sentence / line break segmentation, display width and code point properties.
- **Easy**: works with `std::string` and friends, one line for most tasks, and ranges that work with the standard library.

## Quick start

```cmake
include(FetchContent)
FetchContent_Declare(uni-algo URL https://github.com/jhtrace/uni-algo/archive/v1.7.0.tar.gz)
FetchContent_MakeAvailable(uni-algo)
target_link_libraries(${PROJECT_NAME} PRIVATE uni-algo::uni-algo)
```

```cpp
std::string s = "Cafe\u0301 👩‍👩‍👧 Straße";

una::norm::to_nfc_utf8(s);                         // "Café 👩‍👩‍👧 Straße"
una::cases::to_uppercase_utf8(s);                  // "CAFÉ 👩‍👩‍👧 STRASSE"
una::caseless::compare_utf8("STRASSE", "straße");  // 0: equal ignoring case
una::display_width_utf8(s);                        // 14 columns in a terminal

for (std::string_view g : una::views::grapheme::utf8(s))
    std::cout << '[' << g << ']';  // [C][a][f][é][ ][👩‍👩‍👧][ ][S][t][r][a][ß][e]
```

Other ways to install and a full set of examples: [Usage](#usage) and [Examples](#examples) below.

## Usage

uni-algo needs C++17 or later and nothing else. CI tests it with GCC 10 to 14, Clang 13 to 18,
Apple Clang and MSVC. With MSVC, compile with `/utf-8` so that string literals like `"Straße"` are UTF-8.

### Add it to your project

<details open><summary><b>CMake FetchContent</b> (recommended)</summary>

```cmake
include(FetchContent)
FetchContent_Declare(uni-algo URL https://github.com/jhtrace/uni-algo/archive/v1.7.0.tar.gz)
FetchContent_MakeAvailable(uni-algo)

target_link_libraries(${PROJECT_NAME} PRIVATE uni-algo::uni-algo)
```

</details>

<details><summary><b>CMake add_subdirectory</b></summary>

Copy or add this repository as a Git submodule, then:

```cmake
add_subdirectory(external/uni-algo)
target_link_libraries(${PROJECT_NAME} PRIVATE uni-algo::uni-algo)
```

</details>

<details><summary><b>CMake find_package</b> (installed library)</summary>

```sh
cmake -S uni-algo -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
cmake --install build
```

```cmake
find_package(uni-algo CONFIG REQUIRED)
target_link_libraries(${PROJECT_NAME} PRIVATE uni-algo::uni-algo)
```

</details>

<details><summary><b>Header-only</b></summary>

With CMake, set `UNI_ALGO_HEADER_ONLY` before adding the library:

```cmake
set(UNI_ALGO_HEADER_ONLY ON CACHE INTERNAL "")
FetchContent_MakeAvailable(uni-algo)   # or add_subdirectory(...)
```

Without CMake, add `include/` to your include path and define `UNI_ALGO_STATIC_DATA`.
The header-only version can also be used in `constexpr` code (C++20).

</details>

<details><summary><b>Single header</b></summary>

Download `uni_algo.h` from the [latest release](https://github.com/jhtrace/uni-algo/releases/latest)
and include it. There is nothing else to compile or link:

```sh
curl -LO https://github.com/jhtrace/uni-algo/releases/latest/download/uni_algo.h
g++ -std=c++17 main.cpp   # main.cpp has #include "uni_algo.h"
```

It is the header-only version of the library in one file, generated from `include/` for every release
by [tools/single_include.py](tools/single_include.py) and tested in CI with the whole test suite.
`uni_algo_ext.h` also has the extensions (`uni_algo/ext`). The file is about 2.7 MB, mostly Unicode data,
so in a bigger project with many `.cpp` files one of the ways above builds faster.

</details>

<details><summary><b>Without a build system</b></summary>

Add `include/` to your include path and compile `src/data.cpp` (the Unicode data tables) together with your code:

```sh
g++ -std=c++17 -I uni-algo/include main.cpp uni-algo/src/data.cpp
```

</details>

<details><summary><b>vcpkg and Conan</b></summary>

The vcpkg port and the Conan recipe still install the original version 1.2.0 (Unicode 15.1),
without the fixes and features of this fork. Until they are updated, use one of the ways above.

</details>

More details, including options to leave out parts of the Unicode data: [doc/INSTALL.md](doc/INSTALL.md)

### Which header do I need?

Include `uni_algo/all.h` for everything, or only the parts you use:

| Header | What it gives you |
|---|---|
| `uni_algo/conv.h` | UTF-8/16/32 conversion and validation (header-only) |
| `uni_algo/case.h` | upper/lower/title case, case folding, case-insensitive compare, search and collation |
| `uni_algo/norm.h` | normalization: NFC, NFD, NFKC, NFKD, remove accents |
| `uni_algo/ranges_grapheme.h` | user-perceived characters (grapheme clusters) |
| `uni_algo/ranges_word.h` | words |
| `uni_algo/ranges_sentence.h` | sentences |
| `uni_algo/ranges_line_break.h` | line break opportunities for word wrap |
| `uni_algo/width.h` | display width in a terminal or monospaced font |
| `uni_algo/prop.h`, `uni_algo/script.h` | code point properties and scripts |
| `uni_algo/ranges.h`, `uni_algo/ranges_conv.h`, `uni_algo/ranges_norm.h` | ranges to combine steps in one pass |

Function names end with the encoding they work with: `_utf8` takes `std::string_view` (or `std::u8string_view`)
and `_utf16` takes `std::u16string_view`. Every function accepts any input and never produces
ill-formed UTF: invalid sequences become U+FFFD unless you use the `una::strict` versions.

## Examples

Every example below is compiled and run in CI, and its output is checked against the `// Output:` comment.
More examples: [doc/EXAMPLES.md](doc/EXAMPLES.md)

- [Convert and validate UTF-8, UTF-16 and UTF-32](#convert-and-validate-utf-8-utf-16-and-utf-32)
- [Change case](#change-case)
- [Compare and search ignoring case](#compare-and-search-ignoring-case)
- [Normalize text](#normalize-text)
- [Count and cut user-perceived characters](#count-and-cut-user-perceived-characters)
- [Split text into words](#split-text-into-words)
- [Split text into sentences](#split-text-into-sentences)
- [Wrap text to a width](#wrap-text-to-a-width)
- [Measure display width](#measure-display-width)
- [Code point properties and scripts](#code-point-properties-and-scripts)
- [Combine steps with ranges](#combine-steps-with-ranges)

### Convert and validate UTF-8, UTF-16 and UTF-32

```cpp
#include "uni_algo/conv.h"

// Lenient conversion never fails: broken input becomes U+FFFD (the replacement character)
std::u16string u16 = una::utf8to16u("Hello, 世界");
std::string    u8  = una::utf16to8(u"Te\xD800st");   // "\xD800" is a lone surrogate

std::cout << u16.size() << '\n';
std::cout << u8 << '\n';

// Strict conversion stops at the first error and tells you where it is
una::error error;
std::string strict = una::strict::utf16to8(u"Te\xD800st", error);
std::cout << (error ? "error at " + std::to_string(error.pos()) : "ok") << '\n';

// Validation (uses SIMD instructions for long strings)
std::cout << std::boolalpha << una::is_valid_utf8("Café") << ' '
          << una::is_valid_utf8("Caf\xC3") << '\n';

// Output:
// 9
// Te�st
// error at 2
// true false
```

### Change case

Full Unicode case mapping, so one character can become several (`ß` becomes `SS`).
Upper, lower and title case take an optional locale for language-specific rules.

```cpp
#include "uni_algo/case.h"

std::cout << una::cases::to_uppercase_utf8("Straße") << '\n';
std::cout << una::cases::to_lowercase_utf8("ДВА") << '\n';
std::cout << una::cases::to_titlecase_utf8("teMPuS eDAX reRuM") << '\n';
std::cout << una::cases::to_casefold_utf8("Ligature ﬃ") << '\n';

// Language rules: Turkish dotted İ, Greek accents, Dutch IJ
std::cout << una::cases::to_uppercase_utf8("istanbul", una::locale("tr")) << '\n';
std::cout << una::cases::to_uppercase_utf8("Ἀριστοτέλης", una::locale("el")) << '\n';
std::cout << una::cases::to_titlecase_utf8("ijsland", una::locale("nl")) << '\n';

// Output:
// STRASSE
// два
// Tempus Edax Rerum
// ligature ffi
// İSTANBUL
// ΑΡΙΣΤΟΤΕΛΗΣ
// IJsland
```

### Compare and search ignoring case

```cpp
#include "uni_algo/case.h"

// Compare and search without caring about case (full case folding: ß matches SS)
std::cout << una::caseless::compare_utf8("STRASSE", "straße") << '\n';

una::found found = una::caseless::find_utf8("Visit the STRASSE museum", "straße");
if (found)
    std::cout << "found at " << found.pos() << ".." << found.end_pos() << '\n';

// Output:
// 0
// found at 10..17
```

### Normalize text

The same text can be written with different code points. Normalize it before you compare, store or index it.

```cpp
#include "uni_algo/norm.h"

std::string decomposed = "Cafe\u0301";   // e + COMBINING ACUTE ACCENT
std::string composed   = "Caf\u00E9";    // é as one code point

// They look the same but are different bytes, so normalize before comparing or storing
std::cout << (decomposed == composed) << ' '
          << (una::norm::to_nfc_utf8(decomposed) == composed) << '\n';

std::cout << una::norm::to_nfd_utf8(composed).size() << ' '
          << una::norm::to_nfc_utf8(decomposed).size() << '\n';

// NFKC also folds compatibility characters, useful for identifiers and search
std::cout << una::norm::to_nfkc_utf8("ﬁle №⑤ ＡＢＣ") << '\n';

// Remove all accents
std::cout << una::norm::to_unaccent_utf8("Crème brûlée, Ångström") << '\n';

// Output:
// 0 1
// 6 5
// file No5 ABC
// Creme brulee, Angstrom
```

### Count and cut user-perceived characters

`std::string::size()` counts bytes. Grapheme clusters are what a user sees as one character:
a letter with accents, an emoji with a skin tone, a flag or a family emoji.

```cpp
#include "uni_algo/ranges_grapheme.h"

// A grapheme cluster is what a user sees as one character
std::string text = "e\u0301👍🏽🇰🇷👨‍👩‍👧";

std::size_t bytes = text.size();
std::size_t chars = 0;
for (std::string_view g : una::views::grapheme::utf8(text))
{
    std::cout << '[' << g << ']';
    ++chars;
}
std::cout << '\n' << bytes << " bytes, " << chars << " characters\n";

// Cut a string to at most 3 characters without breaking any of them
auto view = una::views::grapheme::utf8(text);
auto end = std::next(view.begin(), 3);
std::cout << std::string_view{text}.substr(0, static_cast<std::size_t>(end.begin() - text.begin())) << '\n';

// Output:
// [é][👍🏽][🇰🇷][👨‍👩‍👧]
// 37 bytes, 4 characters
// é👍🏽🇰🇷
```

### Split text into words

```cpp
#include "uni_algo/ranges_word.h"

std::string text = "Hello, world! 你好 3.14 😀";

// word_only skips spaces, punctuation and emoji
for (std::string_view word : una::views::word_only::utf8(text))
    std::cout << '[' << word << ']';
std::cout << '\n';

// The word view gives every segment and tells you what kind it is
auto words = una::views::word::utf8(text);
for (auto it = words.begin(); it != words.end(); ++it)
{
    if (it.is_word_number())
        std::cout << "number: " << *it << '\n';
    else if (it.is_emoji())
        std::cout << "emoji: " << *it << '\n';
}

// Output:
// [Hello][world][你][好][3.14]
// number: 3.14
// emoji: 😀
```

### Split text into sentences

The default Unicode rules do not know about abbreviations, so `"Mr. Smith"` is two sentences.

```cpp
#include "uni_algo/ranges_sentence.h"

std::string text = "Hello world. How are you?\nFine, thanks! It is 3.5 km away.";

for (std::string_view sentence : una::views::sentence::utf8(text))
    std::cout << '[' << sentence << "]\n";

// Output:
// [Hello world. ]
// [How are you?
// ]
// [Fine, thanks! ]
// [It is 3.5 km away.]
```

### Wrap text to a width

The line break view gives every place where a line may be broken (UAX #14), which also works for
CJK text that has no spaces. Combine it with the display width to wrap text in a terminal.

```cpp
#include "uni_algo/ranges_line_break.h"
#include "uni_algo/width.h"

// Wrap text to 20 columns: add segments to a line while they fit
std::string text = "Unicode line breaking works for English, 日本語のテキスト, and emoji 🎉 too.";
const std::size_t max_width = 20;

std::string line;
for (std::string_view segment : una::views::line_break::utf8(text))
{
    std::string candidate = line + std::string{segment};
    // Trailing spaces may hang past the edge, so measure without them
    std::string_view visible{candidate};
    visible = visible.substr(0, visible.find_last_not_of(' ') + 1);
    if (!line.empty() && una::display_width_utf8(visible) > max_width)
    {
        std::cout << '|' << line << "|\n";
        line = std::string{segment};
    }
    else
        line = candidate;
}
std::cout << '|' << line << "|\n";

// Output:
// |Unicode line |
// |breaking works for |
// |English, 日本語のテ|
// |キスト, and emoji 🎉 |
// |too.|
```

### Measure display width

The rules are written down in [doc/API.md](doc/API.md#anchor-width).

```cpp
#include "uni_algo/width.h"

// How many columns a string takes in a terminal (CJK and emoji take 2)
std::cout << una::display_width_utf8("Hello") << ' '
          << una::display_width_utf8("世界") << ' '
          << una::display_width_utf8("e\u0301") << ' '
          << una::display_width_utf8("👨‍👩‍👧") << ' '
          << una::display_width_utf8("±") << ' '
          << una::display_width_utf8("±", una::ambiguous_width::wide) << '\n';

// Pad columns in a table correctly
for (std::string name : {"Seoul", "서울", "東京", "Zürich"})
    std::cout << name << std::string(8 - una::display_width_utf8(name), ' ') << "|\n";

// Output:
// 5 4 1 2 1 2
// Seoul   |
// 서울    |
// 東京    |
// Zürich  |
```

### Code point properties and scripts

```cpp
#include "uni_algo/prop.h"
#include "uni_algo/case.h"
#include "uni_algo/script.h"

std::cout << std::boolalpha
          << una::codepoint::is_alphabetic(U'ж') << ' '
          << una::codepoint::is_numeric(U'٣') << ' '
          << una::codepoint::is_whitespace(U'\u3000') << ' '
          << una::codepoint::is_uppercase(U'Ω') << ' '
          << una::codepoint::is_emoji(U'😀') << '\n';

// General category: Lu = uppercase letter, Nd = decimal number, ...
std::cout << (una::codepoint::get_general_category(U'A') == una::codepoint::general_category::Lu) << '\n';

// Script (UAX #24)
std::cout << (una::codepoint::get_script(U'한') == una::locale::script{"Hang"}) << ' '
          << (una::codepoint::get_script(U'Ж') == una::locale::script{"Cyrl"}) << '\n';

// Script_Extensions: U+3001 IDEOGRAPHIC COMMA is used by Han, Hangul, Hiragana, ...
std::cout << una::codepoint::has_script(U'、', una::locale::script{"Hang"}) << '\n';

// Output:
// true true true true true
// true
// true true
// true
```

### Combine steps with ranges

Functions are the fastest way to do one step. Ranges do several steps in one pass without
temporary strings, and work with the standard library and C++20 ranges.

```cpp
#include "uni_algo/ranges.h"
#include "uni_algo/ranges_conv.h"
#include "uni_algo/ranges_norm.h"

// Ranges do several steps in one pass: UTF-8 -> NFD -> drop accents -> NFC -> UTF-8
// (in C++20 you can use std::views::filter instead of una::views::filter)
std::string text = "bótte bòtte";
std::string result = text
    | una::views::utf8
    | una::views::norm::nfd
    | una::views::filter([](char32_t c) { return c != 0x0300 && c != 0x0301; })
    | una::views::norm::nfc
    | una::ranges::to_utf8<std::string>();
std::cout << result << '\n';

// Walk code points backward
for (char32_t c : std::string_view{"a€😀"} | una::views::utf8 | una::views::reverse)
    std::cout << "U+" << std::hex << std::uppercase << static_cast<unsigned long>(c) << '\n';

// Output:
// botte botte
// U+1F600
// U+20AC
// U+61
```

## Documentation

| | |
|---|---|
| [Examples](doc/EXAMPLES.md) | every module with short code |
| [API reference](doc/API.md) | all functions and ranges |
| [Installation](doc/INSTALL.md) | CMake, vcpkg, header-only, manual |
| [Benchmarks](bench/README.md) | method, charts and numbers for every text |
| [Design](doc/DESIGN.md) | principles and the list of Unicode algorithms |
| [Changelog](CHANGELOG.md) | what changed in each version |

## About this fork

This is an actively maintained fork of [uni-algo/uni-algo](https://github.com/uni-algo/uni-algo),
which has not been updated since January 2024. It keeps the same API, the `una::` namespace and the license.
If the original project becomes active again, the changes here are meant to go back upstream.
All credit for the original design and implementation goes to the original author and contributors.
Bug reports, questions and pull requests are welcome in [issues](https://github.com/jhtrace/uni-algo/issues).
Please report security problems privately, see [SECURITY.md](SECURITY.md).

## License

Public Domain or MIT, choose whichever you want. See [LICENSE.md](LICENSE.md).

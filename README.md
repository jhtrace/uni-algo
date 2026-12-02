<h1 align="center">uni-algo</h1>

<p align="center">
<b>Fast, safe Unicode for C++17, with no dependencies.</b><br>
Conversion, normalization, case mapping, text segmentation and display width, all in one small library.
</p>

<p align="center">
<a href="https://github.com/jhtrace/uni-algo/releases/tag/v1.6.0"><img alt="Version" src="https://img.shields.io/badge/Version-1.6.0-blue"></a>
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
FetchContent_Declare(uni-algo URL https://github.com/jhtrace/uni-algo/archive/v1.6.0.tar.gz)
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

Other ways to install (vcpkg, find_package, header-only, manual): [doc/INSTALL.md](doc/INSTALL.md)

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

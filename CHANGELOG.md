# Changelog
Only the most important stuff is listed here.<br>
See commit history between tags for details.

## Unreleased
- Single header version: `uni_algo.h` and `uni_algo_ext.h` are generated from the sources by `tools/single_include.py` and attached to every release, starting with 1.7.0. They are the header-only version in one file and work with the defines from `uni_algo/config.h`, including `UNI_ALGO_DISABLE_*`. CI runs the whole test suite with them, links a program with two `.cpp` files that include them and checks every `UNI_ALGO_DISABLE_*` define. See [doc/INSTALL.md](doc/INSTALL.md).

## [v1.7.0](https://github.com/jhtrace/uni-algo/tree/v1.7.0) (2026-12-03)
- Fixed linking to the installed library without CMake (only the include directory and the library file): the Unicode data compiled into the library now has the same type in every program, so a program built without `NDEBUG` can link to a Release build of the library and the other way around. Before, the safe layer (on when `NDEBUG` is not defined) changed the type of the data, which MSVC reports as unresolved symbols (LNK2019) and other compilers did not check. The data uses safe arrays only in the header-only version now, see [doc/SAFE_LAYER.md](doc/SAFE_LAYER.md).
- When the library is built as a shared library, `cmake --install` installs a `config.h` that defines `UNI_ALGO_DLL_IMPORT`, so programs that do not use CMake can link to the DLL on Windows without defining it themselves. CMake users already got it from the `uni-algo::uni-algo` target.
- Updated the Unicode data license in `include/uni_algo/impl/data/LICENSE.txt` to the Unicode License v3 (SPDX `Unicode-3.0`) that covers the Unicode 18.0.0 data files.
- Fixed the Debug build of the SIMD grapheme code with GCC and `-Wsign-conversion` (a warning from GCC's own gather intrinsics without optimization).
- New CI: install the library (static and shared, Release and Debug) on Linux and Windows and link a program to it without CMake with and without `NDEBUG`; Debug builds of the tests with GCC and Clang.
- ABI: the type of the exported data changed in Debug builds of the library (Release builds are the same), so it is a new minor version.

## [v1.6.0](https://github.com/jhtrace/uni-algo/tree/v1.6.0) (2026-12-02)
- Faster grapheme clusters: `una::views::grapheme::utf8` on contiguous UTF-8 (`std::string`, `std::string_view`, `std::vector<char>`, arrays) finds the boundaries 64 bytes at a time with SIMD instructions. Every code point gets one of a few classes from an 18 KB table, the classes become bit masks, and the grapheme cluster rules (including GB9c conjuncts and GB11 emoji ZWJ sequences, whose runs are found with one addition per mask) are applied to whole 64-bit masks at once. AVX-512 (VBMI2) or AVX2 on x86-64 is chosen at run time, so the same program still runs on any x86-64 CPU, and NEON is used on AArch64. With the benchmark in `bench` grapheme cluster counting is about 2.3x faster than 1.5.0 with AVX-512 (2x on emoji, 3x on English) and 1.8x with AVX2 (1.1x on emoji, 2.9x on English). On x86-64 CPUs without AVX2 it is about 5% slower than 1.5.0 because of the check for the SIMD code.
- The results are the same: the tests compare the SIMD code with the portable code on the class of every code point, on random strings of difficult code points and ill-formed UTF-8 at every position in a 64-byte block, and on GraphemeBreakTest.txt. Texts shorter than 72 bytes, ill-formed UTF-8, Prepend characters, regional indicators, Hangul L/V/T jamo, other iterators, the reverse direction, `cursor` and constant evaluation use the portable code, which continues from the same state.
- The SIMD code adds about 32 KB to a program that uses grapheme clusters. `UNI_ALGO_DISABLE_SIMD` (added in 1.5.0) turns it off too.
- New benchmark option: the environment variable `BENCH_GRAPHEME_LEVEL` measures grapheme clusters as on a CPU with fewer instruction sets.
- No ABI change: only header code changed.

## [v1.5.0](https://github.com/jhtrace/uni-algo/tree/v1.5.0) (2026-12-01)
- Faster UTF-8 validation: `una::is_valid_utf8` checks strings of 32 bytes and longer with SIMD instructions, AVX2 on x86-64 (detected at run time, so the same program still runs on CPUs without AVX2) and NEON on AArch64. The checks follow J. Keiser and D. Lemire, [Validating UTF-8 In Less Than One Instruction Per Byte](https://arxiv.org/abs/2010.03090) (2021). With the benchmark in `bench` validation is about 9x faster than 1.4.1 on average (12x faster than 1.3.0), from 3.5x on English to 14x-17x on Russian, Arabic and Korean, and within a few percent of simdutf. Shorter strings, other CPUs and constant evaluation use the portable code as before. The results are the same, including the error position of `is_valid_utf8(source, error)`: for ill-formed text the portable code finds the position.
- New define `UNI_ALGO_DISABLE_SIMD` to use the portable code only.
- UTF-8/16/32 conversion is not vectorized: it stays portable code.
- No ABI change: only header code changed.

## [v1.4.1](https://github.com/jhtrace/uni-algo/tree/v1.4.1) (2026-12-01)
- Fixed `cursor` of the word range inside a word with a middle character: in "can't", "3.14" or "a.b" a cursor right after the apostrophe or the dot returned only that character instead of the whole word (the word rules WB6, WB7b and WB12 look one code point ahead). Iterating the range was not affected.
- Fixed `compare_utf8`/`collate_utf8` (case-sensitive and caseless) for a string that ends with a truncated UTF-8 sequence that is also the start of the other string, for example `"\xEF"` and `"\xEF\xBF\xBD"`: the truncated sequence is U+FFFD like everywhere else, so these are equal now. Well-formed strings were not affected.
- Fixed the build with `UNI_ALGO_DISABLE_NFKC_NFKD` (the normalization module did not compile with this define).
- No ABI change: only header code changed.

## [v1.4.0](https://github.com/jhtrace/uni-algo/tree/v1.4.0) (2026-12-01)
- Added line breaking (UAX #14 Unicode Line Breaking Algorithm): `una::views::line_break::utf8`/`utf16` produce the segments of a string between line break opportunities, in both directions and with `cursor` like the other segmentation ranges, and `is_mandatory_break()` tells if a segment ends with a line break character. The default algorithm without tailoring, it passes LineBreakTest.txt 18.0.0. Dictionary-based breaking for Thai, Lao, Khmer and Myanmar is not a part of it. New header `uni_algo/ranges_line_break.h` and new module that can be disabled with `UNI_ALGO_DISABLE_SEGMENT_LINE_BREAK`. See [doc/API.md](doc/API.md) for the details.
- ABI: new exported Unicode data tables (`stage1_segment_line_break`, `stage2_segment_line_break`, about 36 KB) were added for the line breaking module; the existing tables did not change.
- Fixed `cursor` of the grapheme, word, sentence and line break ranges for ill-formed text: a stray UTF-8 continuation byte or an unpaired low surrogate is read as U+FFFD on its own, so the position before it is a boundary, but the cursor used to move past it as if it were inside a code point.
- Documented that `una::norm::is_nfc_*` and `is_nfkc_*` can return false for a normalized string that contains a code point with NFC/NFKC_Quick_Check=Maybe; true is always reliable and `is_nfd_*`/`is_nfkd_*` are exact. The behaviour did not change.
- Added sentence segmentation (UAX #29 Sentence Boundary Rules): `una::views::sentence::utf8`/`utf16` produce the sentences of a string, in both directions and with `cursor` like the grapheme and word ranges. New header `uni_algo/ranges_sentence.h` and new module that can be disabled with `UNI_ALGO_DISABLE_SEGMENT_SENTENCE`.
- ABI: new exported Unicode data tables (`stage1_segment_sentence`, `stage2_segment_sentence`, about 38 KB) were added for the sentence segmentation module.
- Added display width: `una::display_width_utf8`/`utf16` return the number of columns a string takes in a terminal or in a monospaced font and `una::codepoint::display_width` returns it for a code point. Strings are measured by grapheme clusters, so emoji ZWJ sequences, emoji with skin tones, flags, keycaps and Hangul jamo take 2 columns. East_Asian_Width=A takes 1 column by default or 2 with `una::ambiguous_width::wide`. The rules are in [doc/API.md](doc/API.md). New header `uni_algo/width.h`, it needs the Code Point Properties and Grapheme segmentation modules.
- Added code point properties: `una::codepoint::get_east_asian_width` (EastAsianWidth.txt), the emoji properties `is_emoji`, `is_emoji_presentation`, `is_emoji_modifier`, `is_emoji_modifier_base`, `is_emoji_component`, `is_extended_pictographic` (emoji-data.txt) and `is_default_ignorable`, `is_math`, `is_ideographic`, `is_dash`, `is_quotation_mark`, `is_hex_digit`.
- ABI: new exported Unicode data tables (`stage1_prop2`, `stage2_prop2`, about 40 KB) were added to the Code Point Properties module; the existing tables did not change.
- Faster normalization of text that is mostly normalized already, in all normalization forms and both UTF-8 and UTF-16: runs of ASCII are copied in a separate loop and the fast loop keeps its state in local variables. With the benchmark in `bench` (12 texts, GCC 13, -O2) NFC of already-NFC text is about 1.4x faster on average (about 2x on English and German), NFD to NFC about 1.4x and NFD about 1.2x. The results are the same as before.
- Faster processing of ASCII and mostly ASCII text. UTF-8 validation, UTF-8 to UTF-32 conversion and lowercase, uppercase and case folding of UTF-8 handle runs of ASCII 8 bytes at a time (portable code, no SIMD intrinsics), and case mapping of UTF-16, caseless comparison and grapheme cluster segmentation (both directions) have a shortcut for ASCII code points. With the benchmark in `bench` (12 texts, GCC 13, -O3) validation is about 1.4x faster on average (5x on English), case folding and uppercase about 1.75x (5.5x on English), grapheme cluster counting about 1.55x (2x on English) and UTF-8 to UTF-32 about 1.1x (1.4x on English). The results are the same as before.
- The low-level functions `impl_is_valid_utf8`, `impl_case_map_utf8`, `impl_case_map_loc_utf8` and `impl_case_map_locale_utf8` have a new `contiguous` template parameter like the conversion functions already had. It is `true` by default, use `false` for iterators that are not random access.
- The two speedups above do not change the ABI: only inline header code changed. The ABI changes of this release are the new data tables listed above, which are additions only.

## [v1.3.1](https://github.com/jhtrace/uni-algo/tree/v1.3.1) (2026-12-01)
- Fixed `una::codepoint::has_script` returning extra scripts for 114 code points (for example U+02C7 and U+0966..U+096F), caused by the Unicode 16.0.0 change in the format of ScriptExtensions.txt. The generator fix is from [uni-algo#46](https://github.com/uni-algo/uni-algo/pull/46). Thanks [@kluesengeist](https://github.com/kluesengeist).
- No ABI change. Only the contents of the script extensions data changed (the table is smaller: 663 entries instead of 10915), so programs built against the 1.3.0 shared library keep working with 1.3.1 and get the corrected results without rebuilding.

## [v1.3.0](https://github.com/jhtrace/uni-algo/tree/v1.3.0) (2026-11-30)
- Updated to Unicode 18.0.0 (from 15.1.0, so this includes the changes of Unicode 16.0.0 and 17.0.0)
- Updated grapheme cluster rule GB9c to Unicode 18.0.0 (a conjunct no longer has to start with a consonant)
- Full case mapping and case folding now work for code points above U+FFFF (U+1DF95 is the first one, added in Unicode 18.0.0)
- Fixed NFC/NFKC normalization of long sequences of starters that compose with each other (Gurung Khema and Kirat Rai vowel signs, added in Unicode 16.0.0)
- ABI change for the shared library: some internal Unicode data tables and the grapheme segmentation state changed
- Fixed broken compilation in ranges in some cases ([#37](https://github.com/uni-algo/uni-algo/issues/37)). Thanks [@unixod](https://github.com/unixod).

## [v1.2.0](https://github.com/uni-algo/uni-algo/tree/v1.2.0) (2023-12-11)
- Fixed lifetime issue with ranges in some cases (ABI change) ([#35](https://github.com/uni-algo/uni-algo/pull/35)). Thanks [@unixod](https://github.com/unixod).
- Fixed compilation with old versions of Clang compiler ([#34](https://github.com/uni-algo/uni-algo/pull/34)). Thanks [@psiha](https://github.com/psiha).

## [v1.1.0](https://github.com/uni-algo/uni-algo/tree/v1.1.0) (2023-09-12)
- Updated to Unicode 15.1.0

## [v1.0.0](https://github.com/uni-algo/uni-algo/tree/v1.0.0) (2023-07-07)
- Stabilized API ([doc/API_API_STABILITY.md](doc/API_API_STABILITY.md))
- Added more documentation (see `doc` directory)
- Added support for `una::error` to normalization detection functions
- Reduced the size of normalization Unicode data by 80 KB
- Removed normalization functions that work with iterators (they are experimental for now)
- Removed config define `UNI_ALGO_DISABLE_FULL_CASE` (the define is still available for testing purposes but not supported anymore)

## [v0.8.2](https://github.com/uni-algo/uni-algo/tree/v0.8.2) (2023-06-21)
- Fixed normalization detection functions ([#28](https://github.com/uni-algo/uni-algo/issues/28))

## [v0.8.1](https://github.com/uni-algo/uni-algo/tree/v0.8.1) (2023-05-15)
- Fixed constexpr UTF conversion in Clang ([#27](https://github.com/uni-algo/uni-algo/issues/27))

## [v0.8.0](https://github.com/uni-algo/uni-algo/tree/v0.8.0) (2023-05-07)
- Added scripts and script extensions support ([UAX #24: Unicode Script Property](https://www.unicode.org/reports/tr24))
- Added cursor support for text segmentation ([doc/CURSOR.md](doc/CURSOR.md))
- Optimized UTF conversion of ASCII strings
- Changed versions in namespace `una::version` to classes ([#18](https://github.com/uni-algo/uni-algo/issues/18))
- File `uni_algo/version.h` is not included by other files anymore
- Improved `una::error` class added `una::error::code`
- Renamed `search` functions to `find` ([#23](https://github.com/uni-algo/uni-algo/issues/23))
- Renamed `una::search` class to `una::found` ([#23](https://github.com/uni-algo/uni-algo/issues/23))
- Renamed config defines:
  - `UNI_ALGO_DISABLE_SHRINK_TO_FIT` to `UNI_ALGO_NO_SHRINK_TO_FIT`
  - `UNI_ALGO_DISABLE_BREAK_GRAPHEME` to `UNI_ALGO_DISABLE_SEGMENT_GRAPHEME`
  - `UNI_ALGO_DISABLE_BREAK_WORD` to `UNI_ALGO_DISABLE_SEGMENT_WORD`

## [v0.7.1](https://github.com/uni-algo/uni-algo/tree/v0.7.1) (2023-02-27)
- Fixed bug when normalization and UTF-16 views are used with input ranges ([#22](https://github.com/uni-algo/uni-algo/issues/22)). Thanks [@tocic](https://github.com/tocic).

## [v0.7.0](https://github.com/uni-algo/uni-algo/tree/v0.7.0) (2023-02-07)
- Renamed main namespace from `uni::` to `una::`
- Splitted .h files with ranges and functions: ([#15](https://github.com/uni-algo/uni-algo/issues/15))
  - Added files: `uni_algo/ranges_norm.h` and `uni_algo/ranges_conv.h`
  - Renamed file `uni_algo/break_grapheme.h` to `uni_algo/ranges_grapheme.h`
  - Renamed file `uni_algo/break_word.h` to `uni_algo/ranges_word.h`
- The library is full constexpr now (requeries C++20 or higher and header-only enabled)
- Added safe layer (bounds checks enabled in debug disabled in release)
- In C++23 std::string::resize_and_overwrite is now used for better performance
- Added ASCII extension
- Removed function uni::codepoint::to_decompose_hangul_u32

## [v0.6.0](https://github.com/uni-algo/uni-algo/tree/v0.6.0) (2022-11-07)
- Added uni::is_valid_utf8/16/32 functions for strings
- Added custom allocator support for template functions
- Added custom allocator support for output ranges
- Added header-only support (CMake option UNI_ALGO_HEADER_ONLY=ON)
- Added shared library support (CMake option BUILD_SHARED_LIBS=ON)
- Renamed file uni_algo/convert.h to uni_algo/conv.h
- Lowered requirements for word/grapheme breaks to bidirectional range
- Extensions now use unx namespace instead of uni

## [v0.5.0](https://github.com/uni-algo/uni-algo/tree/v0.5.0) (2022-10-01)
- Updated to Unicode 15.0.0
- Added single include version
- Renamed files from cpp_uni_* to uni_algo/*
- Renamed most functions, utf8/utf16 now at the end of a function
- Added better locale support
- Added word properties
- Added reverse grapheme/word algorithms
- Added alternative syntax for code point general category
- Removed function uni::codepoint::is_same_category
- Redesigned transliterators more than two times faster now

## [v0.4.0](https://github.com/uni-algo/uni-algo/tree/v0.4.0) (2022-08-30)
- Added code point basic properties
- Added code point case properties
- Added code point case tranformations
- Added code point normalization properties
- Added code point normalization tranformations
- Added ranges to_utf8_reserve and to_utf16_reserve

## [v0.3.0](https://github.com/uni-algo/uni-algo/tree/v0.3.0) (2022-08-07)
- Added support for char8_t strings
- Switched from iterators to ranges
- Switched to ranges in transliterators
- Added utf8, utf16, basic views
- Added to_utf8, to_utf16 ranges
- Added normalization views
- Added break: grapheme, word, word_only views
- Added internal translit view
- Removed utf8, utf16, output, translit, func iterators
- Removed normalization iterators
- Removed break: grapheme, word iterators
- Renamed function is_pos() to has_pos() in class error

## [v0.2.0](https://github.com/uni-algo/uni-algo/tree/v0.2.0) (2022-07-14)
- Updated to Unicode 14.0.0

## [v0.1.0](https://github.com/uni-algo/uni-algo/tree/v0.1.0) (2022-07-07)
- Initial commit

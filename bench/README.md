# Benchmarks

This folder compares uni-algo with other Unicode libraries on the same texts,
with the same harness and the same compiler settings.

**Latest results: [results/README.md](results/README.md)**

The goal is to give users honest numbers for choosing a library, and to give
this project a baseline to improve on. The comparison includes the cases where
uni-algo is slower, and the notes below describe where the libraries do
different amounts of work.

## Summary (2026-12-01, uni-algo 1.3.1 with the unreleased changes, GCC 13 -O3, Xeon 2.1 GHz VM)

Where uni-algo is slower:

- **UTF-8 validation and conversion**: simdutf is about 10x faster at validation,
  4x faster at conversion to UTF-16 and 3x faster at conversion to UTF-32. It uses SIMD instructions; uni-algo is
  portable scalar code that handles runs of ASCII 8 bytes at a time. uni-algo is about 1.7x faster than ICU
  at validation (6x on English), 2.2x at UTF-8 to UTF-16 and 1.5x at UTF-8 to UTF-32.
- **Normalization**: ICU is 1.24x faster for NFC of text that is already NFC (about 1.7x on German
  and 2x on French, where ICU skips quickly over text that cannot change). uni-algo is about 1.16x faster
  at NFC from NFD and 1.1x at NFD.

Where uni-algo is faster:

- **Case mapping**: about 3.3x faster than ICU at case folding and 4.9x at uppercase
  (9x or more on English and German, where most of the text is ASCII).
- **Segmentation**: about 4.7x faster than ICU at counting grapheme clusters and about 4.5x
  at word boundaries (3x on English, French and German; ICU does more work for Thai, Chinese and Japanese,
  see the notes below). Sentence boundaries are about 1.4x faster than ICU and 6x faster than
  cpp-unicodelib, which finds the same boundaries on every text. Line breaks (UAX #14) are about 1.5x
  faster than ICU (1.1x-1.45x on most texts; ICU uses a dictionary for Thai, see the notes); none of the
  other small libraries has line breaking.
- **Display width**: about 6.6x faster than libunicode and 1.2x faster than utf8proc, which
  sums code point widths without looking at grapheme clusters.
- Among the small libraries (utf8proc, cpp-unicodelib, libunicode) it was the fastest in
  every operation measured, with the largest margins in NFC normalization (4x or more on every text).
- **Size**: the smallest program for NFC plus grapheme counting, 196 KB of code and data,
  against 352-524 KB for the other small libraries. This needs `--gc-sections` (see the notes).

Exact numbers for every text: [results/README.md](results/README.md).

## Libraries

| Library | Version | Unicode | Kind |
|---|---|---|---|
| uni-algo | this repository | 18.0 | UTF-8/16 conversion, normalization, case, segmentation |
| [ICU](https://icu.unicode.org/) | system package (74.2 in the published run) | 15.1 | the full-featured reference implementation |
| [simdutf](https://github.com/simdutf/simdutf) | v9.5.1 | - | SIMD UTF-8/16/32 validation and transcoding only |
| [utf8proc](https://github.com/JuliaStrings/utf8proc) | v2.12.0 | 18.0 | small C library: normalization, case folding, graphemes |
| [cpp-unicodelib](https://github.com/yhirose/cpp-unicodelib) | v18.0.0 | 18.0 | header-only C++17, works on UTF-32 |
| [libunicode](https://github.com/contour-terminal/libunicode) | v0.9.5 | 17.0 | C++20, used by the Contour terminal |

The versions are pinned in [CMakeLists.txt](CMakeLists.txt). ICU comes from the system
because building it from source is a project of its own.

## Texts

Twelve UTF-8 texts from [lemire/unicode_lipsum](https://github.com/lemire/unicode_lipsum)
(pinned commit): the Wikipedia article "Mars" in Arabic, Chinese, English, French,
German, Hindi, Japanese, Korean, Russian, Thai and Vietnamese, plus an emoji lorem ipsum.
They range from 64 KB to 580 KB, so the data stays in cache and the numbers measure
the code rather than memory bandwidth.

`make_inputs` converts every text to NFC and to NFD first. All operations run on the
NFC version, except "nfc (from nfd)", which runs on the NFD version. (The Hindi text
contains three code points that are not in NFC; the others already are.)

## Operations

| Operation | What is measured |
|---|---|
| validate | check that the input is valid UTF-8 |
| utf8to16, utf8to32 | convert UTF-8 to a new UTF-16 / UTF-32 string |
| nfc (from nfd) | normalize NFD input to NFC, UTF-8 to UTF-8 |
| nfc (already nfc) | the same on input that is already NFC (the common case in practice) |
| nfd | normalize to NFD, UTF-8 to UTF-8 |
| casefold | full case folding, UTF-8 to UTF-8 |
| uppercase | full uppercase mapping, UTF-8 to UTF-8 |
| grapheme count | count extended grapheme clusters (UAX #29) |
| word boundaries | iterate over word boundaries (UAX #29) |
| sentence boundaries | iterate over sentence boundaries (UAX #29) |
| line breaks | iterate over line break opportunities (UAX #14) |
| display width | columns a string takes in a terminal (grapheme clusters, East Asian Width, emoji) |

Speed is reported as MB/s of input: each function is called repeatedly for at
least 0.1 s, five times, and the best of the five is kept. The summary is the
geometric mean over the twelve texts.

## Notes on fairness

- Every library is called through its most direct public API for UTF-8 input and
  output. When a library only works on UTF-32 (cpp-unicodelib) or offers case
  mapping per code point (libunicode), the conversion to and from UTF-8 is part of
  the measured time, because a UTF-8 caller has to pay it too.
- utf8proc has no full uppercase mapping for strings, so its row uses simple
  (one-to-one) uppercase and is marked with `*`. It does less work than the others there.
- ICU's word break iterator uses dictionaries for Thai, Chinese and Japanese to find
  words without spaces. That is more work than the UAX #29 rules the other libraries
  implement, so ICU's word numbers for those three texts are not a like-for-like comparison.
- ICU 74 has Unicode 15.1 data, where `;` does not have the SContinue sentence break property it has
  in Unicode 18.0, so its sentence counts differ slightly from uni-algo and cpp-unicodelib.
- ICU's line break iterator also uses a dictionary for Thai, which has no spaces between words,
  so it finds many more break opportunities there (45,123 against 26,841) and is about 3.5x slower on that text.
  On the other texts the two libraries find almost the same breaks: the differences come from the Unicode
  version: U+00B7 MIDDLE DOT is IS in Unicode 18.0 (no break before it, it was AI before) and quotation marks
  next to ideographs follow rule LB19a, which is newer than the Unicode 15.1 rules in ICU 74.
- ICU case mapping writes into a buffer sized for the worst case (3x the input), so it
  needs one call instead of two.
- simdutf picks the best SIMD kernel for the CPU at run time (AVX-512 on the machine used
  for the published results). The other libraries are scalar.
- The binary size comparison links ICU dynamically (its data library alone is 29 MB),
  so its size is not comparable with the statically linked libraries.
- Everything is built with `-ffunction-sections -fdata-sections` and linked with
  `--gc-sections` (CMake option `BENCH_GC_SECTIONS`, on by default). This matters for
  uni-algo's size: it keeps all its tables in one object file, so without these flags the
  linker keeps every table and the same program is 726 KB (utf8proc 355 KB,
  cpp-unicodelib 352 KB, libunicode 5.7 MB).
- The libraries implement different Unicode versions (see the table above), which can change
  a few results, for example grapheme boundaries in Indic scripts.
- Results come from one machine, a cloud VM. Between two runs some numbers moved by up to 10%,
  and different ratios on other CPUs and compilers. Please run it yourself before relying
  on a number.

## Running it

Requirements: CMake 3.16+, a C++20 compiler (C++17 is enough without libunicode),
git, curl, Python 3, and ICU development files (`libicu-dev` on Debian/Ubuntu)
unless ICU is disabled.

```sh
cmake -S bench -B bench/build -DCMAKE_BUILD_TYPE=Release
cmake --build bench/build -j
bench/run.sh
```

`run.sh` downloads the texts on first use, runs every benchmark that was built and
rewrites `bench/results/` (CSV files plus the generated `README.md`).
To write somewhere else: `bench/run.sh <build-dir> <out-dir>`.

Options:

- `-DBENCH_ICU=OFF`, `-DBENCH_SIMDUTF=OFF`, `-DBENCH_UTF8PROC=OFF`,
  `-DBENCH_CPP_UNICODELIB=OFF`, `-DBENCH_LIBUNICODE=OFF` skip a library.
- libunicode downloads the Unicode Character Database from unicode.org while it builds.
  If that is not possible, pass an extracted UCD 17 directory with
  `-DLIBUNICODE_UCD_DIR=/path/to/ucd`.
- `BENCH_ROUNDS` and `BENCH_MIN_TIME` (environment variables) change the number of
  timed rounds and the minimum time per round.

To benchmark only uni-algo after a change, build with the other libraries turned off,
or run `bench/build/bench_uni_algo` directly:

```sh
bench/fetch_data.sh   # once
bench/build/make_inputs bench/data/*.txt
bench/build/bench_uni_algo bench/data/*.txt
```

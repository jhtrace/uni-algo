# Benchmarks

This folder compares uni-algo with other Unicode libraries on the same texts,
with the same harness and the same compiler settings.

**Latest results: [results/README.md](results/README.md)**

The goal is to give users honest numbers for choosing a library, and to give
this project a baseline to improve on. The comparison includes the cases where
uni-algo is slower, and the notes below describe where the libraries do
different amounts of work.

## Summary (2026-12-02, uni-algo 1.6.0, GCC 13.3 -O3, Xeon 2.3 GHz VM with AVX-512, ICU 74.2)

All ratios are geometric means over the twelve texts, from one run in which every
library, including the older uni-algo release, was measured on the same machine.

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="results/charts/overview-dark.svg">
  <img alt="How much faster uni-algo is than every library in the benchmark (blue: uni-algo faster, orange: the other library faster)" src="results/charts/overview.svg">
</picture>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="results/charts/speedup-dark.svg">
  <img alt="Speed of uni-algo 1.6.0 relative to 1.3.0 for each operation" src="results/charts/speedup.svg">
</picture>

**Compared with uni-algo 1.3.0** (built from the tag with the same settings):
UTF-8 validation is about 12x faster (SIMD since 1.5.0), grapheme clusters 3.4x (SIMD since 1.6.0, see below),
case folding about 1.75x, uppercase 1.55x, NFC 1.35x (both from NFD and on
text that is already NFC), UTF-8 to UTF-32 1.15x and NFD 1.2x. Text that is mostly ASCII gains the most:
on English, case folding is about 5.5x faster and grapheme clusters 5x.
UTF-8 to UTF-16 and word boundaries did not change (1.03x and 0.97x, within the noise between runs).
Sentence and line break segmentation and display width are new in 1.4.0.

**Grapheme clusters depend on the CPU** since 1.6.0. The published run uses AVX-512 (with VBMI2);
the same program was also run with `BENCH_GRAPHEME_LEVEL` set to use only what an older CPU has
([results/grapheme-levels.csv](results/grapheme-levels.csv)):

| CPU | Grapheme clusters, MB/s | vs 1.3.0 | Range over the texts |
|---|---:|---:|---|
| AVX-512 VBMI2 (Intel Ice Lake and later, AMD Zen 4 and later) | 809 | 3.4x | 2.1x (emoji) - 5.1x (English) |
| AVX2 only | 628 | 2.6x | 1.2x (emoji) - 5.1x (English) |
| x86-64 without AVX2 | 342 | 1.45x | the portable code, as in 1.5.0 |

Compared with 1.5.0 (commit 7f434d3) in a separate run on the same machine, with both programs
alternating: 2.3x faster with AVX-512, 1.8x with AVX2, and about 5% slower on a CPU without AVX2
(the cost of checking for the SIMD code on every step). AArch64 uses NEON like the AVX2 code;
it is tested in CI but was not measured here. The gain is smaller than the speed of the SIMD code itself
(1.4-1.6 GB/s for the non-Latin texts, about 7 GB/s for English, with AVX-512) because the range
still returns one grapheme cluster at a time. The SIMD code adds about 32 KB to a program that uses
grapheme clusters (an 18 KB table and the code for the three instruction sets);
`UNI_ALGO_DISABLE_SIMD` removes it.

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="results/charts/vs-icu-dark.svg">
  <img alt="Speed of uni-algo relative to ICU for each operation" src="results/charts/vs-icu.svg">
</picture>

**Compared with ICU**, uni-algo is faster at segmentation (10x grapheme clusters, 4x word boundaries,
1.25x sentence boundaries, 1.5x line breaks), case mapping (3.3x case folding, 4x uppercase)
and UTF-8 validation and conversion (14x validation, 1.4x-2x conversion).
ICU is faster at normalization of text that is already NFC, by about 1.65x:
it skips quickly over text that cannot change.
ICU is also about 1.1x faster at NFD and even at NFC from NFD, but both depend on the language:
uni-algo is faster on some texts (French, German, Japanese, Vietnamese for NFC from NFD) and ICU on the others.

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="results/charts/vs-small-dark.svg">
  <img alt="Speed of uni-algo relative to the fastest of utf8proc, cpp-unicodelib and libunicode" src="results/charts/vs-small.svg">
</picture>

**Compared with the other small libraries** (utf8proc, cpp-unicodelib, libunicode), uni-algo was the
fastest at every operation, from about 1.1x (display width against utf8proc, which sums code point widths
without looking at grapheme clusters, so it does less work and is faster on emoji) to 10x-12x (NFC against utf8proc) and 24x (UTF-8 validation).
It also builds the smallest program for NFC plus grapheme counting: 228 KB of code and data against
352-524 KB (this needs `--gc-sections`, see the notes; 196 KB with `UNI_ALGO_DISABLE_SIMD`).

**Where uni-algo is slower**: besides NFC on already normalized text (ICU, above), simdutf is
about 4x faster at conversion to UTF-16 and 2.8x at conversion to UTF-32. Both libraries use SIMD
instructions for UTF-8 validation and are close there: simdutf was 1.03x, 1.17x and 1.19x faster in three runs
(it uses AVX-512 on this machine, uni-algo AVX2). uni-algo converts with portable scalar code that handles runs of ASCII
8 bytes at a time: it is a general Unicode library, while simdutf specializes in fast transcoding.

Exact numbers for every text: [results/README.md](results/README.md).
Earlier versions of this summary said uni-algo was about 1.15x faster than ICU at NFC from NFD
and NFD; in the runs with every library measured together, those two are even or slightly in ICU's favour.

## Checking these numbers

Everything the summary and the charts are made from is in this repository:

- **Raw results**: [results/results.csv](results/results.csv) has one line per library, operation and text
  (MB/s and a checksum: the output length or count, so the libraries can be seen to do the same work).
  [results/README.md](results/README.md) shows every number in tables, and the charts are drawn from the
  same file by [charts.py](charts.py).
- **Machine and versions**: [results/environment.txt](results/environment.txt) lists the CPU and its SIMD
  instruction sets, the OS, the compiler and flags, and the exact version of every library
  (the versions are pinned in [CMakeLists.txt](CMakeLists.txt), ICU is the Ubuntu 24.04 package).
- **Inputs**: [fetch_data.sh](fetch_data.sh) downloads the texts from a pinned commit, and
  [make_inputs.cpp](make_inputs.cpp) makes the NFC and NFD versions.
- **Method**: the code of every measured call is in `bench_<library>.cpp`, and the timing loop is
  in [harness.h](harness.h) (see Operations below).
- **How much runs differ**: a [second run](results/repeat/README.md) of the 1.5.0 programs on another
  machine of the same type, compared with [compare_runs.py](compare_runs.py). Most numbers moved by
  less than 10%, so read the ratios with a margin of about 10-20%. Only grapheme clusters changed
  in 1.6.0. The 1.6.0 run had a faster machine (2.3 GHz instead of 2.1 GHz), so every absolute number is
  higher; relative to 1.3.0 in the same run, the other uni-algo operations moved by less than 10% from the 1.5.0 run.
- **Same results as before**: `check_results.py` checks that uni-algo and the older release give the same
  checksums (for grapheme clusters, the count of clusters), and the tests in `test/` compare the SIMD code with the portable code:
  validation on every kind of well-formed and ill-formed input, grapheme clusters on the class of every code point,
  random strings of difficult code points and ill-formed UTF-8 at every position in a 64-byte block,
  and GraphemeBreakTest.txt, with each instruction set the test machine has.
- **Reproduce**: the commands in [Running it](#running-it) below build everything and rewrite
  `results/` (about 10 minutes); CI builds and runs a short version on every change
  ([bench.yml](../.github/workflows/bench.yml)). Absolute speeds depend on the machine,
  the ratios between libraries are what should carry over.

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
  for the published results). uni-algo uses AVX2 for UTF-8 validation (NEON on ARM) and scalar
  code for everything else; the other libraries are scalar.
- The binary size comparison links ICU dynamically (its data library alone is 29 MB),
  so its size is not comparable with the statically linked libraries.
- Everything is built with `-ffunction-sections -fdata-sections` and linked with
  `--gc-sections` (CMake option `BENCH_GC_SECTIONS`, on by default). This matters for
  uni-algo's size: it keeps all its tables in one object file, so without these flags the
  linker keeps every table and the same program is 839 KB (utf8proc 355 KB,
  cpp-unicodelib 352 KB, libunicode 5.7 MB).
- The libraries implement different Unicode versions (see the table above), which can change
  a few results, for example grapheme boundaries in Indic scripts.
- Results come from one machine, a cloud VM. Between two full runs most numbers moved by less than 5%,
  but some moved by up to 13% (uni-algo's UTF-8 to UTF-16, ICU's word and line breaks).
  Expect different ratios on other CPUs and compilers, and please run it yourself before
  relying on a number.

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

`run.sh` also draws the charts in `results/charts/` when matplotlib is installed
(`pip install matplotlib`), and `check_results.py` checks the output (CI runs both).

Options:

- `-DBENCH_UNI_ALGO_BASELINE=v1.3.0` also builds the same benchmark against an older release
  (any tag of this repository) as `bench_uni_algo_baseline`. The results page then shows the change
  between the two versions, and `check_results.py` checks that both give the same results.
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

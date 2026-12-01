# Benchmarks

This folder compares uni-algo with other Unicode libraries on the same texts,
with the same harness and the same compiler settings.

**Latest results: [results/README.md](results/README.md)**

The goal is to give users honest numbers for choosing a library, and to give
this project a baseline to improve on. The comparison includes the cases where
uni-algo is slower, and the notes below describe where the libraries do
different amounts of work.

## Libraries

| Library | Version | Kind |
|---|---|---|
| uni-algo | this repository | UTF-8/16 conversion, normalization, case, segmentation |
| [ICU](https://icu.unicode.org/) | system package (74 in the published run) | the full-featured reference implementation |
| [simdutf](https://github.com/simdutf/simdutf) | v9.5.1 | SIMD UTF-8/16/32 validation and transcoding only |
| [utf8proc](https://github.com/JuliaStrings/utf8proc) | v2.12.0 | small C library: normalization, case folding, graphemes |
| [cpp-unicodelib](https://github.com/yhirose/cpp-unicodelib) | v18.0.0 | header-only C++17, works on UTF-32 |
| [libunicode](https://github.com/contour-terminal/libunicode) | v0.9.5 | C++20, used by the Contour terminal |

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
- ICU case mapping writes into a buffer sized for the worst case (3x the input), so it
  needs one call instead of two.
- simdutf picks the best SIMD kernel for the CPU at run time (AVX-512 on the machine used
  for the published results). The other libraries are scalar.
- The binary size comparison links ICU dynamically (its data library alone is 29 MB),
  so its size is not comparable with the statically linked libraries.
- Results come from one machine, a cloud VM. Expect a few percent of noise between runs,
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

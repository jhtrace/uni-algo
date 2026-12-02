# Contributing

Bug reports and pull requests are welcome. This file is mostly about tests,
because every change must keep all of them passing.

## Running the tests

```
cmake -S test -B build -DDOWNLOAD_UNICODE_TEST_FILES=ON
cmake --build build
cd build && ctest --output-on-failure
```

`DOWNLOAD_UNICODE_TEST_FILES=ON` downloads the Unicode data files once into the build directory.
Without it only the tests that do not need the files run, which is fast but misses a lot.

## What the tests check

- The official conformance tests: NormalizationTest.txt, GraphemeBreakTest.txt, WordBreakTest.txt,
  SentenceBreakTest.txt and LineBreakTest.txt, forward, backward and with a cursor at every position.
- The data tables against the Unicode Character Database for every code point
  (general category, binary properties, simple and full case mappings, scripts and script extensions,
  normalization quick check, grapheme/word/sentence/line break properties), see `test/test_ucd_data.h`.
  The conformance tests only use a sample of code points, so a table can be wrong for a few code points
  and still pass them.
- Random text built from code points that the algorithms treat in special ways, mixed with ill-formed
  UTF-8 and UTF-16, checked with properties that must always hold, see `test/test_random.h` and
  `test/fuzz/invariants.h`. For example UTF-8 and UTF-16 give the same results, segmentation gives
  the same boundaries forward, backward and with a cursor, and normalizing twice changes nothing.
  `UNI_ALGO_TEST_RANDOM_SEED` and `UNI_ALGO_TEST_RANDOM_COUNT` select other or more strings.
- Hand-written tests for everything else in `test/test_*.h`.

## What runs on every pull request

The GitHub Actions workflows in `.github/workflows` run all of the above on:

- GCC 10 to 14, Clang 13 to 18, Apple Clang and MSVC, C++17, C++20 and C++23
- the library built together with the tests, as a static library, as a shared library, header-only and constexpr
- AddressSanitizer and UndefinedBehaviorSanitizer
- libFuzzer for 2 minutes per target (`test/fuzz`), 30 minutes once a week
- every `UNI_ALGO_DISABLE_*` define on its own (`test/config/disabled_modules.cpp`)
- the generated data tables compared with the output of the generator (`gen/check_data.sh`)
- every C++ example in README.md compiled, run and its output compared with the `// Output:` comment
  (`test/readme/check_examples.py README.md`)
- Clang-Tidy

## Rules for changes

- A bug fix comes with a test that fails without the fix.
- A new function or algorithm comes with tests, and with conformance data if Unicode publishes it.
- Never edit `include/uni_algo/impl/data` by hand: change the generator in `gen` and regenerate
  (see `gen/checklist.md`), the CI checks that the tables match the generator.
- When updating to a new Unicode version, update the version in `test/CMakeLists.txt` too
  so the tests use the files of the same version.

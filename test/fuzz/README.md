# Fuzzing

Two libFuzzer targets run every algorithm on the input and check the properties in `invariants.h`:

- `fuzz_utf8` takes the input as UTF-8 (ill-formed sequences included)
- `fuzz_utf16` takes the input as UTF-16 code units (lone surrogates included)

They need Clang with libFuzzer (on Ubuntu: `libclang-rt-18-dev`).

```
CXX=clang++ cmake -S test/fuzz -B build-fuzz
cmake --build build-fuzz
mkdir -p corpus
./build-fuzz/fuzz_utf8 corpus -max_total_time=60 -max_len=512
```

A crash writes the input to a `crash-*` file, run the target with that file to reproduce it.
The same checks run on random text in the normal tests (`test/test_random.h`), so a failure
found here can be turned into a regression test there or in the test of the algorithm.

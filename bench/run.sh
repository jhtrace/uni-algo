#!/bin/sh
# Runs every benchmark program found in the build directory and writes
#   <out>/results.csv   speed results (library,operation,file,mb_per_s,checksum)
#   <out>/sizes.csv     code + data size of a small NFC + grapheme program per library
#   <out>/environment.txt  CPU, OS, compiler and library versions
# then generates <out>/README.md with report.py.
#
# Usage: bench/run.sh [build-dir] [out-dir]
# Defaults: build-dir = bench/build, out-dir = bench/results
# The texts are downloaded to bench/data on first run (see fetch_data.sh).
set -eu

HERE=$(cd "$(dirname "$0")" && pwd)
BUILD=${1:-$HERE/build}
OUT=${2:-$HERE/results}
DATA=${BENCH_DATA:-$HERE/data}

[ -f "$DATA/english.txt" ] || "$HERE/fetch_data.sh" "$DATA"
mkdir -p "$OUT"

FILES="arabic chinese emoji english french german hindi japanese korean russian thai vietnamese"
INPUTS=""
for f in $FILES; do INPUTS="$INPUTS $DATA/$f.txt"; done

# shellcheck disable=SC2086
"$BUILD/make_inputs" $INPUTS

echo "library,operation,file,mb_per_s,checksum" > "$OUT/results.csv"
for lib in uni_algo uni_algo_baseline icu simdutf utf8proc cpp_unicodelib libunicode; do
    exe="$BUILD/bench_$lib"
    if [ -x "$exe" ]; then
        echo "Running $lib..."
        # shellcheck disable=SC2086
        "$exe" $INPUTS >> "$OUT/results.csv"
    else
        echo "Skipping $lib (not built)"
    fi
done

echo "library,code_and_data_bytes,linked_libraries" > "$OUT/sizes.csv"
for lib in uni_algo utf8proc cpp_unicodelib libunicode icu; do
    exe="$BUILD/size_$lib"
    [ -x "$exe" ] || continue
    # text + data from binutils "size": independent of padding and debug info
    bytes=$(size "$exe" | awk 'NR == 2 { print $1 + $2 }')
    libs=$(ldd "$exe" 2>/dev/null | awk '{print $1}' | grep -E 'icu' | tr '\n' ' ' || true)
    echo "$lib,$bytes,$libs" >> "$OUT/sizes.csv"
done

{
    echo "date: $(date -u +%Y-%m-%d)"
    # The version in CMakeLists.txt, because the release tag is made after the benchmark run
    echo "uni-algo: v$(sed -n 's/^project("uni-algo" VERSION \([0-9.]*\).*/\1/p' "$HERE/../CMakeLists.txt") (git $(git -C "$HERE/.." describe --tags --always --dirty 2>/dev/null || echo unknown))"
    echo "cpu: $(grep -m1 'model name' /proc/cpuinfo 2>/dev/null | cut -d: -f2- | sed 's/^ //')"
    echo "cores: $(nproc 2>/dev/null || echo unknown)"
    # SIMD instruction sets of the CPU: simdutf and uni-algo pick their code paths from these at run time
    echo "cpu simd: $( (grep -m1 -E '^(flags|Features)' /proc/cpuinfo 2>/dev/null || sysctl -n machdep.cpu.features machdep.cpu.leaf7_features 2>/dev/null) | tr ' ' '\n' | tr 'A-Z' 'a-z' | grep -E '^(sse4_2|sse4\.2|avx|avx2|avx512f|avx512bw|avx512vl|asimd)$' | tr '\n' ' ')"
    echo "os: $(. /etc/os-release 2>/dev/null && echo "$PRETTY_NAME" || uname -s) ($(uname -r))"
    grep -E '^CMAKE_CXX_COMPILER:|^CMAKE_BUILD_TYPE:|^CMAKE_CXX_FLAGS:|^CMAKE_CXX_FLAGS_RELEASE:|^BENCH_GC_SECTIONS:|^BENCH_UNI_ALGO_BASELINE:' "$BUILD/CMakeCache.txt" | sed 's/:[A-Z]*=/: /'
    echo "compiler version: $($(grep '^CMAKE_CXX_COMPILER:' "$BUILD/CMakeCache.txt" | cut -d= -f2) --version | head -1)"
    sed -n 's/^set(BENCH_\([A-Z0-9_]*\)_TAG \(.*\))$/\1: \2/p' "$HERE/CMakeLists.txt"
    echo "ICU: $(pkg-config --modversion icu-uc 2>/dev/null || echo unknown)"
} > "$OUT/environment.txt"

# Charts first: the report links the ones that exist
if python3 -c "import matplotlib" 2>/dev/null; then
    python3 "$HERE/charts.py" "$OUT"
else
    echo "matplotlib not found, charts not drawn (pip install matplotlib)"
fi
python3 "$HERE/report.py" "$OUT"
echo "Results written to $OUT"

#!/bin/sh
# Regenerate the Unicode data tables from the Unicode Character Database files
# and check that they are the same as the tables in include/uni_algo/impl/data.
# This catches tables that were edited by hand or not regenerated after a change in the generator.
#
# Usage: gen/check_data.sh [work directory]
# Needs: a C++17 compiler (CXX, default g++), curl
# Set UNICODE_DATA_DIR to a directory with the files to skip downloading.

set -eu

ROOT=$(cd "$(dirname "$0")/.." && pwd)
WORK=${1:-$ROOT/build-gen}
CXX=${CXX:-g++}

# Must be the same as the version of the data in the library
VERSION=$(sed -n 's/^#define UNI_ALGO_UNICODE_VERSION \([0-9]*\).*/\1/p' "$ROOT/include/uni_algo/impl/impl_unicode_version.h")
MAJOR=$((VERSION / 1000000))
MINOR=$((VERSION / 1000 % 1000))
UPDATE=$((VERSION % 1000))
V="$MAJOR.$MINOR.$UPDATE"

UCD_FILES="UnicodeData.txt CaseFolding.txt SpecialCasing.txt DerivedCoreProperties.txt
DerivedNormalizationProps.txt PropList.txt PropertyValueAliases.txt Scripts.txt ScriptExtensions.txt
EastAsianWidth.txt LineBreak.txt auxiliary/GraphemeBreakProperty.txt auxiliary/WordBreakProperty.txt
auxiliary/SentenceBreakProperty.txt emoji/emoji-data.txt"

mkdir -p "$WORK"
cd "$WORK"

download() {
    # download <file name> <url>...
    name=$1
    shift
    for url in "$@"; do
        if curl -sSfL --retry 3 -o "$name" "$url"; then
            return 0
        fi
    done
    echo "Cannot download $name" >&2
    exit 1
}

for f in $UCD_FILES; do
    name=$(basename "$f")
    if [ -n "${UNICODE_DATA_DIR:-}" ]; then
        cp "$UNICODE_DATA_DIR/$name" .
    else
        download "$name" \
            "https://www.unicode.org/Public/$V/ucd/$f" \
            "https://raw.githubusercontent.com/unicode-org/unicodetools/main/unicodetools/data/ucd/$V/$f"
    fi
done
if [ -n "${UNICODE_DATA_DIR:-}" ]; then
    cp "$UNICODE_DATA_DIR/allkeys.txt" .
else
    download allkeys.txt \
        "https://www.unicode.org/Public/UCA/$V/allkeys.txt" \
        "https://www.unicode.org/Public/$V/uca/allkeys.txt" \
        "https://raw.githubusercontent.com/unicode-org/unicodetools/main/unicodetools/data/uca/$V/allkeys.txt"
fi

cp "$ROOT"/gen/blank/* .
"$CXX" -std=c++17 -O2 "$ROOT/gen/main.cpp" -o gen
./gen > gen.log

status=0
for f in "$ROOT"/include/uni_algo/impl/data/*.h; do
    name=$(basename "$f")
    if ! cmp -s "$f" "$name"; then
        echo "DIFFERENT: include/uni_algo/impl/data/$name" >&2
        diff "$f" "$name" | head -20 >&2 || true
        status=1
    fi
done

if [ $status -eq 0 ]; then
    echo "Unicode $V data tables are up to date"
else
    echo "The data tables differ from the generator output, run the generator (see gen/checklist.md)" >&2
fi
exit $status

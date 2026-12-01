#!/bin/sh
# Downloads the benchmark texts into bench/data (or the directory given as $1).
# Texts: the "Mars" Wikipedia article in 11 languages plus an emoji lorem ipsum,
# from https://github.com/lemire/unicode_lipsum (pinned commit, see below).
set -eu

COMMIT=b0f1d0c1cb0cb168fc08dbf0e3b7100cdec517dc
BASE="https://raw.githubusercontent.com/lemire/unicode_lipsum/$COMMIT"
DIR="${1:-$(dirname "$0")/data}"
mkdir -p "$DIR"

for lang in arabic chinese english french german hindi japanese korean russian thai vietnamese; do
    curl -fsSL "$BASE/wikipedia_mars/$lang.utf8.txt" -o "$DIR/$lang.txt"
done
curl -fsSL "$BASE/lipsum/Emoji-Lipsum.utf8.txt" -o "$DIR/emoji.txt"

echo "Texts saved to $DIR"

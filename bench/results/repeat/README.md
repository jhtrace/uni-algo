# Second run

The published results in [../README.md](../README.md) are from one run (2026-12-01).
This folder holds a second, independent run of the same programs (the same build of the same code,
commit b1ada0c) on another virtual machine of the same type a day later, so a reader can see how much
the numbers move between runs: [results.csv](results.csv), [environment.txt](environment.txt).

The table below was made with `python3 bench/compare_runs.py bench/results/results.csv bench/results/repeat/results.csv`.
"Change" is the change of the geometric mean over the twelve texts; the last column is the largest
change for a single text.

Most geometric means moved by less than 10%. The largest changes were ICU's NFC of already-NFC text (-21.5%)
and simdutf's validation (+11.4%) and UTF-8 to UTF-32 (+15.1%). Single texts can move by 10-20%,
a few by 30-50%, because each number is the best of five short rounds on a shared virtual machine.
Ratios between libraries in the summary should therefore be read with a margin of about 10-20%:
for UTF-8 validation simdutf was 1.03x faster than uni-algo in the published run and 1.17x faster in this one.

| Library | Operation | Run 1 (MB/s) | Run 2 (MB/s) | Change | Largest change for one text |
|---|---|---:|---:|---:|---:|
| uni-algo | validate | 19116 | 18801 | -1.6% | 9.4% |
| uni-algo | utf8to16 | 1172 | 1160 | -1.0% | 10.9% |
| uni-algo | utf8to32 | 1055 | 989 | -6.3% | 15.3% |
| uni-algo | nfc (from nfd) | 647 | 610 | -5.8% | 23.4% |
| uni-algo | nfc (already nfc) | 731 | 698 | -4.5% | 13.2% |
| uni-algo | nfd | 677 | 630 | -7.0% | 16.8% |
| uni-algo | casefold | 1077 | 1145 | +6.4% | 17.0% |
| uni-algo | uppercase | 1072 | 1078 | +0.5% | 13.0% |
| uni-algo | grapheme count | 300 | 295 | -1.6% | 10.6% |
| uni-algo | word boundaries | 228 | 228 | +0.1% | 19.2% |
| uni-algo | sentence boundaries | 226 | 228 | +0.8% | 7.7% |
| uni-algo | line breaks | 144 | 143 | -0.6% | 6.1% |
| uni-algo | display width | 484 | 442 | -8.6% | 17.8% |
| uni-algo v1.3.0 | validate | 1553 | 1387 | -10.7% | 20.7% |
| uni-algo v1.3.0 | utf8to16 | 1110 | 981 | -11.6% | 21.8% |
| uni-algo v1.3.0 | utf8to32 | 838 | 787 | -6.1% | 14.9% |
| uni-algo v1.3.0 | nfc (from nfd) | 502 | 474 | -5.7% | 15.6% |
| uni-algo v1.3.0 | nfc (already nfc) | 565 | 527 | -6.8% | 17.2% |
| uni-algo v1.3.0 | nfd | 575 | 509 | -11.5% | 26.0% |
| uni-algo v1.3.0 | casefold | 642 | 624 | -2.8% | 8.8% |
| uni-algo v1.3.0 | uppercase | 656 | 664 | +1.3% | 13.4% |
| uni-algo v1.3.0 | grapheme count | 204 | 194 | -4.7% | 10.1% |
| uni-algo v1.3.0 | word boundaries | 216 | 211 | -1.9% | 7.6% |
| ICU | validate | 1360 | 1282 | -5.8% | 14.6% |
| ICU | utf8to16 | 571 | 554 | -2.9% | 8.8% |
| ICU | utf8to32 | 749 | 737 | -1.6% | 12.7% |
| ICU | nfc (from nfd) | 705 | 611 | -13.3% | 38.8% |
| ICU | nfc (already nfc) | 1283 | 1008 | -21.5% | 44.9% |
| ICU | nfd | 762 | 702 | -7.9% | 17.4% |
| ICU | casefold | 335 | 333 | -0.5% | 7.7% |
| ICU | uppercase | 246 | 240 | -2.5% | 14.7% |
| ICU | grapheme count | 65 | 63 | -1.9% | 11.6% |
| ICU | word boundaries | 51 | 50 | -2.5% | 8.5% |
| ICU | sentence boundaries | 168 | 162 | -3.2% | 17.6% |
| ICU | line breaks | 94 | 93 | -0.6% | 7.1% |
| simdutf | validate | 19661 | 21906 | +11.4% | 48.8% |
| simdutf | utf8to16 | 4635 | 4659 | +0.5% | 14.6% |
| simdutf | utf8to32 | 2770 | 3189 | +15.1% | 31.9% |
| utf8proc | validate | 751 | 669 | -11.0% | 19.4% |
| utf8proc | utf8to32 | 506 | 519 | +2.6% | 8.6% |
| utf8proc | nfc (from nfd) | 62 | 62 | -0.9% | 20.8% |
| utf8proc | nfc (already nfc) | 60 | 60 | +0.3% | 8.3% |
| utf8proc | nfd | 82 | 78 | -4.5% | 9.8% |
| utf8proc | casefold | 79 | 74 | -6.4% | 12.2% |
| utf8proc | uppercase (simple) | 156 | 144 | -7.8% | 11.9% |
| utf8proc | grapheme count | 143 | 120 | -15.8% | 30.2% |
| utf8proc | display width | 393 | 371 | -5.7% | 12.1% |
| cpp-unicodelib | utf8to16 | 289 | 277 | -4.0% | 12.8% |
| cpp-unicodelib | utf8to32 | 440 | 465 | +5.8% | 23.9% |
| cpp-unicodelib | nfc (from nfd) | 10 | 10 | +0.0% | 9.1% |
| cpp-unicodelib | nfc (already nfc) | 9 | 10 | +2.1% | 40.5% |
| cpp-unicodelib | nfd | 137 | 130 | -5.5% | 13.8% |
| cpp-unicodelib | casefold | 153 | 135 | -11.8% | 18.7% |
| cpp-unicodelib | uppercase | 117 | 106 | -9.1% | 18.0% |
| cpp-unicodelib | grapheme count | 175 | 165 | -5.7% | 16.7% |
| cpp-unicodelib | word boundaries | 106 | 108 | +1.5% | 7.3% |
| cpp-unicodelib | sentence boundaries | 41 | 39 | -4.0% | 15.3% |
| libunicode | utf8to16 | 865 | 788 | -8.8% | 18.1% |
| libunicode | utf8to32 | 780 | 704 | -9.8% | 18.9% |
| libunicode | nfc (from nfd) | 21 | 19 | -10.6% | 19.2% |
| libunicode | nfc (already nfc) | 19 | 19 | -1.0% | 8.5% |
| libunicode | nfd | 48 | 46 | -4.6% | 16.6% |
| libunicode | casefold | 50 | 46 | -7.9% | 18.9% |
| libunicode | uppercase | 60 | 57 | -4.3% | 12.2% |
| libunicode | grapheme count | 76 | 73 | -3.9% | 19.4% |
| libunicode | word boundaries | 115 | 109 | -4.8% | 19.4% |
| libunicode | display width | 71 | 66 | -6.5% | 17.8% |

Largest change of a geometric mean: 21.5%

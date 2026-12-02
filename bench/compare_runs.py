#!/usr/bin/env python3
# Compares two benchmark runs (two results.csv files made by run.sh) and prints
# how much the numbers moved between them, as a Markdown table.
# For every library and operation: the change of the geometric mean over the texts
# and the largest change for a single text, in percent of the first run.
#
# Usage: python3 bench/compare_runs.py bench/results/results.csv bench/results/repeat/results.csv

import csv
import math
import sys
from collections import defaultdict


def load(path):
    data = defaultdict(dict)
    with open(path, newline="") as f:
        for row in csv.DictReader(f):
            data[(row["library"], row["operation"])][row["file"]] = float(row["mb_per_s"])
    return data


def geomean(values):
    return math.exp(sum(math.log(v) for v in values) / len(values))


def main():
    if len(sys.argv) != 3:
        sys.exit("usage: compare_runs.py <first results.csv> <second results.csv>")
    a, b = load(sys.argv[1]), load(sys.argv[2])

    print("| Library | Operation | Run 1 (MB/s) | Run 2 (MB/s) | Change | Largest change for one text |")
    print("|---|---|---:|---:|---:|---:|")
    worst = 0.0
    for key in a:
        if key not in b:
            continue
        files = [f for f in a[key] if f in b[key]]
        if not files:
            continue
        ga = geomean([a[key][f] for f in files])
        gb = geomean([b[key][f] for f in files])
        change = (gb / ga - 1) * 100
        largest = max((abs(b[key][f] / a[key][f] - 1) * 100 for f in files))
        worst = max(worst, abs(change))
        print("| %s | %s | %.0f | %.0f | %+.1f%% | %.1f%% |" % (key[0], key[1], ga, gb, change, largest))
    print()
    print("Largest change of a geometric mean: %.1f%%" % worst)


if __name__ == "__main__":
    main()

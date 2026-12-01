#!/usr/bin/env python3
# Sanity checks for the output of run.sh, used by CI:
# - uni-algo has a result for every operation and every text
# - every speed is a positive number
# - where an older uni-algo release (BENCH_UNI_ALGO_BASELINE) was measured, both
#   versions report the same checksum (output length or count) for each operation
#   and text, so a speed change is not hiding a change in the result
# - the generated README.md exists, and when matplotlib is installed, the charts
#   for the libraries that were measured
# Usage: check_results.py <out-dir>

import csv
import os
import sys

OPS = ["validate", "utf8to16", "utf8to32", "nfc (from nfd)", "nfc (already nfc)", "nfd",
       "casefold", "uppercase", "grapheme count", "word boundaries", "sentence boundaries",
       "line breaks", "display width"]
TEXTS = 12


def main():
    out = sys.argv[1]
    errors = []
    rows = {}
    with open(os.path.join(out, "results.csv"), newline="") as f:
        for row in csv.DictReader(f):
            key = (row["library"], row["operation"], row["file"])
            if key in rows:
                errors.append("duplicate result: %s" % (key,))
            rows[key] = row
            if not float(row["mb_per_s"]) > 0:
                errors.append("speed is not positive: %s" % (key,))

    for op in OPS:
        n = sum(1 for (lib, o, _) in rows if lib == "uni-algo" and o == op)
        if n != TEXTS:
            errors.append("uni-algo has %d results for '%s', expected %d" % (n, op, TEXTS))

    for (lib, op, file), row in rows.items():
        if not lib.startswith("uni-algo "):
            continue
        current = rows.get(("uni-algo", op, file))
        if current is None:
            errors.append("%s measured '%s' on %s but uni-algo did not" % (lib, op, file))
        elif current["checksum"] != row["checksum"]:
            errors.append("checksum of '%s' on %s: %s %s, uni-algo %s"
                          % (op, file, lib, row["checksum"], current["checksum"]))

    if not os.path.exists(os.path.join(out, "README.md")):
        errors.append("README.md was not generated")
    try:
        import matplotlib  # noqa: F401
        libs = {lib for (lib, _, _) in rows}
        expected = []
        if any(lib.startswith("uni-algo ") for lib in libs):
            expected.append("speedup")
        if libs & {"ICU", "simdutf", "utf8proc", "cpp-unicodelib", "libunicode"}:
            expected.append("overview")
        if "ICU" in libs:
            expected.append("vs-icu")
        if libs & {"utf8proc", "cpp-unicodelib", "libunicode"}:
            expected.append("vs-small")
        for name in expected:
            for suffix in ("", "-dark"):
                path = os.path.join(out, "charts", name + suffix + ".svg")
                if not os.path.exists(path):
                    errors.append(path + " was not generated")
    except ImportError:
        pass

    for e in errors:
        print("error:", e)
    print("%d results checked, %d errors" % (len(rows), len(errors)))
    sys.exit(1 if errors else 0)


if __name__ == "__main__":
    main()

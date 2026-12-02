#!/usr/bin/env python3
# Draws the summary charts from the output of run.sh as SVG files:
#   <out>/charts/<name>.svg and <out>/charts/<name>-dark.svg (for dark themes)
#
#   overview.svg    how much faster uni-algo is than every library, one row per operation
#   speedup.svg     this version compared with the BENCH_UNI_ALGO_BASELINE release
#   vs-icu.svg      uni-algo compared with ICU
#   vs-small.svg    uni-algo compared with the fastest of utf8proc, cpp-unicodelib, libunicode
#
# Every value is a geometric mean over the texts, as in results/README.md.
# Needs matplotlib (pip install matplotlib). Usage: charts.py <out-dir>

import csv
import math
import os
import sys
from collections import defaultdict

import matplotlib

matplotlib.use("Agg")
# Same SVG ids on every run, so regenerating unchanged results does not change the files
matplotlib.rcParams["svg.hashsalt"] = "uni-algo-bench"
import matplotlib.pyplot as plt  # noqa: E402
from matplotlib.ticker import FixedLocator, NullLocator  # noqa: E402

OPS = ["validate", "utf8to16", "utf8to32", "nfc (from nfd)", "nfc (already nfc)", "nfd",
       "casefold", "uppercase", "grapheme count", "word boundaries", "sentence boundaries",
       "line breaks", "display width"]
SMALL = ["utf8proc", "cpp-unicodelib", "libunicode"]
OTHERS = ["ICU", "simdutf"] + SMALL

THEMES = {
    "light": {"surface": "#ffffff", "text": "#191919", "muted": "#666666", "grid": "#e4e4e4",
              "faster": "#257de0", "slower": "#f47230", "same": "#9c9c9c",
              "tint_win": "#dcebfb", "tint_lose": "#fde3d4", "tint_same": "#eeeeee", "tint_none": "#ffffff"},
    "dark": {"surface": "#0d1117", "text": "#efefef", "muted": "#9c9c9c", "grid": "#30363d",
             "faster": "#338ced", "slower": "#e76624", "same": "#6e7681",
             "tint_win": "#13304f", "tint_lose": "#4a2614", "tint_same": "#21262d", "tint_none": "#0d1117"},
}


# Differences under 6% are within the run-to-run noise seen on the test machine
NOISE = 1.06


def same(r):
    return 1 / NOISE < r < NOISE


def geomean(values):
    return math.exp(sum(math.log(v) for v in values) / len(values))


def load(out):
    speed = defaultdict(dict)
    with open(os.path.join(out, "results.csv"), newline="") as f:
        for row in csv.DictReader(f):
            op = "uppercase" if row["operation"] == "uppercase (simple)" else row["operation"]
            speed[(op, row["library"])][row["file"]] = float(row["mb_per_s"])
    return {k: geomean(list(v.values())) for k, v in speed.items()}


def ratio_label(r):
    return f"{r:.1f}x" if r < 9.95 else f"{r:.0f}x"


def draw(path, theme, title, subtitle, rows, log, note=None, room=2.2):
    """rows: list of (label, ratio, annotation); ratio > 1 means uni-algo (or this version) is faster."""
    t = THEMES[theme]
    plt.rcParams.update({"font.family": "sans-serif",
                         "font.sans-serif": ["Helvetica", "Arial", "DejaVu Sans"],
                         "svg.fonttype": "none", "font.size": 11})
    height = 1.35 + 0.36 * len(rows) + (0.3 if note else 0)
    fig, ax = plt.subplots(figsize=(8.2, height))
    fig.patch.set_facecolor(t["surface"])
    ax.set_facecolor(t["surface"])

    labels = [r[0] for r in rows]
    values = [r[1] for r in rows]
    y = list(range(len(rows)))
    colors = [t["same"] if same(v) else t["faster"] if v >= 1 else t["slower"] for v in values]

    if log:
        ax.set_xscale("log")
        lo = min(min(values) / 1.6, 0.5)
        hi = max(max(values) * room, 2)
        ax.set_xlim(lo, hi)
        ax.barh(y, [v - 1 if v >= 1 else -(1 - v) for v in values], left=1, height=0.62,
                color=colors, zorder=2)
        ticks = [x for x in (0.05, 0.1, 0.2, 0.5, 1, 2, 5, 10, 20, 50) if lo <= x <= hi]
        ax.xaxis.set_major_locator(FixedLocator(ticks))
        ax.xaxis.set_minor_locator(NullLocator())
        ax.set_xticklabels([("1/%gx" % (1 / x)) if x < 1 else "%gx" % x for x in ticks])
    else:
        hi = max(values) * 1.28
        ax.set_xlim(0, hi)
        ax.barh(y, values, height=0.62, color=colors, zorder=2)
        ticks = [x for x in range(0, int(hi) + 1)]
        ax.xaxis.set_major_locator(FixedLocator(ticks))
        ax.set_xticklabels(["%dx" % x for x in ticks])

    for yi, (label, v, annotation) in zip(y, rows):
        text = annotation
        if same(v):
            ax.text(max(v, 1) * (1.06 if log else 1) + (0 if log else hi * 0.012), yi, text, va="center",
                    ha="left", color=t["muted"], fontsize=10)
        elif v >= 1:
            ax.text(v * (1.06 if log else 1) + (0 if log else hi * 0.012), yi, text, va="center",
                    ha="left", color=t["text"], fontsize=10)
        else:
            ax.text(v / 1.06, yi, text, va="center", ha="right", color=t["text"], fontsize=10)

    ax.axvline(1, color=t["muted"], linewidth=1, zorder=3)
    ax.set_yticks(y)
    ax.set_yticklabels(labels, color=t["text"])
    ax.invert_yaxis()
    ax.tick_params(axis="x", colors=t["muted"], length=0)
    ax.tick_params(axis="y", length=0)
    ax.grid(axis="x", color=t["grid"], linewidth=0.8, zorder=0)
    for spine in ax.spines.values():
        spine.set_visible(False)

    fig.text(0.012, 1 - 0.22 / height, title, fontsize=13.5, fontweight="bold", color=t["text"],
             ha="left", va="top")
    fig.text(0.012, 1 - 0.52 / height, subtitle, fontsize=10, color=t["muted"], ha="left", va="top")
    if note:
        fig.text(0.012, 0.12 / height, note, fontsize=9, color=t["muted"], ha="left", va="bottom")
    fig.subplots_adjust(left=0.2, right=0.97, top=1 - 0.95 / height,
                        bottom=(0.42 + (0.3 if note else 0)) / height)
    fig.savefig(path, facecolor=t["surface"], metadata={"Date": None})
    plt.close(fig)


def draw_overview(path, theme, g, libs, ops, note):
    """A grid: one row per operation, one column per library. The uni-algo column
    shows MB/s, the others show how much faster uni-algo is than that library
    (or how much slower, where that library is faster)."""
    t = THEMES[theme]
    plt.rcParams.update({"font.family": "sans-serif",
                         "font.sans-serif": ["Helvetica", "Arial", "DejaVu Sans"],
                         "svg.fonttype": "none", "font.size": 11})
    label_w, col_w, row_h, head_h, top_h, foot_h = 1.75, 1.18, 0.34, 0.62, 1.0, 0.75
    # The title, legend and notes are single lines, so keep at least the width of the full grid
    width = max(label_w + col_w * len(libs) + 0.15, 9.0)
    height = top_h + head_h + row_h * len(ops) + foot_h
    fig = plt.figure(figsize=(width, height))
    fig.patch.set_facecolor(t["surface"])
    ax = fig.add_axes([0, 0, 1, 1])
    ax.set_xlim(0, width)
    ax.set_ylim(height, 0)
    ax.axis("off")

    cells = []
    for op in ops:
        ua = g.get((op, "uni-algo"))
        for lib in libs[1:]:
            v = g.get((op, lib))
            if v is not None and ua is not None:
                cells.append(ua / v)
    wins = sum(1 for r in cells if r >= NOISE)
    losses = sum(1 for r in cells if r <= 1 / NOISE)

    ax.text(0.12, 0.3, "How much faster uni-algo is than each library", fontsize=13.5,
            fontweight="bold", color=t["text"], va="center")
    ax.text(0.12, 0.64, "uni-algo is faster in %d of %d comparisons, the other library in %d.  "
            "Blue: uni-algo is faster.  Orange: the other library is faster.  Gray: within 6%%."
            % (wins, len(cells), losses), fontsize=10, color=t["muted"], va="center")

    y0 = top_h + head_h
    for j, lib in enumerate(libs):
        x = label_w + col_w * j + col_w / 2
        ax.text(x, top_h + head_h * 0.36, lib, ha="center", va="center", fontsize=10.5,
                fontweight="bold", color=t["text"])
        ax.text(x, top_h + head_h * 0.76, "speed" if lib == "uni-algo" else "uni-algo is", ha="center",
                va="center", fontsize=8.5, color=t["muted"])
    for i, op in enumerate(ops):
        y = y0 + row_h * i
        ax.text(0.12, y + row_h / 2, op, va="center", fontsize=10.5, color=t["text"])
        ua = g.get((op, "uni-algo"))
        for j, lib in enumerate(libs):
            x = label_w + col_w * j
            v = g.get((op, lib))
            weight, edge = "normal", "none"
            if lib == "uni-algo":
                fill, text, color = t["tint_same"], "%s MB/s" % format(round(ua), ","), t["text"]
            elif v is None or ua is None:
                fill, text, color = t["tint_none"], "", t["muted"]
            else:
                r = ua / v
                if same(r):
                    fill, text, color = t["tint_same"], "about the same", t["text"]
                elif r > 1:
                    fill, text, color, weight = t["faster"], ratio_label(r) + " faster", "#ffffff", "bold"
                else:
                    fill, text, color, weight = t["tint_lose"], ratio_label(1 / r) + " slower", t["text"], "bold"
                    edge = t["slower"]
            ax.add_patch(plt.Rectangle((x + 0.03, y + 0.03), col_w - 0.06, row_h - 0.06,
                                       facecolor=fill, edgecolor=edge, linewidth=1.2))
            ax.text(x + col_w / 2, y + row_h / 2, text, ha="center", va="center", fontsize=9.5, color=color,
                    fontweight=weight)
    ax.text(0.12, y0 + row_h * len(ops) + 0.3, note, fontsize=9, color=t["muted"], va="center")
    ax.text(0.12, y0 + row_h * len(ops) + 0.55,
            "Each cell: uni-algo's speed relative to that library (\"4.0x slower\": that library is 4.0x faster). "
            "Empty: no such function.",
            fontsize=9, color=t["muted"], va="center")
    fig.savefig(path, facecolor=t["surface"], metadata={"Date": None})
    plt.close(fig)


def main():
    out = sys.argv[1]
    g = load(out)
    env = {}
    with open(os.path.join(out, "environment.txt")) as f:
        for line in f:
            k, _, v = line.partition(":")
            env[k.strip()] = v.strip()
    compiler = env.get("compiler version", "").split()
    name = "Clang" if "clang" in env.get("compiler version", "") else "GCC"
    where = "%s %s %s" % (name, compiler[-1] if compiler else "?", env.get("CMAKE_CXX_FLAGS_RELEASE", "").split(" ")[0])
    charts = []

    base = env.get("BENCH_UNI_ALGO_BASELINE")
    if base and any((op, "uni-algo " + base) in g for op in OPS):
        rows = []
        for op in OPS:
            if (op, "uni-algo " + base) in g:
                r = g[(op, "uni-algo")] / g[(op, "uni-algo " + base)]
                rows.append((op, r, "no change" if same(r) else ratio_label(r)))
        version = env.get("uni-algo", "this version").split()[0].split("-")[0]
        charts.append(("speedup", "uni-algo %s compared with %s" % (version, base),
                       "Speed relative to %s, higher is better. Gray: within run-to-run noise (geometric mean of 12 texts; %s)" % (base, where),
                       rows, False, None))

    if any((op, "ICU") in g for op in OPS):
        rows = []
        for op in OPS:
            if (op, "ICU") in g and (op, "uni-algo") in g:
                r = g[(op, "uni-algo")] / g[(op, "ICU")]
                rows.append((op, r, "about the same" if same(r) else ratio_label(r) + " faster" if r >= 1
                             else ratio_label(1 / r) + " slower"))
        icu = env.get("ICU", "")
        charts.append(("vs-icu", "uni-algo compared with ICU " + icu,
                       "Right: uni-algo is faster. Left: ICU is faster (geometric mean of 12 texts, log scale)",
                       rows, True,
                       "ICU uses dictionaries for Thai, Chinese and Japanese words and Thai lines, so it does more "
                       "work there (see bench/README.md)."))

    if any((op, lib) in g for op in OPS for lib in SMALL):
        rows = []
        for op in OPS:
            others = [(g[(op, lib)], lib) for lib in SMALL if (op, lib) in g]
            if not others or (op, "uni-algo") not in g:
                continue
            best, lib = max(others)
            r = g[(op, "uni-algo")] / best
            rows.append((op, r, "about the same as " + lib if same(r) else
                         ("%s faster than %s" if r >= 1 else "%s slower than %s")
                         % (ratio_label(r if r >= 1 else 1 / r), lib)))
        charts.append(("vs-small", "uni-algo compared with the other small libraries",
                       "Against the fastest of utf8proc, cpp-unicodelib and libunicode for each operation (log scale)",
                       rows, True,
                       "utf8proc's uppercase is simple (one-to-one) mapping, less work than full uppercase."))

    os.makedirs(os.path.join(out, "charts"), exist_ok=True)
    libs = ["uni-algo"] + [lib for lib in OTHERS if any((op, lib) in g for op in OPS)]
    if len(libs) > 1:
        ops = [op for op in OPS if (op, "uni-algo") in g]
        note = "Geometric mean of 12 texts; %s." % where
        if "utf8proc" in libs:
            note += " utf8proc's uppercase is simple (one-to-one) mapping, less work than full uppercase."
        for theme in THEMES:
            suffix = "" if theme == "light" else "-dark"
            draw_overview(os.path.join(out, "charts", "overview" + suffix + ".svg"), theme, g, libs, ops, note)
    for name, title, subtitle, rows, log, note in charts:
        for theme in THEMES:
            suffix = "" if theme == "light" else "-dark"
            draw(os.path.join(out, "charts", name + suffix + ".svg"), theme, title, subtitle, rows, log, note,
                 room=6 if name == "vs-small" else 2.2)


if __name__ == "__main__":
    main()

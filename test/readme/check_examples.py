#!/usr/bin/env python3
"""Compile and run every C++ example in a Markdown file and check its output.

Every ```cpp block becomes one program: the #include lines go to the top of the file,
everything else goes into main(). If the block contains "// Output:", the comment lines
after it are the expected output (several "// Output:" parts are joined), and the program
must print exactly that. A block without "// Output:" only has to compile and run.

Usage: check_examples.py README.md [--cxx g++] [--keep DIR]
"""

import argparse
import os
import re
import shutil
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

PRELUDE = """\
#include <algorithm>
#include <cassert>
#include <iostream>
#include <iterator>
#include <string>
#include <string_view>
#include <vector>
#include "uni_algo/all.h"
"""

FLAGS = ["-std=c++17", "-O1", "-Wall", "-Wextra", "-Werror",
         "-Wno-unused-result", "-Wno-unused-variable", "-Wno-unused-value"]


def extract_blocks(path):
    blocks = []
    lines = open(path, encoding="utf-8").read().split("\n")
    i = 0
    while i < len(lines):
        if lines[i].strip() == "```cpp":
            start = i + 1
            i += 1
            while lines[i].strip() != "```":
                i += 1
            blocks.append((start + 1, lines[start:i]))
        i += 1
    return blocks


def make_program(code):
    includes, body, expected = [], [], []
    has_output = False
    in_output = False
    for line in code:
        if line.startswith("#include"):
            includes.append(line)
            continue
        if line.strip() == "// Output:":
            has_output = True
            in_output = True
            continue
        if in_output:
            if line.startswith("//"):
                text = line[2:]
                expected.append(text[1:] if text.startswith(" ") else text)
                continue
            in_output = False
        body.append(line)
    source = PRELUDE + "\n".join(includes) + "\n\nint main()\n{\n"
    source += "\n".join("    " + l if l else "" for l in body) + "\n}\n"
    return source, ("\n".join(expected) + "\n" if has_output else None)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("markdown")
    parser.add_argument("--cxx", default=os.environ.get("CXX", "g++"))
    parser.add_argument("--keep", help="directory to keep the generated programs in")
    args = parser.parse_args()

    work = args.keep or tempfile.mkdtemp()
    os.makedirs(work, exist_ok=True)
    include = ["-I", os.path.join(ROOT, "include")]

    data_obj = os.path.join(work, "data.o")
    subprocess.run([args.cxx, *FLAGS, *include, "-c", os.path.join(ROOT, "src", "data.cpp"),
                    "-o", data_obj], check=True)

    # All download links must point to the same version, so none is left behind after a release
    versions = set(re.findall(r"archive/v(\d+\.\d+\.\d+)", open(args.markdown, encoding="utf-8").read()))
    if len(versions) > 1:
        print(f"FAIL {args.markdown}: different versions in download links: {sorted(versions)}")
        return 1

    blocks = extract_blocks(args.markdown)
    if not blocks:
        print(f"no ```cpp blocks in {args.markdown}")
        return 1

    failed = 0
    for line_no, code in blocks:
        name = f"{os.path.basename(args.markdown)}:{line_no}"
        source, expected = make_program(code)
        src = os.path.join(work, f"example_{line_no}.cpp")
        exe = os.path.join(work, f"example_{line_no}")
        with open(src, "w", encoding="utf-8") as f:
            f.write(source)

        build = subprocess.run([args.cxx, *FLAGS, *include, src, data_obj, "-o", exe],
                               capture_output=True, text=True)
        if build.returncode != 0:
            print(f"FAIL {name}: does not compile ({src})\n{build.stderr}")
            failed += 1
            continue

        run = subprocess.run([exe], capture_output=True)
        out = run.stdout.decode("utf-8", errors="replace")
        if run.returncode != 0:
            print(f"FAIL {name}: exit code {run.returncode}\n{out}{run.stderr.decode(errors='replace')}")
            failed += 1
        elif expected is not None and out != expected:
            print(f"FAIL {name}: wrong output\n--- expected\n{expected}--- actual\n{out}")
            failed += 1
        else:
            print(f"ok   {name}" + ("" if expected is not None else " (compiles and runs)"))

    print(f"{len(blocks) - failed} of {len(blocks)} examples passed")
    if not args.keep:
        shutil.rmtree(work, ignore_errors=True)
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())

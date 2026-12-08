#!/usr/bin/env python3
# Single header generator for uni-algo.
# License: Public Domain or MIT - choose whatever you want.
# See LICENSE.md
#
# Makes one header from the files in include/uni_algo by following their
# #include "..." directives, so the result always matches the sources:
#
#   python3 tools/single_include.py [--include-dir include] [--output-dir .]
#
# It writes two files:
#   uni_algo.h      everything in uni_algo/all.h
#   uni_algo_ext.h  the same plus the extensions in uni_algo/ext
#
# The single header is the header-only version of the library (UNI_ALGO_STATIC_DATA).
#
# How the files are joined, so that each file is in the output once and every
# configuration (UNI_ALGO_DISABLE_* and the other defines in config.h) still works:
# - A file without an include guard (internal_defines.h, internal_undefs.h,
#   the data tables) is copied at every #include, as the compiler does.
# - A file with an include guard that is included from one place is copied there.
#   It is also copied at every #include (the guard skips the later copies) if it is
#   included after a file without a guard, because then it needs the macros that
#   file defines (internal_stages.h after internal_defines.h).
# - A file with an include guard that is included from several places goes before
#   the files that include it, inside #if with the conditions that hold at every
#   place where it is included (for example !defined(UNI_ALGO_DISABLE_PROP)),
#   so it is compiled whenever one of these #include lines would be.
#   These conditions may only use macros that the user or config.h defines.
# - The include guards stay. #include <...> lines stay as they are.

import argparse
import os
import re
import sys

INCLUDE_RE = re.compile(r'^\s*#\s*include\s*"([^"]+)"')
IF_RE = re.compile(r'^\s*#\s*if\s+(.*)$')
IFDEF_RE = re.compile(r'^\s*#\s*ifdef\s+(\w+)')
IFNDEF_RE = re.compile(r'^\s*#\s*ifndef\s+(\w+)')
ELIF_RE = re.compile(r'^\s*#\s*elif\s+(.*)$')
ELSE_RE = re.compile(r'^\s*#\s*else\b')
ENDIF_RE = re.compile(r'^\s*#\s*endif\b')
DEFINE_RE = re.compile(r'^\s*#\s*define\s+(\w+)')
IDENT_RE = re.compile(r'[A-Za-z_]\w*')
VERSION_RE = re.compile(r'#define\s+UNI_ALGO_CPP_LIB_VERSION\s+(\d+)')
UNICODE_RE = re.compile(r'#define\s+UNI_ALGO_UNICODE_VERSION\s+(\d+)')

ALL_HEADERS = ['uni_algo/all.h']
EXT_HEADERS = [
    'uni_algo/ext/ascii.h',
    'uni_algo/ext/translit/macedonian_to_latin_docs.h',
    'uni_algo/ext/translit/japanese_kana_to_romaji_hepburn.h',
]
# The only file that may define macros used in the conditions of the files that are moved up
CONFIG = 'uni_algo/config.h'


class GenError(Exception):
    pass


def read_lines(path):
    with open(path, encoding='utf-8', newline='') as f:
        text = f.read()
    if '\r' in text:
        raise GenError(path + ': CR line endings are not expected')
    lines = text.split('\n')
    if lines and lines[-1] == '':
        lines.pop()
    return lines


def strip_comment(text):
    return re.sub(r'//.*$|/\*.*?\*/', '', text).strip()


def is_comment(line):
    s = line.strip()
    return s.startswith('//') or s.startswith('/*') or s.startswith('*') or s.endswith('*/')


def is_if(line):
    return IF_RE.match(line) or IFDEF_RE.match(line) or IFNDEF_RE.match(line)


def negate(expr):
    return expr[1:] if expr.startswith('!') else '!' + expr


def find_guard(lines):
    """Return the guard macro if the file is '#ifndef X / #define X ... #endif', else None."""
    code = [i for i, line in enumerate(lines) if line.strip() and not is_comment(line)]
    if len(code) < 3:
        return None
    first = IFNDEF_RE.match(lines[code[0]])
    second = DEFINE_RE.match(lines[code[1]])
    if not first or not second or first.group(1) != second.group(1):
        return None
    if not ENDIF_RE.match(lines[code[-1]]):
        return None
    # The #endif at the end must close the #ifndef at the start
    depth = 0
    for i in code:
        if is_if(lines[i]):
            depth += 1
        elif ENDIF_RE.match(lines[i]):
            depth -= 1
            if depth == 0 and i != code[-1]:
                return None
    return first.group(1)


class Conditions:
    """The #if/#elif/#else conditions that are open at the current line of a file."""

    def __init__(self):
        self.levels = []  # per level: (conditions of the earlier branches, condition of this branch)

    def update(self, line):
        m = IF_RE.match(line)
        if m:
            self.levels.append(([], '(' + strip_comment(m.group(1)) + ')'))
            return
        m = IFDEF_RE.match(line)
        if m:
            self.levels.append(([], 'defined(' + m.group(1) + ')'))
            return
        m = IFNDEF_RE.match(line)
        if m:
            self.levels.append(([], '!defined(' + m.group(1) + ')'))
            return
        m = ELIF_RE.match(line)
        if m:
            earlier, current = self.pop(line)
            self.levels.append((earlier + [current], '(' + strip_comment(m.group(1)) + ')'))
            return
        if ELSE_RE.match(line):
            earlier, current = self.pop(line)
            self.levels.append((earlier + [current], None))
            return
        if ENDIF_RE.match(line):
            self.pop(line)

    def pop(self, line):
        if not self.levels:
            raise GenError('"' + line.strip() + '" without #if')
        return self.levels.pop()

    def current(self, skip):
        """The open conditions as a set of expressions, without the first `skip` levels (the guard)."""
        result = set()
        for earlier, current in self.levels[skip:]:
            result.update(negate(e) for e in earlier)
            if current is not None:
                result.update(split_and(current))
        return frozenset(result)


def split_and(expr):
    """'(!defined(A) && !defined(B))' -> ['!defined(A)', '!defined(B)'], other expressions stay whole."""
    m = re.fullmatch(r'\((.*)\)', expr)
    if m:
        atoms = [a.strip() for a in m.group(1).split('&&')]
        if all(re.fullmatch(r'!?defined\(\w+\)', a) for a in atoms):
            return atoms
    return [expr]


class Amalgamator:
    def __init__(self, include_dir, roots):
        self.include_dir = os.path.abspath(include_dir)
        self.roots = [os.path.normpath(os.path.join(self.include_dir, r)) for r in roots]
        self.cache = {}

    def rel(self, path):
        return os.path.relpath(path, self.include_dir).replace(os.sep, '/')

    def load(self, path):
        if path not in self.cache:
            if not os.path.isfile(path):
                raise GenError('not found: ' + self.rel(path))
            lines = read_lines(path)
            self.cache[path] = (lines, find_guard(lines))
        return self.cache[path]

    def guarded(self, path):
        return self.load(path)[1] is not None

    def target(self, path, name):
        return os.path.normpath(os.path.join(os.path.dirname(path), name))

    # Pass 1: find every #include of the files with a guard

    def scan(self):
        self.sites = {}  # guarded file -> [(guarded file that includes it, conditions at the #include)]
        self.everywhere = set()  # guarded files that are copied at every #include
        self.order = []  # guarded files, each after the files it includes
        visited = set()

        def visit(path):
            visited.add(path)
            deps = []

            def on_include(target, conds, in_context):
                self.sites.setdefault(target, []).append((path, conds))
                if in_context:
                    self.everywhere.add(target)
                if target not in deps:
                    deps.append(target)

            self.walk(path, True, frozenset(), [path], on_include)
            for dep in deps:
                if dep not in visited:
                    visit(dep)
            self.order.append(path)

        for root in self.roots:
            if not self.guarded(root):
                raise GenError(self.rel(root) + ': must have an include guard')
            if root not in visited:
                visit(root)

    def walk(self, path, guarded, outer, stack, on_include):
        """Call on_include(target, conditions, in_context) for every guarded file that the file
        includes, going into the included files without a guard. in_context: an earlier line
        of the same file includes a file without a guard."""
        lines, _ = self.load(path)
        conds = Conditions()
        skip = 1 if guarded else 0
        in_context = False
        for line in lines:
            m = INCLUDE_RE.match(line)
            if m:
                target = self.target(path, m.group(1))
                if target in stack:
                    raise GenError('include cycle: ' + ' -> '.join(self.rel(p) for p in stack + [target]))
                here = outer | conds.current(skip)
                if self.guarded(target):
                    on_include(target, here, in_context)
                else:
                    in_context = True
                    self.walk(target, False, here, stack + [target], on_include)
                continue
            try:
                conds.update(line)
            except GenError as e:
                raise GenError(self.rel(path) + ': ' + str(e))
        if conds.levels:
            raise GenError(self.rel(path) + ': unbalanced #if/#endif')

    # Pass 2: decide where each file goes

    def plan(self):
        self.scan()
        # Files that are included from several places go up front
        self.moved = [p for p in self.order if len(self.sites.get(p, [])) > 1
                      and p not in self.roots and p not in self.everywhere]
        # The conditions under which each file is compiled, the files that include it first
        self.compiled = {}
        for path in reversed(self.order):
            if path in self.roots:
                self.compiled[path] = frozenset()
                continue
            sets = [self.compiled[parent] | conds for parent, conds in self.sites[path]]
            self.compiled[path] = frozenset.intersection(*sets)
        # A moved file is checked above the lines that come before its #include lines,
        # so its conditions must not use macros that the library defines (except config.h,
        # which is moved first because every file includes it)
        config = os.path.normpath(os.path.join(self.include_dir, CONFIG))
        defined = set()
        for path, (lines, _) in self.cache.items():
            if path != config:
                defined.update(m.group(1) for m in map(DEFINE_RE.match, lines) if m)
        for path in self.moved:
            names = set()
            for expr in self.compiled[path]:
                names.update(n for n in IDENT_RE.findall(expr) if n != 'defined')
            bad = sorted(names & defined)
            if bad:
                raise GenError(self.rel(path) + ' is included from several places under conditions '
                               'that use macros defined in the library: ' + ', '.join(bad))
            if names and (config not in self.moved or self.compiled[config]
                          or self.moved.index(config) > self.moved.index(path)):
                raise GenError(CONFIG + ' must come before ' + self.rel(path))

    # Pass 3: write

    def emit(self):
        self.plan()
        out = []
        for path in self.moved:
            cond = ' && '.join(sorted(self.compiled[path]))
            if cond:
                out.append('#if ' + cond)
            self.copy(path, out)
            if cond:
                out.append('#endif')
            out.append('')
        for root in self.roots:
            self.copy(root, out)
            out.append('')
        return out

    def copy(self, path, out):
        lines, _ = self.load(path)
        out.append('// ---- ' + self.rel(path) + ' ----')
        for line in lines:
            m = INCLUDE_RE.match(line)
            if m:
                target = self.target(path, m.group(1))
                out.append('// ' + line.strip())
                if target in self.moved or target in self.roots:
                    continue  # it is above or below in the output
                self.copy(target, out)
                continue
            out.append(line)
        out.append('// ---- end of ' + self.rel(path) + ' ----')


def comment_block(text):
    lines = text.rstrip('\n').split('\n')
    return '\n'.join(['/*'] + [(' * ' + line).rstrip() for line in lines] + [' */'])


def version_string(include_dir, regex, name):
    path = os.path.join(include_dir, 'uni_algo', 'impl', name)
    with open(path, encoding='utf-8') as f:
        m = regex.search(f.read())
    if not m:
        raise GenError('version not found in ' + name)
    v = int(m.group(1))
    return '{}.{}.{}'.format(v // 1000000, v // 1000 % 1000, v % 1000)


def generate(include_dir, roots, guard, license_text, data_license_text):
    body = Amalgamator(include_dir, roots).emit()

    lib_version = version_string(include_dir, VERSION_RE, 'impl_cpp_lib_version.h')
    unicode_version = version_string(include_dir, UNICODE_RE, 'impl_unicode_version.h')

    head = [
        '/* uni-algo ' + lib_version + ' (Unicode ' + unicode_version + '), single header version.',
        ' * C++ Standard Library wrapper for Unicode Algorithms Implementation.',
        ' * https://github.com/jhtrace/uni-algo',
        ' * License: Public Domain or MIT - choose whatever you want.',
        ' * The Unicode data is under the Unicode License v3.',
        ' * See the notices at the end of this file. */',
        '',
        '// Generated from the files in include/uni_algo by tools/single_include.py. Do not edit.',
        '// This is the header-only version of the library: the Unicode data is in this file',
        '// and there is nothing to compile or link. una::locale::system() is not available,',
        '// the same as in the header-only version with CMake.',
        '',
        '#ifndef ' + guard,
        '#define ' + guard,
        '',
        '#ifndef UNI_ALGO_STATIC_DATA',
        '#define UNI_ALGO_STATIC_DATA',
        '#endif',
        '',
    ]
    tail = [
        '#endif // ' + guard,
        '',
        comment_block(license_text),
        '',
        comment_block(data_license_text),
        '',
    ]
    return '\n'.join(head + body + tail)


def main():
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    parser = argparse.ArgumentParser(description='Generate the single header version of uni-algo.')
    parser.add_argument('--include-dir', default=os.path.join(root, 'include'),
                        help='directory that contains uni_algo/ (default: include)')
    parser.add_argument('--license', default=None,
                        help='license file (default: LICENSE.md next to the include directory)')
    parser.add_argument('--output-dir', default='.', help='where to write the files (default: .)')
    args = parser.parse_args()

    include_dir = os.path.abspath(args.include_dir)
    license_path = args.license or os.path.join(os.path.dirname(include_dir), 'LICENSE.md')
    data_license_path = os.path.join(include_dir, 'uni_algo', 'impl', 'data', 'LICENSE.txt')

    try:
        license_text = '\n'.join(read_lines(license_path))
        data_license_text = '\n'.join(read_lines(data_license_path))
        outputs = {
            'uni_algo.h': generate(include_dir, ALL_HEADERS, 'UNI_ALGO_SINGLE_INCLUDE_H',
                                   license_text, data_license_text),
            'uni_algo_ext.h': generate(include_dir, ALL_HEADERS + EXT_HEADERS,
                                       'UNI_ALGO_SINGLE_INCLUDE_EXT_H', license_text, data_license_text),
        }
    except GenError as e:
        print('error: ' + str(e), file=sys.stderr)
        return 1

    os.makedirs(args.output_dir, exist_ok=True)
    for name, text in outputs.items():
        path = os.path.join(args.output_dir, name)
        with open(path, 'w', encoding='utf-8', newline='\n') as f:
            f.write(text)
        print('{}: {:,} bytes'.format(path, len(text.encode('utf-8'))))
    return 0


if __name__ == '__main__':
    sys.exit(main())

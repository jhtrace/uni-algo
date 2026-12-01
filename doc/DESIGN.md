# Design

Why the library exists, the principles it follows and the Unicode algorithms it implements.

## Introduction

There are plenty of Unicode libraries for C/C++ out there that implement random
Unicode algorithms, but many of them don't handle ill-formed UTF sequences at all.<br>
In the best-case scenario, you'll get an exception/error; in the worst-case, undefined behavior.
The biggest problem is that in 99% cases everything will be fine.
This is inappropriate for security reasons.<br>
This library handles such problems (there are not only ill-formed sequences actually)
properly and always according to The Unicode Standard.

In C/C++, unlike some other programming languages, there is no safe type for UTF-8/UTF-16
that guarantees that the data will be well-formed; this makes the problem even worse.
The library doesn't introduce such a type either because the library doesn't work with
types/strings/files/streams, it works with the data inside them and makes it safe when it's needed.

Check this article if you want more information about ill-formed sequences: https://hsivonen.fi/broken-utf-8<br>
It is a bit outdated because ICU (International Components for Unicode) now uses W3C conformant
implementation too, but the information in the article is very useful.<br>
This library does use W3C conformant implementation too.

## Principles

The design of the library follows these principles:<br>
Security. Performance. Usability. Portability.

Security means:
- None of the functions can ever produce an ill-formed UTF-8/16/32 sequence, even if the input was some random bytes;
this also means that the data can never cause an undefined behavior.
- All standards are followed exactly as written,
which also means that all the Unicode algorithms are conformant with The Unicode Standard.
- Test files provided by The Unicode Standard are used with many other tests.
- The library never uses dangerous things like pointer casts etc.
- The library has two levels: a low level of pure algorithms where very few things are allowed,
and a wrapper level of very easy-to-use functions and ranges.
- The library does not use raw pointers or C arrays, and uses safe iterators and arrays with bounds checks through
[the safe layer](https://github.com/uni-algo/uni-algo/blob/main/doc/SAFE_LAYER.md) in debug, with the ability to enable it in release.
- GCC with `-Wall` and many extra warnings is used in the development and Clang-Tidy is used as a static analyzer.

Performance means:
- The library is designed for the performance from the beginning.
- The performance is at least the same as other implementations.
- Most of the optimization techniques that are mentioned in The Unicode Standard are used.
- The library uses low-level optimizations when it's possible.

Usability means:
- The only dependency is the C++ standard library.
- Most of the functions can be used in a single line. See [EXAMPLES.md](EXAMPLES.md).
- The library doesn't introduce new types for strings it uses: `std::string`, `std::u16string` etc.
- Ranges and views are compatible with the C++ standard library.
- The library doesn't use exceptions or RTTI, so it can be compiled with `-fno-exceptions` and `-fno-rtti`.
- The library itself is header-only, but Unicode data (one .cpp file) must be compiled.
Pure header-only version is also available.
- You can disable modules or even a part of a module by using configuration defines
that can drastically reduce the size of Unicode data that must be compiled.

Portability means:
- The library works even if all available types are 64-bit with `sizeof == 1`
and/or fixed width types are unavailable and/or `CHAR_BIT` is not 8.
- The exact same behavior on all platforms, the library doesn't use `std::locale`
and things related to it because most of that stuff is broken
(see [P2020R0](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2020/p2020r0.pdf)).

## Unicode Algorithms

**Unicode algorithms that the library does implement:**

The Unicode Standard 3.4 Table 3-1. Named Unicode Algorithms:
- Default Case Conversion (locale-independent and locale-dependent)
- Default Case Folding
- Default Caseless Matching
- Character Segmentation (UAX #29)
- Word Segmentation (UAX #29)
- Sentence Segmentation (UAX #29)
- Line Breaking Algorithm (UAX #14)
- Normalization* (UAX #15)

Other algorithms and properties:
- East Asian Width (UAX #11) and emoji properties (UTS #51)
- Display width of strings in terminals and monospaced fonts (see doc/API.md for the exact rules)

And algorithms that are a part of normalization:
- Canonical Ordering
- Canonical Composition
- Hangul Syllable Composition
- Hangul Syllable Decomposition

*The library implements the normalization algorithm in a stream-friendly way,
so it can be used with streams and without memory allocations in all cases.<br>
For more info see: https://www.unicode.org/reports/tr15/#Stream_Safe_Text_Format

**Other algorithms:**

The library implements a very simple collation algorithm
that uses DUCET (Default Unicode Collation Element Table)
to sort code points in the correct order instead of sorting them
in code point order as a simple comparison function does.
Case insensitive version of the algorithm is based on Default Caseless Matching.

And a very simple search algorithm that is based on Default Caseless Matching.

**Unicode algorithms that the library does not implement:**

Unicode Collation Algorithm (UCA) (UTS #10)<br>
A very complex algorithm to sort strings in many different ways with many different rules.

Bidirectional Algorithm (UBA) (UAX #9)<br>
Specifications for the positioning of characters from right to left, such as Arabic or Hebrew.

These algorithms are planned for future versions of the library. UCA is long-term plan.

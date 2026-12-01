/* Fuzz target for Unicode Algorithms Implementation.
 * License: Public Domain or MIT - choose whatever you want.
 * See LICENSE.md */

// Takes the input as UTF-16 code units (lone surrogates included) and runs all algorithms on it,
// checking the invariants in invariants.h. Build with -fsanitize=fuzzer, see README.md.

#include "invariants.h"

#include <cstddef>
#include <cstdint>

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size)
{
    if (size > 4096)
        return 0; // Cursor checks are quadratic, longer inputs only slow the fuzzer down

    std::u16string s16(size / 2, u'\0');
    for (std::size_t i = 0; i < s16.size(); ++i)
        s16[i] = static_cast<char16_t>(data[i * 2] | (data[i * 2 + 1] << 8));

    invariants::check_all_utf16(s16);

    return 0;
}

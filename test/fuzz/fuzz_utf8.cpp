/* Fuzz target for Unicode Algorithms Implementation.
 * License: Public Domain or MIT - choose whatever you want.
 * See LICENSE.md */

// Takes the input as UTF-8 (ill-formed included) and runs all algorithms on it,
// checking the invariants in invariants.h. Build with -fsanitize=fuzzer, see README.md.

#include "invariants.h"

#include <cstddef>
#include <cstdint>

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size)
{
    if (size > 4096)
        return 0; // Cursor checks are quadratic, longer inputs only slow the fuzzer down

    invariants::check_all_utf8(std::string_view{reinterpret_cast<const char*>(data), size});

    return 0;
}

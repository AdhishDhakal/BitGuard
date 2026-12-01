#pragma once

// STUB of M1's include/types.hpp, copied from TEAM_CONVENTIONS.md §5.
// Lets the ECC code build before M1 adds the real file. When
// include/types.hpp exists: delete this file and drop -Itests/stubs.

#include <cstdint>
#include <vector>

namespace bitguard {

using Bytes = std::vector<std::uint8_t>;

enum class Algorithm : std::uint8_t { None = 0, Rle = 1, Huffman = 2, Lzss = 3 };

}  // namespace bitguard

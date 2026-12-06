#pragma once

#include <cstdint>
#include <vector>

namespace bitguard {

using Bytes = std::vector<std::uint8_t>;

enum class Algorithm : std::uint8_t {
    None = 0,
    Rle = 1,
    Huffman = 2,
    Lzss = 3
};

} // namespace bitguard
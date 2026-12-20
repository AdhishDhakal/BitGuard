#pragma once

#include <cstddef>
#include <cstdint>

#include "types.hpp"

namespace bitguard::error_injector
{

    class Xorshift32
    {
    public:
        explicit Xorshift32(std::uint32_t seed) noexcept;
        // Xorshift32 - creates the generator from seed

        std::uint32_t next() noexcept;
        // next - advances the generator and returns the next 32-bit value.

    private:
        std::uint32_t state_;
    };

    void flip_bit(Bytes &data, std::size_t bit_index) noexcept;
    // flip_bit:flips exactly one bit in data
    // data:the byte buffer to modify

    std::size_t flip_random(Bytes &data, double ber, Xorshift32 &rng) noexcept;
    // flip_random: flips every bit independently with probability `ber`.
    // data: the byte buffer to modify
    [[nodiscard]] bool flip_two_in_block(Bytes &data, std::size_t block_bits, Xorshift32 &rng) noexcept;
    // flip_two_in_block: flips two different bits inside one complete ECC block.
    // data:the encoded byte buffer to modify
}
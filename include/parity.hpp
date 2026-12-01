#pragma once

#include <cstdint>
#include "ecc_status.hpp"

// Even parity: one extra bit per byte, chosen so that the 9 bits
// together hold an even number of 1s. It detects any odd number of
// flips but cannot say which bit flipped, so it never corrects.

namespace bitguard::parity {

// bit - work out the even-parity bit of one byte.
//   byte: the 8 data bits
// Returns 1 if byte has an odd number of 1s, otherwise 0.
// Example: parity::bit(0x4B) == 0   (0100 1011 has four 1s)
//          parity::bit(0x07) == 1   (0000 0111 has three 1s)
[[nodiscard]] std::uint8_t bit(std::uint8_t byte);

// check - check a received byte against its stored parity bit.
//   byte:       the 8 data bits as received
//   parity_bit: the parity bit as received (must be 0 or 1)
// Returns EccStatus::Ok if the 9 bits still have an even number of 1s,
//         EccStatus::Uncorrectable if not (an error was detected),
//         EccStatus::BadArg if parity_bit is not 0 or 1.
// Example: parity::check(0x4B, 0) == EccStatus::Ok
//          parity::check(0x4A, 0) == EccStatus::Uncorrectable  (bit 0 flipped)
[[nodiscard]] EccStatus check(std::uint8_t byte, std::uint8_t parity_bit);

}  // namespace bitguard::parity

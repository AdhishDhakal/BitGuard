#pragma once

#include <cstddef>
#include <cstdint>
#include "ecc_status.hpp"
#include "types.hpp"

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

// encode - protect a whole buffer: every byte becomes 9 bits (the 8
// data bits, then its parity bit), packed MSB first one after another.
// The last byte is padded with 0 bits.
//   in:  the data bytes (any length, may be empty)
//   out: replaced with ceil(9 * in.size() / 8) bytes
// Example: {0x07} -> bits 0000 0111 1 -> {0x07, 0x80}
void encode(const Bytes& in, Bytes& out);

// decode - check every 9-bit block made by encode and take out the data.
//   in:           the encoded bytes, possibly with flipped bits
//   original_len: how many data bytes were encoded (needed because the
//                 padding bits look like data)
//   out:          replaced with original_len data bytes, as received
//                 (parity can't fix anything, so bad bytes stay bad)
//   report:       blocks is set to original_len, uncorrectable to the
//                 number of blocks with an odd number of flips
// Returns EccStatus::Ok if every block passed,
//         EccStatus::Uncorrectable if at least one block failed,
//         EccStatus::BadArg if in.size() is not ceil(9 * original_len / 8)
//         (then out is empty and report is all zeros).
// Example: decode({0x07, 0x80}, 1, out, r) == Ok, out == {0x07}
//          decode({0x06, 0x80}, 1, out, r) == Uncorrectable, r.uncorrectable == 1
[[nodiscard]] EccStatus decode(const Bytes& in, std::size_t original_len,
                               Bytes& out, DecodeReport& report);

}  // namespace bitguard::parity

// Even parity (Member 3): one check bit per byte.
// Detects any odd number of bit flips; never corrects.

#include "parity.hpp"

namespace bitguard::parity {

std::uint8_t bit(std::uint8_t byte)
{
    std::uint8_t p = 0;

    // Walk the 8 bits and keep a running XOR, the same as doing it by
    // hand: every 1 toggles p, every 0 leaves it alone. At the end
    // p is 1 exactly when the count of 1s was odd.
    for (unsigned i = 0; i < 8; ++i) {
        p ^= static_cast<std::uint8_t>((byte >> i) & 1u);
    }
    return p;
}

EccStatus check(std::uint8_t byte, std::uint8_t parity_bit)
{
    if (parity_bit > 1) {
        return EccStatus::BadArg;
    }

    // XOR of all 9 bits is 0 when the total number of 1s is even.
    // bit(byte) already gives the XOR of the 8 data bits, so we only
    // need to XOR the stored parity bit on top.
    if ((bit(byte) ^ parity_bit) == 0) {
        return EccStatus::Ok;
    }

    // Odd count: some odd number of bits flipped. We can't tell
    // which one, so the error is detected but not fixable.
    return EccStatus::Uncorrectable;
}

}  // namespace bitguard::parity

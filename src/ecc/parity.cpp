// Even parity (Member 3): one check bit per byte.
// Detects any odd number of bit flips; never corrects.

#include "parity.hpp"

#include <limits>

namespace bitguard::parity {

namespace {

constexpr std::size_t BLOCK_BITS = 9;  // 8 data bits + 1 parity bit

// Bytes needed for `count` blocks of 9 bits, rounded up to whole bytes.
// The + 7 makes the division round up: 9 bits -> 2 bytes, 72 -> 9.
std::size_t encoded_size(std::size_t count)
{
    return (count * BLOCK_BITS + 7) / 8;
}

// Stream bit `index` lives in byte index / 8. The stream is MSB first
// (TEAM_CONVENTIONS §6), so stream bit 0 is the 0x80 bit of byte 0,
// stream bit 1 is 0x40, ..., stream bit 8 is the 0x80 bit of byte 1.
// put_bit only sets bits, so `buf` must start as all zeros.
void put_bit(Bytes& buf, std::size_t index, unsigned value)
{
    if (value != 0) {
        buf[index / 8] |= static_cast<std::uint8_t>(0x80u >> (index % 8));
    }
}

unsigned get_bit(const Bytes& buf, std::size_t index)
{
    return (buf[index / 8] >> (7 - index % 8)) & 1u;
}

}  // namespace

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

void encode(const Bytes& in, Bytes& out)
{
    // Build into a local buffer and swap at the end, so encode(buf, buf)
    // still works (writing straight into `out` would wipe `in` first).
    Bytes result(encoded_size(in.size()), 0);   // all 0s, so padding is 0
    std::size_t pos = 0;                         // next free bit in the stream

    for (const std::uint8_t byte : in) {
        for (unsigned i = 0; i < 8; ++i) {
            put_bit(result, pos++, (byte >> (7 - i)) & 1u);  // bit 7 first
        }
        put_bit(result, pos++, bit(byte));
    }
    out.swap(result);
}

EccStatus decode(const Bytes& in, std::size_t original_len,
                 Bytes& out, DecodeReport& report)
{
    // original_len comes from outside (the file header), so make sure
    // 9 * original_len can't overflow before using it, then check that
    // the buffer is exactly the size encode would have made.
    if (original_len > std::numeric_limits<std::size_t>::max() / BLOCK_BITS
        || in.size() != encoded_size(original_len)) {
        out.clear();
        report = DecodeReport{};
        return EccStatus::BadArg;
    }

    Bytes result(original_len, 0);
    DecodeReport counts;
    std::size_t pos = 0;

    for (std::size_t k = 0; k < original_len; ++k) {
        // Rebuild the data byte from 8 stream bits, MSB first: shift
        // what we have one place left, then put the new bit at the end.
        unsigned value = 0;
        for (unsigned i = 0; i < 8; ++i) {
            value = (value << 1) | get_bit(in, pos++);
        }
        const auto data = static_cast<std::uint8_t>(value);
        const auto stored = static_cast<std::uint8_t>(get_bit(in, pos++));

        ++counts.blocks;
        // stored is always 0 or 1 here, so check() can't say BadArg.
        if (check(data, stored) == EccStatus::Uncorrectable) {
            ++counts.uncorrectable;
        }
        result[k] = data;   // kept as received: parity can't repair it
    }

    out.swap(result);
    report = counts;
    return counts.uncorrectable == 0 ? EccStatus::Ok : EccStatus::Uncorrectable;
}

}  // namespace bitguard::parity

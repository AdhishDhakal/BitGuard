#pragma once

#include <cstddef>
#include <cstdint>

#include "types.hpp"

namespace bitguard::bit_io {

// BitWriter - packs individual bits MSB-first into a byte buffer.
class BitWriter {
public:
    // write_bit - appends a single bit (0 or 1) to the stream, MSB-first.
    //   bit: 0 or non-zero (treated as 1)
    void write_bit(unsigned bit);

    // write_bits - appends the lowest `count` bits of `value`, MSB-first.
    //   value: source integer containing the bits to write
    //   count: number of bits to write (0 to 32)
    // Example: write_bits(0b101, 3) writes 1, then 0, then 1.
    void write_bits(std::uint32_t value, unsigned count);

    // bit_count - returns the total number of bits written so far.
    std::size_t bit_count() const;

    // finish - flushes any partial byte by padding trailing bits with 0s
    // and returns the completed byte buffer, resetting the writer.
    Bytes finish();

private:
    Bytes buffer_;
    std::uint8_t current_byte_ = 0;
    unsigned bit_pos_ = 0;
    std::size_t total_bits_ = 0;
};

// BitReader - reads individual bits MSB-first from a byte buffer.
class BitReader {
public:
    // BitReader - constructs a reader over `data` without copying it.
    //   data: byte buffer to read from (must outlive the BitReader)
    explicit BitReader(const Bytes& data);

    // read_bit - reads the next bit MSB-first into `bit` (0 or 1).
    // Returns false when no bits remain in `data`.
    [[nodiscard]] bool read_bit(unsigned& bit);

    // read_bits - reads `count` bits MSB-first into `value` (0 to 32).
    // Returns false if fewer than `count` bits remain or `count` > 32.
    // Example: reading 3 bits from 0xA0 (10100000) sets `value` to 0b101.
    [[nodiscard]] bool read_bits(unsigned count, std::uint32_t& value);

private:
    const Bytes& data_;
    std::size_t byte_pos_ = 0;
    unsigned bit_pos_ = 0;
};

} // namespace bitguard::bit_io
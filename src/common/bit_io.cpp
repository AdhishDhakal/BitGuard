// Implements BitWriter and BitReader for MSB-first bit-level stream I/O.
// Used by container headers, compression codecs, and ECC block packers.

#include "bit_io.hpp"

namespace bitguard::bit_io {

void BitWriter::write_bit(unsigned bit) {
    // Bit 0 of a byte is its MSB (position 7); bit 7 is its LSB (position 0).
    if ((bit & 1U) != 0U) {
        const unsigned shift = 7U - bit_pos_;
        current_byte_ = static_cast<std::uint8_t>(current_byte_ | (1U << shift));
    }

    ++bit_pos_;
    ++total_bits_;

    if (bit_pos_ == 8U) {
        buffer_.push_back(current_byte_);
        current_byte_ = 0;
        bit_pos_ = 0;
    }
}

void BitWriter::write_bits(std::uint32_t value, unsigned count) {
    if (count > 32U) {
        count = 32U;
    }

    for (unsigned i = 0; i < count; ++i) {
        const unsigned shift = count - 1U - i;
        const unsigned bit = (value >> shift) & 1U;
        write_bit(bit);
    }
}

std::size_t BitWriter::bit_count() const {
    return total_bits_;
}

Bytes BitWriter::finish() {
    // Unwritten trailing bits in current_byte_ are already 0-initialized.
    if (bit_pos_ > 0U) {
        buffer_.push_back(current_byte_);
        current_byte_ = 0;
        bit_pos_ = 0;
    }

    total_bits_ = 0;
    Bytes result = std::move(buffer_);
    buffer_.clear();
    return result;
}

BitReader::BitReader(const Bytes& data) : data_(data) {}

bool BitReader::read_bit(unsigned& bit) {
    if (byte_pos_ >= data_.size()) {
        return false;
    }

    const unsigned shift = 7U - bit_pos_;
    bit = (static_cast<unsigned>(data_[byte_pos_]) >> shift) & 1U;

    ++bit_pos_;
    if (bit_pos_ == 8U) {
        bit_pos_ = 0;
        ++byte_pos_;
    }

    return true;
}

bool BitReader::read_bits(unsigned count, std::uint32_t& value) {
    if (count > 32U) {
        return false;
    }

    std::uint32_t result = 0;
    for (unsigned i = 0; i < count; ++i) {
        unsigned bit = 0;
        if (!read_bit(bit)) {
            return false;
        }
        result = (result << 1U) | bit;
    }

    value = result;
    return true;
}

} // namespace bitguard::bit_io
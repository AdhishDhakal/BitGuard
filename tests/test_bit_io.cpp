// Unit tests for BitWriter and BitReader (MSB-first bit stream I/O).

#include "bit_io.hpp"
#include "check.hpp"

using bitguard::Bytes;
using bitguard::bit_io::BitReader;
using bitguard::bit_io::BitWriter;

namespace {

void test_zero_bits() {
    BitWriter writer;
    CHECK(writer.bit_count() == 0U);

    const Bytes out = writer.finish();
    CHECK(out.empty());

    BitReader reader(out);
    std::uint32_t val = 99U;
    CHECK(reader.read_bits(0U, val));
    CHECK(val == 0U);

    unsigned bit = 1U;
    CHECK(!reader.read_bit(bit));
}

void test_one_bit() {
    BitWriter writer;
    writer.write_bit(1U);
    CHECK(writer.bit_count() == 1U);

    // 1 bit at MSB followed by seven 0-padding bits -> 0b10000000 = 0x80.
    const Bytes out = writer.finish();
    CHECK(out.size() == 1U);
    CHECK(out[0] == 0x80U);

    BitReader reader(out);
    unsigned bit = 0U;
    CHECK(reader.read_bit(bit));
    CHECK(bit == 1U);

    // Next 7 padding bits must all be 0.
    for (int i = 0; i < 7; ++i) {
        CHECK(reader.read_bit(bit));
        CHECK(bit == 0U);
    }

    // Reading past the end of the buffer must return false.
    CHECK(!reader.read_bit(bit));
}

void test_seven_bits() {
    BitWriter writer;
    writer.write_bits(0x5BU, 7U); // 0b1011011
    CHECK(writer.bit_count() == 7U);

    // 0b1011011 + one 0 padding bit -> 0b10110110 = 0xB6.
    const Bytes out = writer.finish();
    CHECK(out.size() == 1U);
    CHECK(out[0] == 0xB6U);

    BitReader reader(out);
    std::uint32_t val = 0U;
    CHECK(reader.read_bits(7U, val));
    CHECK(val == 0x5BU);

    unsigned pad_bit = 1U;
    CHECK(reader.read_bit(pad_bit));
    CHECK(pad_bit == 0U);
    CHECK(!reader.read_bit(pad_bit));
}

void test_eight_bits() {
    BitWriter writer;
    writer.write_bits(0xA5U, 8U); // 0b10100101
    CHECK(writer.bit_count() == 8U);

    const Bytes out = writer.finish();
    CHECK(out.size() == 1U);
    CHECK(out[0] == 0xA5U);

    BitReader reader(out);
    std::uint32_t val = 0U;
    CHECK(reader.read_bits(8U, val));
    CHECK(val == 0xA5U);
    CHECK(!reader.read_bits(1U, val));
}

void test_nine_bits() {
    BitWriter writer;
    writer.write_bits(0x1A5U, 9U); // 0b1'1010'0101
    CHECK(writer.bit_count() == 9U);

    // Byte 0: 11010010 (0xD2), Byte 1: 10000000 (0x80).
    const Bytes out = writer.finish();
    CHECK(out.size() == 2U);
    CHECK(out[0] == 0xD2U);
    CHECK(out[1] == 0x80U);

    BitReader reader(out);
    std::uint32_t val = 0U;
    CHECK(reader.read_bits(9U, val));
    CHECK(val == 0x1A5U);

    // Remaining 7 padding bits must be 0.
    std::uint32_t padding = 1U;
    CHECK(reader.read_bits(7U, padding));
    CHECK(padding == 0U);
    CHECK(!reader.read_bits(1U, val));
}

void test_mixed_stream() {
    BitWriter writer;
    writer.write_bits(0x5U, 3U);      // 101
    writer.write_bits(0x13U, 5U);     // 10011 -> byte 0 = 10110011 = 0xB3
    writer.write_bits(0xCU, 4U);      // 1100
    writer.write_bits(0xABCDEU, 20U); // 1010 1011 1100 1101 1110 -> 0xCA, 0xBC, 0xDE
    CHECK(writer.bit_count() == 32U);

    const Bytes out = writer.finish();
    CHECK(out.size() == 4U);
    CHECK(out[0] == 0xB3U);
    CHECK(out[1] == 0xCAU);
    CHECK(out[2] == 0xBCU);
    CHECK(out[3] == 0xDEU);

    BitReader reader(out);
    std::uint32_t a = 0U;
    std::uint32_t b = 0U;
    std::uint32_t c = 0U;
    std::uint32_t d = 0U;
    CHECK(reader.read_bits(3U, a) && a == 0x5U);
    CHECK(reader.read_bits(5U, b) && b == 0x13U);
    CHECK(reader.read_bits(4U, c) && c == 0xCU);
    CHECK(reader.read_bits(20U, d) && d == 0xABCDEU);
    CHECK(!reader.read_bits(1U, a));
}

} // namespace

int main() {
    test_zero_bits();
    test_one_bit();
    test_seven_bits();
    test_eight_bits();
    test_nine_bits();
    test_mixed_stream();
    return check_summary();
}
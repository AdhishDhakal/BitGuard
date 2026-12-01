// Tests for the ECC module (Member 3): parity, Hamming(7,4), SECDED(72,64).
// Build: g++ -std=c++17 -Wall -Wextra -pedantic -Wshadow -Iinclude -Itests/stubs
//            tests/test_ecc.cpp src/ecc/parity.cpp -o build/test_ecc
//        (on Windows add -static so the exe runs without libstdc++-6.dll)
// Returns 0 if every check passes, 1 otherwise.

#include <cstdint>
#include <cstdio>
#include "parity.hpp"

using namespace bitguard;

// Local copy of the team's CHECK helper (TEAM_CONVENTIONS.md §11.1).
// Delete this block and include "check.hpp" once M1 adds tests/check.hpp.
namespace {
int g_passed = 0;
int g_failed = 0;

int check_summary()
{
    std::printf("%d passed, %d failed\n", g_passed, g_failed);
    return g_failed == 0 ? 0 : 1;
}
}  // namespace

#define CHECK(cond) do { if (cond) ++g_passed; else { ++g_failed; \
    std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); } } while (0)

namespace {

// Slow but obviously correct reference: count the 1s, then look at
// whether the count is odd. Used to check parity::bit on every byte.
unsigned count_ones(std::uint8_t b)
{
    unsigned n = 0;
    for (unsigned i = 0; i < 8; ++i) {
        if (b & (1u << i)) {
            ++n;
        }
    }
    return n;
}

void test_parity_bit_examples()
{
    CHECK(parity::bit(0x00) == 0);   // no 1s: even
    CHECK(parity::bit(0x4B) == 0);   // 0100 1011: four 1s (worked by hand)
    CHECK(parity::bit(0x07) == 1);   // 0000 0111: three 1s
    CHECK(parity::bit(0x01) == 1);   // lowest bit only
    CHECK(parity::bit(0x80) == 1);   // highest bit only: catches a loop that stops at bit 6
    CHECK(parity::bit(0xFF) == 0);   // eight 1s: even
}

void test_parity_bit_all_bytes()
{
    // Compare with the reference for all 256 values. Counted as one
    // CHECK so a broken function doesn't print 128 lines.
    bool ok = true;
    for (unsigned v = 0; v < 256; ++v) {
        const auto b = static_cast<std::uint8_t>(v);
        if (parity::bit(b) != (count_ones(b) & 1u)) {
            ok = false;
        }
    }
    CHECK(ok);
}

void test_parity_check_clean()
{
    // A byte with its own parity bit must always pass.
    bool ok = true;
    for (unsigned v = 0; v < 256; ++v) {
        const auto b = static_cast<std::uint8_t>(v);
        if (parity::check(b, parity::bit(b)) != EccStatus::Ok) {
            ok = false;
        }
    }
    CHECK(ok);
}

void test_parity_check_single_flip()
{
    // Every possible single flip, for every byte: 256 x 9 cases.
    // Positions 0..7 flip a data bit, position 8 flips the parity bit.
    bool ok = true;
    for (unsigned v = 0; v < 256; ++v) {
        const auto original = static_cast<std::uint8_t>(v);
        const std::uint8_t p = parity::bit(original);
        for (unsigned pos = 0; pos < 9; ++pos) {
            std::uint8_t b = original;
            std::uint8_t q = p;
            if (pos < 8) {
                b ^= static_cast<std::uint8_t>(1u << pos);
            } else {
                q ^= 1u;
            }
            if (parity::check(b, q) != EccStatus::Uncorrectable) {
                ok = false;
            }
        }
    }
    CHECK(ok);
    CHECK(parity::check(0x4A, 0) == EccStatus::Uncorrectable);  // the by-hand example
}

void test_parity_check_double_flip_missed()
{
    // Known limit, not a bug: two flips keep the count even, so
    // parity reports Ok. The test documents this behaviour.
    const std::uint8_t b = 0x4B ^ 0x03;   // flip bits 0 and 1
    CHECK(parity::check(b, parity::bit(0x4B)) == EccStatus::Ok);
}

void test_parity_check_every_flip_count()
{
    // An error mask is 9 bits: a 1 means "flip this bit". Bits 0..7
    // flip the data byte, bit 8 flips the parity bit. Trying all 512
    // masks on all 256 bytes covers 0 to 9 flips at every position.
    // Odd number of flips -> must be detected (Uncorrectable).
    // Even number of flips -> parity can't see it, so Ok (known limit).
    bool ok = true;
    for (unsigned v = 0; v < 256; ++v) {
        const auto original = static_cast<std::uint8_t>(v);
        const std::uint8_t p = parity::bit(original);
        for (unsigned mask = 0; mask < 512; ++mask) {
            const auto b = static_cast<std::uint8_t>(original ^ (mask & 0xFFu));
            const auto q = static_cast<std::uint8_t>(p ^ (mask >> 8));
            const unsigned flips = count_ones(static_cast<std::uint8_t>(mask & 0xFFu))
                                   + (mask >> 8);
            const EccStatus expected = (flips % 2 == 1) ? EccStatus::Uncorrectable
                                                        : EccStatus::Ok;
            if (parity::check(b, q) != expected) {
                ok = false;
            }
        }
    }
    CHECK(ok);
}

void test_parity_check_bad_arg()
{
    CHECK(parity::check(0x00, 2) == EccStatus::BadArg);
    CHECK(parity::check(0x4B, 0xFF) == EccStatus::BadArg);
}

// ---- whole-buffer encode / decode ----

// All 256 byte values in order, used as a "covers everything" input.
Bytes all_bytes()
{
    Bytes b;
    for (unsigned v = 0; v < 256; ++v) {
        b.push_back(static_cast<std::uint8_t>(v));
    }
    return b;
}

void test_parity_encode_layout()
{
    // Worked by hand: 8 data bits, then the parity bit, MSB first.
    Bytes out;
    parity::encode({}, out);
    CHECK(out.empty());

    parity::encode({0x07}, out);                // 0000 0111 1 + 7 pad bits
    CHECK(out == (Bytes{0x07, 0x80}));

    parity::encode({0x4B}, out);                // 0100 1011 0 + 7 pad bits
    CHECK(out == (Bytes{0x4B, 0x00}));

    // 00000111 1 01001011 0 -> 0000 0111 | 1010 0101 | 1000 0000
    parity::encode({0x07, 0x4B}, out);
    CHECK(out == (Bytes{0x07, 0xA5, 0x80}));

    parity::encode(Bytes(8, 0xFF), out);        // 8 x 9 bits = 72 bits = 9 bytes
    CHECK(out.size() == 9);
}

void test_parity_round_trip()
{
    Bytes encoded, decoded;
    DecodeReport r;

    CHECK(parity::decode({}, 0, decoded, r) == EccStatus::Ok);   // empty input
    CHECK(decoded.empty() && r.blocks == 0);

    const Bytes data = all_bytes();
    parity::encode(data, encoded);
    CHECK(parity::decode(encoded, data.size(), decoded, r) == EccStatus::Ok);
    CHECK(decoded == data);
    CHECK(r.blocks == 256 && r.corrected == 0 && r.uncorrectable == 0);
}

void test_parity_decode_every_single_flip()
{
    // 256 bytes x 9 bits = 2304 bits = exactly 288 bytes, no padding, so
    // every stream bit belongs to some block. Flipping any one of them
    // must make exactly one block fail.
    const Bytes data = all_bytes();
    Bytes encoded;
    parity::encode(data, encoded);

    bool ok = true;
    for (std::size_t i = 0; i < encoded.size() * 8; ++i) {
        Bytes damaged = encoded;
        damaged[i / 8] ^= static_cast<std::uint8_t>(0x80u >> (i % 8));
        Bytes decoded;
        DecodeReport r;
        if (parity::decode(damaged, data.size(), decoded, r) != EccStatus::Uncorrectable
            || r.uncorrectable != 1 || r.blocks != 256) {
            ok = false;
        }
    }
    CHECK(ok);
}

void test_parity_decode_limits()
{
    Bytes decoded;
    DecodeReport r;

    // A flip in the padding is not in any block, so nothing is wrong.
    CHECK(parity::decode({0x07, 0x81}, 1, decoded, r) == EccStatus::Ok);
    CHECK(decoded == Bytes{0x07});

    // Two flips in one block: silent corruption (known limit).
    // 0x07 -> 0x04 (bits 0 and 1 flipped), parity bit unchanged.
    CHECK(parity::decode({0x04, 0x80}, 1, decoded, r) == EccStatus::Ok);
    CHECK(decoded == Bytes{0x04});

    // One flip: detected, and the bad byte is handed back unchanged.
    CHECK(parity::decode({0x06, 0x80}, 1, decoded, r) == EccStatus::Uncorrectable);
    CHECK(decoded == Bytes{0x06} && r.uncorrectable == 1);
}

void test_parity_decode_bad_arg()
{
    Bytes decoded{0xAA};          // must be emptied on BadArg
    DecodeReport r;
    r.blocks = 99;                // must be reset on BadArg

    CHECK(parity::decode({0x07}, 1, decoded, r) == EccStatus::BadArg);    // too short
    CHECK(decoded.empty() && r.blocks == 0);
    CHECK(parity::decode({0x07, 0x80, 0x00}, 1, decoded, r) == EccStatus::BadArg);
    CHECK(parity::decode({}, 1, decoded, r) == EccStatus::BadArg);
    // 9 * len would overflow size_t: must be refused, not wrap around.
    CHECK(parity::decode({}, static_cast<std::size_t>(-1), decoded, r) == EccStatus::BadArg);
}

void test_parity_same_buffer()
{
    // encode/decode must work when in and out are the same vector.
    Bytes buf{0x07, 0x4B};
    parity::encode(buf, buf);
    CHECK(buf == (Bytes{0x07, 0xA5, 0x80}));
    DecodeReport r;
    CHECK(parity::decode(buf, 2, buf, r) == EccStatus::Ok);
    CHECK(buf == (Bytes{0x07, 0x4B}));
}

}  // namespace

int main()
{
    test_parity_bit_examples();
    test_parity_bit_all_bytes();
    test_parity_check_clean();
    test_parity_check_single_flip();
    test_parity_check_double_flip_missed();
    test_parity_check_every_flip_count();
    test_parity_check_bad_arg();
    test_parity_encode_layout();
    test_parity_round_trip();
    test_parity_decode_every_single_flip();
    test_parity_decode_limits();
    test_parity_decode_bad_arg();
    test_parity_same_buffer();

    std::printf("test_ecc: ");
    return check_summary();
}

// Tests for the ECC module (Member 3): parity, Hamming(7,4), SECDED(72,64).
// Build: g++ -std=c++17 -Wall -Wextra -pedantic -Wshadow -Iinclude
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

void test_parity_check_bad_arg()
{
    CHECK(parity::check(0x00, 2) == EccStatus::BadArg);
    CHECK(parity::check(0x4B, 0xFF) == EccStatus::BadArg);
}

}  // namespace

int main()
{
    test_parity_bit_examples();
    test_parity_bit_all_bytes();
    test_parity_check_clean();
    test_parity_check_single_flip();
    test_parity_check_double_flip_missed();
    test_parity_check_bad_arg();

    std::printf("test_ecc: ");
    return check_summary();
}

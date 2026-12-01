/*
 * Tests for the ECC module (Member 4): parity, Hamming(7,4), SECDED(72,64).
 * Build: gcc -std=c11 -Wall -Wextra -pedantic -Iinclude
 *            tests/test_ecc.c src/ecc/parity.c -o build/test_ecc
 * Returns 0 if every check passes, 1 otherwise.
 */
#include <stdio.h>
#include <stdint.h>
#include "parity.h"

static int passed = 0;
static int failed = 0;

#define CHECK(cond) do { if (cond) passed++; else { failed++; \
    printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); } } while (0)

/* Slow but obviously correct reference: count the 1s, then look at
   whether the count is odd. Used to check parity_bit on every byte. */
static uint8_t count_ones(uint8_t b)
{
    uint8_t n = 0;
    for (int i = 0; i < 8; i++) {
        if (b & (1u << i)) {
            n++;
        }
    }
    return n;
}

static void test_parity_bit_examples(void)
{
    CHECK(parity_bit(0x00) == 0);   /* no 1s: even */
    CHECK(parity_bit(0x4B) == 0);   /* 0100 1011: four 1s (worked by hand) */
    CHECK(parity_bit(0x07) == 1);   /* 0000 0111: three 1s */
    CHECK(parity_bit(0x01) == 1);   /* lowest bit only */
    CHECK(parity_bit(0x80) == 1);   /* highest bit only: catches a loop that stops at bit 6 */
    CHECK(parity_bit(0xFF) == 0);   /* eight 1s: even */
}

static void test_parity_bit_all_bytes(void)
{
    /* Compare with the reference for all 256 values. Counted as one
       CHECK so a broken function doesn't print 128 lines. */
    int ok = 1;
    for (int v = 0; v < 256; v++) {
        if (parity_bit((uint8_t)v) != (count_ones((uint8_t)v) & 1u)) {
            ok = 0;
        }
    }
    CHECK(ok);
}

static void test_parity_check_clean(void)
{
    /* A byte with its own parity bit must always pass. */
    int ok = 1;
    for (int v = 0; v < 256; v++) {
        if (parity_check((uint8_t)v, parity_bit((uint8_t)v)) != ECC_OK) {
            ok = 0;
        }
    }
    CHECK(ok);
}

static void test_parity_check_single_flip(void)
{
    /* Every possible single flip, for every byte: 256 x 9 cases.
       Positions 0..7 flip a data bit, position 8 flips the parity bit. */
    int ok = 1;
    for (int v = 0; v < 256; v++) {
        uint8_t p = parity_bit((uint8_t)v);
        for (int pos = 0; pos < 9; pos++) {
            uint8_t b = (uint8_t)v;
            uint8_t q = p;
            if (pos < 8) {
                b ^= (uint8_t)(1u << pos);
            } else {
                q ^= 1u;
            }
            if (parity_check(b, q) != ECC_UNCORRECTABLE) {
                ok = 0;
            }
        }
    }
    CHECK(ok);
    CHECK(parity_check(0x4A, 0) == ECC_UNCORRECTABLE);  /* the by-hand example */
}

static void test_parity_check_double_flip_missed(void)
{
    /* Known limit, not a bug: two flips keep the count even, so
       parity reports OK. The test documents this behaviour. */
    uint8_t b = 0x4B ^ 0x03;    /* flip bits 0 and 1 */
    CHECK(parity_check(b, parity_bit(0x4B)) == ECC_OK);
}

static void test_parity_check_bad_arg(void)
{
    CHECK(parity_check(0x00, 2) == ECC_ERR_ARG);
    CHECK(parity_check(0x4B, 0xFF) == ECC_ERR_ARG);
}

int main(void)
{
    test_parity_bit_examples();
    test_parity_bit_all_bytes();
    test_parity_check_clean();
    test_parity_check_single_flip();
    test_parity_check_double_flip_missed();
    test_parity_check_bad_arg();

    printf("test_ecc: %d passed, %d failed\n", passed, failed);
    return failed == 0 ? 0 : 1;
}

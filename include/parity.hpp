#ifndef PARITY_H
#define PARITY_H

#include <stdint.h>
#include "ecc_status.h"

/*
 * Even parity: one extra bit per byte, chosen so that the 9 bits
 * together hold an even number of 1s. It detects any odd number of
 * flips but cannot say which bit flipped, so it never corrects.
 */

/*
 * parity_bit - work out the even-parity bit of one byte.
 *   byte: the 8 data bits
 * Returns 1 if byte has an odd number of 1s, otherwise 0.
 * Example: parity_bit(0x4B) == 0   (0100 1011 has four 1s)
 *          parity_bit(0x07) == 1   (0000 0111 has three 1s)
 */
uint8_t parity_bit(uint8_t byte);

/*
 * parity_check - check a received byte against its stored parity bit.
 *   byte:   the 8 data bits as received
 *   parity: the parity bit as received (must be 0 or 1)
 * Returns ECC_OK if the 9 bits still have an even number of 1s,
 *         ECC_UNCORRECTABLE if not (an error was detected),
 *         ECC_ERR_ARG if parity is not 0 or 1.
 * Example: parity_check(0x4B, 0) == ECC_OK
 *          parity_check(0x4A, 0) == ECC_UNCORRECTABLE  (bit 0 flipped)
 */
ecc_status_t parity_check(uint8_t byte, uint8_t parity);

#endif /* PARITY_H */

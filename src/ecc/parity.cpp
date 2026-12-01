#include "parity.h"

uint8_t parity_bit(uint8_t byte)
{
    uint8_t p = 0;

    /* Walk the 8 bits and keep a running XOR, the same as doing it by
       hand: every 1 toggles p, every 0 leaves it alone. At the end
       p is 1 exactly when the count of 1s was odd. */
    for (int i = 0; i < 8; i++) {
        p ^= (uint8_t)((byte >> i) & 1u);
    }
    return p;
}

ecc_status_t parity_check(uint8_t byte, uint8_t parity)
{
    if (parity > 1) {
        return ECC_ERR_ARG;
    }

    /* XOR of all 9 bits is 0 when the total number of 1s is even.
       parity_bit(byte) already gives the XOR of the 8 data bits,
       so we only need to XOR the stored parity bit on top. */
    if ((parity_bit(byte) ^ parity) == 0) {
        return ECC_OK;
    }

    /* Odd count: some odd number of bits flipped. We can't tell
       which one, so the error is detected but not fixable. */
    return ECC_UNCORRECTABLE;
}

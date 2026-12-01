#ifndef ECC_STATUS_H
#define ECC_STATUS_H

/*
 * Result codes shared by the parity, Hamming and SECDED modules.
 * The pipeline uses them to tell apart "recovered", "detected" and
 * "silent" corruption (proposal Table 3.3).
 *
 *   ECC_OK            no error was found
 *   ECC_CORRECTED     an error was found and fixed
 *   ECC_UNCORRECTABLE an error was found but cannot be fixed
 *                     (for parity this is every detected error)
 *   ECC_ERR_ARG       bad input: NULL pointer, wrong length, bit not 0/1
 */
typedef enum {
    ECC_OK,
    ECC_CORRECTED,
    ECC_UNCORRECTABLE,
    ECC_ERR_ARG
} ecc_status_t;

#endif /* ECC_STATUS_H */

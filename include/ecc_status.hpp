#pragma once

#include <cstddef>

namespace bitguard {

// Result codes shared by the parity, Hamming and SECDED modules.
// The pipeline uses them to tell apart "recovered", "detected" and
// "silent" corruption (proposal Table 3.3).
//
//   Ok             no error was found
//   Corrected      an error was found and fixed
//   Uncorrectable  an error was found but cannot be fixed
//                  (for parity this is every detected error)
//   BadArg         bad input: wrong length, a bit that is not 0/1, ...
//
// It is an enum class, so the values must be written EccStatus::Ok etc.
// and they never silently turn into an int.
enum class EccStatus {
    Ok,
    Corrected,
    Uncorrectable,
    BadArg
};

// What a whole-buffer decode found, block by block. The pipeline adds
// these up for the statistics. A "block" is one codeword: 9 bits for
// parity, 7 for Hamming(7,4), 72 for SECDED(72,64).
struct DecodeReport {
    std::size_t blocks = 0;         // codewords looked at
    std::size_t corrected = 0;      // had an error that was fixed
    std::size_t uncorrectable = 0;  // had an error that could not be fixed
};

}  // namespace bitguard

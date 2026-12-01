#pragma once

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

}  // namespace bitguard

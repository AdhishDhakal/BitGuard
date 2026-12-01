# BitGuard team conventions (v2: C++, 4 members)

These are the rules that let our 4 parts fit together without surprises. This is a
**proposal**: if you disagree with anything, say so in the group **before** we start
coding, not after. Once we agree, changes go through the group too.

What changed from v1:
- The language is now **C++17** instead of C11.
- We are now **4 members** instead of 5. The work is split again in section 1.
- Some rules that were only a short line in v1 now have their own sections: shared
  interfaces (§5), bit order (§6) and the definition of done (§12).

> **Before anything else:** the approved proposal (docs/main.pdf) still says "C" in
> Table 1.3, §4.1.2 (portability) and §4.1.3 (dependencies), and lists 5 members
> in Table 5.2. We should tell our supervisor about the switch to C++ and the new
> work split, and get an OK, so the viva doesn't catch us out.

---

## 1. Who owns what

| Member | Owns (src + include + tests) | Reviewer |
|---|---|---|
| **M1** | bit_io, container, rle, **Makefile**, shared test helper `tests/check.hpp`, shared types `include/types.hpp` | M2 |
| **M2** | huffman, lzss | M1 |
| **M3** | parity, hamming, secded, crc32, shared ECC status `include/ecc_status.hpp` | M4 |
| **M4** | error_injector, pipeline, cli, main, stats, `scripts/` | M3 |

Why these reviewer pairs: each reviewer uses the module they review.
M2's compressors write through M1's BitWriter. M4's pipeline calls M3's ECC
decoders. So reviewing the code also helps the reviewer understand the code they
depend on, and gives every module a second person who can take over (proposal Table 5.3).

### File map

| Module | Header | Source | Test |
|---|---|---|---|
| bit_io | include/bit_io.hpp | src/common/bit_io.cpp | tests/test_bit_io.cpp |
| container | include/container.hpp | src/common/container.cpp | tests/test_container.cpp |
| rle | include/rle.hpp | src/compression/rle.cpp | tests/test_rle.cpp |
| huffman | include/huffman.hpp | src/compression/huffman.cpp | tests/test_huffman.cpp |
| lzss | include/lzss.hpp | src/compression/lzss.cpp | tests/test_lzss.cpp |
| parity, hamming, secded | include/{parity,hamming,secded}.hpp | src/ecc/*.cpp | tests/test_ecc.cpp |
| crc32 | include/crc32.hpp | src/ecc/crc32.cpp | tests/test_crc32.cpp |
| error_injector | include/error_injector.hpp | src/common/error_injector.cpp | tests/test_error_injector.cpp |
| pipeline | include/pipeline.hpp | src/common/pipeline.cpp | tests/test_pipeline.cpp |
| stats | include/stats.hpp | src/common/stats.cpp | (covered in test_pipeline.cpp) |
| cli, main | include/cli.hpp | src/cli.cpp, src/main.cpp | manual + test_pipeline.cpp |

### Ownership rules
- **Only edit your own files.** If you need a change in someone else's module, open a
  GitHub issue for the owner. Include:
  1. what you need and why,
  2. where (`file:line`),
  3. a suggested fix or function signature,
  4. a tiny example (input → expected output).
- **Shared files** (Makefile, .gitignore, README.md, `include/types.hpp`,
  `include/ecc_status.hpp`, `tests/check.hpp`) are changed only by their owner,
  and only after the group agrees.
- A reviewer may *suggest* changes in PR comments but doesn't push to the other
  person's branch.

---

## 2. Language and allowed library

- **C++17**, standard library only, no third-party libraries.
- It must build on **Linux g++** and **Windows MinGW-w64 g++** (version 9 or newer).
- We write "C with classes, done safely". We keep the code simple enough that we can
  explain every line in the viva.

| Use | Avoid / banned |
|---|---|
| `std::vector<std::uint8_t>` for byte buffers | `new` / `delete`, `malloc` / `free` |
| `std::array` for fixed tables (CRC table, Hamming masks) | C arrays for buffers whose size is decided at run time; VLAs |
| `std::unique_ptr` for trees (Huffman nodes) | `std::shared_ptr` (not needed here) |
| `std::string`, `std::string_view` for text and paths | `char*` strings in new code |
| `<cstdint>` types: `std::uint8_t`, `std::uint32_t`, `std::uint64_t` | `int` / `long` for bit or byte values |
| `std::size_t` for lengths and indexes | mixing signed and unsigned in comparisons |
| `constexpr` for constants | `#define` for constants (macros only for `CHECK`) |
| `static_cast<>` | C-style casts `(int)x` |
| our own xorshift generator (§9) | `rand()`, `<random>` distributions (output differs between compilers) |
| `<fstream>` **only** in container, cli, stats | file I/O inside algorithm modules |
| `<iostream>` / printing **only** in cli, main, stats, tests | printing from algorithm modules |

- No `using namespace std;` in headers. In `.cpp` files it's allowed, but writing
  `std::` is preferred.
- No global variables that change. `const` / `constexpr` globals (lookup tables) are fine.
- Algorithm modules work on **memory buffers only**. Reading and writing files is the
  job of container / cli / pipeline. This keeps every module testable on its own.

---

## 3. Naming and files

| Thing | Style | Example |
|---|---|---|
| Namespace | `bitguard::<module>` | `bitguard::hamming`, `bitguard::rle` |
| Functions, variables, parameters | `snake_case` | `encode_block()`, `bit_count` |
| Types (class, struct, enum) | `PascalCase` | `BitWriter`, `EccStatus`, `RunConfig` |
| Enum values (`enum class`) | `PascalCase` | `EccStatus::Corrected` |
| Constants | `UPPER_CASE` + `constexpr` | `constexpr std::size_t HAMMING_BLOCK_BITS = 7;` |
| Private class members | trailing underscore | `buffer_`, `bit_pos_` |
| Files | `snake_case.hpp` / `.cpp` | `error_injector.hpp` |

- In C we put the module name at the start of every function (`hamming_encode`). In
  C++ the **namespace** does that job instead:
  `bitguard::hamming::encode(...)`, `bitguard::rle::compress(...)`.
- Helpers that are used in only one `.cpp` file go in an **anonymous namespace**
  (`namespace { ... }`). This is the C++ replacement for `static` functions. They
  must not appear in the header.
- Headers start with `#pragma once`. It is supported by g++, MinGW, clang and MSVC.
- A header includes what it uses (`<cstdint>`, `<vector>`, …). Don't rely on another
  header to include them for you.
- Always use `enum class`, never a plain `enum`. Its values don't leak into the
  surrounding scope, and it doesn't convert to `int` without an explicit cast.

---

## 4. Errors

### 4.1 Status codes, not exceptions, for expected failures
Corrupted input is **normal** in this project. The error injector creates it on
purpose. So a bad block, a broken Huffman stream or a CRC mismatch must come back as
a **status value**, not as a thrown exception and never as a crash
(proposal §4.1.2, "Reliability").

```cpp
// include/ecc_status.hpp (owned by M3)
enum class EccStatus { Ok, Corrected, Uncorrectable, BadArg };

// each module has its own enum with the same idea
enum class CompStatus { Ok, Corrupt, BadArg };          // rle, huffman, lzss
enum class ContainerStatus { Ok, BadMagic, Truncated, UnknownAlgorithm };
```

- **Inputs** come in as `const T&`. **Outputs** go out through `T&` parameters.
  The function **returns** the status.
- The pipeline must be able to tell *recovered / detected / silent* apart
  (proposal Table 3.3). So "it failed" isn't enough. Say *how* it failed.
- Mark status-returning functions `[[nodiscard]]`, so that ignoring the result gives
  a compiler warning.

### 4.2 Exceptions
- Modules **never `throw`** for bad data or bad arguments.
- Only `std::bad_alloc` (out of memory) may escape. `main()` catches `std::exception`
  at the top, prints a clear message and returns non-zero.
- **Never call `exit()` or `abort()` inside a module.** Only `main.cpp` / `cli.cpp`
  decide when the program stops.

### 4.3 Defensive checks
- Check lengths and indexes before you use them. Never read past the end of a buffer,
  even if the input is garbage.
- Use `.at()` or an explicit check where the index comes from input data. `[]` is
  fine where the loop bounds already guarantee the index is valid.
- An empty input is valid: compressing 0 bytes must give a valid output that
  decompresses back to 0 bytes.

---

## 5. Shared interfaces (draft, owners finalise)

The interfaces between modules are the only thing that **must** match exactly. Each
owner finalises their own header, posts it in the group, and after that changes it
only through an issue. The shapes below are a starting point:

```cpp
// include/types.hpp (M1): shared by everyone
namespace bitguard {
using Bytes = std::vector<std::uint8_t>;
enum class Algorithm : std::uint8_t { None = 0, Rle = 1, Huffman = 2, Lzss = 3 };
}

// bit_io (M1)
class BitWriter {
public:
    void write_bit(unsigned bit);                        // bit is 0 or 1
    void write_bits(std::uint32_t value, unsigned count);// MSB of value first
    std::size_t bit_count() const;
    Bytes finish();                                      // pads last byte with 0s
};
class BitReader {
public:
    explicit BitReader(const Bytes& data);
    [[nodiscard]] bool read_bit(unsigned& bit);          // false at end of data
    [[nodiscard]] bool read_bits(unsigned count, std::uint32_t& value);
};

// every compressor (M1: rle, M2: huffman, lzss): same shape so the pipeline can swap them
[[nodiscard]] CompStatus compress(const Bytes& in, Bytes& out);
[[nodiscard]] CompStatus decompress(const Bytes& in, Bytes& out);

// crc32 (M3)
std::uint32_t compute(const Bytes& data);                // crc32::compute

// every ECC scheme (M3): parity, hamming, secded
struct DecodeReport { std::size_t blocks = 0, corrected = 0, uncorrectable = 0; };
void encode(const Bytes& in, Bytes& out);
[[nodiscard]] EccStatus decode(const Bytes& in, std::size_t original_len,
                               Bytes& out, DecodeReport& report);

// error_injector (M4)
class Xorshift32 { public: explicit Xorshift32(std::uint32_t seed); std::uint32_t next(); };
void flip_bit(Bytes& data, std::size_t bit_index);
std::size_t flip_random(Bytes& data, double ber, Xorshift32& rng);  // returns flips made

// pipeline (M4)
enum class Outcome { Recovered, Detected, Silent };      // proposal Table 3.3
RunResult run(const Bytes& input, const RunConfig& config);
```

---

## 6. Bits, bytes and the file format (everyone must follow)

Most bugs in this project come from people counting bits differently. One rule
for everyone:

- **Bit order: MSB first.** Bit 0 of a stream is the **most significant** bit of
  byte 0. Bit 7 is the LSB of byte 0. Bit 8 is the MSB of byte 1, and so on.
  BitWriter, BitReader, the ECC block packing and the injector's `bit_index` all use
  this same numbering.
- **ECC positions are 1-based inside a codeword**, as in the proposal:
  Hamming(7,4) is `p1 p2 d1 p3 d2 d3 d4` at positions 1–7. This is separate from the
  stream bit index above.
- **Padding:** the last byte is padded with `0` bits. The real length is always stored
  somewhere (container header or `original_len`), so the padding can be removed.
- **Multi-byte numbers are stored little-endian**, written one byte at a time with
  shifts. Never `fwrite`/`memcpy` a struct or an `int` straight to a file. Its size
  and byte order can be different on another compiler.
- **Container header** (proposal §3.1), 11 bytes:

  | Offset | Size | Field |
  |---|---|---|
  | 0 | 2 | magic `"BG"` (0x42 0x47) |
  | 2 | 1 | algorithm (`Algorithm` value) |
  | 3 | 4 | original length in bytes |
  | 7 | 4 | CRC-32 of the original data |

  For Huffman, the frequency table comes right after the header. The header itself is
  assumed to be intact (Table 1.3); we never inject errors into it.

---

## 7. Comments

- Every public function has a short block comment **in its header**: what it does,
  its parameters, what it returns, and a tiny example if it helps.
  ```cpp
  // encode - turns every 4 data bits of `in` into a 7-bit Hamming codeword.
  //   in:  the data bytes (any length, may be empty)
  //   out: the packed codewords, MSB first, last byte padded with 0s
  // Example: data nibble 1011 -> codeword 0110011
  void encode(const Bytes& in, Bytes& out);
  ```
- Inside functions, explain *why* the tricky lines are there ("p1 covers positions
  1,3,5,7"). Don't explain the obvious ("increment i").
- Write comments the way you'd explain it to a teammate, in simple English.
- Every `.cpp` file starts with 2–3 lines saying what the file is for.

---

## 8. Formatting

- 4 spaces, no tabs. Lines up to 100 characters.
- Braces on the same line (`if (x) {`). Always use braces, even for one-line `if`s.
- One declaration per line. Declare variables close to where they're first used.
- `const` wherever a value doesn't change (parameters, locals, member functions).
- Pass large objects (`Bytes`, `std::string`) by `const&`. Pass small ones (`int`,
  `std::uint8_t`, `std::size_t`) by value.

---

## 9. Randomness and reproducibility

- **All** randomness goes through M4's `Xorshift32`, seeded by the user (proposal
  §3.4). The same seed must give **byte-for-byte the same result on Linux and
  Windows**.
- No `rand()`, no `std::random_device`, no `<random>` distributions, no time-based
  seeds unless the user asks for one.
- To turn a random number into a probability, divide by 2³² in one fixed way
  (M4 documents how). We don't use floating-point code that can round differently
  on different machines.
- `scripts/generate_data.py` also takes a seed, so the 50 KB test files can be
  created again exactly.

---

## 10. Build (M1 sets up the Makefile)

```
make             # build bin/bitguard (bitguard.exe on Windows)
make test        # build and run every tests/test_*.cpp, fail if any fails
make test-<mod>  # e.g. make test-ecc, make test-huffman, make test-pipeline
make asan        # AddressSanitizer + UBSan build (Linux/WSL only; MinGW can't)
make clean       # delete build/ and bin/
```

- Compiler: `g++`. Flags:
  `-std=c++17 -Wall -Wextra -pedantic -Wshadow -Iinclude`
- **Zero warnings** before merging. A warning is treated as a bug.
- Object files go in `build/`, binaries in `bin/`. Neither folder is committed.
- On Windows, link with `-static`, so `bitguard.exe` runs without needing
  `libstdc++-6.dll` next to it.
- Before every PR, run `make asan` and `make test` on Linux/WSL at least once. Memory
  bugs often don't show up on Windows.

---

## 11. Tests

### 11.1 How we write them
- Each `tests/test_<mod>.cpp` has its own `main()` and uses the shared helper in
  `tests/check.hpp` (owned by M1). No test framework:
  ```cpp
  #pragma once
  #include <cstdio>
  static int g_passed = 0, g_failed = 0;
  #define CHECK(cond) do { if (cond) ++g_passed; else { ++g_failed; \
      std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); } } while (0)
  inline int check_summary() {
      std::printf("%d passed, %d failed\n", g_passed, g_failed);
      return g_failed == 0 ? 0 : 1;
  }
  ```
  `main()` ends with `return check_summary();`.
- Tests **only use the public header**. They don't reach into the `.cpp` internals.
- If your module depends on one that isn't ready, use a **stub** (§11.3).

### 11.2 Required tests (proposal §3.6)

| Module | Must test |
|---|---|
| bit_io | write then read gives back the same bits; 0, 1, 7, 8, 9 bits; padding is 0s; reading past the end returns false |
| container | write then read gives back the same header; bad magic, short input and unknown algorithm each give the right status |
| rle, huffman, lzss | **round trip** on empty, 1-byte, repetitive and random inputs; corrupted input gives `Corrupt` and never crashes |
| huffman | the proposal example `AAAAAAAABBBBCCD` encodes to **25 bits** |
| parity | every odd number of flips in a 9-bit block is detected |
| hamming | **all 16 values × 7 error positions = 112 cases** corrected |
| secded | checked by hand on Hamming(8,4) first, then (72,64): **every single flip corrected, every double flip detected**, and a flip in the overall parity bit only is handled (Table 3.2) |
| crc32 | CRC-32 of `"123456789"` = **0xCBF43926**; empty input = 0x00000000 |
| error_injector | the same seed gives the same output; `flip_bit` flips exactly one bit; a double flip stays inside one block |
| pipeline | BADA worked example (Table 3.4) gives `Recovered`; with no errors every combination gives `Recovered`; a forced double flip with Hamming gives `Detected` or `Silent`, never a crash |

### 11.3 Stubs
- Agree on the **header** first, then everyone codes against it.
- Until a module exists, write a small stand-in in
  `tests/stubs/<module>_stub.cpp` that matches the header **exactly**. Stubs
  never go in `src/`.
- Integrating later = delete the stub, link the real `.cpp`, re-run the tests.
- A stub can be very simple (e.g. a "compressor" that just copies its input). It only
  has to keep the shape of the interface.

---

## 12. Definition of done (per module)

A module is ready to merge when:
1. Its header is final and matches §5 (or the group agreed on a change).
2. All its required tests from §11.2 pass with `make test-<mod>`.
3. It builds with **zero warnings** on MinGW **and** Linux/WSL.
4. `make asan` finds nothing.
5. It doesn't print, exit, throw on bad data, or use `new`/`delete`.
6. Every public function has its header comment (§7).
7. The reviewer has approved the PR and can explain the module in their own words.
8. The owner has written their module notes (for the final report, proposal §5.1).

---

## 13. Git

### Branches
- Never commit directly to `main`.
- One branch per member's area. Sub-branches are fine for a single piece of work:

  | Member | Branch | Example sub-branch |
  |---|---|---|
  | M1 | `feature/bitio` | `feature/bitio-container` |
  | M2 | `feature/compression` | `feature/compression-lzss` |
  | M3 | `feature/ecc` | `feature/ecc-hamming` |
  | M4 | `feature/pipeline` | `feature/pipeline-cli` |

### Commits
- Small and often: one logical change per commit.
- Short, lowercase, imperative messages: `add rle encoder`,
  `fix off-by-one in window search`, `port parity to c++`.
- Don't commit generated files: `build/`, `bin/`, `*.o`, `*.exe`, the generated
  50 KB data files, or temporary CSVs. Final result CSVs and graphs for the report
  are committed once, at the end, by M4.
- Don't commit personal tool config or notes (see §15).

### Pull requests
- Merge only through a PR, after `make test` passes and your reviewer approves.
- The PR description says: what it adds, how it was tested, and anything the
  reviewer should look at closely.
- Pull `main` into your branch regularly (at least once a week, and before opening a
  PR), so integration doesn't become one big conflict at the end.
- The reviewer checks: the interface matches §5, the bit order matches §6, the
  required tests from §11.2 exist, and nothing in §2's "avoid" column was used.

### Milestones (proposal Table 5.1)
| Week | Must be working |
|---|---|
| 4 | bit_io and RLE pass their tests; the container works |
| 8 | Huffman, parity, Hamming(7,4) and SECDED pass their tests |
| 10 | LZSS and CRC-32 pass (CRC-32 gives 0xCBF43926) |
| 12 | Full pipeline runs from the CLI and writes a CSV |
| 14 | All experiments done; tables and graphs ready |
| 16 | Report submitted, presentation rehearsed |

If the schedule slips, **LZSS is dropped first** (FR3 is "Should"). We still have RLE,
Huffman and every ECC scheme.

---

## 14. Moving the existing files from C to C++

The repository still has empty `.c` / `.h` files and a little C code. Each owner
moves **their own** files:

1. `git mv src/ecc/parity.c src/ecc/parity.cpp`, and likewise for each header
   (`.h` → `.hpp`) and test (`tests/test_x.c` → `.cpp`).
2. Put the code inside `namespace bitguard::<module>` and update the names to §3.
3. M1 updates the Makefile (`g++`, `-std=c++17`, `.cpp` patterns) and the shared
   files (`types.hpp`, `check.hpp`).
4. M3 replaces `include/ecc_status.h` with `include/ecc_status.hpp` (an `enum class`).
5. Do it in one small PR per member, titled e.g. `port ecc to c++`, so the history
   stays readable.

---

## 15. If you use AI coding tools (Claude, Copilot, ChatGPT, …)

- **You must be able to explain every line you commit.** The viva will ask. Don't
  commit anything you can't explain.
- Keep the tool inside **your own module**. Don't let it edit other members' files.
  Have it draft an issue instead.
- Make it follow sections 2–13 (paste them into its instructions file).
- Keep tool config files and personal notes out of the repo. Add them to
  `.git/info/exclude`, which is local-only and never pushed. Don't add them to the
  shared `.gitignore`.
- No auto-generated attribution lines in commits. Write commit messages yourself.
- Check our course's rules on AI use and follow them.

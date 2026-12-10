# Testing Strategy, Verification Matrix & Benchmarks

## 1. Testing Methodology

All verification was executed on the real 16-bit real-mode MS-DOS executables (`BUILD\FORENSIX.EXE`, `BUILD\BENCH.EXE`, and module unit tests) compiled with **Turbo C++ 3.00 (`-ms -w`)** and **Microsoft MASM 6.11 (`ml /c /Cx /Zm`, `.8086`)** inside **DOSBox Staging 0.83.0**.

1. **Deterministic Fixture Generation:** External Python 3 utility [TOOLS/GEN_DATA.PY](file:///C:/project/FORENSIX/TOOLS/GEN_DATA.PY) generates all 10 deterministic test fixtures in `TESTDATA\` (including the unified `TESTDATA\DEMO.IMG`).
2. **System & Negative Test Suite (20 Cases):** Executed against `BUILD\FORENSIX.EXE` via scripted stdin redirection in DOSBox Staging 0.83.0.
3. **Evidence Preservation & Payload Verification:** Verified externally via Python 3 on Windows that all 10 `TESTDATA\` files retain 100% identical SHA-256 digests before and after full execution, and that all carved files in `RECOVER\` match their embedded payloads byte-for-byte.
4. **C vs. 8086 MASM Benchmarking:** Measured via `BUILD\BENCH.EXE` using the DOS BIOS tick counter (`<bios.h>` `biostime(0, 0L)`, ~18.2065 ticks/sec) over identical 4,096-byte buffers with parity verified prior to timing.

---

## 2. Master 20-Case Verification Matrix (`BUILD\FORENSIX.EXE` in DOSBox Staging 0.83.0)

| Test ID | Scenario | Input Fixture | Expected Result | Observed Output (Verified) | Status |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **TC-01** | Valid BMP carving & validation | `CRVTEST.BIN` | Validate 54-byte header + DIB; carve exact 246 B to `RECOVER\` | `RECOVER\REC_0001.BMP` (246 B), byte-for-byte identical | **PASS** |
| **TC-02** | Valid JPEG carving & validation | `CRVTEST.BIN` | Validate SOI+APP0 + MASM EOI `FF D9`; carve 138 B | `RECOVER\REC_0002.JPG` (138 B), byte-for-byte identical | **PASS** |
| **TC-03** | Valid PDF carving & validation | `CRVTEST.BIN` | Validate `%PDF-1.4` + cross-4KB `%%EOF`; carve 276 B | `RECOVER\REC_0003.PDF` (276 B), byte-for-byte identical | **PASS** |
| **TC-04** | Valid PNG signature detection | `SIGTEST.BIN` | Detect 8-byte PNG at offset `4092`; mark carve unsupported | Hit #4 `PNG 0x00000FFC (4092)`; carver `CARVE_UNSUPPORTED` | **PASS** |
| **TC-05** | Random binary file | `RAND.BIN` (8,192 B) | 0 signatures detected; 0 false recoveries | `No known file signatures detected.` (0 carved) | **PASS** |
| **TC-06** | Empty 0-byte evidence file | `EMPTY.BIN` (0 B) | Opens safely; 0 hits; CRC-16 `0x0000`; non-FAT rejected | Size `0 B`, `CRC-16 : 0x0000`, FAT `rc=-5` | **PASS** |
| **TC-07** | Truncated JPEG (no `FF D9`) | `CRVTEST.BIN` (off `5000`) | Reject cleanly as `CARVE_TRUNCATED`; no file emitted | `REJECTED CARVE_TRUNCATED`; no false file written | **PASS** |
| **TC-08** | Corrupted BMP header | `CRVTEST.BIN` (off `512`) | Reject cleanly as `CARVE_INVALID_HDR`; no file emitted | `REJECTED CARVE_INVALID_HDR`; no false file written | **PASS** |
| **TC-09** | Multiple signatures in one image | `SIGTEST.BIN` | Detect all 7 signatures incl. 2 JPEGs in same chunk | `Total Signatures Detected: 7` (exact offsets, 0 dupes) | **PASS** |
| **TC-10** | Cross-4KB & 8KB chunk signatures | `SIGTEST.BIN` | Detect PNG at `4092` (4KB) & PDF at `8190` (8KB) once | `0x00000FFC (4092)` & `0x00001FFE (8190)` exact | **PASS** |
| **TC-11** | Unmodified evidence CRC-16 (`MATCH`) | `EVTEST.BIN` vs `EVTEST.BIN` | Both `0xEBE1`; `MATCH` reported | `0xEBE1` vs `0xEBE1` -> `MATCH (Identical CRC-16/ARC)` | **PASS** |
| **TC-12** | 1-bit modified CRC-16 (`MISMATCH`) | `EVTEST.BIN` vs `EVMOD.BIN` | Distinct CRC-16 (`0xEBE1` vs `0xC895`); `MISMATCH` | `0xEBE1` vs `0xC895` -> `MISMATCH` detected | **PASS** |
| **TC-13** | Valid FAT12 disk image | `FAT12.IMG` (102,400 B) | Classify FAT12 (195 clusters); parse BPB & even/odd chain | `Data Clusters : 195 -> FAT12`, 2 active, 2 deleted | **PASS** |
| **TC-14** | Valid FAT16 (misleading label) | `FAT16.IMG` (2,119,168 B) | Classify FAT16 by cluster count (`4100 >= 4085`), ignore `"FAT12   "` | `Data Clusters : 4100 -> FAT16`, active + deleted OK | **PASS** |
| **TC-15** | Deleted FAT `0xE5` candidates | `FAT12.IMG` | Flag free cluster (`?ELETED1.DAT`) vs overwritten (`?VERWRT.BIN`) | Clus 5 `FREE / POTENTIALLY RECOVERABLE`; Clus 6 `LIKELY OVERWRITTEN` | **PASS** |
| **TC-16** | Invalid / non-FAT image | `BADFS.IMG` (2,048 B) | Reject invalid boot signature/BPB gracefully | `Evidence is not a valid FAT12/FAT16 volume (rc=-5).` | **PASS** |
| **TC-17** | Unsupported format carve (PNG/ZIP) | `SIGTEST.BIN` | Reject PNG/ZIP carve cleanly without crashing | Recorded as `CARVE_UNSUPPORTED` | **PASS** |
| **TC-18** | Missing / invalid input filename | `TESTDATA\NOFILE.BIN` | Return `FX_ERR_OPEN` (`-2`); no crash | `Failed to open "TESTDATA\NOFILE.BIN" (rc=-2).` | **PASS** |
| **TC-19** | Unwritable / invalid report paths | `TESTDATA\BAD.TXT`, `REPORTS\NODIR\BAD.TXT` | Reject non-`REPORTS\` (`-1`) and missing subdir (`-2`) | Rejected cleanly with `rc=-1` and `rc=-2` | **PASS** |
| **TC-20** | Repeated scan on same loaded image | `CRVTEST.BIN` (2× Option 3) | Idempotent hit count (`5` both times), zero duplicate accumulation | Both runs reported `Total Signatures Detected: 5` | **PASS** |

**Suite Summary:** **20 / 20 PASSED** (`0` failures).

---

## 3. Unified Master Demo Image (`TESTDATA\DEMO.IMG`) & Evidence Preservation

- **Image:** `TESTDATA\DEMO.IMG` (`131,072` bytes, FAT12, `249` data clusters, CRC-16/ARC `0x9836`).
- **End-to-End Run (Options 1–7 -> `REPORTS\DEMO_RPT.TXT`):**
  - **Signature Scanner (MASM):** Detected 4 raw hits: `0x00000628` (false positive `"BM"` inside root dir entry `"CASE01  BMP"`), `0x00000E00` (BMP), `0x00001000` (JPEG), `0x00001200` (deleted PDF).
  - **File Carving:** Rejected the root-directory false positive (`CARVE_INVALID_HDR`) and validated/carved all 3 real payloads (`RECOVER\REC_0001.BMP` 246 B / `0x400C`, `REC_0002.JPG` 138 B / `0xE4E3`, `REC_0003.PDF` 276 B / `0xD260`) — **100% byte-for-byte identical** to original embedded payloads.
  - **FAT12 Analysis:** Identified 3 active files (`CASE01.BMP`, `PHOTO1.JPG`, `NOTES.TXT`) and 2 deleted `0xE5` candidates (`?ECRET.PDF` clus 4 `FREE`, `?VERWRT.BIN` clus 5 `ALLOCATED / LIKELY OVERWRITTEN`).
- **Evidence Preservation Proof:** All **10 / 10** fixtures in `TESTDATA\` (`EVTEST.BIN`, `EVMOD.BIN`, `EMPTY.BIN`, `RAND.BIN`, `SIGTEST.BIN`, `CRVTEST.BIN`, `FAT12.IMG`, `FAT16.IMG`, `BADFS.IMG`, `DEMO.IMG`) were verified by Python SHA-256 on Windows to be **100% identical before and after** the entire test suite.

---

## 4. C vs. 8086 MASM Performance Benchmark (`BUILD\BENCH.EXE`)

Executed inside **DOSBox Staging 0.83.0** (`18.2065` BIOS ticks/sec, identical 4,096-byte buffers, 100% parity pre-verified: `A1=-1`, `A2=8 hits`, `B=0x7FDF`):

| Benchmark | Iterations | Total Bytes | BIOS Ticks | Elapsed (s) | Throughput (KB/s) | MASM Speedup |
| :--- | ---: | ---: | ---: | ---: | ---: | ---: |
| **A1: Scan No-Match (C)** | 1,500 | 6,144,000 | 263 | 14.445 | 415.4 | — |
| **A1: Scan No-Match (8086 MASM)** | 1,500 | 6,144,000 | 27 | 1.483 | 4,045.9 | **9.74x** |
| **A2: Scan Multi-Hit, 8/4KB (C)** | 1,000 | 4,096,000 | 180 | 9.887 | 404.6 | — |
| **A2: Scan Multi-Hit, 8/4KB (8086 MASM)** | 1,000 | 4,096,000 | 29 | 1.593 | 2,511.2 | **6.21x** |
| **B: CRC-16/ARC `0xA001` (C)** | 100 | 409,600 | 208 | 11.424 | 35.0 | — |
| **B: CRC-16/ARC `0xA001` (8086 MASM)** | 100 | 409,600 | 100 | 5.493 | 72.8 | **2.08x** |

### Honest Architectural Analysis
1. **Signature Scanning (`9.74x` no-match, `6.21x` multi-hit):** `ASM\SCANNER.ASM` delegates the inner byte scan to the hardware 8086 string instruction `REPNE SCASB` (plus `REPE CMPSB` on first-byte hits). Under Turbo C 3.0's default `-ms` code generation, `c_find_signature()` executes a multi-instruction indexed loop with frequent stack-frame loads/stores per byte, whereas `REPNE SCASB` executes in a single tight instruction and also benefits from DOSBox Staging's tight string-instruction emulation loop. The multi-hit speedup (`6.21x`) is modestly lower than no-match (`9.74x`) because 8 matches per 4 KB buffer introduce 9 C-to-MASM `cdecl` call/return transitions per chunk.
2. **CRC-16/ARC (`2.08x`):** Both `c_crc16_update()` and `asm_crc16_update()` execute the exact same bit-by-bit `O(8N)` reflected polynomial algorithm without a lookup table (preserving `DGROUP` and demonstrating register-level bitwise 8086 execution). The `2.08x` speedup comes from keeping the CRC accumulator (`AX`), polynomial `0xA001` (`DX`), pointer (`SI`), byte counter (`CX`), and bit counter (`BL`) entirely in CPU registers and branching directly on `SHR AX, 1` -> `JNC` (Carry Flag) instead of Turbo C 3.0's `(crc & 1U)` mask and stack-frame variable traffic.
3. **Emulation Caveat:** Timings were measured under DOSBox Staging 0.83.0 software emulation rather than physical 1981 4.77 MHz 8086 silicon; while the relative architectural advantage of `REPNE SCASB` and register-resident bit loops holds on real 8086 hardware, absolute KB/s figures reflect DOSBox cycle throughput.

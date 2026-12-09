# Testing Strategy and Test Matrix

## 1. Testing Methodology

Testing is conducted in three stages inside **DOSBox**:
1. **Unit & Toolchain Verification:** Confirming C-to-MASM calling conventions (Milestone 1) and verifying MASM routines against C reference implementations.
2. **Module Functional Testing:** Executing each module against deterministic binary test images generated externally via Python 3 (`TESTDATA\`).
3. **System & Preservation Testing:** Verifying end-to-end menu workflows, report accuracy, and proving that original evidence CRC-16 checksums remain identical before and after analysis.

*Note: All Actual Results and Pass/Fail statuses below are marked `[PENDING]` until executed on the compiled 16-bit DOS binary.*

## 2. Master Test Case Matrix

| Test ID | Module | Input / Scenario | Expected Result | Actual Result | Status |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **TC-01** | Integration | `TEST.EXE` (`asm_add(1234, 4321)`) | Returns `5555`, `sizeof(int)=2`, `sizeof(long)=4` | `[PENDING]` | `[PENDING]` |
| **TC-02** | Evidence | Valid `SAMPLE.IMG` | Opens read-only, displays accurate 32-bit byte size | `[PENDING]` | `[PENDING]` |
| **TC-03** | Evidence | Non-existent filename | Graceful error message; no crash | `[PENDING]` | `[PENDING]` |
| **TC-04** | Evidence | Empty 0-byte file | Opens safely; size = 0; scanner/carver skip gracefully | `[PENDING]` | `[PENDING]` |
| **TC-05** | HexView | `SAMPLE.BMP` at offset `0x00000000` | Displays `42 4D ...` and `BM...` ASCII | `[PENDING]` | `[PENDING]` |
| **TC-06** | Scanner | Image with BMP, JPEG, PDF, PNG signatures | Detects all 4 signatures at exact offsets (C == MASM) | `[PENDING]` | `[PENDING]` |
| **TC-07** | Scanner | Signature placed at byte 4,094–4,097 | Cross-chunk overlap detects signature once at exact offset | `[PENDING]` | `[PENDING]` |
| **TC-08** | Scanner | Random binary noise file | 0 signatures detected; no false positives | `[PENDING]` | `[PENDING]` |
| **TC-09** | Carving | Valid embedded BMP, JPEG, PDF | All 3 carved to `RECOVER\`; files open cleanly on host | `[PENDING]` | `[PENDING]` |
| **TC-10** | Carving | Truncated JPEG (missing `FF D9`) | Flagged as candidate only; rejected by validator | `[PENDING]` | `[PENDING]` |
| **TC-11** | Carving | Corrupted BMP header (`bfSize` > image) | Flagged as invalid; not falsely reported as recovered | `[PENDING]` | `[PENDING]` |
| **TC-12** | Integrity | ASCII `"123456789"` vector | Both C and MASM CRC-16/ARC return `0xBB3D` | `[PENDING]` | `[PENDING]` |
| **TC-13** | Integrity | `SAMPLE.IMG` vs. `MODIFIED.IMG` (1-bit flip) | Distinct CRC-16 values; mismatch reported | `[PENDING]` | `[PENDING]` |
| **TC-14** | FAT12/16 | Valid FAT12 image (1.44 MB) | Correctly classified as FAT12 via cluster count | `[PENDING]` | `[PENDING]` |
| **TC-15** | FAT12/16 | Valid FAT16 image with deleted file | Correctly classified as FAT16; `0xE5` entry flagged | `[PENDING]` | `[PENDING]` |
| **TC-16** | FAT12/16 | Non-FAT binary image | Rejects invalid boot signature/BPB gracefully | `[PENDING]` | `[PENDING]` |
| **TC-17** | Preservation | Full scan + carve + FAT + report on `SAMPLE.IMG` | Pre-run and post-run CRC-16 of `SAMPLE.IMG` are identical | `[PENDING]` | `[PENDING]` |

## 3. Performance Evaluation Plan

Once Modules 3 and 5 pass functional validation, C vs. MASM execution times will be measured inside DOSBox using the BIOS tick counter (`0x0040:0x006C`, ~18.2 ticks/sec) over repeated iterations of a fixed 64 KB+ test buffer so timing resolution is meaningful. Results will be recorded honestly without assuming Assembly is universally faster under emulation.
# FORENSIX Project Status

**Last Updated:** 2026-12-10

---

## Verified 16-Bit DOS Toolchain
- **Emulator:** DOSBox Staging 0.83.0 (`--noprimaryconf --conf`)
  - Path: `C:\Users\Febin Baiju\AppData\Local\Programs\TurboCPP\runtime\dosbox\dosbox-staging-v0.83.0\dosbox.exe`
- **C Compiler & Linker:** Turbo C++ 3.0 (`TCC.EXE` 541,027 bytes, `TLINK.EXE` 131,113 bytes, Turbo Link Version 5.0)
  - Mounted at `C:\TURBOC3\BIN` (`mount c "C:\Users\Febin Baiju\AppData\Local\TurboCPP"`)
- **Assembler:** Microsoft MASM 6.11 (`ML.EXE` 388,608 bytes, `ML.ERR` 9,287 bytes, `MASM.EXE` 49,152 bytes, `DOSXNT.EXE` 393,942 bytes, `DOSXNT.386` 9,343 bytes)
  - Decompressed from local MASM 6.11 installer via `DISK1\DECOMP.EXE` into `C:\MASM\`
  - Mounted at `E:\` (`mount e "C:\MASM"`), flags: `ml /c /Cx /Zm` (16-bit OMF)
- **Host Helper:** Python 3.14.0 (`C:\Python314\python.exe`) for external test-image generation only

---

## Phase & Milestone Tracker

| Phase | Milestone | Status | Verification Evidence |
| :--- | :--- | :--- | :--- |
| **Phase 1** | Workspace & Toolchain Inspection | **Completed** | Verified DOSBox Staging 0.83.0, Turbo C 3.0, Python 3.14.0; extracted & verified MASM 6.11 (`ml /?`). |
| **Phase 2** | Planning & Contract Lock | **Completed** | Isolated Git repo initialized; `plan.md` promoted; 8 docs organized in `DOCS\`; `INTEGRTY.H` & MASM 6.11 (`/c /Cx /Zm`) reconciled; `DOCS\limitations.md`, `CHANGELOG.md`, `README.md`, `status.md`, `TODO.md` synchronized. |
| **Phase 3** | Project Setup & Shared Headers | **Completed** | DOS 8.3 directories created (`SRC\`, `ASM\`, `INCLUDE\`, `TESTDATA\`, `RECOVER\`, `REPORTS\`, `BUILD\`, `DOCS\`); `INCLUDE\FORENSIC.H`, `INCLUDE\ASMAPI.H`, and `BUILD.BAT` created. |
| **Phase 4** | C-to-MASM Proof (Hard Gate — Milestone 1) | **Completed (PASS)** | Fresh build & run of `M1TEST\ADD86.ASM` + `M1TEST\TEST.C` in DOSBox Staging 0.83.0 (`sizeof(int) = 2`, `sizeof(long) = 4`, `asm_add(1234, 4321) = 5555`, `STATUS: PASS`). |
| **Phase 5** | Incremental Module Implementation | **Completed (PASS)** | All 8 modules (`EVIDENCE`, `HEXVIEW`, `SCANNER.ASM`+`BITOPS.ASM`+`SIGSCAN`, `CARVING`, `CRC16.ASM`+`CRCMGR`, `FAT16`, `REPORTER`, `MENU`+`MAIN`) implemented and verified (0 warnings, 0 errors). |
| **Phase 6** | Full System Integration | **Completed (PASS)** | Full scratch `BUILD.BAT` via `@BUILD\LINK.RSP` produced `BUILD\FORENSIX.EXE` (37,748 B). Map: `_TEXT`=24,207 B (36.9%), `DGROUP`=37,746 B (57.6%). Scripted E2E DOSBox smoke test passed across all 8 options + mid-session evidence switch. |
| **Phase 7** | Verification, Negative Testing & Benchmarking | **Completed (PASS)** | `TOOLS\GEN_DATA.PY` (10 fixtures incl. `DEMO.IMG`); 20/20 test cases passed on `BUILD\FORENSIX.EXE`; 10/10 SHA-256 unchanged; `DEMO.IMG` carvings byte-for-byte identical; `BENCH.EXE` verified (`9.74x` / `6.21x` scan, `2.08x` CRC-16). |
| **Phase 8** | Final Delivery Packaging | **Completed (PASS)** | All docs & `DOCS\DEMO_GUIDE.md` synchronized; workspace hygiene audited; clean scratch `BUILD.BAT` (0 warnings/errors) & `DEMO.IMG` re-verified; tagged `v1.0-release`. |

---

## Phase 4 Hard Gate (Milestone 1) — Exact DOSBox Output

```text
 Assembling: add86.asm
Turbo C++ Version 3.00 Copyright (c) 1992 Borland International
test.c:


	Available memory 4142448

Turbo C++ Version 3.00 Copyright (c) 1992 Borland International
Turbo Link  Version 5.0 Copyright (c) 1992 Borland International


	Available memory 4184216

--- EXECUTION OUTPUT ---
sizeof(int)  = 2
sizeof(long) = 4
asm_add(1234, 4321) = 5555
STATUS: PASS
```

---

## Phase 5, Module 1 (Evidence Manager) — Exact DOSBox Output

Build: `tcc -c -ms -w -IINCLUDE -nBUILD SRC\EVIDENCE.C`, `tcc -c -ms -w -IINCLUDE -nBUILD SRC\TEST_EV.C`, `tcc -ms -eBUILD\TEST_EV.EXE BUILD\TEST_EV.OBJ BUILD\EVIDENCE.OBJ` (0 warnings, 0 errors).

```text
=== FORENSIX Module 1 Unit Test: EVIDENCE.C ===

[PASS] T1: Open TESTDATA\EVTEST.BIN (size=10000 bytes)
------------------------------------------------------------
 EVIDENCE METADATA (READ-ONLY GATEWAY)
------------------------------------------------------------
 File Path      : TESTDATA\EVTEST.BIN
 Access Mode    : Read-Only Binary ("rb")
 File Size      : 10000 bytes (0x00002710)
 4KB Chunks     : 3
 Current Offset : 0 (0x00000000)
------------------------------------------------------------
[PASS] T2a: Chunk 0 (off=0, req=4096, got=4096) pattern OK
[PASS] T2b: Mid-file (off=4090, req=16, got=16) pattern OK
[PASS] T2c: Final partial (off=8192, req=4096, got=1808) pattern OK
[PASS] T3: Read at/past EOF (off=10000 & 15000) -> 0 bytes
[PASS] T3b: ev_close() zeroed EvidenceCtx cleanly
[PASS] T4: Empty file TESTDATA\EMPTY.BIN (size=0, read=0)
[PASS] T5: Missing file (rc=-2) and NULL/empty paths rejected

SUMMARY: 8 passed, 0 failed
STATUS: PASS
```

---

## Phase 5, Module 2 (Hexadecimal Analyzer) — Exact DOSBox Output

Build: `tcc -c -ms -w -IINCLUDE -nBUILD SRC\EVIDENCE.C`, `SRC\HEXVIEW.C`, `SRC\TEST_HEX.C`, linked `BUILD\TEST_HEX.EXE` (0 warnings, 0 errors; max line width = 77 chars).

```text
=== FORENSIX Module 2 Unit Test: HEXVIEW.C ===

--- T1a: Dump offset 0x00000000 (32 bytes) ---
Offset    00 01 02 03 04 05 06 07  08 09 0A 0B 0C 0D 0E 0F |0123456789ABCDEF|
-----------------------------------------------------------------------------
00000000: 5A 7F A4 C9 EE 13 38 5D  82 A7 CC F1 16 3B 60 85 |Z.....8].....;`.|
00000010: AA CF F4 19 3E 63 88 AD  D2 F7 1C 41 66 8B B0 D5 |....>c.....Af...|
[PASS] T1a: hex_dump_range(0, 32) returned FX_OK

--- T1b: Dump partial EOF offset 9990 (10 bytes) ---
Offset    00 01 02 03 04 05 06 07  08 09 0A 0B 0C 0D 0E 0F |0123456789ABCDEF|
-----------------------------------------------------------------------------
00002706: 33 58 7D A2 C7 EC 11 36  5B 80                   |3X}....6[.      |
[PASS] T1b: hex_dump_range(9990, 10) returned FX_OK

[PASS] T2a: Chunk-0 search found at 100 (0x00000064)
[PASS] T2b: Cross-4KB boundary search found at 4092 (0x00000FFC)
[PASS] T2c: Absent byte sequence returned 0 (not found)
[PASS] T3a: NULL/zero/oversize arguments rejected cleanly
[PASS] T3b: Closed & NULL EvidenceCtx rejected (FX_ERR_NOT_LOAD)
[PASS] T3c: Empty file (0 bytes) handled safely (EOF / not-found)

SUMMARY: 8 passed, 0 failed
STATUS: PASS
```

---

## Phase 5, Module 3 (8086 MASM Signature Scanner) — Exact DOSBox Output

Build: `ml /c /Cx /Zm` on `ASM\SCANNER.ASM` & `ASM\BITOPS.ASM`, `tcc -c -ms -w -IINCLUDE` on `EVIDENCE.C`, `SIGSCAN.C`, `TEST_SIG.C`, linked `BUILD\TEST_SIG.EXE` (0 warnings, 0 errors).

```text
=== FORENSIX Module 3 Unit Test: SCANNER.ASM + BITOPS.ASM + SIGSCAN.C ===

[PASS] T1: asm_find_signature() boundary & guard checks (NULL/0/32768/idx0/end)
[PASS] T2: BITOPS.ASM (asm_swap16, asm_popcount16, asm_memcmp) all OK
[PASS] T3: MASM chunked scan detected all 7 signatures (0 dupes, cross-4KB & 8KB OK)
------------------------------------------------------------
 SIGNATURE SCAN RESULTS (Engine: 8086 MASM (SCANNER.ASM))
 Note: Hits below are 'Signature Detected' only (unvalidated)
------------------------------------------------------------
 #    Format   Hex Offset   Dec Offset   Status
 ---- -------- ------------ ------------ ------------------
 1    BMP      0x00000000   0            Signature Detected
 2    JPEG     0x00000200   512          Signature Detected
 3    ZIP      0x00000800   2048         Signature Detected
 4    PNG      0x00000FFC   4092         Signature Detected
 5    JPEG     0x00001770   6000         Signature Detected
 6    JPEG     0x000017D4   6100         Signature Detected
 7    PDF      0x00001FFE   8190         Signature Detected
------------------------------------------------------------
 Total Signatures Detected: 7
[PASS] T4: C reference vs. 8086 MASM 100% parity (7/7 identical hits)
[PASS] T5: Empty file (0 bytes) and all-0x00 buffer returned 0 hits cleanly

SUMMARY: 5 passed, 0 failed
STATUS: PASS
```

---

## Phase 5, Module 4 (File Carving & Recovery) — Exact DOSBox Output

Build: `tcc -c -ms -w -IINCLUDE -nBUILD SRC\CARVING.C`, `SRC\TEST_CRV.C`, linked `BUILD\TEST_CRV.EXE` with `SIGSCAN.OBJ`, `EVIDENCE.OBJ`, `SCANNER.OBJ` (0 warnings, 0 errors).

```text
=== FORENSIX Module 4 Unit Test: CARVING.C ===

[PASS] T1: MASM scanner found 5 candidates in TESTDATA\CRVTEST.BIN
-----------------------------------------------------------------------------
 FILE CARVING & RECOVERY SUMMARY (Contiguous BMP / JPEG / PDF -> RECOVER\)
-----------------------------------------------------------------------------
 Candidates: 5 | Validated: 3 | Recovered: 3 | Rejected: 2
-----------------------------------------------------------------------------
 #   Fmt  Offset     Size     Stage      Output / Reason
 --- ---- ---------- -------- ---------- ------------------------------------
 1   BMP  0x00000000 246      RECOVERED  RECOVER\REC_0001.BMP
 2   BMP  0x00000200 0        REJECTED   CARVE_INVALID_HDR
 3   JPEG 0x00000400 138      RECOVERED  RECOVER\REC_0002.JPG
 4   PDF  0x00000F3C 276      RECOVERED  RECOVER\REC_0003.PDF
 5   JPEG 0x00001388 0        REJECTED   CARVE_TRUNCATED
-----------------------------------------------------------------------------
[PASS] T2: Summary counts exact (5 cand, 3 validated/recovered, 2 rejected)
[PASS] T3: Valid BMP carved -> RECOVER\REC_0001.BMP (246 bytes)
[PASS] T4: Corrupted BMP rejected cleanly (CARVE_INVALID_HDR)
[PASS] T5: Valid JPEG carved -> RECOVER\REC_0002.JPG (138 bytes)
[PASS] T6: Valid cross-4KB PDF carved -> RECOVER\REC_0003.PDF (276 bytes)
[PASS] T7: Truncated JPEG rejected cleanly (CARVE_TRUNCATED)
[PASS] T8: Unsupported PNG candidate returned CARVE_UNSUPPORTED

SUMMARY: 8 passed, 0 failed
STATUS: PASS
```

Python Windows verification:
- `RECOVER\REC_0001.BMP` (246 bytes), `RECOVER\REC_0002.JPG` (138 bytes), `RECOVER\REC_0003.PDF` (276 bytes): all 3 byte-for-byte identical to original embedded payloads; zero false files written for rejected candidates.
- `TESTDATA\CRVTEST.BIN` SHA-256 unchanged before/after (`e27cdf91a5560bb487a8c5a9d96b65c0421f5b56f3b47802f6e96524be74d60c`).

---

## Phase 5, Module 5 (Integrity Verification Engine) — Exact DOSBox Output

Build: `ml /c /Cx /Zm /FoBUILD\CRC16.OBJ ASM\CRC16.ASM`, `tcc -c -ms -w -IINCLUDE` on `CRCMGR.C` & `TEST_CRC.C`, linked `BUILD\TEST_CRC.EXE` (0 warnings, 0 errors).

```text
=== FORENSIX Module 5 Unit Test: CRC16.ASM + CRCMGR.C ===

[PASS] T1: Standard vector "123456789" -> C=0xBB3D, MASM=0xBB3D (exp 0xBB3D)
[PASS] T2: Incremental chaining ("1234"+"56789") -> C=0xBB3D, MASM=0xBB3D
[PASS] T3: NULL/len=0 guards preserve init_crc; EMPTY.BIN -> 0x0000
[PASS] T4: EVTEST.BIN 4KB chunked CRC -> C=0xEBE1, MASM=0xEBE1 (matches ground truth)
[PASS] T5: 1-bit flip in chunk 2 detected (EVMOD=0xC895 != EVTEST=0xEBE1)
[PASS] T6: Recovered file RECOVER\REC_0001.BMP -> 0x400C (matches ground truth)

SUMMARY: 6 passed, 0 failed
STATUS: PASS
```

---

## Phase 5, Module 6 (FAT12/FAT16 Analyzer) — Exact DOSBox Output

Build: `tcc -c -ms -w -IINCLUDE -nBUILD SRC\FAT16.C`, `SRC\TEST_FAT.C`, linked `BUILD\TEST_FAT.EXE` with `EVIDENCE.OBJ` (0 warnings, 0 errors).

```text
=== FORENSIX Module 6 Unit Test: FAT16.C ===

[PASS] T1a: FAT12.IMG BPB geometry exact (195 clusters -> FAT12)
[PASS] T1b: FAT12 12-bit even/odd chain OK (2->003, 3->004, 4->FFF, 5->000, 6->FFF)
[PASS] T1c: FAT12 root dir OK (LFN/Vol skipped, 2 active, 2 deleted: 1 FREE, 1 OVERWRITTEN)
[PASS] T2a: FAT16.IMG classified as FAT16 by cluster count (4100 >= 4085, ignoring label)
[PASS] T2b: FAT16 entries exact (2->0003, 3->FFFF, 4->0000)
[PASS] T2c: FAT16 root dir OK (1 active, 1 deleted FREE candidate)
[PASS] T3a: Non-FAT TESTDATA\BADFS.IMG rejected cleanly (FX_ERR_FORMAT)
[PASS] T3b: Empty 0-byte TESTDATA\EMPTY.BIN rejected cleanly (FX_ERR_FORMAT)

SUMMARY: 8 passed, 0 failed
STATUS: PASS
```

---

## Phase 5, Module 7 (Forensic Report Generator) — Exact DOSBox Output

Build: `tcc -c -ms -w -IINCLUDE -nBUILD SRC\REPORTER.C`, `SRC\TEST_RPT.C`, linked via response file (`tcc @rpt.rsp`) against 8 real modules (`EVIDENCE`, `SIGSCAN`, `CARVING`, `CRCMGR`, `FAT16`, `REPORTER`, `SCANNER.ASM`, `CRC16.ASM`, + `TEST_RPT`) — 0 warnings, 0 errors.
- Note: Multi-object linking in DOS requires a `@file.rsp` response file due to the MS-DOS 127-character command-line limit (will be applied to `BUILD.BAT` in Phase 6).
- Linker Map (`BUILD\TEST_RPT.MAP`): `_TEXT` (`CODE`) = `04CB6H` (19,638 B / 30.0% of 64 KB); `DGROUP` (`_DATA` + `_BSS` + `_STACK`) = `07446H` (29,766 B / 45.4% of 64 KB).

```text
=== FORENSIX Module 7 Integration Test: REPORTER.C ===

[PASS] T1: REPORTS\RPT_CRV.TXT generated & verified (ev CRC=0xA46F, 5 hits, 3 carved)
[PASS] T2: REPORTS\RPT_FAT.TXT generated & verified (FAT12 CRC=0xDB2E, scan/carve unexecuted)
[PASS] T3: NULL bundle, closed ctx, non-REPORTS path, and missing subdir rejected cleanly

SUMMARY: 3 passed, 0 failed
STATUS: PASS
```

---

## Phase 5 Module 8 & Phase 6 (Full `BUILD\FORENSIX.EXE` Integration) — Verified

- **Full Scratch Build (`BUILD.BAT clean` + `BUILD.BAT`):** All 3 MASM 6.11 `.ASM` kernels (`SCANNER.ASM`, `CRC16.ASM`, `BITOPS.ASM`) and all 9 Turbo C 3.0 `.C` modules (`MAIN.C`, `MENU.C`, `EVIDENCE.C`, `HEXVIEW.C`, `SIGSCAN.C`, `CARVING.C`, `CRCMGR.C`, `FAT16.C`, `REPORTER.C`) compiled/assembled with **0 warnings, 0 errors** and linked via `@BUILD\LINK.RSP` into `BUILD\FORENSIX.EXE` (`37,748` bytes).
- **Linker Map (`BUILD\FORENSIX.MAP`):**
  - `_TEXT` (`CODE`): `05E8FH` (**24,207 bytes** / 36.9% of 64 KB `SMALL` limit)
  - `DGROUP` (`_DATA` + `_BSS` + `_STACK`): `032D6H + 0601CH + 00080H = 09372H` (**37,746 bytes** / 57.6% of 64 KB `DGROUP` limit)
- **End-to-End Scripted DOSBox Smoke Test (`FORENSIX.EXE < e2e.in`):**
  - Invalid choice (`99`) & unloaded-evidence guard (Option 3) handled cleanly.
  - Full workflow on `TESTDATA\CRVTEST.BIN` (Options 1–7 -> `REPORTS\E2E_CRV.TXT`, 3,519 bytes; CRC-16 `0xA46F`; 5 hits; 3 carved).
  - Mid-session switch to `TESTDATA\FAT12.IMG` reset prior scan/carve/CRC state cleanly (Options 1, 6, 5, 7 -> `REPORTS\E2E_FAT.TXT`, 3,090 bytes; CRC-16 `0xDB2E`; FAT12 195 clusters; scan/carve marked `"Not executed in this session."`), followed by clean Exit (Option 8).
  - Source SHA-256 unchanged for both `TESTDATA\CRVTEST.BIN` and `TESTDATA\FAT12.IMG`.

---

## Phase 7 (20-Case Verification, `DEMO.IMG` & C-vs-MASM Benchmark) — Verified

- **Test Suite:** **20 / 20 PASSED** on `BUILD\FORENSIX.EXE` in DOSBox Staging 0.83.0 (recorded in `DOCS\testing.md`).
- **Evidence Preservation:** All **10 / 10** `TESTDATA\*` images verified 100% SHA-256 unchanged before and after suite execution.
- **Unified Demo (`TESTDATA\DEMO.IMG`):** End-to-end Options 1–7 carved `REC_0001.BMP` (246 B), `REC_0002.JPG` (138 B), and `REC_0003.PDF` (276 B) byte-for-byte identical while rejecting root-directory false positive `"BM"` at `0x00000628` (`CARVE_INVALID_HDR`).
- **C vs. 8086 MASM Benchmark (`BUILD\BENCH.EXE`, >= 27 BIOS ticks/test, 100% parity):**
  - Scan No-Match (1,500 × 4 KB): C `263` ticks (`415.4 KB/s`) vs MASM `27` ticks (`4,045.9 KB/s`) -> **`9.74x`**
  - Scan Multi-Hit (1,000 × 4 KB): C `180` ticks (`404.6 KB/s`) vs MASM `29` ticks (`2,511.2 KB/s`) -> **`6.21x`**
  - CRC-16/ARC (100 × 4 KB): C `208` ticks (`35.0 KB/s`) vs MASM `100` ticks (`72.8 KB/s`) -> **`2.08x`**

---

## Phase 8 (Final Delivery Packaging & Scratch Build Gate) — Verified

- Synchronized `plan.md`, `status.md`, `README.md`, `CHANGELOG.md`, `TODO.md`, `DOCS\architecture.md`, `DOCS\testing.md`, `DOCS\limitations.md`, `DOCS\user-manual.md`, and created `DOCS\DEMO_GUIDE.md` (12-step 6-member viva script).
- Audited repository hygiene (removed `TOOLS/__pycache__`, added `__pycache__/` and `*.pyc` to `.gitignore`).
- Executed final clean scratch build (`BUILD.BAT clean` + `BUILD.BAT`) in DOSBox Staging 0.83.0: **0 warnings, 0 errors**, `BUILD\FORENSIX.EXE` (`37,748` B), `_TEXT` = `24,207` B (36.9%), `DGROUP` = `37,746` B (57.6%).
- Re-verified `BUILD\FORENSIX.EXE` end-to-end on `TESTDATA\DEMO.IMG` after the final scratch build and tagged `v1.0-release`.

---

## `v1.1-gui` — Desktop Forensic Workbench GUI (Verified)

- Added zero-dependency dark-themed Desktop Forensic Workbench (`GUI\DOS_BRIDGE.PY`, `GUI\SERVER.PY`, `GUI\STATIC\INDEX.HTML`, `STYLE.CSS`, `APP.JS`, `LAUNCH_GUI.BAT`) wrapping the real 16-bit `BUILD\FORENSIX.EXE` and `BUILD\BENCH.EXE` inside DOSBox Staging 0.83.0 (zero `v1.0-release` C/ASM files modified).
- Automated E2E API verification passed all 12 checks (static UI, load `DEMO.IMG`, hex dump, MASM scan `4` hits, carving `3` recovered + `1` `CARVE_INVALID_HDR` + inline `/api/recovered/REC_0001.BMP` HTTP 200, MASM CRC-16 `0x9836`, FAT12 `249` clusters, report `REPORTS\GUI_DEMO.TXT`, `EVTEST` vs `EVMOD` `MISMATCH`, live `BENCH.EXE` `[PARITY OK]` `9.74x`/`6.21x`/`2.08x`, and unchanged `DEMO.IMG` SHA-256).
- Verified `BUILD.BAT clean` + `BUILD.BAT` non-regression (0 warnings, 0 errors, `FORENSIX.EXE` = 37,748 B).

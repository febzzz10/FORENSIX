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
| **Phase 5** | Incremental Module Implementation | **In Progress** | M1–M6 PASS; M7 (`REPORTER.C`) **Completed (PASS)** (3/3, 8 real modules linked via `@.RSP`, `_TEXT`=19.6 KB, `DGROUP`=29.8 KB). Next: Module 8 (`MAIN.C` + `MENU.C`). |
| **Phase 6** | Full System Integration | **Not Started** | Pending Phase 5. |
| **Phase 7** | Verification, Negative Testing & Benchmarking | **Not Started** | Pending Phase 6. |
| **Phase 8** | Final Delivery Packaging | **Not Started** | Pending Phase 7. |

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

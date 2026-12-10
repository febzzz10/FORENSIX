# CHANGELOG

All notable verified changes to **FORENSIX** are recorded here chronologically.

---

## [1.1.0-gui] - 2026-12-10 — Desktop Forensic Workbench GUI (`v1.1-gui`)

### Added
- `GUI\DOS_BRIDGE.PY`: Zero-dependency Python 3 stdlib orchestrator executing real 16-bit `BUILD\FORENSIX.EXE` and `BUILD\BENCH.EXE` inside DOSBox Staging 0.83.0 using isolated temporary directories, strict DOS 8.3 path validation, stdout parsers, and external host SHA-256 preservation verification.
- `GUI\SERVER.PY`: Local `127.0.0.1` HTTP API and static workbench server with inline preview/download routes for `RECOVER\` and `REPORTS\`.
- `GUI\STATIC\INDEX.HTML`, `STYLE.CSS`, `APP.JS`: Dark-themed Digital Forensics Workbench (7 module views, Top Status Bar with SHA-256 Seal, Run Full Pipeline button, inline BMP/JPEG/PDF previewer, interactive C-vs-MASM horizontal bar charts, and collapsible Live 16-Bit DOSBox Engine Console drawer).
- `LAUNCH_GUI.BAT`: One-click Windows launcher opening Edge/Chrome in standalone desktop `--app` mode.

### Verified
- Zero `v1.0-release` C/ASM/test files modified; `BUILD.BAT clean` + `BUILD.BAT` passed with 0 warnings, 0 errors.
- Automated 12-check E2E API + DOSBox Staging 0.83.0 test suite passed (including live `BENCH.EXE` `9.74x`/`6.21x`/`2.08x` and unchanged `DEMO.IMG` SHA-256).
- Tagged `v1.1-gui`.

---

## [1.0.0] - 2026-12-10 — Phase 8: Final `v1.0-release` Delivery Packaging

### Added
- `DOCS\DEMO_GUIDE.md` (Member 6): 12-step live faculty viva demonstration script using `TESTDATA\DEMO.IMG`, mapped across all 6 team members (Members 1–6).

### Changed
- Synchronized `plan.md`, `status.md`, `README.md`, `TODO.md`, `DOCS\architecture.md` (with verified `BUILD\FORENSIX.MAP` footprint and `@BUILD\LINK.RSP` MS-DOS 127-char solution), and `DOCS\user-manual.md` (exact 8-option menu and `D:\` DOSBox mount guide).
- Updated `.gitignore` to exclude `__pycache__/` and `*.pyc`; removed tracked `TOOLS\__pycache__`.

### Verified
- Committed Phase 7 (`3f0493f`).
- Passed final clean scratch build gate (`BUILD.BAT clean` + `BUILD.BAT`) in DOSBox Staging 0.83.0 with **0 warnings, 0 errors** (`BUILD\FORENSIX.EXE` = 37,748 B; `_TEXT` = 24,207 B / 36.9%; `DGROUP` = 37,746 B / 57.6%).
- Re-verified `BUILD\FORENSIX.EXE` end-to-end on `TESTDATA\DEMO.IMG` and confirmed unchanged SHA-256.
- Tagged final release `v1.0-release`.

---

## [0.9.5] - 2026-12-10 — Phase 7: Full 20-Case Verification, `DEMO.IMG` & C-vs-MASM Benchmarks

### Added
- `TOOLS\GEN_DATA.PY` (Member 6): Reproducible Python 3 generator creating all 10 deterministic fixtures in `TESTDATA\` including `RAND.BIN` and the unified 128 KB FAT12 master demo image `TESTDATA\DEMO.IMG`.
- `SRC\BENCH.C`: 16-bit DOS BIOS-tick (`biostime`) benchmark harness comparing Turbo C 3.0 vs. 8086 MASM 6.11 for signature scanning (`SCANNER.ASM`) and CRC-16/ARC (`CRC16.ASM`).

### Fixed
- Removed `>` redirection characters from `REM` comments in `BUILD.BAT` (preventing DOS `COMMAND.COM` from creating stray `FULL`/`REMOVE` files).

### Verified
- Committed Phase 6 and tagged `v0.9-integrated` (`4c07f35`).
- Executed all 20 system and negative test cases on `BUILD\FORENSIX.EXE` in DOSBox Staging 0.83.0 (**20/20 PASS**), verified 10/10 `TESTDATA\*` SHA-256 unchanged, and verified `DEMO.IMG` carved outputs byte-for-byte identical.
- Executed `BUILD\BENCH.EXE` (`>= 27` BIOS ticks per test, 100% parity): MASM achieved `9.74x` (scan no-match), `6.21x` (scan multi-hit), and `2.08x` (CRC-16/ARC).
- Populated `DOCS\testing.md` with observed results, benchmark table, and architectural analysis.

---

## [0.9.0] - 2026-12-10 — Phase 5 Module 8 (DOS UI) & Phase 6 Full Integration

### Added
- `INCLUDE\MENU.H`, `SRC\MENU.C`, `SRC\MAIN.C` (Member 1): 8-option 80x25 text-mode DOS interface with static `ForensixSession` in `DGROUP`, safe `fgets()` line-buffered input, unloaded-evidence guards, automatic session result reset on evidence open/close, and zero stubs.
- `BUILD\LINK.RSP` & updated `BUILD.BAT`: Full scratch build assembling all 3 MASM 6.11 kernels (`ml /c /Cx /Zm`), compiling all 9 Turbo C 3.0 modules (`tcc -c -ms -w -IINCLUDE -nBUILD`), and linking `BUILD\FORENSIX.EXE` + `BUILD\FORENSIX.MAP` via `@BUILD\LINK.RSP`.

### Verified
- Committed Module 7 (`d9ba133`).
- Full scratch `BUILD.BAT` succeeded with **0 warnings, 0 errors**, producing `BUILD\FORENSIX.EXE` (37,748 bytes).
- Verified `BUILD\FORENSIX.MAP`: `_TEXT` = 24,207 bytes (36.9% of 64 KB), `DGROUP` = 37,746 bytes (57.6% of 64 KB).
- Executed full scripted E2E smoke test of `BUILD\FORENSIX.EXE` in DOSBox Staging 0.83.0 across all 8 menu options, mid-session evidence switch (`CRVTEST.BIN` -> `FAT12.IMG`), report generation (`REPORTS\E2E_CRV.TXT`, `REPORTS\E2E_FAT.TXT`), and verified source SHA-256 hashes unchanged.

---

## [0.8.0] - 2026-12-10 — Phase 5, Module 7: Forensic Report Generator

### Added
- `INCLUDE\REPORTER.H` & `SRC\REPORTER.C` (Member 1): Pointer-based `ReportBundle` (zero duplicated large arrays in `DGROUP`) exporting factual plain-text reports strictly under `REPORTS\*.TXT` with DOS `<dos.h>` timestamp, evidence metadata, signature hits, carving summary, CRC-16/ARC checksums (source + recovered files + non-crypto disclaimer), FAT12/16 analysis, and honest technical limitations.
- `SRC\TEST_RPT.C`: End-to-end integration test linking 8 real modules and verifying `REPORTS\RPT_CRV.TXT`, `REPORTS\RPT_FAT.TXT`, and error guards.

### Verified
- Committed Module 6 (`789ee86`).
- Compiled `SRC\REPORTER.C` and `SRC\TEST_RPT.C` (`tcc -c -ms -w -IINCLUDE`, 0 warnings, 0 errors), linked `BUILD\TEST_RPT.EXE` via `@rpt.rsp` response file (avoiding MS-DOS 127-char command-line truncation), and verified in DOSBox Staging 0.83.0 (`3 passed, 0 failed`, `STATUS: PASS`).
- Confirmed healthy `SMALL` model segment usage in `BUILD\TEST_RPT.MAP`: `_TEXT` = 19,638 bytes (30.0% of 64 KB), `DGROUP` = 29,766 bytes (45.4% of 64 KB).

---

## [0.7.0] - 2026-12-10 — Phase 5, Module 6: FAT12/FAT16 Analyzer

### Added
- `INCLUDE\FAT.H` & `SRC\FAT16.C` (Member 6): Read-only FAT12/FAT16 Boot Sector (BPB) parser using explicit little-endian decoding and Microsoft cluster-count classification (`< 4085` = FAT12, `4085..65524` = FAT16), on-demand 12-bit even/odd & 16-bit FAT entry reader (`fat_read_entry`), and 512-byte on-demand root directory scanner (`fat_scan_root_dir`) skipping LFN/volume labels and flagging `0xE5` deleted-entry candidates with starting-cluster availability (`FREE` vs. `ALLOCATED / LIKELY OVERWRITTEN`).
- `SRC\TEST_FAT.C` & deterministic fixtures `TESTDATA\FAT12.IMG` (195 clusters), `TESTDATA\FAT16.IMG` (4,100 clusters with deliberately misleading `"FAT12   "` label), and `TESTDATA\BADFS.IMG` (non-FAT).

### Verified
- Committed Module 5 (`089a606`).
- Compiled `SRC\FAT16.C` and `SRC\TEST_FAT.C` (`tcc -c -ms -w -IINCLUDE`, 0 warnings, 0 errors), linked `BUILD\TEST_FAT.EXE`, and verified in DOSBox Staging 0.83.0 (`8 passed, 0 failed`, `STATUS: PASS`).

---

## [0.6.0] - 2026-12-10 — Phase 5, Module 5: Integrity Verification Engine

### Added
- `ASM\CRC16.ASM` (Member 5): Pure `.8086` `SMALL`-model `cdecl` `_asm_crc16_update` implementing reflected CRC-16/ARC (`0xA001`) with NULL/zero-length guards and exact ABI match to `INCLUDE\ASMAPI.H`.
- `INCLUDE\INTEGRTY.H` & `SRC\CRCMGR.C` (Member 5): C reference `c_crc16_update`, chunked 4 KB `crc16_evidence` (via `EVIDENCE.H`) and `crc16_file` (`"rb"`), `crc16_compare` (`MATCH`/`MISMATCH`), and non-cryptographic integrity report formatting.
- `SRC\TEST_CRC.C` & `TESTDATA\EVMOD.BIN` (1-bit flipped copy of `EVTEST.BIN` at offset 5000).

### Verified
- Committed Module 4 (`61c202e`).
- Assembled `ASM\CRC16.ASM` (`ml /c /Cx /Zm`), compiled `CRCMGR.C` and `TEST_CRC.C` (`tcc -c -ms -w -IINCLUDE`), linked `BUILD\TEST_CRC.EXE` (0 warnings, 0 errors), and verified in DOSBox Staging 0.83.0 (`6 passed, 0 failed`, `STATUS: PASS`).
- Confirmed `"123456789"` == `0xBB3D` (single & chained, C & MASM), `EVTEST.BIN` == `0xEBE1`, `EVMOD.BIN` == `0xC895` (`MISMATCH`), `EMPTY.BIN` == `0x0000`, and `RECOVER\REC_0001.BMP` == `0x400C`.

---

## [0.5.0] - 2026-12-10 — Phase 5, Module 4: File Carving & Recovery Engine

### Added
- `INCLUDE\CARVING.H` & `SRC\CARVING.C` (Member 4): Contiguous structural validation and 4 KB streaming file recovery into `RECOVER\` (`REC_XXXX.BMP/JPG/PDF`), reusing `asm_find_signature()` (`SCANNER.ASM`) with 16-byte overlap for JPEG `FF D9` and PDF `%%EOF` footer detection. Distinguishes `CARVE_OK`, `CARVE_INVALID_HDR`, `CARVE_TRUNCATED`, `CARVE_UNSUPPORTED`, and `CARVE_IO_ERR`.
- `SRC\TEST_CRV.C` & `TESTDATA\CRVTEST.BIN` (6,000-byte fixture containing valid BMP, corrupted BMP, valid JPEG, cross-4KB valid PDF, and truncated JPEG).

### Verified
- Committed Module 3 (`cb93dd9`).
- Compiled `SRC\CARVING.C` and `SRC\TEST_CRV.C` (`tcc -c -ms -w -IINCLUDE`, 0 warnings, 0 errors), linked `BUILD\TEST_CRV.EXE`, and verified in DOSBox Staging 0.83.0 (`8 passed, 0 failed`, `STATUS: PASS`).
- Verified via Python 3 on Windows that `REC_0001.BMP` (246 B), `REC_0002.JPG` (138 B), and `REC_0003.PDF` (276 B) are byte-for-byte identical to original embedded payloads, no false files were written for rejected candidates, and `TESTDATA\CRVTEST.BIN` SHA-256 remained unchanged.

---

## [0.4.0] - 2026-12-10 — Phase 5, Module 3: 8086 MASM Signature Scanner

### Added
- `ASM\SCANNER.ASM` (Member 3): Pure `.8086` `SMALL`-model `cdecl` `_asm_find_signature` using `REPNE SCASB` + `REPE CMPSB` with `ES=DS` preservation, `CLD`, and `length <= 32767` / NULL / zero-length guards.
- `ASM\BITOPS.ASM` (Member 3): Pure `.8086` `SMALL`-model `cdecl` `_asm_swap16`, `_asm_popcount16`, and `_asm_memcmp`.
- `INCLUDE\SCANNER.H` & `SRC\SIGSCAN.C` (Member 3): 4,096-byte chunked signature scanner with 16-byte sliding overlap, deduplication, multi-hit-per-chunk support, 5-format signature DB (BMP, JPEG, PDF, PNG, ZIP), and C reference matcher (`c_find_signature`).
- `SRC\TEST_SIG.C` & `TESTDATA\SIGTEST.BIN` (10,240-byte fixture with 7 embedded signatures including cross-4KB PNG and cross-8KB PDF).

### Verified
- Committed Module 2 (`2b0f6b2`).
- Assembled `ASM\SCANNER.ASM` and `ASM\BITOPS.ASM` (`ml /c /Cx /Zm`), compiled `EVIDENCE.C`, `SIGSCAN.C`, `TEST_SIG.C` (`tcc -c -ms -w -IINCLUDE`), linked `BUILD\TEST_SIG.EXE` (0 warnings, 0 errors), and verified in DOSBox Staging 0.83.0 (`5 passed, 0 failed`, `STATUS: PASS`, 100% C vs. 8086 MASM parity).

---

## [0.3.0] - 2026-12-10 — Phase 5, Module 2: Hexadecimal Analyzer

### Added
- `INCLUDE\HEXVIEW.H` & `SRC\HEXVIEW.C` (Member 2): 80-column safe hexadecimal/ASCII dumper (`hex_dump_range`, 77-char rows with partial-row alignment), chunked sliding-overlap byte search (`hex_search_bytes`), and interactive DOS text-mode pager (`hex_interactive_viewer`) accessing evidence exclusively via `EVIDENCE.H`.
- `SRC\TEST_HEX.C`: Non-interactive 16-bit DOS unit test harness for Module 2.

### Verified
- Committed Module 1 (`0d75316`).
- Compiled `SRC\EVIDENCE.C`, `SRC\HEXVIEW.C`, and `SRC\TEST_HEX.C` with `tcc -c -ms -w -IINCLUDE` (0 warnings, 0 errors), linked `BUILD\TEST_HEX.EXE`, and verified in DOSBox Staging 0.83.0 (`8 passed, 0 failed`, `STATUS: PASS`, max line width 77 chars, cross-4KB search at offset 4092 passed).

---

## [0.2.0] - 2026-12-10 — Phase 5, Module 1: Evidence Manager

### Added
- `INCLUDE\EVIDENCE.H` & `SRC\EVIDENCE.C` (Member 2): Read-only (`"rb"`) evidence gateway with path validation, 32-bit `DWORD` size computation via `fseek`/`ftell`, 4,096-byte chunked reader with EOF/partial-chunk clamping, metadata printer, and safe `ev_close()`.
- `SRC\TEST_EV.C`: Standalone 16-bit DOS unit test harness for Module 1.
- `TESTDATA\EVTEST.BIN` (10,000-byte patterned binary fixture) and `TESTDATA\EMPTY.BIN` (0-byte fixture).

### Verified
- Initial Git baseline committed and tagged `v0.1-milestone1` (`af342b8`).
- Compiled `SRC\EVIDENCE.C` and `SRC\TEST_EV.C` with `tcc -c -ms -w -IINCLUDE` (0 warnings, 0 errors), linked `BUILD\TEST_EV.EXE`, and executed in DOSBox Staging 0.83.0 (`8 passed, 0 failed`, `STATUS: PASS`).

---

## [0.1.0] - 2026-12-10 — Toolchain Setup, Phase 2–3 Contract Lock & Phase 4 Hard Gate

### Environment & Toolchain
- Verified **DOSBox Staging 0.83.0** (`--noprimaryconf --conf`) and **Turbo C++ 3.0** (`TCC.EXE`, `TLINK.EXE`, `C0S.OBJ`, `CS.LIB`).
- Decompressed **Microsoft MASM 6.11** (`ML.EXE`, `ML.ERR`, `MASM.EXE`, `DOSXNT.EXE`, `DOSXNT.386`) from local installer via `DISK1\DECOMP.EXE` into `C:\MASM\`.
- Verified `ml /?` inside DOSBox Staging 0.83.0 using mounts `C:` (TurboCPP), `D:` (`C:\project\FORENSIX`), `E:` (`C:\MASM`).
- Initialized isolated Git repository inside `C:\project\FORENSIX` with `.gitignore` excluding build artifacts and runtime output directories (`RECOVER\*`, `REPORTS\*`).

### Documentation & Project Structure
- Promoted `forensix_master_development_plan.md` to `plan.md`.
- Organized project documentation into `DOCS\` (`architecture.md`, `testing.md`, `user-manual.md`, `limitations.md`, `module_documentation.md`, `algorithms_and_technical_specifications.md`, `problem_statement.md`, `project_abstract.md`, `project_objectives.md`).
- Reconciled DOS 8.3 header naming (`integrity.h` -> `INTEGRTY.H`) and toolchain references (`Microsoft MASM 6.11`, 16-bit OMF, `/c /Cx /Zm`) across documentation.
- Created DOS 8.3 directory tree: `SRC\`, `ASM\`, `INCLUDE\`, `TESTDATA\`, `RECOVER\`, `REPORTS\`, `BUILD\`, `DOCS\`.

### Shared Headers & Build System
- Created `INCLUDE\FORENSIC.H` (C89 fixed types `BYTE`, `WORD`, `DWORD`, buffer/overlap constants, error codes, shared structs).
- Created `INCLUDE\ASMAPI.H` (frozen `SMALL`-model `cdecl` prototypes for `SCANNER.ASM`, `CRC16.ASM`, and `BITOPS.ASM`).
- Created `BUILD.BAT` targeting Turbo C 3.0 (`tcc -c -ms`) + MASM 6.11 (`ml /c /Cx /Zm`).

### Phase 4 Hard Gate (Milestone 1)
- Built and verified `M1TEST\ADD86.ASM` + `M1TEST\TEST.C` inside DOSBox Staging 0.83.0 (`TEST.EXE` passed all checks).

# CHANGELOG

All notable verified changes to **FORENSIX** are recorded here chronologically.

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

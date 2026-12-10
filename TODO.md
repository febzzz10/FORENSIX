# FORENSIX TODO

## Completed (Phases 1–4)
- [x] Decompress Microsoft MASM 6.11 (`ML.EXE`, `ML.ERR`, `MASM.EXE`, `DOSXNT.EXE`, `DOSXNT.386`) into `C:\MASM\` via `DISK1\DECOMP.EXE`.
- [x] Verify `ml /?` inside DOSBox Staging 0.83.0 with `C:` (TurboCPP), `D:` (`C:\project\FORENSIX`), `E:` (`C:\MASM`).
- [x] Initialize isolated Git repository in `C:\project\FORENSIX` with `.gitignore`.
- [x] Promote `forensix_master_development_plan.md` to `plan.md`, organize 8 docs into `DOCS\`, reconcile `INTEGRTY.H` and MASM 6.11 (`/c /Cx /Zm`), and create `DOCS\limitations.md`, `CHANGELOG.md`, `README.md`.
- [x] Create DOS 8.3 directories (`SRC\`, `ASM\`, `INCLUDE\`, `TESTDATA\`, `RECOVER\`, `REPORTS\`, `BUILD\`, `DOCS\`), `INCLUDE\FORENSIC.H`, `INCLUDE\ASMAPI.H`, and `BUILD.BAT`.
- [x] **Phase 4 Hard Gate (Milestone 1):** Cleanly assembled `M1TEST\ADD86.ASM`, compiled `M1TEST\TEST.C`, linked `TEST.EXE`, and verified `STATUS: PASS` in DOSBox Staging 0.83.0.
- [x] **Phase 5, Module 1 (Evidence Manager):** Implemented `INCLUDE\EVIDENCE.H`, `SRC\EVIDENCE.C`, and `SRC\TEST_EV.C`; verified 8/8 tests passing in DOSBox Staging 0.83.0.
- [x] **Phase 5, Module 2 (Hexadecimal Analyzer):** Implemented `INCLUDE\HEXVIEW.H`, `SRC\HEXVIEW.C`, and `SRC\TEST_HEX.C`; verified 8/8 tests passing in DOSBox Staging 0.83.0 (max line width 77 chars, cross-4KB boundary search verified).
- [x] **Phase 5, Module 3 (8086 MASM Signature Scanner):** Implemented `ASM\SCANNER.ASM`, `ASM\BITOPS.ASM`, `INCLUDE\SCANNER.H`, `SRC\SIGSCAN.C`, and `SRC\TEST_SIG.C`; verified 5/5 tests passing in DOSBox Staging 0.83.0 with 100% C vs. MASM parity across all 7 signatures (including cross-4KB and cross-8KB boundaries).
- [x] **Phase 5, Module 4 (File Carving & Recovery):** Implemented `INCLUDE\CARVING.H`, `SRC\CARVING.C`, and `SRC\TEST_CRV.C`; verified 8/8 tests passing in DOSBox Staging 0.83.0, byte-for-byte payload match on Windows, and unchanged source SHA-256.
- [x] **Phase 5, Module 5 (Integrity Verification):** Implemented `ASM\CRC16.ASM`, `INCLUDE\INTEGRTY.H`, `SRC\CRCMGR.C`, and `SRC\TEST_CRC.C`; verified 6/6 tests passing in DOSBox Staging 0.83.0 (`0xBB3D`, 100% C/MASM parity, 1-bit flip detection).
- [x] **Phase 5, Module 6 (FAT12/FAT16 Analyzer):** Implemented `INCLUDE\FAT.H`, `SRC\FAT16.C`, and `SRC\TEST_FAT.C`; verified 8/8 tests passing in DOSBox Staging 0.83.0 across `FAT12.IMG`, `FAT16.IMG` (cluster-count rule), and `BADFS.IMG`.
- [x] **Phase 5, Module 7 (Forensic Report Generator):** Implemented `INCLUDE\REPORTER.H`, `SRC\REPORTER.C`, and `SRC\TEST_RPT.C`; verified 3/3 integration tests passing in DOSBox Staging 0.83.0 (`_TEXT`=19.6 KB, `DGROUP`=29.8 KB).
- [x] **Phase 5, Module 8 (DOS UI) & Phase 6 (Full System Integration):** Implemented `INCLUDE\MENU.H`, `SRC\MENU.C`, `SRC\MAIN.C`, and `BUILD\LINK.RSP`; full scratch `BUILD.BAT` produced `BUILD\FORENSIX.EXE` (37,748 B, 0 warnings/errors, `_TEXT`=24.2 KB, `DGROUP`=37.7 KB); E2E scripted smoke test passed in DOSBox Staging 0.83.0.
- [x] **Phase 7 (Verification, Negative Testing & Benchmarking):** Created `TOOLS\GEN_DATA.PY` (`DEMO.IMG` + 9 fixtures) and `SRC\BENCH.C`; passed 20/20 test cases on `BUILD\FORENSIX.EXE`, verified 10/10 SHA-256 preservation, recorded C-vs-MASM benchmarks (`9.74x`, `6.21x`, `2.08x`) in `DOCS\testing.md`.

## Next Actions (Phase 8 — Awaiting Approval)
- [ ] Phase 8: Final delivery packaging, repo cleanliness check, `DOCS\user-manual.md` sync, and verified live demonstration script.

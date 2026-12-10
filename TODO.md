# FORENSIX TODO

## v1.0 Release Status: COMPLETE (0 Open Blockers)

### Completed (Phases 1–8)
- [x] **Phase 1–3:** Verified DOSBox Staging 0.83.0, Turbo C++ 3.00 (`-ms -w`), and Microsoft MASM 6.11 (`ML.EXE` `/c /Cx /Zm`); initialized isolated Git repo; locked DOS 8.3 directory tree, `INCLUDE\FORENSIC.H`, `INCLUDE\ASMAPI.H`, and `BUILD.BAT`.
- [x] **Phase 4 (Hard Gate — Milestone 1):** Verified `M1TEST\ADD86.ASM` + `M1TEST\TEST.C` in DOSBox (`STATUS: PASS`, tagged `v0.1-milestone1`).
- [x] **Phase 5, Module 1 (Evidence Manager):** `INCLUDE\EVIDENCE.H`, `SRC\EVIDENCE.C` (8/8 unit tests passed).
- [x] **Phase 5, Module 2 (Hexadecimal Analyzer):** `INCLUDE\HEXVIEW.H`, `SRC\HEXVIEW.C` (8/8 unit tests passed, max 77 cols, cross-4KB search verified).
- [x] **Phase 5, Module 3 (8086 MASM Signature Scanner):** `ASM\SCANNER.ASM`, `ASM\BITOPS.ASM`, `INCLUDE\SCANNER.H`, `SRC\SIGSCAN.C` (5/5 passed, 100% C/MASM parity).
- [x] **Phase 5, Module 4 (File Carving & Recovery):** `INCLUDE\CARVING.H`, `SRC\CARVING.C` (8/8 passed, byte-for-byte verified on Windows).
- [x] **Phase 5, Module 5 (Integrity Verification):** `ASM\CRC16.ASM`, `INCLUDE\INTEGRTY.H`, `SRC\CRCMGR.C` (6/6 passed, `"123456789"` == `0xBB3D`).
- [x] **Phase 5, Module 6 (FAT12/FAT16 Analyzer):** `INCLUDE\FAT.H`, `SRC\FAT16.C` (8/8 passed, cluster-count classification & `0xE5` verified).
- [x] **Phase 5, Module 7 (Forensic Report Generator):** `INCLUDE\REPORTER.H`, `SRC\REPORTER.C` (3/3 integration tests passed).
- [x] **Phase 5, Module 8 & Phase 6 (Full Integration):** `INCLUDE\MENU.H`, `SRC\MENU.C`, `SRC\MAIN.C`, `BUILD\LINK.RSP` -> `BUILD\FORENSIX.EXE` (37,748 B, 0 warnings/errors, `_TEXT`=24.2 KB, `DGROUP`=37.7 KB, tagged `v0.9-integrated`).
- [x] **Phase 7 (QA & Benchmarking):** `TOOLS\GEN_DATA.PY`, `TESTDATA\DEMO.IMG`, 20/20 system/negative tests passed, 10/10 SHA-256 preservation verified, `BUILD\BENCH.EXE` (`9.74x` / `6.21x` scan, `2.08x` CRC-16).
- [x] **Phase 8 (Final Delivery Packaging):** Synchronized all docs, authored `DOCS\DEMO_GUIDE.md`, audited repo hygiene, passed final clean scratch build + `DEMO.IMG` re-verification, tagged `v1.0-release`.

---

## Optional Post-v1.0 Enhancements (Out of v1.0 Scope)
- [ ] Add PNG (`IHDR`..`IEND`) and ZIP (`PK\x03\x04`..EOCD) contiguous carving support in `CARVING.C`.
- [ ] Add automated contiguous cluster-chain extraction for deleted FAT12/FAT16 files with free starting clusters.
- [ ] Add 256-entry lookup-table CRC-16/ARC variant for comparison against the register-only bit-loop kernel.
- [ ] Add MBR partition table parsing and FAT32 read-only support (would evaluate `MEDIUM` memory model if code approaches 64 KB).

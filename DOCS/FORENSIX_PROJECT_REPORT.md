# FORENSIX — Combined Hardware and C Programming Project Report

> **Print-Ready Word Document:** [DOCS/FORENSIX_PROJECT_REPORT.docx](file:///C:/project/FORENSIX/DOCS/FORENSIX_PROJECT_REPORT.docx) (formatted strictly to `Report format.pdf`: A4 paper, 1-inch margins, Times New Roman, 16 pt Bold main headings, 14 pt Bold subheadings, 12 pt justified body text, 1.5 line spacing, page numbers in footer, numbered tables, and 3 embedded high-DPI figures/screenshots).

---

## 1. Cover Page
- **Project Title:** FORENSIX – A Hybrid C (Turbo C++ 3.00) and 8086 Assembly (MASM 6.11)-Based Digital Forensics and File Recovery Engine
- **Team Members (6-Member Ownership):**
  - Member 1 (Lead): `[Enter Name 1]` (`[Roll No. 1]`) — `MAIN.C`, `MENU.C`, `REPORTER.C`, `FORENSIC.H`, `ASMAPI.H`, `BUILD.BAT`
  - Member 2: `[Enter Name 2]` (`[Roll No. 2]`) — `EVIDENCE.C`, `EVIDENCE.H`, `HEXVIEW.C`, `HEXVIEW.H`
  - Member 3: `[Enter Name 3]` (`[Roll No. 3]`) — `SIGSCAN.C`, `SCANNER.H`, `SCANNER.ASM`, `BITOPS.ASM`
  - Member 4: `[Enter Name 4]` (`[Roll No. 4]`) — `CARVING.C`, `CARVING.H`
  - Member 5: `[Enter Name 5]` (`[Roll No. 5]`) — `CRCMGR.C`, `INTEGRTY.H`, `CRC16.ASM`
  - Member 6: `[Enter Name 6]` (`[Roll No. 6]`) — `FAT16.C`, `FAT.H`, `GEN_DATA.PY`, QA & Docs
- **Class / Batch:** `[Enter Class / Batch]`
- **Department:** `[Enter Department Name]`
- **Name of Institution:** `[Enter Institution Name]`
- **Academic Year:** `2025 – 2026`

---

## 2. Abstract
Modern digital forensics suites abstract away low-level storage structures, byte-level pattern matching, and processor register constraints, creating an educational gap between cybersecurity theory and systems engineering. FORENSIX addresses this challenge by implementing a genuine 16-bit real-mode MS-DOS digital forensics and file recovery engine that integrates ANSI C89 (Turbo C++ 3.00) with pure Intel 8086 Assembly Language (Microsoft MASM 6.11) under the `SMALL` memory model. On the hardware and low-level side, the system operates directly on the 8086 register architecture (executing hardware string instructions `REPNE SCASB` / `REPE CMPSB` and register-resident CRC-16/ARC bit loops) and acquires read-only raw volume images from a physical 16 MB FAT16 USB flash drive (`FXUSB16`). The C programming layer orchestrates an 8-option text menu, read-only 4,096-byte chunked evidence I/O with 32-bit offsets, hexadecimal inspection, contiguous BMP/JPEG/PDF structural validation and carving, FAT12/FAT16 boot sector and deleted-entry (`0xE5`) parsing, and plain-text forensic reporting. Verified inside DOSBox Staging 0.83.0, FORENSIX passed all 20 system test cases, recovered real deleted PDF files byte-for-byte from physical USB media, preserved source SHA-256 hashes, and demonstrated `2.08x` to `9.74x` measured 8086 MASM speedups over Turbo C 3.0.

---

## 3. Introduction
- **Background:** Digital forensics requires inspecting raw storage media, validating file structures, verifying integrity, and parsing filesystems without altering source evidence.
- **Problem Statement:** Abstraction gap in high-level suites, lack of production-style C/8086 integration, 64 KB real-mode segment constraints, and false-positive carving risks.
- **Objectives:** Genuine 16-bit `BUILD\FORENSIX.EXE`, read-only `"rb"` 4 KB chunked gateway, pure `.8086` MASM kernels (`SCANNER.ASM`, `CRC16.ASM`, `BITOPS.ASM`), contiguous BMP/JPEG/PDF validation, FAT12/FAT16 BPB & `0xE5` analysis, real USB recovery, and C-vs-MASM benchmarking.
- **Scope & Applications:** Static binary and FAT12/FAT16 disk images (including physical USB acquisitions) for cybersecurity education, systems programming, and forensics labs.

---

## 4. Hardware Component
- **4.1 Hardware Requirements:** Intel 8086 16-bit real-mode architecture (emulated via DOSBox Staging 0.83.0), Physical Removable USB Flash Drive (`FXUSB16`, 16 MB FAT16 partition, 32,480 clusters), Windows 11 host workstation, 8253/8254 PIT BIOS timer (`18.2065 Hz`).
- **4.2 Architecture & Block Diagram:** Included as **Figure 4.1** in `FORENSIX_PROJECT_REPORT.docx`.
- **4.3 Working Principle:** 8086 segmented `SMALL` model (`CS`, `DS=SS=DGROUP`), `cdecl` stack frame, `REPNE SCASB` / `REPE CMPSB`, register-resident `SHR AX, 1` + `JNC` + `XOR AX, 0A001h`, and physical FAT16 `0xE5` deletion semantics.
- **4.4 Hardware & 8086 Assembly Implementation:** Pure `.8086` kernels (`SCANNER.ASM`, `CRC16.ASM`, `BITOPS.ASM`) + physical `FXUSB16 (E:)` acquisition to `TESTDATA\USB01.IMG` (placeholder included in `.docx` for inserting your physical USB photograph).
- **4.5 Testing & Results:** Milestone 1 Hard Gate (`PASS`), 100% C/MASM parity, real USB recovery of 69,171 B `RESUME.PDF` (100% SHA-256 match) & 357,520 B `?ETTIN~1.PDF`, and `BENCH.EXE` speedups (**`9.74x`** scan no-match, **`6.21x`** scan multi-hit, **`2.08x`** CRC-16/ARC).

---

## 5. C Programming Component
- **5.1 Software Requirements:** Turbo C++ 3.00 (`-ms -w`), Microsoft MASM 6.11 (`/c /Cx /Zm`), Turbo Link 5.0 (`@BUILD\LINK.RSP`), DOSBox Staging 0.83.0, Python 3.14 stdlib Workbench GUI (`GUI\`).
- **5.2 Algorithm:** Complete step-by-step algorithms for all 8 modules.
- **5.3 Flowchart:** Included as **Figure 5.1** in `FORENSIX_PROJECT_REPORT.docx`.
- **5.4 Source Code:** Formatted listings of `INCLUDE\ASMAPI.H`, `SRC\EVIDENCE.C`, `ASM\SCANNER.ASM`, `ASM\CRC16.ASM`, and `SRC\MAIN.C` included in `.docx`.
- **5.5 Output & Testing:** Complete 20/20 verified test matrix (**Table 5.2**), real `USB01.IMG` console output, and live Workbench screenshot (**Figure 5.2**).

---

## 6. Integration of Hardware and C Programming
- 16-bit OMF linking via `@BUILD\LINK.RSP` (solving the MS-DOS 127-character command-line limit).
- Verified `BUILD\FORENSIX.MAP` footprint: `_TEXT` = `24,207` B (`36.9%` of 64 KB), `DGROUP` = `37,746` B (`57.6%` of 64 KB, `> 27 KB` headroom).
- Physical USB read-only acquisition (`TOOLS\ACQUIRE_USB.PS1`) bridged directly into the Desktop Forensic IDE Workbench (`GUI\DOS_BRIDGE.PY`).

---

## 7. Results and Discussion
- All 6 objectives achieved; 20/20 test cases passed; 10/10 `TESTDATA\*` SHA-256 digests unchanged; real cluster-reuse phenomenon observed and documented on physical USB (`?LISHA~1.PDF` / `?ENU.PDF` / `?ETTIN~1.PDF` sharing Cluster 6).
- Honest technical boundaries: 2 GB signed `fseek` limit, contiguous carving only, FAT12/16 only, non-cryptographic CRC-16/ARC.

---

## 8. Conclusion & 9. References
- Summarizes learning outcomes across all 6 members, future enhancements (PNG/ZIP carving, cluster-chain extraction, lookup-table CRC-16, FAT32), and 8 authoritative references (Intel 8086 Manual, Microsoft FAT Spec, Borland Turbo C++ 3.0, MASM 6.11, Brian Carrier, Greg Cook CRC Catalogue, DOSBox Staging, BMP/PDF Specs).

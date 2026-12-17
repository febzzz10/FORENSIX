# FORENSIX

**FORENSIX — A Hybrid C and 8086 Assembly-Based Digital Forensics and File Recovery Engine**

A genuine 16-bit real-mode MS-DOS digital forensics and file recovery engine built with **Turbo C++ 3.00** (`TCC.EXE` `-ms -w` / **Turbo Link 5.0**) and **Microsoft MASM 6.11** (`ML.EXE` `/c /Cx /Zm`, pure `.8086`, 16-bit OMF), targeting the `SMALL` memory model (`-ms` / `.MODEL SMALL`) and `cdecl` calling convention inside **DOSBox Staging 0.83.0**.

In addition to the standalone 16-bit MS-DOS engine (`BUILD\FORENSIX.EXE`), the repository includes a zero-dependency Python 3 **Desktop Forensic Workbench GUI** (`GUI\`, `LAUNCH_GUI.BAT`) that orchestrates the real 16-bit DOS binaries inside DOSBox Staging, a read-only **Physical USB Acquisition** utility (`TOOLS\ACQUIRE_USB.PS1`), a deterministic test-fixture generator (`TOOLS\GEN_DATA.PY`), a BIOS-tick C-vs-MASM benchmark suite (`SRC\BENCH.C`), and complete project documentation (`DOCS\`).

---

## Key Capabilities & Modular Architecture

FORENSIX follows a **four-layer modular architecture** separating presentation, forensic analysis, read-only evidence I/O, and pure `.8086` assembly compute kernels:

```text
+-----------------------------------------------------------------------+
| LAYER 1: Presentation & Control (Turbo C 3.0)                         |
|   MAIN.C  |  MENU.C  |  REPORTER.C                                    |
+-----------------------------------------------------------------------+
                                  |
                                  v
+-----------------------------------------------------------------------+
| LAYER 2: Forensic Analysis Engines (Turbo C 3.0)                      |
|   HEXVIEW.C | SIGSCAN.C | CARVING.C | CRCMGR.C | FAT16.C              |
+-----------------------------------------------------------------------+
                  |                                    |
                  v                                    v
+-----------------------------------+  +--------------------------------+
| LAYER 3: Evidence I/O Gateway (C) |  | LAYER 4: 8086 MASM Core        |
|   EVIDENCE.C (read-only "rb",     |  |   SCANNER.ASM (pattern match)  |
|   32-bit offsets, 4 KB chunks)    |  |   CRC16.ASM   (CRC-16/ARC)     |
|                                   |  |   BITOPS.ASM  (bitwise utils)  |
+-----------------------------------+  +--------------------------------+
```

### Core 16-Bit Forensic Modules

| # | Module | Source Files | Responsibilities |
| :-: | :--- | :--- | :--- |
| **1** | **Evidence Manager** | `EVIDENCE.C`, `EVIDENCE.H` | Exclusive read-only (`"rb"`) evidence gateway, 32-bit `DWORD` offsets via `fseek`/`ftell`, 4,096-byte chunked streaming I/O (never loads full images into RAM). |
| **2** | **Hexadecimal Analyzer** | `HEXVIEW.C`, `HEXVIEW.H` | 77-column (80x25-safe) hex/ASCII dumps, cross-4KB sliding-overlap byte search, and interactive DOS pager (`[N]ext`, `[P]rev`, `[G]oto`, `[S]earch`, `[Q]uit`). |
| **3** | **8086 Signature Scanner** | `SCANNER.ASM`, `BITOPS.ASM`, `SIGSCAN.C`, `SCANNER.H` | Pure `.8086` `REPNE SCASB` + `REPE CMPSB` scanner with 16-byte chunk overlap; detects **BMP**, **JPEG**, **PDF**, **PNG**, and **ZIP** magic headers (`Signature Detected`). |
| **4** | **File Carving & Recovery** | `CARVING.C`, `CARVING.H` | Format-specific structural validation and 4 KB streaming extraction of contiguous **BMP**, **JPEG**, and **PDF** payloads into `RECOVER\REC_XXXX.*`; cleanly distinguishes `CARVE_OK`, `CARVE_INVALID_HDR`, `CARVE_TRUNCATED`, `CARVE_UNSUPPORTED`, and `CARVE_IO_ERR`. |
| **5** | **Integrity Verification** | `CRC16.ASM`, `CRCMGR.C`, `INTEGRTY.H` | Pure `.8086` register-resident reflected **CRC-16/ARC** (`poly=0xA001`, `init=0x0000`, `"123456789"` -> `0xBB3D`) for source/recovered file comparison (`MATCH`/`MISMATCH`). |
| **6** | **FAT12/FAT16 Analyzer** | `FAT16.C`, `FAT.H` | Sector 0 Boot Sector (BPB) parser, strict Microsoft cluster-count classification (`< 4,085` = FAT12, `4,085..65,524` = FAT16), on-demand 12-bit/16-bit FAT table reader, and root directory / deleted `0xE5` candidate analysis (`FREE` vs. `ALLOCATED / LIKELY OVERWRITTEN`). |
| **7** | **Forensic Reporter** | `REPORTER.C`, `REPORTER.H` | Pointer-based `ReportBundle` (zero duplicated `DGROUP` buffers) exporting factual plain-text reports strictly under `REPORTS\*.TXT` with DOS timestamps and scope disclaimers. |
| **8** | **80x25 DOS Text Menu** | `MAIN.C`, `MENU.C`, `MENU.H` | 8-option text-mode interface with static `ForensixSession` in `DGROUP`, safe `fgets()` line-buffered input, unloaded-evidence guards, and automatic session reset on evidence switch. |

### Desktop Forensic Workbench GUI & USB Acquisition
- **Desktop Workbench (`GUI\`, `LAUNCH_GUI.BAT`):** Zero-dependency Python 3 stdlib server (`GUI\SERVER.PY` on `127.0.0.1:8765`) + dark-themed desktop UI opened in standalone Edge/Chrome `--app` mode. Every action executes the real compiled 16-bit `BUILD\FORENSIX.EXE` or `BUILD\BENCH.EXE` inside DOSBox Staging via `GUI\DOS_BRIDGE.PY`, providing inline BMP/JPEG/PDF previews, host SHA-256 preservation verification, C-vs-MASM benchmark charts, and a live 16-bit DOSBox console drawer.
- **Physical USB Acquisition (`TOOLS\ACQUIRE_USB.PS1`):** Read-only raw volume imaging (`\\.\<Drive>:`) for removable FAT16 USB drives (enforcing `Removable` drive type and a 128 MB safety cap), verified with physical 16 MB FAT16 USB recovery into `TESTDATA\USB01.IMG`.

---

## Verified 16-Bit Toolchain & Memory Footprint

### Toolchain
- **Emulator:** DOSBox Staging 0.83.0 (`dosbox.exe --noprimaryconf --conf`)
- **C Compiler & Linker:** Borland Turbo C++ 3.00 (`TCC.EXE` `-ms -w`, `TLINK.EXE` / Turbo Link 5.0)
- **Assembler:** Microsoft MASM 6.11 (`ML.EXE` `/c /Cx /Zm`, pure `.8086`, 16-bit OMF)
- **Host Utilities:** Python 3 (stdlib only, for `TOOLS\GEN_DATA.PY` and `GUI\SERVER.PY`) and Windows PowerShell (for optional `TOOLS\ACQUIRE_USB.PS1`)

### Verified Linker Footprint (`BUILD\FORENSIX.MAP`)
Linked cleanly via `@BUILD\LINK.RSP` (avoiding the real-mode MS-DOS 127-character command-line limit) with **0 warnings, 0 errors**:

- **Executable:** `BUILD\FORENSIX.EXE` (`37,594` bytes)
- **`_TEXT` (`CODE`):** `05E19H` = `24,089` bytes (**36.8%** of 64 KB code segment)
- **`DGROUP` (`DATA` + `BSS` + `STACK`):** `09060H` = `36,960` bytes (**56.4%** of 64 KB data segment; >28 KB headroom)

---

## Quick Start: Build, Run, Test & Benchmark

### 1. DOSBox Staging Mount Setup
Mount Turbo C++ 3.00 (`C:`), this repository (`D:`), and MASM 6.11 (`E:`):

```bat
mount c "C:\Users\Febin Baiju\AppData\Local\TurboCPP"
mount d "C:\project\FORENSIX"
mount e "C:\MASM"
set PATH=C:\TURBOC3\BIN;E:\;%PATH%
d:
```

### 2. Generate Deterministic Test Fixtures (Host Windows, Optional)
```powershell
python TOOLS\GEN_DATA.PY
```
Generates all 10 deterministic binary and FAT12/FAT16 fixtures in `TESTDATA\`, including the unified 128 KB FAT12 master demo image `TESTDATA\DEMO.IMG`.

### 3. Clean Scratch Build Inside DOSBox (`D:\`)
```bat
BUILD.BAT clean
BUILD.BAT
```
Assembles all 3 MASM 6.11 kernels (`SCANNER.ASM`, `CRC16.ASM`, `BITOPS.ASM`), compiles all 9 Turbo C++ 3.00 modules (`-ms -w`), and links `BUILD\FORENSIX.EXE` + `BUILD\FORENSIX.MAP` via `@BUILD\LINK.RSP`.

*(Optional)* Run the Phase 4 Milestone 1 C-to-MASM integration proof:
```bat
BUILD.BAT m1
```

### 4. Run via Desktop Forensic Workbench GUI (Recommended on Windows)
Double-click `LAUNCH_GUI.BAT` or run from PowerShell/CMD:
```bat
LAUNCH_GUI.BAT
```
Starts `GUI\SERVER.PY` on `http://127.0.0.1:8765` and launches Edge/Chrome in standalone desktop `--app` mode.

### 5. Run 16-Bit DOS Engine Directly Inside DOSBox (`D:\`)
```bat
BUILD\FORENSIX.EXE
```
Load `TESTDATA\DEMO.IMG` via **Option 1** to exercise all 8 menu options end-to-end (Hex Dump, MASM Signature Scan, Contiguous Carving to `RECOVER\`, CRC-16/ARC Integrity Check, FAT12/16 BPB & `0xE5` Deleted-Entry Analysis, and Report Export to `REPORTS\*.TXT`).

### 6. Acquire a Physical Removable USB Image (Optional, Windows Admin/Read-Only)
Acquire directly from the Workbench GUI (`/api/usb/acquire`) or via PowerShell:
```powershell
powershell -ExecutionPolicy Bypass -File TOOLS\ACQUIRE_USB.PS1 -DriveLetter E -OutputPath TESTDATA\USB01.IMG -LogPath BUILD\usb_acq.log
```

### 7. Build & Run C vs. 8086 MASM Benchmark Inside DOSBox (`D:\`)
```bat
tcc -c -ms -w -IINCLUDE -nBUILD SRC\BENCH.C
tcc -ms -eBUILD\BENCH.EXE BUILD\BENCH.OBJ BUILD\SIGSCAN.OBJ BUILD\CRCMGR.OBJ BUILD\EVIDENCE.OBJ BUILD\SCANNER.OBJ BUILD\CRC16.OBJ
BUILD\BENCH.EXE
```

---

## Verification & Benchmark Summary

### System & Evidence Preservation Verification
- **System & Negative Test Suite:** **20 / 20 PASS** on `BUILD\FORENSIX.EXE` in DOSBox Staging 0.83.0 (see [DOCS/testing.md](DOCS/testing.md)).
- **Evidence Preservation Proof:** All 10 `TESTDATA\` fixtures verified via host Python SHA-256 to remain **100% byte-for-byte unchanged** before and after full forensic runs.
- **Carving & Physical USB Validation:** `DEMO.IMG` carved BMP/JPEG/PDF payloads verified 100% byte-for-byte identical; real deleted PDFs (`RESUME.PDF`, `?ETTIN~1.PDF`) recovered byte-for-byte from physical 16 MB FAT16 USB media (`FXUSB16`).

### C vs. 8086 MASM Performance (`BUILD\BENCH.EXE`, DOSBox Staging 0.83.0)
Measured using the DOS BIOS tick timer (`biostime`, `18.2065` ticks/sec) over 4,096-byte buffers with **100% C/MASM output parity**:

| Benchmark | Iterations | Total Bytes | C Ticks (s) | MASM Ticks (s) | MASM Speedup |
| :--- | ---: | ---: | ---: | ---: | ---: |
| **A1: Signature Scan (No-Match)** | 1,500 | 6,144,000 | 263 (14.445 s) | 27 (1.483 s) | **9.74x** |
| **A2: Signature Scan (8 Hits / 4 KB)** | 1,000 | 4,096,000 | 180 (9.887 s) | 29 (1.593 s) | **6.21x** |
| **B: CRC-16/ARC (`0xA001`)** | 100 | 409,600 | 208 (11.424 s) | 100 (5.493 s) | **2.08x** |

---

## Honest Technical & Forensic Boundaries

- **16-Bit Real-Mode Constraints:** `SMALL` model (64 KB `CS` / 64 KB `DGROUP`), pure `.8086` instructions, DOS 8.3 filenames inside DOSBox, and 32-bit signed `fseek` limits.
- **Contiguous Carving Only:** Carves contiguous BMP, JPEG, and PDF streams; does not reassemble fragmented files across non-contiguous cluster chains (PNG/ZIP are detected only and marked `CARVE_UNSUPPORTED`).
- **Non-Cryptographic Integrity:** CRC-16/ARC detects accidental corruption/modification only—it is **not** a cryptographic hash (SHA-256/SHA-512) and is not a legal chain-of-custody substitute.
- **FAT12 / FAT16 Scope:** Parses FAT12 and FAT16 boot sectors, FAT tables, and root directories (`0xE5` candidates); does not parse FAT32, exFAT, NTFS, EXT, or APFS.
- **Educational Prototype:** Built for systems programming and digital forensics education; not certified for courtroom admissibility. See [DOCS/limitations.md](DOCS/limitations.md) for full details.

---

## Directory Structure (DOS 8.3 Compliant)

```text
FORENSIX/
  SRC/          MAIN.C, MENU.C, EVIDENCE.C, HEXVIEW.C, SIGSCAN.C, CARVING.C,
                CRCMGR.C, FAT16.C, REPORTER.C, BENCH.C, TEST_*.C (unit tests)
  ASM/          SCANNER.ASM, CRC16.ASM, BITOPS.ASM (pure .8086 MASM 6.11)
  INCLUDE/      FORENSIC.H, ASMAPI.H, EVIDENCE.H, HEXVIEW.H, SCANNER.H,
                CARVING.H, INTEGRTY.H, FAT.H, REPORTER.H, MENU.H
  TESTDATA/     DEMO.IMG, CRVTEST.BIN, SIGTEST.BIN, FAT12.IMG, FAT16.IMG,
                BADFS.IMG, EVTEST.BIN, EVMOD.BIN, RAND.BIN, EMPTY.BIN
  RECOVER/      Isolated output directory for structurally validated carved files
  REPORTS/      Plain-text forensic reports exported by REPORTER.C (REPORTS\*.TXT)
  BUILD/        LINK.RSP, compiled .OBJ, FORENSIX.MAP, FORENSIX.EXE, BENCH.EXE
  M1TEST/       Phase 4 Hard Gate C-to-MASM integration proof (TEST.C, ADD86.ASM)
  TOOLS/        GEN_DATA.PY (fixture generator), ACQUIRE_USB.PS1 (read-only USB imager)
  GUI/          Zero-dependency Desktop Forensic Workbench (SERVER.PY, DOS_BRIDGE.PY,
                STATIC\INDEX.HTML, STYLE.CSS, APP.JS)
  DOCS/         Architecture, testing, limitations, user manual, demo guide & project report
  projects/     Presentation deck workspace & exported slide assets
  BUILD.BAT     16-bit DOS scratch build script (clean / default / m1)
  LAUNCH_GUI.BAT  One-click Windows launcher for the Desktop Forensic Workbench
```

---

## Project Documentation

- [plan.md](plan.md) — Authoritative Master Development Plan
- [status.md](status.md) — Phase & milestone verification log (Phases 1–8)
- [CHANGELOG.md](CHANGELOG.md) — Chronological verified release history
- [TODO.md](TODO.md) — v1.0 completion record & post-v1.0 roadmap
- [DOCS/architecture.md](DOCS/architecture.md) — Layered architecture, `FORENSIX.MAP` footprint & C–MASM `cdecl` ABI
- [DOCS/testing.md](DOCS/testing.md) — 20-case verification matrix, preservation proof & C-vs-MASM benchmarks
- [DOCS/limitations.md](DOCS/limitations.md) — Honest technical and forensic scope boundaries
- [DOCS/user-manual.md](DOCS/user-manual.md) — Step-by-step 16-bit DOS menu operation guide
- [DOCS/DEMO_GUIDE.md](DOCS/DEMO_GUIDE.md) — 12-step live faculty viva demonstration script
- [DOCS/FORENSIX_PROJECT_REPORT.md](DOCS/FORENSIX_PROJECT_REPORT.md) & [DOCS/FORENSIX_PROJECT_REPORT.docx](DOCS/FORENSIX_PROJECT_REPORT.docx) — Combined Hardware & C Programming project report
- [DOCS/module_documentation.md](DOCS/module_documentation.md) & [DOCS/algorithms_and_technical_specifications.md](DOCS/algorithms_and_technical_specifications.md) — Detailed module & algorithm specs

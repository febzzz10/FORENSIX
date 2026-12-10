# FORENSIX v1.0

**FORENSIX – A Hybrid C and 8086 Assembly-Based Digital Forensics and File Recovery Engine**

A genuine 16-bit real-mode MS-DOS digital forensics and file recovery engine built with **Turbo C++ 3.00** (`TCC.EXE` `-ms -w` / **Turbo Link 5.0**) and **Microsoft MASM 6.11** (`ML.EXE` `/c /Cx /Zm`, pure `.8086`, 16-bit OMF), targeting the `SMALL` memory model (`-ms` / `.MODEL SMALL`) and `cdecl` calling convention inside **DOSBox Staging 0.83.0**.

---

## Verified Toolchain & DOSBox Staging 0.83.0 Setup

- **Emulator:** DOSBox Staging 0.83.0 (`C:\Users\Febin Baiju\AppData\Local\Programs\TurboCPP\runtime\dosbox\dosbox-staging-v0.83.0\dosbox.exe`)
- **C Compiler & Linker:** Turbo C++ 3.00 (`C:\Users\Febin Baiju\AppData\Local\TurboCPP\TURBOC3\BIN\TCC.EXE`, `TLINK.EXE`)
- **Assembler:** Microsoft MASM 6.11 (`C:\MASM\ML.EXE`, 16-bit OMF, `/c /Cx /Zm`)
- **External Fixture Utility:** Python 3.14.0 (`C:\Python314\python.exe`) for `TOOLS\GEN_DATA.PY` only (never called by `FORENSIX.EXE`)

### DOSBox Mount Commands
```bat
mount c "C:\Users\Febin Baiju\AppData\Local\TurboCPP"
mount d "C:\project\FORENSIX"
mount e "C:\MASM"
set PATH=C:\TURBOC3\BIN;E:\;%PATH%
d:
```

---

## Build, Run, Test & Benchmark

### 1. Generate Deterministic Test Fixtures (Host Windows, Optional)
```powershell
python TOOLS\GEN_DATA.PY
```
Generates all 10 deterministic fixtures in `TESTDATA\`, including the unified 128 KB FAT12 master demo image `TESTDATA\DEMO.IMG`.

### 2. Clean Scratch Build Inside DOSBox (`D:\`)
```bat
BUILD.BAT clean
BUILD.BAT
```
Assembles all 3 MASM 6.11 kernels (`ASM\SCANNER.ASM`, `ASM\CRC16.ASM`, `ASM\BITOPS.ASM`), compiles all 9 Turbo C++ 3.00 modules (`-ms -w`, 0 warnings, 0 errors), and links `BUILD\FORENSIX.EXE` (`37,748` bytes) + `BUILD\FORENSIX.MAP` via `@BUILD\LINK.RSP` (avoiding the MS-DOS 127-character command-line limit).

- **Verified Footprint (`BUILD\FORENSIX.MAP`):** `_TEXT` = `24,207` B (36.9% of 64 KB), `DGROUP` = `37,746` B (57.6% of 64 KB).

### 3. Run FORENSIX (Desktop Forensic Workbench GUI — `v1.1-gui`)
Double-click `LAUNCH_GUI.BAT` (or run from PowerShell/CMD):
```bat
LAUNCH_GUI.BAT
```
Starts the zero-dependency Python 3 stdlib server (`GUI\SERVER.PY`) on `http://127.0.0.1:8765` and launches Edge/Chrome in standalone desktop `--app` mode. Every forensic action executes the real compiled 16-bit `BUILD\FORENSIX.EXE` / `BUILD\BENCH.EXE` inside **DOSBox Staging 0.83.0**, with live DOSBox console output and host SHA-256 preservation verification.

### 4. Run FORENSIX Directly Inside DOSBox (`D:\`)
```bat
BUILD\FORENSIX.EXE
```
Try loading `TESTDATA\DEMO.IMG` via Option 1 to exercise all 8 menu options end-to-end.

### 5. Run C vs. 8086 MASM Benchmark Inside DOSBox (`D:\`)
```bat
tcc -c -ms -w -IINCLUDE -nBUILD SRC\BENCH.C
tcc -ms -eBUILD\BENCH.EXE BUILD\BENCH.OBJ BUILD\SIGSCAN.OBJ BUILD\CRCMGR.OBJ BUILD\EVIDENCE.OBJ BUILD\SCANNER.OBJ BUILD\CRC16.OBJ
BUILD\BENCH.EXE
```
*(Verified DOSBox Staging 0.83.0 results: `9.74x` scan no-match, `6.21x` scan multi-hit, `2.08x` CRC-16/ARC with 100% C/MASM parity.)*

---

## Directory Structure (DOS 8.3 Compliant)

- `SRC\` — Turbo C 3.0 (ANSI C89) modules (`MAIN.C`, `MENU.C`, `EVIDENCE.C`, `HEXVIEW.C`, `SIGSCAN.C`, `CARVING.C`, `CRCMGR.C`, `FAT16.C`, `REPORTER.C`), benchmark (`BENCH.C`), and unit tests (`TEST_*.C`)
- `ASM\` — Pure `.8086` MASM 6.11 kernels (`SCANNER.ASM`, `CRC16.ASM`, `BITOPS.ASM`)
- `INCLUDE\` — Shared C/MASM headers (`FORENSIC.H`, `ASMAPI.H`, `EVIDENCE.H`, `HEXVIEW.H`, `SCANNER.H`, `CARVING.H`, `INTEGRTY.H`, `FAT.H`, `REPORTER.H`, `MENU.H`)
- `TESTDATA\` — 10 deterministic binary and FAT12/FAT16 test images (`DEMO.IMG`, `CRVTEST.BIN`, `SIGTEST.BIN`, `FAT12.IMG`, `FAT16.IMG`, `BADFS.IMG`, `EVTEST.BIN`, `EVMOD.BIN`, `RAND.BIN`, `EMPTY.BIN`)
- `RECOVER\` — Isolated output directory for structurally validated carved files
- `REPORTS\` — Plain-text forensic reports generated from verified runs
- `BUILD\` — Response file (`LINK.RSP`), `.OBJ`, `FORENSIX.MAP`, and `FORENSIX.EXE`
- `M1TEST\` — Phase 4 Hard Gate C-to-MASM proof (`TEST.C`, `ADD86.ASM`)
- `TOOLS\` — External Python 3 test-fixture generator (`GEN_DATA.PY`)
- `GUI\` — Zero-dependency Forensic Workbench desktop GUI (`SERVER.PY`, `DOS_BRIDGE.PY`, `STATIC\INDEX.HTML`, `STYLE.CSS`, `APP.JS`) + root `LAUNCH_GUI.BAT`
- `DOCS\` — Full engineering, testing, limitations, user manual, and live demonstration docs

---

## Project Documentation

- [plan.md](file:///C:/project/FORENSIX/plan.md) — Authoritative Master Development Plan
- [status.md](file:///C:/project/FORENSIX/status.md) — Live phase & milestone verification log (Phases 1–8)
- [TODO.md](file:///C:/project/FORENSIX/TODO.md) — v1.0 completion record & optional post-v1.0 ideas
- [CHANGELOG.md](file:///C:/project/FORENSIX/CHANGELOG.md) — Chronological verified release history
- [DOCS/architecture.md](file:///C:/project/FORENSIX/DOCS/architecture.md) — Layered architecture, `FORENSIX.MAP` footprint & C–MASM ABI
- [DOCS/testing.md](file:///C:/project/FORENSIX/DOCS/testing.md) — 20-case verification matrix, preservation proof & C-vs-MASM benchmarks
- [DOCS/limitations.md](file:///C:/project/FORENSIX/DOCS/limitations.md) — Honest technical and forensic scope boundaries
- [DOCS/user-manual.md](file:///C:/project/FORENSIX/DOCS/user-manual.md) — Step-by-step DOS menu operation guide
- [DOCS/DEMO_GUIDE.md](file:///C:/project/FORENSIX/DOCS/DEMO_GUIDE.md) — 12-step live faculty viva demonstration script (6-member mapped)

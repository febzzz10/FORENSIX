# FORENSIX

**FORENSIX – A Hybrid C and 8086 Assembly-Based Digital Forensics and File Recovery Engine**

A 16-bit real-mode MS-DOS digital forensics and file recovery engine built with **Turbo C 3.0** (`TCC.EXE` / `TLINK.EXE`) and **Microsoft MASM 6.11 (16-bit OMF, `/c /Cx /Zm`)**, targeting the `SMALL` memory model (`-ms` / `.MODEL SMALL`) and `cdecl` calling convention.

---

## Verified Toolchain & DOSBox Staging 0.83.0 Setup

- **Emulator:** DOSBox Staging 0.83.0 (`C:\Users\Febin Baiju\AppData\Local\Programs\TurboCPP\runtime\dosbox\dosbox-staging-v0.83.0\dosbox.exe`)
- **C Compiler & Linker:** Turbo C++ 3.0 (`C:\Users\Febin Baiju\AppData\Local\TurboCPP\TURBOC3\BIN\TCC.EXE`, `TLINK.EXE`)
- **Assembler:** Microsoft MASM 6.11 (`C:\MASM\ML.EXE`, 16-bit OMF, `/c /Cx /Zm`)
- **Host Helper (Optional):** Python 3.14.0 (`C:\Python314\python.exe`) for external test-image generation only

### DOSBox Mount Commands
```ini
mount c "C:\Users\Febin Baiju\AppData\Local\TurboCPP"
mount d "C:\project\FORENSIX"
mount e "C:\MASM"
set PATH=C:\TURBOC3\BIN;E:\;%PATH%
d:
```

---

## Build Commands (16-Bit OMF, `SMALL` Model)

- **Assemble (MASM 6.11):** `ml /c /Cx /Zm /FoBUILD\<file>.OBJ ASM\<file>.ASM`
- **Compile (Turbo C 3.0):** `tcc -c -ms -w -IINCLUDE -nBUILD SRC\<file>.C`
- **Link (Turbo C 3.0 / TLINK via Response File):** `tcc @BUILD\LINK.RSP` (avoids MS-DOS 127-char command-line limit; emits `BUILD\FORENSIX.EXE` and `BUILD\FORENSIX.MAP`)
- **Automated Build & Run:** From `D:\` inside DOSBox, run `BUILD.BAT` (or `BUILD.BAT clean` / `BUILD.BAT m1`), then execute `BUILD\FORENSIX.EXE`.

---

## Directory Structure (DOS 8.3 Compliant)

- `SRC\` — Turbo C 3.0 (ANSI C89) source files
- `ASM\` — 8086 MASM 6.11 assembly kernels (`SCANNER.ASM`, `CRC16.ASM`, `BITOPS.ASM`)
- `INCLUDE\` — Shared C/MASM header contracts (`FORENSIC.H`, `ASMAPI.H`, module headers)
- `TESTDATA\` — Deterministic binary and FAT12/FAT16 test images
- `RECOVER\` — Isolated output directory for structurally validated carved files
- `REPORTS\` — Plain-text forensic reports generated from verified runs
- `BUILD\` — Compiled `.OBJ`, `.MAP`, and `FORENSIX.EXE` artifacts
- `M1TEST\` — Phase 4 Hard Gate C-to-MASM integration proof (`TEST.C`, `ADD86.ASM`)
- `DOCS\` — Architecture, testing, limitations, and user documentation

---

## Project Documentation

- [plan.md](file:///C:/project/FORENSIX/plan.md) — Authoritative Master Development Plan
- [status.md](file:///C:/project/FORENSIX/status.md) — Live phase and milestone verification log
- [TODO.md](file:///C:/project/FORENSIX/TODO.md) — Open tasks, blockers, and next actions
- [CHANGELOG.md](file:///C:/project/FORENSIX/CHANGELOG.md) — Chronological log of verified changes
- [DOCS/architecture.md](file:///C:/project/FORENSIX/DOCS/architecture.md) — Layered architecture, memory map, and C–MASM ABI
- [DOCS/testing.md](file:///C:/project/FORENSIX/DOCS/testing.md) — Test matrix, vectors, and observed results
- [DOCS/limitations.md](file:///C:/project/FORENSIX/DOCS/limitations.md) — Honest technical and forensic scope boundaries
- [DOCS/user-manual.md](file:///C:/project/FORENSIX/DOCS/user-manual.md) — DOS menu operation guide

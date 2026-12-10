# System Architecture

## 1. Architectural Overview

FORENSIX is designed as a **four-layer modular architecture** running in 16-bit real-mode MS-DOS (`SMALL` memory model). High-level control flow, file I/O, and filesystem parsing are isolated in **Turbo C++ 3.00 (ANSI C89, `-ms -w`)**, while tight byte-level compute loops are isolated in **Microsoft MASM 6.11 (16-bit OMF, `/c /Cx /Zm`, `.8086`)**.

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

## 2. Memory Model, 16-Bit Constraints & Verified Segment Footprint

* **Memory Model:** `SMALL` (`-ms` in Turbo C++ 3.00, `.MODEL SMALL` in Microsoft MASM 6.11).
  * Code resides in a single 64 KB segment (`CS`).
  * Data and stack share a single 64 KB segment (`DS = SS = DGROUP`).
  * All pointers passed between C and MASM are **16-bit near pointers**.
* **Static Buffer Discipline:** Large evidence files are never loaded into RAM. Chunk buffers (`4,096` bytes), sector buffers (`512` bytes), and the master `ForensixSession` state are placed statically in `DGROUP` (never on the 4 KB 16-bit DOS stack).
* **32-Bit File Offsets:** Because `int` and `unsigned int` are 16-bit (max 65,535), all evidence sizes and file offsets strictly use `DWORD` (`unsigned long`) via `fseek()` and `ftell()`.
* **MS-DOS 127-Character Command-Line Limit (`@BUILD\LINK.RSP`):** Real-mode MS-DOS truncates command lines exceeding 127 characters, which broke naive single-line linking of 12 `.OBJ` files. FORENSIX links cleanly via a Turbo C response file (`tcc @BUILD\LINK.RSP`) invoking **Turbo Link 5.0** with `-ms -M`.
* **Verified Linker Footprint (`BUILD\FORENSIX.MAP`, `BUILD\FORENSIX.EXE` = 37,748 bytes):**

| Segment | Class | Hex Length | Bytes | % of 64 KB Limit |
| :--- | :--- | ---: | ---: | ---: |
| `_TEXT` | `CODE` | `05E8FH` | 24,207 | 36.9% |
| `_DATA` | `DATA` | `032D6H` | 12,998 | — |
| `_BSS` | `BSS` | `0601CH` | 24,604 | — |
| `_STACK` | `STACK` | `00080H` | 128 | — |
| **Total `DGROUP`** | `DATA+BSS+STACK` | **`09372H`** | **37,746** | **57.6%** (> 27 KB headroom) |

## 3. C-to-MASM Integration Contract (`cdecl`)

| Aspect | Specification |
| :--- | :--- |
| **Instruction Set** | Pure `.8086` only (enforced by `.8086` directive in every `.ASM` file; zero 186/286/386 opcodes). |
| **Symbol Naming** | Turbo C prepends `_` to C identifiers. MASM declares `PUBLIC _func_name` and assembles with `ml /c /Cx /Zm` (`/Cx` preserves case in public/extern symbols; `/Zm` enables MASM 5.10 compatibility). |
| **Argument Order** | Pushed right-to-left on the stack. |
| **Stack Frame (`NEAR`)** | `[BP+0]` = saved `BP`, `[BP+2]` = 16-bit return `IP`, `[BP+4]` = Arg 1, `[BP+6]` = Arg 2, `[BP+8]` = Arg 3, `[BP+10]` = Arg 4. |
| **Stack Cleanup** | Caller-cleanup (`cdecl`). MASM returns with plain `RET`. |
| **Return Values** | 16-bit values (`int`, `WORD`) in `AX`; 32-bit values (`DWORD`) in `DX:AX`. |
| **Register Preservation** | MASM **must** preserve `BP`, `SI`, `DI`, `DS`, `ES`, `SS`, `SP`, and Direction Flag (`CLD`). Scratch registers: `AX`, `BX`, `CX`, `DX`. |

## 4. Directory Structure (DOS 8.3 Compliant)

```text
FORENSIX/
  SRC/          MAIN.C, MENU.C, EVIDENCE.C, HEXVIEW.C, SIGSCAN.C,
                CARVING.C, CRCMGR.C, FAT16.C, REPORTER.C, BENCH.C, TEST_*.C
  ASM/          SCANNER.ASM, CRC16.ASM, BITOPS.ASM
  INCLUDE/      FORENSIC.H, ASMAPI.H, EVIDENCE.H, HEXVIEW.H, SCANNER.H,
                CARVING.H, INTEGRTY.H, FAT.H, REPORTER.H, MENU.H
  TESTDATA/     DEMO.IMG, EVTEST.BIN, EVMOD.BIN, EMPTY.BIN, RAND.BIN,
                SIGTEST.BIN, CRVTEST.BIN, FAT12.IMG, FAT16.IMG, BADFS.IMG
  RECOVER/      Isolated output directory for structurally validated carved files
  REPORTS/      Generated plain-text forensic reports (REPORTS\*.TXT)
  BUILD/        LINK.RSP, compiled .OBJ, FORENSIX.MAP, and FORENSIX.EXE
  M1TEST/       Phase 4 Hard Gate C-to-MASM integration proof (TEST.C, ADD86.ASM)
  TOOLS/        GEN_DATA.PY (external Python 3 test-fixture generator)
  DOCS/         Project, architecture, testing, limitations, manual & demo docs
  BUILD.BAT     16-bit DOS build script (MASM 6.11 + Turbo C 3.0 + @BUILD\LINK.RSP)
```

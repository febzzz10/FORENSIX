# System Architecture

## 1. Architectural Overview

FORENSIX is designed as a **four-layer modular architecture** running in 16-bit real-mode DOS (`SMALL` memory model). High-level control flow, file I/O, and filesystem parsing are isolated in **Turbo C 3.0**, while tight byte-level compute loops are isolated in **Microsoft MASM 6.11 (16-bit OMF, `/c /Cx /Zm`)**.

```text
+-----------------------------------------------------------------------+
| LAYER 1: Presentation & Control (Turbo C 3.0)                         |
|   main.c  |  menu.c  |  reporter.c                                    |
+-----------------------------------------------------------------------+
                                  |
                                  v
+-----------------------------------------------------------------------+
| LAYER 2: Forensic Analysis Engines (Turbo C 3.0)                      |
|   hexview.c | sigscan.c | carving.c | crcmgr.c | fat16.c              |
+-----------------------------------------------------------------------+
                  |                                    |
                  v                                    v
+-----------------------------------+  +--------------------------------+
| LAYER 3: Evidence I/O Gateway (C) |  | LAYER 4: 8086 MASM Core        |
|   evidence.c (read-only "rb",     |  |   scanner.asm (pattern match)  |
|   32-bit offsets, 4 KB chunks)    |  |   crc16.asm   (CRC-16/ARC)     |
|                                   |  |   bitops.asm  (bitwise utils)  |
+-----------------------------------+  +--------------------------------+
```

## 2. Memory Model & 16-Bit Constraints

* **Memory Model:** `SMALL` (`-ms` in Turbo C 3.0, `.MODEL SMALL` in Microsoft MASM 6.11).
  * Code resides in a single 64 KB segment (`CS`).
  * Data and stack share a single 64 KB segment (`DS = SS = DGROUP`).
  * All pointers passed between C and MASM are **16-bit near pointers**.
* **Data Segment Budget:** To prevent `DGROUP` overflow, large evidence files are never loaded into memory. Modules share or dynamically allocate a single **4,096-byte** I/O buffer.
* **32-Bit File Offsets:** Because `int` and `unsigned int` are 16-bit (max 65,535), all evidence sizes and file offsets strictly use `unsigned long` (32-bit) via `fseek()` and `ftell()`.
* **DOS 8.3 Filenames:** All source files, headers, directories, and output files strictly adhere to the 8.3 filename limit (e.g., `hexview.c`, `sigscan.c`, `crcmgr.c`, `fat16.c`, `recover/`).

## 3. C-to-MASM Integration Contract (`cdecl`)

| Aspect | Specification |
| :--- | :--- |
| **Symbol Naming** | Turbo C prepends `_` to C identifiers. MASM must declare `PUBLIC _func_name` and assemble with `ml /c /Cx /Zm` (`/Cx` preserves lowercase public/extern names). |
| **Argument Order** | Pushed right-to-left on the stack. |
| **Stack Frame (`NEAR`)** | `[BP+0]` = saved `BP`, `[BP+2]` = 16-bit return `IP`, `[BP+4]` = Arg 1, `[BP+6]` = Arg 2, `[BP+8]` = Arg 3, `[BP+10]` = Arg 4. |
| **Stack Cleanup** | Caller-cleanup (`cdecl`). MASM returns with plain `RET`. |
| **Return Values** | 16-bit values (`int`, `unsigned int`) in `AX`; 32-bit values (`unsigned long`) in `DX:AX`. |
| **Register Preservation** | MASM **must** preserve `BP`, `SI`, `DI`, `DS`, `ES`, `SS`, `SP`, and Direction Flag (`CLD`). Scratch registers: `AX`, `BX`, `CX`, `DX`. |

## 4. Directory Structure

```text
FORENSIX/
  SRC/          main.c, menu.c, evidence.c, hexview.c, sigscan.c,
                carving.c, crcmgr.c, fat16.c, reporter.c
  ASM/          scanner.asm, crc16.asm, bitops.asm
  INCLUDE/      forensic.h, asmapi.h, evidence.h, scanner.h,
                carving.h, INTEGRTY.H, fat.h
  TESTDATA/     sample.img, sample.bmp, sample.jpg, sample.pdf,
                corrupt.img, modified.img
  RECOVER/      Isolated output directory for validated carved files
  REPORTS/      Generated plain-text forensic reports
  BUILD/        Intermediate .OBJ files and final FORENSIX.EXE
  DOCS/         Project documentation
  BUILD.BAT     16-bit DOS build script (MASM + TCC/TLINK)
```
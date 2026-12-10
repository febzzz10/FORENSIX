# FORENSIX v1.0 – User Manual

## 1. System Requirements

* **Host OS:** Windows 10/11 (editing, optional Python 3 fixture generation via `TOOLS\GEN_DATA.PY`)
* **Emulator:** DOSBox Staging 0.83.0 (verified) or DOSBox 0.74-3
* **Target Runtime:** 16-bit Real-Mode MS-DOS (`BUILD\FORENSIX.EXE`, `SMALL` memory model)
* **Toolchain (for rebuilding):** Turbo C++ 3.00 (`TCC.EXE`, `TLINK.EXE`) + Microsoft MASM 6.11 (`ML.EXE`)

## 2. Launching FORENSIX in DOSBox Staging 0.83.0

1. Mount Turbo C++ 3.00 (`C:`), the FORENSIX workspace (`D:`), and MASM 6.11 (`E:`):
   ```bat
   mount c "C:\Users\Febin Baiju\AppData\Local\TurboCPP"
   mount d "C:\project\FORENSIX"
   mount e "C:\MASM"
   set PATH=C:\TURBOC3\BIN;E:\;%PATH%
   d:
   ```
2. *(Optional)* Rebuild from scratch:
   ```bat
   BUILD.BAT clean
   BUILD.BAT
   ```
3. Launch FORENSIX from the project root (`D:\`) so relative paths (`TESTDATA\`, `RECOVER\`, `REPORTS\`) resolve cleanly:
   ```bat
   BUILD\FORENSIX.EXE
   ```

## 3. Main Menu Navigation (80x25 Text Mode)

```text
=============================================================================
 FORENSIX v1.0 - Hybrid C & 8086 MASM Digital Forensics Engine (16-Bit DOS)
=============================================================================
 Evidence : (None loaded)
-----------------------------------------------------------------------------
 1. Evidence Management      (Open / Metadata / Close)
 2. Hexadecimal Analyzer     (Dump / Search / Interactive Pager)
 3. Signature Scanner        (8086 MASM SCANNER.ASM)
 4. File Recovery            (Contiguous BMP / JPEG / PDF -> RECOVER\)
 5. Integrity Verification   (8086 MASM CRC-16/ARC 0xA001)
 6. FAT Filesystem Analysis  (FAT12 / FAT16 BPB & Deleted 0xE5)
 7. Generate Forensic Report (Export to REPORTS\*.TXT)
 8. Exit
-----------------------------------------------------------------------------
Select option (1-8):
```

> **Guard Behavior:** Selecting Options 2–7 before loading an evidence image displays `[ERROR] No evidence file loaded. Use Option 1 to open an image first.` Opening a new evidence file or closing the current one automatically resets all cached scan, carving, CRC-16, and FAT results.

### Option 1: Evidence Management
* **1. Open Evidence Image (Read-Only):** Enter a DOS 8.3 path (e.g., `TESTDATA\DEMO.IMG`). Opens strictly in `"rb"` mode, computes 32-bit size, resets prior session results, and prints metadata.
* **2. Display Current Evidence Metadata:** Shows path, read-only status, exact byte size (decimal & hex), 4 KB chunk count, and current offset.
* **3. Close Current Evidence:** Closes the file handle and clears session state.

### Option 2: Hexadecimal Analyzer
* **1. Dump Hex/ASCII Range:** Enter a start offset (decimal or `0xHEX`, e.g., `0x0E00`) and byte count (`1..4096`, default `64`). Displays aligned 77-column rows (`8-digit offset`, 16 hex bytes, 16 ASCII chars).
* **2. Search Hex Byte Sequence:** Enter hex bytes (e.g., `FF D8 FF`, up to 16 bytes) to locate the first match across 4 KB chunk boundaries.
* **3. Interactive Hex Pager:** Navigate with `[N]ext (+256)`, `[P]rev (-256)`, `[G]oto`, `[S]earch hex`, and `[Q]uit`.

### Option 3: Signature Scanner (8086 MASM `SCANNER.ASM`)
* Scans the loaded image in 4,096-byte chunks with a 16-byte sliding overlap window using `_asm_find_signature` (`REPNE SCASB` + `REPE CMPSB`).
* Detects **BMP** (`42 4D`), **JPEG** (`FF D8 FF`), **PDF** (`%PDF-`), **PNG** (`89 50 4E 47 0D 0A 1A 0A`), and **ZIP** (`50 4B 03 04`).
* All hits are honestly labeled **`Signature Detected`** (unvalidated).

### Option 4: File Recovery (Contiguous Carving to `RECOVER\`)
* Automatically runs Option 3 if no scan has been performed yet.
* Performs format-specific structural validation for **BMP** (54-byte header + DIB), **JPEG** (SOI + marker + chunked MASM EOI `FF D9`), and **PDF** (`%PDF-1./2.` + chunked MASM `%%EOF`).
* Streams validated contiguous payloads in 4 KB chunks to `RECOVER\REC_0001.BMP`, `RECOVER\REC_0002.JPG`, etc. Rejects invalid headers (`CARVE_INVALID_HDR`), missing footers (`CARVE_TRUNCATED`), and unsupported formats (`CARVE_UNSUPPORTED` for PNG/ZIP) without emitting partial files.

### Option 5: Integrity Verification (8086 MASM `CRC16.ASM`)
* **1. Compute Source Evidence CRC-16/ARC:** Computes reflected CRC-16/ARC (`0xA001`, init `0x0000`) via `_asm_crc16_update`.
* **2. Compute CRC-16/ARC of Any File Path:** Computes checksum of any file (e.g., `RECOVER\REC_0001.BMP`).
* **3. Compare Source Evidence vs. Another File:** Reports `MATCH` or `MISMATCH`.
* *Disclaimer:* CRC-16/ARC detects accidental corruption/modification only—it is **not** a cryptographic hash.

### Option 6: FAT12/FAT16 Filesystem Analysis
* Parses Sector 0 Boot Sector & BPB, classifies **FAT12** (`< 4,085` clusters) vs. **FAT16** (`4,085..65,524` clusters) strictly by cluster count (never trusting the ASCII volume label), reads 12-bit/16-bit FAT entries on demand, skips LFN/volume labels, and lists active files and deleted `0xE5` candidates with starting-cluster availability (`FREE / POTENTIALLY RECOVERABLE (contiguous)` vs. `ALLOCATED / LIKELY OVERWRITTEN`).

### Option 7: Generate Forensic Report
* Prompts for an output path under `REPORTS\` (press Enter for default `REPORTS\REPORT01.TXT`).
* Exports actual recorded session results with DOS system timestamp, explicitly labeling any skipped stage as `"Not executed in this session."` and documenting technical limitations.

### Option 8: Exit
* Safely closes any open evidence handle and exits to MS-DOS with return code `0`.

## 4. Technical & Forensic Limitations
See [DOCS/limitations.md](file:///C:/project/FORENSIX/DOCS/limitations.md) for the complete scope boundaries (static read-only images only, contiguous carving only, non-cryptographic CRC-16/ARC, FAT12/16 only).

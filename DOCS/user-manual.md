# FORENSIX v1.0 – User Manual

## 1. System Requirements

* **Host OS:** Windows (for DOSBox, VS Code, HxD, and optional Python test-image generation)
* **Emulator:** DOSBox 0.74-3 or DOSBox-X
* **Target Runtime:** 16-bit Real-Mode DOS environment
* **Disk Space:** Sufficient free space in the mounted `RECOVER\` and `REPORTS\` directories to hold carved files and text reports.

## 2. Launching FORENSIX in DOSBox

1. Start DOSBox and mount your project workspace as drive `C:`:
   ```bat
   mount c C:\DOSDEV
   c:
   cd \FORENSIX\BUILD
   ```
2. Run the executable:
   ```bat
   FORENSIX.EXE
   ```

## 3. Main Menu Navigation

Upon launch, FORENSIX displays the main text-mode interface:

```text
========================================
FORENSIX v1.0 - DIGITAL FORENSICS ENGINE
========================================
1. Evidence Management
2. Hexadecimal Analyzer
3. Signature Scanner (C / 8086 MASM)
4. File Recovery (Carving)
5. Integrity Verification (CRC-16/ARC)
6. FAT12/FAT16 Filesystem Analysis
7. Generate Forensic Report
8. Exit
----------------------------------------
Select option:
```

### Option 1: Evidence Management
* Enter the DOS 8.3 path to your raw evidence image (e.g., `..\TESTDATA\SAMPLE.IMG`).
* FORENSIX opens the file in **read-only binary mode** and displays its filename and exact size in bytes. You must load an evidence file before using Options 2–7.

### Option 2: Hexadecimal Analyzer
* Displays 16 bytes per line with 32-bit hex offsets, hexadecimal byte values, and printable ASCII characters (non-printable bytes shown as `.`).
* Use the on-screen prompts to page forward/backward, jump to a specific hex offset, or search for a byte sequence.

### Option 3: Signature Scanner
* Scans the loaded evidence in 4,096-byte overlapping chunks using the **8086 MASM** signature scanner (with an option to run the C reference scanner for comparison).
* Lists detected file formats (BMP, JPEG, PDF, PNG, ZIP) and their exact 32-bit starting offsets.

### Option 4: File Recovery (Carving)
* Uses candidate offsets from Option 3 to perform format-specific structural validation for **BMP**, **JPEG**, and **PDF** files.
* Validated contiguous files are extracted to `..\RECOVER\` (e.g., `REC_0001.BMP`). Invalid or truncated candidates are logged as warnings and not falsely reported as recovered.

### Option 5: Integrity Verification
* Computes the **CRC-16/ARC** checksum of the loaded evidence image (and optionally recovered files) using the 8086 MASM kernel.
* Allows comparing against a previously recorded checksum to detect accidental corruption or modification. *(Note: CRC-16 is not a cryptographic hash.)*

### Option 6: FAT12/FAT16 Filesystem Analysis
* Parses Sector 0 (Boot Sector / BPB), determines whether the image is FAT12 or FAT16 using cluster-count rules, inspects root directory entries, and highlights deleted-entry candidates (`0xE5`) along with their starting cluster status.

### Option 7: Generate Forensic Report
* Writes a structured plain-text summary of all completed analysis steps from the current session to `..\REPORTS\` (e.g., `REPORT01.TXT`).

### Option 8: Exit
* Safely closes the open evidence handle and returns to the DOS prompt.

## 4. Known Limitations
* FORENSIX analyzes static raw image files; it does not perform live physical disk acquisition.
* File carving supports contiguous files only and cannot reconstruct fragmented files.
* Deleted FAT directory entries indicate candidates only; overwritten clusters cannot be recovered.
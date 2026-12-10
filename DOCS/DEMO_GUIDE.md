# FORENSIX v1.0 – Live Faculty Demonstration Guide

**Target Image:** `TESTDATA\DEMO.IMG` (131,072 bytes, valid FAT12 volume, 249 data clusters, CRC-16/ARC `0x9836`)  
**Runtime:** `BUILD\FORENSIX.EXE` inside **DOSBox Staging 0.83.0** (16-bit Real-Mode MS-DOS, `SMALL` model)

---

## Pre-Demo Checklist (Host Windows)

> **Optional Desktop GUI Demo (`v1.1-gui`):** Double-click `LAUNCH_GUI.BAT` to open the dark-themed **FORENSIX Forensic Workbench** in standalone desktop app mode (`http://127.0.0.1:8765`). Expand the bottom **Live 16-Bit DOSBox Engine Console** drawer during the viva to show faculty that every click executes the real 16-bit `BUILD\FORENSIX.EXE` / `BUILD\BENCH.EXE` inside DOSBox Staging 0.83.0.

1. *(Optional)* Regenerate deterministic fixtures and record baseline SHA-256 of `TESTDATA\DEMO.IMG`:
   ```powershell
   python TOOLS\GEN_DATA.PY
   Get-FileHash TESTDATA\DEMO.IMG -Algorithm SHA256
   ```
   Expected SHA-256: `CD0EFF49B937F208...`
2. Launch DOSBox Staging 0.83.0 and mount the verified toolchain:
   ```bat
   mount c "C:\Users\Febin Baiju\AppData\Local\TurboCPP"
   mount d "C:\project\FORENSIX"
   mount e "C:\MASM"
   set PATH=C:\TURBOC3\BIN;E:\;%PATH%
   d:
   ```

---

## 12-Step Live Viva Demonstration Script (6-Member Ownership Mapping)

| Step | Action / Menu Input | What to Highlight to Faculty | Presenter |
| :--- | :--- | :--- | :--- |
| **1. Launch** | Run `BUILD\FORENSIX.EXE` from `D:\`. | Show clean 80×25 DOS menu, `Evidence : (None loaded)`, and demonstrate `SMALL`-model footprint from `BUILD\FORENSIX.MAP` (`_TEXT` = 24.2 KB / 36.9%, `DGROUP` = 37.7 KB / 57.6%). | **Member 1** *(Lead & Integration)* |
| **2. Load `DEMO.IMG`** | Press `1` -> `1` -> type `TESTDATA\DEMO.IMG`. | Show strict read-only `"rb"` open, exact 32-bit `DWORD` size (`131072` bytes = `0x00020000`, `32` 4 KB chunks), and automatic session-state reset. | **Member 2** *(Evidence & Hex)* |
| **3. Inspect Metadata** | Press `1` -> `2` (or point to metadata block from Step 2). | Explain how `EVIDENCE.C` is the single read-only gateway for all forensic modules—no other module opens source evidence directly. | **Member 2** *(Evidence & Hex)* |
| **4. Hexadecimal Inspect** | Press `2` -> `1` -> offset `0x0E00` -> count `32`. | Show aligned 77-column hex+ASCII dump displaying the embedded BMP header (`42 4D F6 00 ... |BM...|`) at Cluster 2 (Sector 7 = `3584` = `0x0E00`). | **Member 2** *(Evidence & Hex)* |
| **5. 8086 MASM Scan** | Press `3` (Signature Scanner). | Show `ASM\SCANNER.ASM` (`REPNE SCASB` + `REPE CMPSB`) detecting **4 raw signatures** across 4 KB overlapping chunks: `0x00000628` (BMP), `0x00000E00` (BMP), `0x00001000` (JPEG), `0x00001200` (PDF)—all honestly labeled `Signature Detected`. | **Member 3** *(MASM Scanner)* |
| **6. File Carving & Validation** | Press `4` (File Recovery). | Show `CARVING.C` validating headers and using `asm_find_signature()` for chunked EOI (`FF D9`) / `%%EOF` footer detection, streaming validated files in 4 KB chunks to `RECOVER\`. | **Member 4** *(File Carving)* |
| **7. False-Positive Rejection vs. Real Recovery** | Point to Carving Summary table & open `RECOVER\REC_0001.BMP` on Windows. | **Key Forensic Highlight:** Candidate #1 (`0x00000628`) was the ASCII `"BM"` inside root-directory entry `"CASE01  BMP"`—rejected cleanly as **`CARVE_INVALID_HDR`**! Candidates #2–#4 (`REC_0001.BMP` 246 B, `REC_0002.JPG` 138 B, `REC_0003.PDF` 276 B—the deleted PDF!) are structurally validated and byte-for-byte identical. | **Member 4** *(File Carving)* |
| **8. 8086 MASM CRC-16/ARC** | Press `5` -> `1` (Compute Source Evidence CRC-16/ARC). | Show `ASM\CRC16.ASM` (`SHR AX, 1` + `JNC` + `XOR AX, 0A001h`) computing **`0x9836`** for `TESTDATA\DEMO.IMG`. Emphasize the on-screen non-cryptographic disclaimer (accidental corruption detection only, standard vector `"123456789"` == `0xBB3D`). | **Member 5** *(Integrity Engine)* |
| **9. FAT12 Filesystem Analysis** | Press `6` (FAT Filesystem Analysis). | Show BPB geometry (`512` B/sec, `1` sec/clus, `First Data Sector: 7`, **`249` clusters -> `FAT12`** by Microsoft cluster-count rule). Highlight active files (`CASE01.BMP`, `PHOTO1.JPG`, `NOTES.TXT`) vs. deleted `0xE5` candidates: **`?ECRET.PDF` (Clus 4: `FREE / POTENTIALLY RECOVERABLE`)** vs. **`?VERWRT.BIN` (Clus 5: `ALLOCATED / LIKELY OVERWRITTEN` by `NOTES.TXT`)**. | **Member 6** *(FAT12/16 & QA)* |
| **10. Generate Forensic Report** | Press `7` -> type `REPORTS\DEMO_RPT.TXT`, then `8` to Exit cleanly. | Inspect `REPORTS\DEMO_RPT.TXT` (`type REPORTS\DEMO_RPT.TXT` or open in editor) showing real DOS timestamp, all 6 sections, source CRC `0x9836`, recovered file CRCs (`0x400C`, `0xE4E3`, `0xD260`), FAT12 findings, and honest limitations. | **Member 1** *(Lead & Integration)* |
| **11. Run C vs. 8086 MASM Benchmark** | From `D:\` in DOSBox, run `BUILD\BENCH.EXE`. | Show live BIOS-tick (`18.2065 Hz`) parity-checked benchmarks: **`9.74x`** (scan no-match, `REPNE SCASB`), **`6.21x`** (scan multi-hit), and **`2.08x`** (CRC-16/ARC register bit loop). Explain emulation vs. real 8086 caveats honestly. | **Members 3 & 5** *(MASM Kernels)* |
| **12. Prove Evidence Preservation** | On Windows PowerShell, re-run `Get-FileHash TESTDATA\DEMO.IMG -Algorithm SHA256`. | Confirm SHA-256 is **100% identical** before and after full analysis, carving, CRC, FAT parsing, and reporting. | **Member 6** *(QA & Preservation)* |

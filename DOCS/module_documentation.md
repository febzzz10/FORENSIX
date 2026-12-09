# Module Documentation

This document defines the ownership, interfaces, and responsibilities of all FORENSIX modules.

---

## Module 1: Evidence Manager (`evidence.c`, `evidence.h`)
* **Owner:** Member 2
* **Purpose:** Single read-only gateway to raw binary evidence files.
* **Key Functions:**
  * `int ev_open(EvidenceCtx *ctx, const char *path);` — Opens file in `"rb"` mode, computes 32-bit size via `fseek`/`ftell`, populates metadata. Returns `0` on success, negative error code on failure.
  * `void ev_close(EvidenceCtx *ctx);` — Safely closes `FILE *` handle and resets context.
  * `unsigned int ev_read_chunk(EvidenceCtx *ctx, unsigned long offset, unsigned char *buf, unsigned int size);` — Seeks to 32-bit `offset` and reads up to `size` bytes. Returns actual bytes read.
* **Guarantees:** Never opens files with write permissions (`"w"`, `"r+"`, `"a"`).

## Module 2: Hexadecimal Analyzer (`hexview.c`)
* **Owner:** Member 2
* **Purpose:** Interactive 16-byte-per-row hexadecimal and ASCII viewer.
* **Key Functions:**
  * `void hex_display_chunk(EvidenceCtx *ctx, unsigned long start_offset, unsigned int num_bytes);`
  * `void hex_interactive_menu(EvidenceCtx *ctx);` — Supports Next Page, Previous Page, Jump to 32-bit Hex Offset, and Byte Sequence Search.

## Module 3: MASM Signature Scanner (`sigscan.c`, `scanner.h`, `scanner.asm`, `asmapi.h`)
* **Owner:** Member 3
* **Purpose:** Locates known file signatures across chunked evidence using 8086 Assembly.
* **MASM Interface (`asmapi.h`):**
  ```c
  int asm_find_signature(
      unsigned char *buffer,
      unsigned int length,
      unsigned char *signature,
      unsigned int signature_length
  );
  ```
  * **Constraint:** `length <= 32767` (16-bit signed return range; `-1` indicates not found).
* **C Orchestrator (`scanner.h`):**
  * `int scan_evidence_signatures(EvidenceCtx *ctx, ScanResult *results, int max_results, int use_asm);` — Manages 4,096-byte chunks with 16-byte overlap, supports toggling C reference vs. MASM kernel for validation and benchmarking.

## Module 4: File Carving and Recovery Engine (`carving.c`, `carving.h`)
* **Owner:** Member 4
* **Purpose:** Validates candidate signatures and extracts contiguous BMP, JPEG, and PDF files into `RECOVER\`.
* **Key Functions:**
  * `int carve_candidates(EvidenceCtx *ctx, const ScanResult *results, int count, CarveSummary *summary);`
  * Internal validators: `carve_bmp()`, `carve_jpeg()`, `carve_pdf()`.
* **Guarantees:** Output files are named sequentially (e.g., `RECOVER\REC_0001.BMP`) and never overwrite source evidence.

## Module 5: Integrity Verification Engine (`crcmgr.c`, `INTEGRTY.H`, `crc16.asm`, `asmapi.h`)
* **Owner:** Member 5
* **Purpose:** Computes and compares CRC-16/ARC checksums for evidence and recovered files.
* **MASM Interface (`asmapi.h`):**
  ```c
  unsigned int asm_crc16_update(
      unsigned int current_crc,
      unsigned char *buffer,
      unsigned int length
  );
  ```
* **C Orchestrator (`INTEGRTY.H`):**
  * `int crc16_file(const char *path, unsigned int *out_crc, int use_asm);`
  * `unsigned int c_crc16_update(unsigned int current_crc, unsigned char *buffer, unsigned int length);` (Reference validator).

## Module 6: FAT12/FAT16 Filesystem Analyzer (`fat16.c`, `fat.h`)
* **Owner:** Member 6
* **Purpose:** Parses FAT12/FAT16 BPB, FAT tables, and root directory entries; flags deleted-entry candidates (`0xE5`).
* **Key Functions:**
  * `int fat_parse_bpb(EvidenceCtx *ctx, FatInfo *info);`
  * `int fat_scan_root_dir(EvidenceCtx *ctx, const FatInfo *info, FatReport *report);`
  * `unsigned int fat_read_entry(EvidenceCtx *ctx, const FatInfo *info, unsigned int cluster);`

## Module 7: Forensic Report Generator & Main UI (`reporter.c`, `main.c`, `menu.c`)
* **Owner:** Member 1
* **Purpose:** Coordinates user workflow via the DOS text menu and writes structured plain-text forensic reports to `REPORTS\`.
* **Key Functions:**
  * `int generate_report(const AppState *state, const char *report_path);`
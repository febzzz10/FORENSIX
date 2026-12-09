# FORENSIX — Technical & Forensic Limitations

This document states the honest engineering and forensic boundaries of **FORENSIX v1.0** (16-bit Real-Mode DOS, Turbo C 3.0 + Microsoft MASM 6.11).

---

## 1. Platform & Memory Constraints
- **16-Bit Real-Mode DOS (`SMALL` Model):** Code segment is bounded to 64 KB (`CS`) and static/global data + stack share a single 64 KB `DGROUP` segment (`DS = SS`).
- **Chunked Streaming I/O:** Full evidence images are never loaded into RAM. Analysis operates on a shared 4,096-byte buffer with a 16-byte sliding overlap window.
- **32-Bit File Offsets:** Offsets and file sizes use `DWORD` (`unsigned long`, up to 4 GB theoretical; practical DOSBox/FAT16 demonstration images are kept $\le 32\text{ MB}$).
- **8086 Instruction Set Only:** All MASM kernels strictly target 8086 instructions (no 186/286/386+ opcodes or 32-bit registers).
- **DOS 8.3 Filenames:** All paths accessed inside DOSBox must follow 8.3 naming (`max 8 chars + 3-char extension`).

## 2. File Carving Scope
- **Contiguous Files Only:** FORENSIX carves contiguous BMP, JPEG, and PDF streams. It does **not** perform fragmented file reconstruction or cluster-chain reassembly across non-contiguous sectors.
- **Signature vs. Recovery Distinction:**
  - *Signature Detected*: Raw magic bytes matched (e.g., `42 4D`, `FF D8 FF`, `%PDF-`, PNG, ZIP).
  - *Candidate Identified*: Signature passed initial header/bounds sanity checks.
  - *Structurally Validated*: Format-specific structural validation passed (BMP `bfSize` & DIB header; JPEG SOI `FF D8` to EOI `FF D9`; PDF `%PDF-` to `%%EOF`).
  - *Recovered*: Validated payload written cleanly to `RECOVER\`.
- **False Positives / Truncation:** Embedded thumbnails (e.g., EXIF JPEGs inside larger files) or premature `FF D9` / `%%EOF` markers in binary streams can affect contiguous carving accuracy.

## 3. Integrity Verification Scope (CRC-16/ARC)
- **Accidental Corruption Detection Only:** FORENSIX implements reflected **CRC-16/ARC** (`poly=0x8005`, reflected `0xA001`, `init=0x0000`, `xorout=0x0000`, check `"123456789"` $\rightarrow$ `0xBB3D`).
- **Not Cryptographic:** CRC-16 is **never** presented as cryptographic authentication, tamper-proofing, or a replacement for SHA-256/SHA-512 in legal chain-of-custody workflows.

## 4. Filesystem Analysis Scope
- **FAT12 / FAT16 Only:** Parses Boot Sector (BPB), determines FAT type strictly by cluster count (`< 4085` = FAT12, `4085..65524` = FAT16), reads FAT tables, inspects root directory entries, and flags deleted-entry candidates (`0xE5`).
- **Unsupported Filesystems:** Does not parse FAT32, exFAT, NTFS, EXT2/3/4, or APFS.
- **Deleted Entry Caveat:** Detecting an `0xE5` directory entry and checking whether its starting cluster is currently unallocated (`0x0000`) identifies a *recovery candidate*, not guaranteed intact recovery (cluster data may have been overwritten).

## 5. Evidence Acquisition & Legal Admissibility
- **Static Images Only:** Operates exclusively on static raw binary or disk image files opened read-only (`"rb"`). No live physical disk acquisition or hardware write-blocker integration.
- **Academic Prototype:** Intended for cybersecurity education and low-level systems engineering demonstration; not certified for courtroom or law-enforcement forensic admissibility.

# Project Objectives

## Primary Objective

To design, implement, integrate, and validate **FORENSIX**, a functional 16-bit DOS digital forensics and file recovery engine that demonstrates meaningful, technically accurate interoperability between **Turbo C 3.0** and **8086 Assembly Language (Microsoft MASM 6.11, 16-bit OMF, `/c /Cx /Zm`)**.

## Specific Technical Objectives

1. **Establish a Verified 16-Bit Hybrid Toolchain:** Configure DOSBox Staging 0.83.0, Turbo C 3.0, Microsoft MASM 6.11 (`ML.EXE`, `/c /Cx /Zm`), and `TLINK` under the `SMALL` memory model, verifying `cdecl` calling conventions, `/Cx` case-sensitive symbol preservation, and stack-frame integrity.
2. **Implement Read-Only Chunked Evidence Management:** Build a C-based Evidence Manager that opens raw binary images strictly in read-only mode (`"rb"`), tracks 32-bit file offsets (`unsigned long`), and reads evidence in fixed 4,096-byte chunks to respect 16-bit 64 KB segment limits.
3. **Provide Hexadecimal & ASCII Inspection:** Develop an interactive text-mode Hexadecimal Analyzer allowing investigators to view formatted byte offsets, hex dumps, and printable ASCII representations, navigate offsets, and search byte sequences.
4. **Develop an 8086 MASM Binary Signature Scanner:** Implement byte-pattern matching in 8086 Assembly to detect known file signatures (BMP, JPEG, PDF, PNG, ZIP), paired with C-level sliding-window chunk overlap handling so signatures spanning chunk boundaries are accurately detected.
5. **Implement Format-Aware File Carving and Recovery:** Recover contiguous BMP, JPEG, and PDF files from raw binary images using format-specific boundary validation (e.g., BMP header file size, JPEG EOI markers, PDF structure/EOF markers) and write validated outputs strictly to an isolated `RECOVER\` directory.
6. **Build a Dual-Implementation Integrity Verification Engine:** Implement CRC-16/ARC (polynomial $0\text{x}8005$, reflected $0\text{xA}001$, initial value $0\text{x}0000$) in both C (reference) and 8086 MASM, validating both against standard test vectors (`"123456789"` $\rightarrow$ `0xBB3D`) to detect accidental corruption or modification.
7. **Analyze FAT12/FAT16 Filesystem Structures:** Parse the Boot Sector and BIOS Parameter Block (BPB), determine FAT12 vs. FAT16 strictly via cluster-count rules, inspect FAT entries and root directory entries, and identify deleted-entry candidates (`0xE5`) with honest reporting of recovery limitations.
8. **Generate Structured Forensic Reports:** Produce readable, factual plain-text reports in `REPORTS\` summarizing evidence metadata, detected signatures, validated recovered files, CRC-16 checksums, FAT analysis, and encountered errors/warnings.
9. **Conduct Controlled Testing and Performance Evaluation:** Validate all modules against deterministic test images (valid, corrupted, truncated, modified, and FAT12/FAT16 images) and compare C vs. MASM execution behavior under controlled DOSBox conditions.
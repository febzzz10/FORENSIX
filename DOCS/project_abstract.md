# Project Abstract

**Project Title:** FORENSIX – A Hybrid C and 8086 Assembly-Based Digital Forensics and File Recovery Engine  
**Domain:** Cybersecurity, Digital Forensics, Binary File Analysis, Low-Level Systems Programming  
**Platform:** 16-bit Real-Mode DOS (DOSBox Emulator)  
**Toolchain:** Turbo C 3.0, Microsoft MASM 6.11 (16-bit OMF, `/c /Cx /Zm`), 16-bit OMF Linker (`TLINK`)

---

## Abstract

Digital forensics requires the reliable examination of raw binary evidence, identification of embedded file structures, integrity verification, and filesystem metadata analysis without altering the original source data. While modern forensic suites rely on high-level abstractions and 64-bit operating systems, understanding how forensic engines operate directly at the byte, register, and memory-segment level is fundamental to cybersecurity education.

**FORENSIX** is an academic, text-based digital forensics and file recovery prototype engineered using a hybrid **C and 8086 Assembly Language (MASM)** architecture targeting a 16-bit DOS environment. The system demonstrates practical, bidirectional interoperability between high-level C routines and low-level 8086 Assembly kernels compiled into compatible 16-bit OMF object modules under the `SMALL` memory model.

In this architecture, **Turbo C 3.0** manages the user interface, read-only chunked evidence I/O (supporting 32-bit file offsets within 64 KB segment constraints), hexadecimal/ASCII inspection, format-specific file carving workflows (BMP, JPEG, and PDF), FAT12/FAT16 filesystem structure parsing, and structured forensic report generation. **Microsoft MASM 6.11 (16-bit OMF, `/c /Cx /Zm`)** executes performance-critical, byte-level operations—specifically raw binary signature scanning and reflected CRC-16/ARC (`0xA001`) checksum computation—directly within 8086 CPU registers.

FORENSIX enforces strict evidence preservation by opening all input images in binary read-only mode (`"rb"`) and writing all recovered files and reports to isolated output directories. The project serves as an academically defensible demonstration of low-level systems programming applied to digital forensics, clearly documenting both its capabilities and its inherent technical limitations (such as contiguous carving constraints and the non-cryptographic nature of CRC-16).
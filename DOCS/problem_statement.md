# Problem Statement

## 1. Background

In cybersecurity and digital forensics investigations, analysts frequently encounter raw disk images, corrupted storage media, or unallocated binary blobs where filesystem metadata is missing, damaged, or deleted. Recovering usable evidence from such sources requires inspecting raw byte streams, locating file headers and footers, validating internal file structures, verifying data integrity, and parsing low-level filesystem tables such as FAT12 and FAT16.

## 2. The Problem

1. **Abstraction Gap in Forensic Education:** Modern commercial and open-source forensic tools (e.g., Autopsy, FTK, Scalpel) abstract away memory management, byte-level pattern matching, bitwise checksum computation, and real-mode hardware constraints. As a result, students often treat digital forensics as a "black box" without understanding the underlying computer architecture and low-level data structures.
2. **Lack of Hybrid C/Assembly Demonstrations:** Few academic prototypes demonstrate meaningful, production-style integration between C and 8086 Assembly Language (`cdecl` calling conventions, stack frame management, OMF object linking, and 16-bit segment/offset constraints) in a practical cybersecurity context rather than isolated toy exercises.
3. **Resource-Constrained Evidence Processing:** Analyzing multi-megabyte binary images inside a 16-bit real-mode DOS environment (limited to 64 KB data segments and 16-bit near pointers) presents severe memory-management challenges. Loading entire evidence files into RAM is impossible, requiring careful chunked I/O, sliding-window overlap handling for cross-boundary signatures, and 32-bit offset tracking.
4. **Evidence Preservation & Validation Risks:** Naive file carvers often assume a signature match guarantees a valid file, overwrite source evidence, or fail to distinguish between accidental corruption detection (CRC-16) and cryptographic authentication.

## 3. Proposed Solution

**FORENSIX** addresses these challenges by implementing a modular, read-only digital forensics and file recovery engine in **Turbo C 3.0** and **Microsoft MASM 6.11 (16-bit OMF, `/c /Cx /Zm`)**. It processes raw binary evidence in safe 4,096-byte chunks, delegates byte-pattern scanning and CRC-16/ARC computation to verified 8086 Assembly routines, validates carved file structures (BMP, JPEG, PDF) before reporting recovery, parses FAT12/FAT16 boot sectors and root directories to flag deleted-entry candidates, and outputs structured forensic reports without modifying the original evidence.
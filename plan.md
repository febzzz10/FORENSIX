# FORENSIX – Master Development Plan

**Full Title:** FORENSIX – A Hybrid C and 8086 Assembly-Based Digital Forensics and File Recovery Engine  
**Version:** 1.0 (Baseline Planning Document)  
**Target Platform:** 16-bit Real-Mode MS-DOS (DOSBox Emulator)  
**Toolchain:** Turbo C 3.0, Microsoft MASM 6.11 (16-bit OMF, `ML /c /Cx /Zm`), 16-bit OMF Linker (`TLINK`)  
**Team Size:** 6 Members  
**Duration:** 10 Weeks  

---

## Section 1 – Project Overview

### 1.1 Project Introduction
**FORENSIX** is an academic, text-based digital forensics and file recovery engine engineered to operate inside a 16-bit real-mode DOS environment. It combines **Turbo C 3.0** for high-level application control, file I/O, filesystem parsing, and reporting with **8086 Assembly Language (Microsoft MASM 6.11, 16-bit OMF, `/c /Cx /Zm`)** for low-level byte-pattern matching, bitwise operations, and CRC-16/ARC integrity computation.

### 1.2 Abstract
Digital forensics relies on inspecting raw binary media, identifying embedded file formats, validating file structures, verifying data integrity, and analyzing filesystem metadata without modifying original evidence. FORENSIX demonstrates how high-level C and low-level 8086 Assembly interoperate via 16-bit OMF object linking under the `SMALL` memory model to solve real-world forensic tasks within strict 64 KB segment constraints. The system processes raw binary evidence in read-only 4,096-byte chunks with 32-bit file offsets, detects file signatures across chunk boundaries, carves contiguous BMP, JPEG, and PDF files into an isolated output directory, computes CRC-16/ARC checksums, analyzes FAT12/FAT16 boot sectors and root directories for deleted-entry candidates, and generates factual plain-text forensic reports.

### 1.3 Problem Statement
1. **Educational Abstraction Gap:** Modern 64-bit forensic suites obscure low-level memory management, byte-level scanning, and filesystem structures.
2. **Limited Hybrid C/Assembly Prototypes:** Few academic projects demonstrate genuine, non-trivial C-to-8086 MASM integration (`cdecl` stack frames, `/Cx` symbol preservation, OMF linking) in a cybersecurity domain.
3. **16-Bit Resource Constraints:** Analyzing multi-megabyte disk images inside a 16-bit DOS environment (64 KB data segment limit, 16-bit `int`) requires chunked streaming I/O, sliding-window overlap handling, and 32-bit offset arithmetic.
4. **Evidence Integrity Risks:** Naive carving tools often conflate signature detection with valid file recovery or risk modifying source images.

### 1.4 Proposed Solution
FORENSIX implements a modular, four-layer hybrid engine that enforces strict read-only evidence access (`"rb"`), delegates tight byte-comparison and CRC-16 loops to verified 8086 MASM kernels, performs format-specific structural validation before reporting carved files, and documents all technical limitations honestly.

### 1.5 Project Objectives
1. Build a working 16-bit DOS digital forensics tool using Turbo C 3.0 and Microsoft MASM 6.11 (16-bit OMF, `/c /Cx /Zm`).
2. Demonstrate verified C-to-MASM function calls, parameter passing, and OMF linking.
3. Implement read-only, chunked binary evidence management with 32-bit offsets.
4. Provide an interactive Hexadecimal and ASCII evidence inspector.
5. Detect known binary file signatures (BMP, JPEG, PDF, PNG, ZIP) in 8086 Assembly, including cross-chunk boundary matches.
6. Carve and structurally validate contiguous BMP, JPEG, and PDF files into a separate output directory.
7. Implement and cross-validate CRC-16/ARC (`0xA001`) in both C and 8086 MASM.
8. Parse FAT12/FAT16 BPB, FAT tables, and root directories to identify deleted-entry candidates (`0xE5`).
9. Generate structured, factual plain-text forensic reports.
10. Evaluate C vs. MASM performance and verify evidence preservation through controlled testing.

### 1.6 Scope
* **In Scope (v1.0):** Static raw binary evidence images and FAT12/FAT16 disk images; contiguous file carving (BMP, JPEG, PDF); signature detection (BMP, JPEG, PDF, PNG, ZIP); CRC-16/ARC corruption detection; FAT12/FAT16 metadata and deleted-entry candidate listing; text-based DOS UI; plain-text reporting.
* **Out of Scope (v1.0):** Live physical disk acquisition, NTFS/EXT4/FAT32 parsing, fragmented file reconstruction, cryptographic authentication (SHA-256 inside DOS), GUI, and legal forensic admissibility claims.

### 1.7 Expected Outcomes
A compiled, tested `FORENSIX.EXE` running inside DOSBox, complete with deterministic test images, verified C/MASM unit and integration tests, performance benchmarks, and full academic documentation.

### 1.8 Real-World Relevance
Understanding how signature carvers, checksum engines, and FAT parsers operate at the register and byte level directly prepares cybersecurity engineers for incident response, malware analysis, embedded forensics, and reverse engineering.

---

## Section 2 – Requirements Analysis

### 2.1 Functional Requirements
| ID | Requirement | Module |
| :--- | :--- | :--- |
| **FR-01** | Open raw binary evidence files strictly in read-only binary mode (`"rb"`) and display metadata. | Evidence Manager |
| **FR-02** | Read evidence in 4,096-byte chunks using 32-bit offsets (`unsigned long`). | Evidence Manager |
| **FR-03** | Display 16-byte-per-row Hexadecimal and printable ASCII dumps with offset navigation and byte search. | Hex Analyzer |
| **FR-04** | Scan evidence for BMP, JPEG, PDF, PNG, and ZIP signatures using 8086 MASM, handling chunk-boundary splits. | Signature Scanner |
| **FR-05** | Carve and structurally validate contiguous BMP, JPEG, and PDF files into `RECOVER\`. | File Carving |
| **FR-06** | Compute and compare CRC-16/ARC checksums using both C (reference) and 8086 MASM. | Integrity Engine |
| **FR-07** | Parse FAT12/FAT16 Boot Sector (BPB), classify FAT type by cluster count, and list root directory & deleted (`0xE5`) candidates. | FAT Analyzer |
| **FR-08** | Generate a structured plain-text forensic report in `REPORTS\` reflecting actual session results. | Report Generator |
| **FR-09** | Provide a consistent 80x25 text-mode DOS menu for all operations. | DOS UI |

### 2.2 Non-Functional Requirements
* **Evidence Preservation:** Source evidence files must never be opened with write permissions or modified.
* **Memory Safety:** Total static/global data + stack must fit safely within the 64 KB `DGROUP` segment of the `SMALL` memory model.
* **Reliability:** All file I/O (`fopen`, `fseek`, `fread`, `fwrite`) and memory allocations must check return values and handle errors gracefully without crashing DOSBox.
* **Maintainability:** Strict DOS 8.3 filenames, C89/ANSI syntax compatible with Turbo C 3.0, and frozen header contracts.

### 2.3 Hardware & Software Requirements
* **Host Hardware:** x86/x64 Windows PC, 4 GB+ RAM, 500 MB free disk space.
* **Host Software:** Windows 10/11, DOSBox (0.74-3 or DOSBox-X), VS Code (editing only), Git, HxD Hex Editor, Python 3 (optional external test-image generator).
* **DOS Toolchain (Inside DOSBox Staging 0.83.0):** Turbo C 3.0 (`TCC.EXE`, `TLINK.EXE`, `C0S.OBJ`, `CS.LIB`), Microsoft MASM 6.11 (`ML.EXE` with `/c /Cx /Zm`, `MASM.EXE` compatibility driver, `DOSXNT.EXE`), Turbo Debugger (`TD.EXE`, optional).

### 2.4 Toolchain Compatibility & DOS Memory Limitations
* **Object Format:** Both Turbo C 3.0 and Microsoft MASM 6.11 (`ML.EXE`, default 16-bit OMF output) emit 16-bit **Intel OMF** `.OBJ` files. Modern 32-bit/64-bit COFF/ELF object files are incompatible.
* **Data Types:** In Turbo C 3.0, `int` and `unsigned int` are **16-bit** (2 bytes); `long` and `unsigned long` are **32-bit** (4 bytes).
* **Segment Limits:** Real-mode 8086 uses `Segment:Offset` addressing with a maximum 64 KB per segment. Under `SMALL` model, all code $\le 64\text{ KB}$ and all data + stack $\le 64\text{ KB}$.
* **DOS 8.3 Naming:** All filenames and directory names accessed by DOS tools must be $\le 8$ characters plus a 3-character extension (e.g., `RECOVER\` instead of `recovered/`, `HEXVIEW.C` instead of `hexviewer.c`).

### 2.5 Project Assumptions
* **A-01 (TO BE VERIFIED):** `TLINK.EXE` from Turbo C 3.0 accepts 16-bit OMF `.OBJ` files assembled by Microsoft MASM 6.11 using `ml /c /Cx /Zm`.
* **A-02 (TO BE VERIFIED):** Total compiled code size of all 8 modules fits within the 64 KB `SMALL` model code segment. If exceeded, migration to `MEDIUM` model (far code, near data) will be triggered.
* **A-03:** Evidence images used in demonstrations are contiguous for carving tests and $\le 32\text{ MB}$ (well within 32-bit `unsigned long` and FAT16 limits).

---

## Section 3 – System Architecture

### 3.1 Layered Architecture
FORENSIX enforces a strict four-layer design. C handles control, I/O, and parsing; 8086 MASM handles pure in-memory byte and bitwise computation.

```mermaid
graph TD
    subgraph L1 ["Layer 1: Presentation & Control (Turbo C 3.0)"]
        MAIN[main.c / menu.c]
        REP[reporter.c]
    end

    subgraph L2 ["Layer 2: Forensic Analysis Engines (Turbo C 3.0)"]
        HEX[hexview.c]
        SIG[sigscan.c]
        CRV[carving.c]
        CRC[crcmgr.c]
        FAT[fat16.c]
    end

    subgraph L3 ["Layer 3: Evidence I/O Gateway (Turbo C 3.0)"]
        EV[evidence.c - Read-Only 'rb', 32-bit Offsets, 4KB Chunks]
    end

    subgraph L4 ["Layer 4: 8086 Assembly Core (MASM 6.11)"]
        ASMSIG[scanner.asm]
        ASMCRC[crc16.asm]
        ASMBIT[bitops.asm]
    end

    MAIN --> HEX & SIG & CRV & CRC & FAT & REP
    HEX & SIG & CRV & CRC & FAT --> EV
    SIG --> ASMSIG
    CRV --> SIG
    CRC --> ASMCRC
    ASMSIG -.-> ASMBIT
    ASMCRC -.-> ASMBIT
```

### 3.2 Module Dependency Diagram
```mermaid
graph LR
    ASMAPI[asmapi.h + ASM/*.ASM]
    FOR[forensic.h]
    EV[evidence.h / evidence.c]
    HEX[hexview.c]
    SIG[scanner.h / sigscan.c]
    CRV[carving.h / carving.c]
    CRC[INTEGRTY.H / crcmgr.c]
    FAT[fat.h / fat16.c]
    REP[reporter.c]
    UI[main.c / menu.c]

    EV --> FOR
    HEX --> FOR & EV
    SIG --> FOR & EV & ASMAPI
    CRV --> FOR & EV & SIG
    CRC --> FOR & EV & ASMAPI
    FAT --> FOR & EV
    REP --> FOR & EV & SIG & CRV & CRC & FAT
    UI --> FOR & EV & HEX & SIG & CRV & CRC & FAT & REP
```

### 3.3 Evidence-Processing Workflow
```mermaid
flowchart LR
    A[Load Evidence 'rb'] --> B[Read 4096-Byte Chunk + 16B Overlap]
    B --> C{Operation?}
    C -->|Hex View| D[Format 16B Hex + ASCII]
    C -->|Sig Scan| E[Call MASM _asm_find_signature]
    C -->|CRC-16| F[Call MASM _asm_crc16_update]
    C -->|FAT12/16| G[Parse BPB, FAT, Root Dir]
    E --> H[Record Candidate Offsets]
    H --> I[Format-Specific Validation: BMP/JPG/PDF]
    I -->|Valid| J[Extract to RECOVER\]
    I -->|Invalid| K[Log Warning]
    D & F & G & J & K --> L[Generate Report in REPORTS\]
```

### 3.4 C-to-Assembly Communication Workflow
```mermaid
sequenceDiagram
    participant C as Turbo C 3.0 (Caller)
    participant S as 16-bit Stack (SS:SP)
    participant A as 8086 MASM (Callee)

    C->>S: Push args right-to-left (16-bit near ptrs / WORDs)
    C->>A: CALL NEAR _asm_func (pushes 16-bit IP)
    A->>S: PUSH BP; MOV BP, SP
    A->>S: PUSH SI, DI (preserve callee-saved regs)
    A->>S: Read args at [BP+4], [BP+6], [BP+8]...
    Note over A: Execute 8086 loop in AX, BX, CX, DX, SI, DI
    A->>S: POP DI, SI, BP
    A->>C: RET (Result in AX; Caller cleans stack via ADD SP, N)
```

---

## Section 4 – Detailed Module Design

### 4.1 Module 1: Evidence Manager (`evidence.c`, `evidence.h`)
* **Owner:** Member 2
* **Purpose:** Sole read-only gateway to binary evidence files.
* **Responsibilities:** Validate paths, open `"rb"`, compute 32-bit file size, serve chunked reads, close handles safely.
* **Input:** DOS 8.3 file path, 32-bit offset, destination buffer, byte count.
* **Output:** Populated `EvidenceCtx` struct, bytes read into buffer.
* **Internal Operations & Algorithms:** Uses `fopen(path, "rb")`, `fseek(fp, 0L, SEEK_END)`, `ftell(fp)` for 32-bit size, and `fseek`/`fread` for chunk reads.
* **Dependencies:** `forensic.h`, `<stdio.h>`.
* **Error Handling:** Returns negative error codes (`ERR_FILE_OPEN`, `ERR_SEEK`, `ERR_READ`, `ERR_NULL_PTR`).
* **Tasks & Completion Criteria:** Implement `ev_open`, `ev_close`, `ev_read_chunk`, `ev_print_info`. Complete when 0-byte, missing, and multi-megabyte files are handled without error or modification.

### 4.2 Module 2: Hexadecimal Analyzer (`hexview.c`)
* **Owner:** Member 2
* **Purpose:** Interactive binary inspection in 80x25 DOS text mode.
* **Responsibilities:** Render 16 bytes/row (`Offset | Hex Bytes | ASCII`), page navigation (Next/Prev), jump to 32-bit hex offset, simple byte-sequence search.
* **Input:** `EvidenceCtx *`, user navigation commands.
* **Output:** Formatted console output (e.g., `00000000  42 4D 36 00 ...  BM6.`).
* **Dependencies:** `forensic.h`, `evidence.h`.
* **Error Handling:** Clamps offsets to `[0, file_size]`; rejects non-hex offset input.
* **Completion Criteria:** Matches HxD output byte-for-byte on `SAMPLE.BMP` and navigates cleanly across chunk boundaries.

### 4.3 Module 3: MASM Signature Scanner (`sigscan.c`, `scanner.h`, `scanner.asm`, `bitops.asm`)
* **Owner:** Member 3
* **Purpose:** Detect known file signatures (BMP, JPEG, PDF, PNG, ZIP) across raw evidence.
* **Responsibilities:** Maintain signature table, manage 4,096-byte chunking with 16-byte overlap, invoke `_asm_find_signature`, provide C reference scanner for validation/benchmarking.
* **Input:** `EvidenceCtx *`, `use_asm` flag.
* **Output:** Array of `ScanResult` structs (format ID, 32-bit absolute offset).
* **Dependencies:** `forensic.h`, `evidence.h`, `asmapi.h`.
* **Error Handling:** Enforces `length <= 32767` before calling MASM; caps results at `MAX_SIGNATURES` with warning flag if exceeded.
* **Completion Criteria:** C and MASM scanners produce 100% identical offset lists, including signatures split across byte 4,095/4,096.

### 4.4 Module 4: File Carving and Recovery Engine (`carving.c`, `carving.h`)
* **Owner:** Member 4
* **Purpose:** Validate candidate signatures and extract contiguous BMP, JPEG, and PDF files.
* **Responsibilities:** Parse format-specific headers/footers, reject invalid/truncated candidates, write validated files to `RECOVER\REC_XXXX.EXT`.
* **Input:** `EvidenceCtx *`, `ScanResult[]`, count.
* **Output:** Extracted files in `RECOVER\`, `CarveSummary` metadata.
* **Dependencies:** `forensic.h`, `evidence.h`, `scanner.h`.
* **Error Handling:** Handles disk-full (`fwrite` short write), invalid headers, and missing footers; deletes partial invalid output files.
* **Completion Criteria:** Carved BMP, JPEG, and PDF files open cleanly in Windows viewers; truncated/corrupted candidates are rejected.

### 4.5 Module 5: Integrity Verification Engine (`crcmgr.c`, `INTEGRTY.H`, `crc16.asm`)
* **Owner:** Member 5
* **Purpose:** Detect accidental corruption or modification via CRC-16/ARC.
* **Responsibilities:** Stream file chunks through `_asm_crc16_update` (and C reference `c_crc16_update`), compare checksums, log mismatches.
* **Input:** File path or `EvidenceCtx *`, optional expected CRC-16.
* **Output:** 16-bit CRC-16/ARC value, match/mismatch status.
* **Dependencies:** `forensic.h`, `evidence.h`, `asmapi.h`.
* **Error Handling:** Returns error code if file cannot be read; explicitly notes CRC-16 is non-cryptographic.
* **Completion Criteria:** Both C and MASM return `0xBB3D` for ASCII `"123456789"` and detect a 1-bit flip in `MODIFIED.IMG`.

### 4.6 Module 6: FAT12/FAT16 Filesystem Analyzer (`fat16.c`, `fat.h`)
* **Owner:** Member 6
* **Purpose:** Inspect FAT12/FAT16 disk-image structures and flag deleted-entry candidates.
* **Responsibilities:** Read Sector 0, parse BPB, classify FAT12 vs. FAT16 by cluster count, read FAT12 (12-bit packed) and FAT16 (16-bit) entries, parse 32-byte root directory entries, flag `0xE5` entries.
* **Input:** `EvidenceCtx *`.
* **Output:** `FatInfo` and `FatReport` structs (metadata, active files, deleted candidates, cluster status).
* **Dependencies:** `forensic.h`, `evidence.h`.
* **Error Handling:** Rejects images lacking `0x55 0xAA` boot signature, invalid `BytesPerSec` ($\ne 512$), or `SecPerClus == 0`.
* **Completion Criteria:** Correctly classifies FAT12 and FAT16 test images and lists deleted `0xE5` entries with accurate cluster status.

### 4.7 Module 7: Forensic Report Generator (`reporter.c`)
* **Owner:** Member 1
* **Purpose:** Persist factual session findings into a readable plain-text report.
* **Responsibilities:** Format evidence metadata, signature hits, carving results (distinguishing candidate vs. validated), CRC-16 values, FAT summary, errors/warnings, and limitations into `REPORTS\REPORT01.TXT`.
* **Input:** `AppState *`, output path.
* **Output:** Plain-text report file.
* **Dependencies:** All module headers.
* **Completion Criteria:** Report accurately reflects actual session data with zero fabricated fields.

### 4.8 Module 8: DOS User Interface (`main.c`, `menu.c`)
* **Owner:** Member 1
* **Purpose:** Provide the 80x25 text-mode DOS menu and session state management.
* **Responsibilities:** Initialize `AppState`, display menu, validate numeric choices, enforce "evidence loaded" precondition for Options 2–7, clean up handles on Exit.
* **Dependencies:** All module headers.
* **Completion Criteria:** All 8 menu options execute real module functions cleanly with zero dead stubs.

---

## Section 5 – C and 8086 MASM Integration

### 5.1 Toolchain & Calling Convention Specification
* **Memory Model:** `SMALL` (`tcc -c -ms`, `.MODEL SMALL`). All pointers are 16-bit near pointers (`DS` segment).
* **OMF Compatibility:** Turbo C 3.0 `TLINK` links 16-bit OMF `.OBJ` files from `TCC` and Microsoft MASM 6.11 (`ML.EXE`). **Do not** pass `/Zi` or `/coff` to `ML.EXE` unless verified compatible with `TLINK`.
* **Symbol Naming:** Turbo C prepends `_` to C symbols (`asm_find_signature` $\rightarrow$ `_asm_find_signature`). Assemble with `ml /c /Cx /Zm file.asm` (`/Cx` preserves case in public/extern symbols; `/Zm` enables MASM 5.10 compatibility).
* **Calling Convention (`cdecl`):**
  * Arguments pushed right-to-left.
  * Stack frame (`NEAR` call): `[BP+0]` = saved `BP`, `[BP+2]` = 16-bit return `IP`, `[BP+4]` = Arg 1, `[BP+6]` = Arg 2, `[BP+8]` = Arg 3, `[BP+10]` = Arg 4.
  * Caller cleans stack; MASM exits with plain `RET`.
  * Return value: 16-bit in `AX` (32-bit in `DX:AX`).
  * Callee must preserve: `BP`, `SI`, `DI`, `DS`, `ES`, `SS`, `SP`, and Direction Flag (`CLD`). Scratch: `AX`, `BX`, `CX`, `DX`.

### 5.2 Proposed MASM Interfaces (`include/asmapi.h`)
```c
/* 1. Binary signature scanner (returns 0..length-1, or -1 if not found)
 * Constraint: length <= 32767 (signed 16-bit int return range) */
int asm_find_signature(
    unsigned char *buffer,
    unsigned int length,
    unsigned char *signature,
    unsigned int signature_length
);

/* 2. Streaming CRC-16/ARC updater (reflected poly 0xA001) */
unsigned int asm_crc16_update(
    unsigned int current_crc,
    unsigned char *buffer,
    unsigned int length
);

/* 3. Bitwise helper: count set bits or swap byte order (16-bit) */
unsigned int asm_swap16(unsigned int val);
```

### 5.3 Items Requiring Toolchain Verification (`TO BE VERIFIED`)
1. **`TO BE VERIFIED` – MASM 6.11 `/c /Cx /Zm` & `TLINK` OMF Compatibility:** Verify via Milestone 1 (`ADD86.ASM` + `TEST.C`) that `ml /c /Cx /Zm add86.asm` links cleanly with `tcc -ms -etest.exe test.obj add86.obj`.
2. **`TO BE VERIFIED` – Stack Offsets & Return Register:** Verify `asm_add(1234, 4321)` returns `5555` in `AX` and does not corrupt `SP` or `BP`.
3. **`TO BE VERIFIED` – Exact Turbo C Include/Lib Paths:** Confirm `C:\TC\INCLUDE` and `C:\TC\LIB` inside the team's DOSBox mount.

---

## Section 6 – Algorithms and Technical Specifications

### 6.1 Chunked Reading & Cross-Chunk Signature Scanning
* **Parameters:** `CHUNK_SIZE = 4096`, `OVERLAP_SIZE = 16` (strictly larger than max signature length of 8 bytes).
* **Pseudocode:**
  ```text
  base_offset = 0
  bytes_read = ev_read_chunk(ctx, 0, buf, CHUNK_SIZE)
  WHILE bytes_read > 0:
      FOR each sig in SIG_DB:
          pos = 0
          WHILE pos < bytes_read:
              rel = asm_find_signature(buf + pos, bytes_read - pos, sig.bytes, sig.len)
              IF rel < 0: BREAK
              abs_off = base_offset + pos + rel
              IF NOT already_recorded(abs_off, sig.id):
                  record_match(abs_off, sig.id)
              pos = pos + rel + 1
      IF bytes_read < CHUNK_SIZE: BREAK
      memcpy(buf, buf + CHUNK_SIZE - OVERLAP_SIZE, OVERLAP_SIZE)
      base_offset += (CHUNK_SIZE - OVERLAP_SIZE)
      new_bytes = ev_read_chunk(ctx, base_offset + OVERLAP_SIZE,
                                buf + OVERLAP_SIZE, CHUNK_SIZE - OVERLAP_SIZE)
      IF new_bytes == 0: BREAK
      bytes_read = OVERLAP_SIZE + new_bytes
  ```

### 6.2 Initial Signature Database
| Format | ID | Hex Signature | Length |
| :--- | :--- | :--- | :--- |
| **BMP** | `FMT_BMP` | `42 4D` | 2 |
| **JPEG** | `FMT_JPG` | `FF D8 FF` | 3 |
| **PDF** | `FMT_PDF` | `25 50 44 46 2D` | 5 |
| **PNG** | `FMT_PNG` | `89 50 4E 47 0D 0A 1A 0A` | 8 |
| **ZIP** | `FMT_ZIP` | `50 4B 03 04` | 4 |

### 6.3 Format-Specific Boundary Detection & Validation
* **BMP:** Read 54-byte header at candidate offset. Extract little-endian `DWORD bfSize` (`+2`) and `DWORD bfOffBits` (`+10`). Valid iff `bfSize >= 54`, `bfOffBits >= 54`, `bfOffBits < bfSize`, and `offset + bfSize <= evidence_size`.
* **JPEG:** Verify `FF D8 FF`. Scan forward in chunks up to `MAX_CARVE_SIZE` (e.g., 2 MB) for End-of-Image `FF D9`. Validate segment markers (`FF E0`/`FF E1`/`FF DB`/`FF C0`) where present to reduce false positives on embedded thumbnails.
* **PDF:** Verify `%PDF-1.` ASCII header. Scan forward for `%%EOF` within `MAX_CARVE_SIZE`, include trailing CR/LF, and extract.
* **Limitations:** Signature presence does not prove file validity; fragmented files cannot be reconstructed by contiguous carving.

### 6.4 CRC-16/ARC Specification
* **Parameters:** Width = 16, Poly = `0x8005`, Reflected Poly = `0xA001`, Init = `0x0000`, RefIn = `true`, RefOut = `true`, XOROut = `0x0000`.
* **Test Vector:** `"123456789"` $\rightarrow$ `0xBB3D`.
* **8086 Loop:** For each byte, `XOR AL, [SI]`, then 8 iterations of `SHR AX, 1` / `JNC skip` / `XOR AX, 0A001h`.

### 6.5 FAT12 / FAT16 Parsing & Deleted-Entry Detection
1. Read Sector 0 (512 bytes). Verify `buf[510] == 0x55` and `buf[511] == 0xAA`.
2. Parse BPB: `BytesPerSec` (`0x0B`), `SecPerClus` (`0x0D`), `RsvdSecCnt` (`0x0E`), `NumFATs` (`0x10`), `RootEntCnt` (`0x11`), `TotSec16` (`0x13`), `FATSz16` (`0x16`), `TotSec32` (`0x20`).
3. Compute cluster count per Microsoft FAT specification:
   $$\text{RootDirSectors} = \left\lfloor \frac{(\text{RootEntCnt} \times 32) + (\text{BytesPerSec} - 1)}{\text{BytesPerSec}} \right\rfloor$$
   $$\text{DataSec} = \text{TotSec} - (\text{RsvdSecCnt} + \text{NumFATs} \times \text{FATSz16} + \text{RootDirSectors})$$
   $$\text{CountOfClusters} = \left\lfloor \frac{\text{DataSec}}{\text{SecPerClus}} \right\rfloor$$
4. Classify strictly by cluster count: $< 4085 \implies$ **FAT12**, $4085 \le C < 65525 \implies$ **FAT16**, $\ge 65525 \implies$ **FAT32 (Unsupported)**.
5. **FAT Entry Lookup:**
   * **FAT12:** Byte offset $= \text{cluster} + (\text{cluster} / 2)$. Read 16-bit word; if `cluster` is odd, `entry >>= 4`, else `entry &= 0x0FFF`.
   * **FAT16:** Byte offset $= \text{cluster} \times 2$. Read 16-bit little-endian word.
6. **Root Directory Scan:** Read 32-byte entries. `entry[0] == 0x00` stops scan; `entry[0] == 0xE5` flags a **deleted-entry candidate**. Check its starting cluster (`+0x1A`) in the FAT to report whether the cluster is free (`0x000`/`0x0000`) or reallocated/overwritten.

---

## Section 7 – Data Structures and Function Contracts (Turbo C 3.0 C89)

### 7.1 Shared Base Types (`include/forensic.h`)
```c
#ifndef FORENSIC_H
#define FORENSIC_H

#include <stdio.h>

typedef unsigned char  BYTE;
typedef unsigned int   WORD;   /* 16-bit in Turbo C 3.0 */
typedef unsigned long  DWORD;  /* 32-bit in Turbo C 3.0 */

#define CHUNK_SIZE       4096U
#define OVERLAP_SIZE     16U
#define MAX_PATH_DOS     64
#define MAX_SIGNATURES   128
#define MAX_FAT_ENTRIES  64

#define ERR_OK           0
#define ERR_NULL_PTR    -1
#define ERR_FILE_OPEN   -2
#define ERR_FILE_READ   -3
#define ERR_FILE_WRITE  -4
#define ERR_INVALID_FMT -5
#define ERR_MEM         -6

#define FMT_UNKNOWN      0
#define FMT_BMP          1
#define FMT_JPG          2
#define FMT_PDF          3
#define FMT_PNG          4
#define FMT_ZIP          5

typedef struct {
    char  path[MAX_PATH_DOS];
    FILE *fp;
    DWORD size;
    int   is_open;
} EvidenceCtx;

typedef struct {
    int   format_id;
    DWORD offset;
} ScanResult;

typedef struct {
    int   total_candidates;
    int   recovered_count;
    int   rejected_count;
} CarveSummary;

typedef struct {
    int   fat_type;        /* 12 or 16, 0 if invalid */
    WORD  bytes_per_sec;
    BYTE  sec_per_clus;
    WORD  rsvd_sec_cnt;
    BYTE  num_fats;
    WORD  root_ent_cnt;
    DWORD total_sectors;
    WORD  fat_sz16;
    DWORD cluster_count;
    DWORD root_dir_offset;
    DWORD fat_offset;
} FatInfo;

#endif
```

### 7.2 Module Function Contracts
| Function | Module | Parameters | Return | Error Conditions | Memory Ownership | Caller |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| `ev_open` | `evidence.c` | `EvidenceCtx *ctx, const char *path` | `int` (`ERR_OK` or `<0`) | Null ptr, missing file | Caller owns `ctx` | `menu.c` |
| `ev_close` | `evidence.c` | `EvidenceCtx *ctx` | `void` | Safe if already closed | Closes `ctx->fp` | `menu.c` |
| `ev_read_chunk` | `evidence.c` | `EvidenceCtx *ctx, DWORD off, BYTE *buf, WORD sz` | `WORD` (bytes read) | `0` on EOF/error | Caller owns `buf` | All engines |
| `hex_interactive` | `hexview.c` | `EvidenceCtx *ctx` | `void` | Handles closed `ctx` | Uses local 256B buf | `menu.c` |
| `asm_find_signature` | `scanner.asm` | `BYTE *buf, WORD len, BYTE *sig, WORD slen` | `int` (`0..len-1` or `-1`) | `len > 32767` $\rightarrow$ `-1` | Caller owns buffers | `sigscan.c` |
| `scan_evidence` | `sigscan.c` | `EvidenceCtx *ctx, ScanResult *out, int max, int use_asm` | `int` (match count or `<0`) | Read error | Caller owns `out` | `menu.c`, `carving.c` |
| `carve_candidates` | `carving.c` | `EvidenceCtx *ctx, const ScanResult *in, int cnt, CarveSummary *sum` | `int` (`ERR_OK` or `<0`) | Write error, disk full | Caller owns structs | `menu.c` |
| `asm_crc16_update` | `crc16.asm` | `WORD crc, BYTE *buf, WORD len` | `WORD` (new CRC) | `len == 0` $\rightarrow$ `crc` | Caller owns `buf` | `crcmgr.c` |
| `crc16_file` | `crcmgr.c` | `const char *path, WORD *out_crc, int use_asm` | `int` (`ERR_OK` or `<0`) | File open/read error | Caller owns `out_crc` | `menu.c`, `reporter.c` |
| `fat_parse_bpb` | `fat16.c` | `EvidenceCtx *ctx, FatInfo *info` | `int` (`ERR_OK` or `<0`) | Bad sig/BPB, FAT32 | Caller owns `info` | `menu.c` |
| `fat_scan_root` | `fat16.c` | `EvidenceCtx *ctx, const FatInfo *info` | `int` (deleted count or `<0`) | Read error | Prints/logs entries | `menu.c` |
| `generate_report` | `reporter.c` | `const AppState *st, const char *out_path` | `int` (`ERR_OK` or `<0`) | File write error | Caller owns `st` | `menu.c` |

---

## Section 8 – Project Directory Structure (DOS 8.3 Compliant)

*(Note: Directory `RECOVER\` and source files `HEXVIEW.C`, `SIGSCAN.C`, `CRCMGR.C`, `FAT16.C`, and `CORRUPT.IMG` are shortened to $\le 8$ characters to guarantee MS-DOS / DOSBox / Turbo C 3.0 compatibility.)*

```text
FORENSIX/
  SRC/
    MAIN.C         Entry point and AppState initialization
    MENU.C         80x25 text-mode DOS menu and dispatcher
    EVIDENCE.C     Module 1: Read-only chunked file I/O
    HEXVIEW.C      Module 2: Hexadecimal and ASCII analyzer
    SIGSCAN.C      Module 3: Chunked signature scanner (C + MASM wrapper)
    CARVING.C      Module 4: BMP, JPEG, PDF boundary validation & carving
    CRCMGR.C       Module 5: CRC-16/ARC file streaming & comparison
    FAT16.C        Module 6: FAT12/FAT16 BPB, FAT, and root-dir analyzer
    REPORTER.C     Module 7: Plain-text forensic report generator
  ASM/
    SCANNER.ASM    8086 MASM byte-pattern matcher (_asm_find_signature)
    CRC16.ASM      8086 MASM CRC-16/ARC kernel (_asm_crc16_update)
    BITOPS.ASM     8086 MASM bitwise helper routines (_asm_swap16)
  INCLUDE/
    FORENSIC.H     Shared types, error codes, constants, AppState
    ASMAPI.H       C prototypes for all 8086 MASM routines
    EVIDENCE.H     Module 1 interface
    SCANNER.H      Module 3 interface
    CARVING.H      Module 4 interface
    INTEGRTY.H     Module 5 interface (8.3 compliant)
    FAT.H          Module 6 interface
  TESTDATA/        SAMPLE.IMG, SAMPLE.BMP, SAMPLE.JPG, SAMPLE.PDF,
                   CORRUPT.IMG, MODIFIED.IMG, FAT12.IMG, FAT16.IMG
  RECOVER/         Isolated output directory for validated carved files
  REPORTS/         Generated plain-text forensic reports
  BUILD/           Compiled .OBJ files and final FORENSIX.EXE
  DOCS/            abstract.md, architecture.md, testing.md, user_manual.md, etc.
  BUILD.BAT        16-bit DOS build script (MASM + TCC/TLINK)
  PLAN.MD          This master development plan
```

---

## Section 9 – Six-Member Team Allocation & Parallelism

| Member | Role | Primary Files Owned | Headers Maintained | Parallel Development Track |
| :--- | :--- | :--- | :--- | :--- |
| **Member 1** | Project Lead & Integrator | `MAIN.C`, `MENU.C`, `REPORTER.C`, `BUILD.BAT` | `FORENSIC.H`, `ASMAPI.H` | Weeks 1–2 setup; Weeks 3–7 UI/Report stubs; Week 8 full integration. |
| **Member 2** | Evidence & Hex Analyzer | `EVIDENCE.C`, `HEXVIEW.C` | `EVIDENCE.H` | **Critical Path (Week 3):** Unblocks all other modules by delivering `EVIDENCE.C`. |
| **Member 3** | 8086 MASM Signature Scanner | `SIGSCAN.C`, `SCANNER.ASM`, `BITOPS.ASM` | `SCANNER.H` | **Parallel (Weeks 4–5):** Develops alongside Member 5 & 6; peer-reviews `CRC16.ASM`. |
| **Member 4** | File Carving & Recovery | `CARVING.C` | `CARVING.H` | **Parallel (Weeks 4–6):** Builds BMP/JPG/PDF validators using mock offsets, then plugs into `SCANNER.H`. |
| **Member 5** | Integrity Verification | `CRCMGR.C`, `CRC16.ASM` | `INTEGRTY.H` | **Parallel (Weeks 4–6):** Independent of carving/FAT; peer-reviews `SCANNER.ASM`. |
| **Member 6** | FAT Analyzer, QA & Docs | `FAT16.C`, Python test-image scripts, `DOCS\` | `FAT.H` | **Parallel (Weeks 3–7):** Builds test `.IMG` files early (Week 3–4), then FAT12/FAT16 parser (Week 6–7). |

---

## Section 10 – Ten-Week Development Schedule

| Week | Objectives | Assigned | Key Deliverables | Exit Criteria / Milestone |
| :--- | :--- | :--- | :--- | :--- |
| **Week 1** | Environment setup, DOSBox Staging 0.83.0 + TC 3.0 + Microsoft MASM 6.11 (16-bit OMF, `/c /Cx /Zm`) verification, Git & folder setup. | All (M1 leads) | Verified toolchain on all 6 machines; repo + headers skeleton. | `TCC`, `ML`/`MASM`, `TLINK` run cleanly in DOSBox. |
| **Week 2** | **Milestone 1:** First C-to-MASM integration test (`ADD86.ASM` + `TEST.C`). | M1, M3, M5 | `TEST.EXE` passing in DOSBox; frozen `ASMAPI.H`. | `asm_add(1234, 4321) == 5555` verified. |
| **Week 3** | Module 1 (Evidence Manager) + Module 2 (Hex Viewer) + Test dataset generation. | M2, M6 | `EVIDENCE.C`, `HEXVIEW.C`, `SAMPLE.IMG` / `SAMPLE.BMP`. | Read-only chunked I/O and Hex dump match HxD. |
| **Week 4** | Module 3 (Signature Scanner C reference + `SCANNER.ASM` + overlap handling). | M3, M4 (prep) | `SIGSCAN.C`, `SCANNER.ASM` passing cross-chunk tests. | **Milestone 2:** C == MASM offsets on all 5 signatures. |
| **Week 5** | Module 4 (File Carving: BMP, JPEG, PDF validation & extraction to `RECOVER\`). | M4, M3 (support) | `CARVING.C` recovering valid files, rejecting corrupted ones. | Carved files open cleanly in Windows viewers. |
| **Week 6** | Module 5 (CRC-16/ARC in C + `CRC16.ASM`) + FAT12/FAT16 test images. | M5, M6 | `CRCMGR.C`, `CRC16.ASM`, `FAT12.IMG`, `FAT16.IMG`. | **Milestone 3:** Both C & MASM return `0xBB3D` for `"123456789"`. |
| **Week 7** | Module 6 (FAT12/FAT16 BPB, FAT table, root dir, deleted `0xE5` candidates). | M6, M1 (reporter) | `FAT16.C`, `REPORTER.C`. | Accurate FAT12/16 classification & deleted entry listing. |
| **Week 8** | Full System Integration (`MAIN.C`, `MENU.C`, `BUILD.BAT`) & memory audit. | All (M1 leads) | Linked `FORENSIX.EXE` with all 8 menu options active. | **Milestone 4:** Zero linker errors, no `DGROUP` overflow. |
| **Week 9** | System/Regression Testing, C vs. MASM benchmarks, final documentation. | All (M6 leads QA) | Completed Test Matrix, Benchmark log, User Manual, Report. | All 17 test cases pass; evidence preservation proven. |
| **Week 10** | Code freeze, demo rehearsal, viva preparation, final submission package. | All | Frozen `v1.0` tag, presentation slides, demo dataset. | **Milestone 5:** Successful dry-run of 12-step demo. |

---

## Section 11 – Testing and Quality Assurance

### 11.1 Testing Levels
* **Unit Testing:** Standalone test harnesses for `EVIDENCE.C`, `SCANNER.ASM`, `CRC16.ASM`, and `FAT16.C`.
* **C vs. MASM Equivalence Testing:** Run identical buffers through C reference and MASM routines; outputs must match 100%.
* **Boundary & Negative Testing:** 0-byte files, missing files, signatures at byte 4,094–4,097, truncated JPEGs, corrupted BMP headers, non-FAT images.
* **Evidence Preservation Verification:** Record host SHA-256 and DOS CRC-16 of `SAMPLE.IMG` before and after a full FORENSIX session; both must remain identical.

### 11.2 Master Test Case Table
*(All Actual Results and Pass/Fail statuses remain `[PENDING]` until executed inside DOSBox.)*

| Test ID | Module | Test Input | Expected Result | Actual Result | Pass/Fail |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **TC-01** | Integration | `TEST.EXE` (`asm_add(1234, 4321)`) | Returns `5555`, `sizeof(int)=2`, `sizeof(long)=4` | `[PENDING]` | `[PENDING]` |
| **TC-02** | Evidence | `SAMPLE.IMG` (valid raw image) | Opens `"rb"`, prints exact 32-bit size | `[PENDING]` | `[PENDING]` |
| **TC-03** | Evidence | `NOFILE.IMG` (missing) | Returns `ERR_FILE_OPEN`, prints error, no crash | `[PENDING]` | `[PENDING]` |
| **TC-04** | Evidence | `EMPTY.IMG` (0 bytes) | Opens safely, size = 0, modules skip gracefully | `[PENDING]` | `[PENDING]` |
| **TC-05** | HexView | `SAMPLE.BMP` at offset `0x00000000` | Displays `42 4D ...` and `BM...` matching HxD | `[PENDING]` | `[PENDING]` |
| **TC-06** | Scanner | Multi-format image (BMP/JPG/PDF/PNG/ZIP) | C and MASM detect all 5 at identical offsets | `[PENDING]` | `[PENDING]` |
| **TC-07** | Scanner | Signature spanning bytes 4,094–4,097 | Detected once at exact offset via overlap window | `[PENDING]` | `[PENDING]` |
| **TC-08** | Scanner | Random binary noise (64 KB) | 0 false signatures detected | `[PENDING]` | `[PENDING]` |
| **TC-09** | Carving | Valid embedded BMP, JPEG, PDF | All 3 extracted to `RECOVER\`, open cleanly | `[PENDING]` | `[PENDING]` |
| **TC-10** | Carving | Truncated JPEG (missing `FF D9`) | Candidate logged, rejected by validator | `[PENDING]` | `[PENDING]` |
| **TC-11** | Carving | Corrupted BMP (`bfSize` > image size) | Candidate logged, rejected by validator | `[PENDING]` | `[PENDING]` |
| **TC-12** | Integrity | ASCII `"123456789"` | C and MASM both return `0xBB3D` | `[PENDING]` | `[PENDING]` |
| **TC-13** | Integrity | `SAMPLE.IMG` vs `MODIFIED.IMG` (1-bit flip) | Different CRC-16 values; mismatch flagged | `[PENDING]` | `[PENDING]` |
| **TC-14** | FAT12/16 | `FAT12.IMG` (1.44 MB floppy image) | Classified as FAT12 via cluster count | `[PENDING]` | `[PENDING]` |
| **TC-15** | FAT12/16 | `FAT16.IMG` with deleted file | Classified as FAT16; `0xE5` entry + cluster shown | `[PENDING]` | `[PENDING]` |
| **TC-16** | FAT12/16 | Non-FAT binary file | Rejects invalid boot signature gracefully | `[PENDING]` | `[PENDING]` |
| **TC-17** | Preservation | Full workflow on `SAMPLE.IMG` | Pre-run and post-run CRC-16/SHA-256 identical | `[PENDING]` | `[PENDING]` |

---

## Section 12 – Performance Evaluation

* **Scope:** Compare C vs. 8086 MASM for (1) Signature Scanning and (2) CRC-16/ARC.
* **Methodology:** Use fixed DOSBox CPU cycles (e.g., `cycles=fixed 10000`) and identical input buffers (e.g., 64 KB repeated 20 times = 1.28 MB total processed) so execution spans multiple BIOS timer ticks (`0x0040:0x006C`, ~18.2 ticks/sec).
* **Metrics Recorded:** Dataset size, bytes processed, elapsed ticks/seconds, detected signatures, and validated recoveries.
* **Interpretation Rule:** Do **not** assume MASM is always faster. Analyze results honestly considering DOSBox dynamic/normal core emulation, Turbo C 3.0 optimization flags, and call overhead.

---

## Section 13 – Risk Management

| Risk | Prob. | Impact | Prevention | Mitigation | Owner |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **R-01:** C/MASM OMF linker incompatibility | Med | High | Run Milestone 1 in Week 2 before writing modules. | Avoid `/ZI`; test `TLINK` vs `LINK` switches. | M1, M3 |
| **R-02:** Calling convention / stack corruption | Med | High | Lock `SMALL` model + `cdecl` + `/c /Cx /Zm` in `ASMAPI.H`. | Inspect with Turbo Debugger (`TD.EXE`). | M3, M5 |
| **R-03:** 64 KB `DGROUP` segment overflow | High | High | Share one 4 KB I/O buffer; avoid large static arrays. | Move buffers to `malloc()` or switch to `MEDIUM`. | M1, M2 |
| **R-04:** 16-bit integer overflow on file offsets | Med | High | Enforce `DWORD` (`unsigned long`) for all offsets/sizes. | Code review all `fseek`/`ftell` calls. | M2, M4 |
| **R-05:** False file carving / bad boundaries | High | Med | Require format-specific header/footer validation. | Log rejected candidates; cap `MAX_CARVE_SIZE`. | M4 |
| **R-06:** Fragmented files fail recovery | High | Low | Explicitly scope v1.0 to contiguous files only. | Document limitation in UI, report, and viva. | M4, M6 |
| **R-07:** FAT12 12-bit nibble unpacking bugs | Med | Med | Test against known Python-generated FAT12 images. | Cross-verify cluster chains with HxD. | M6 |
| **R-08:** Late integration conflicts (Week 8) | Med | High | Freeze headers in Week 2; weekly integration builds. | Drop non-MVP stretch items (PNG/ZIP carving). | M1 |

---

## Section 14 – Security and Forensic Integrity

* **Read-Only Evidence Handling:** `EVIDENCE.C` exclusively uses `fopen(path, "rb")`. No module may open the source evidence for writing.
* **Isolated Output Directories:** Carved files go strictly to `RECOVER\`; reports go strictly to `REPORTS\`.
* **Honest Reporting:** Distinguish clearly between *Signature Detected*, *Candidate Identified*, *Structurally Validated*, and *Successfully Recovered*.
* **CRC-16 Limitation:** CRC-16/ARC detects accidental corruption/modification only. It is **not** cryptographically secure and cannot prove authenticity or resist intentional tampering. Optional host-side SHA-256 verification may be shown alongside it during demonstration.
* **Academic Disclaimer:** FORENSIX is an educational prototype running in an emulator (DOSBox); it does not claim production forensic soundness or legal admissibility.

---

## Section 15 – Final Demonstration Plan

1. Launch `FORENSIX.EXE` inside DOSBox.
2. **Option 1:** Load `..\TESTDATA\SAMPLE.IMG` and display filename + 32-bit byte size.
3. **Option 2:** Inspect offset `0x00000000` in Hex/ASCII viewer.
4. **Option 3:** Run the 8086 MASM Signature Scanner; show detected BMP, JPEG, PDF offsets.
5. **Option 4:** Run File Recovery; show validated files extracted to `RECOVER\` and any corrupted candidate rejected.
6. Verify recovered files open cleanly on the Windows host.
7. **Option 5:** Compute CRC-16/ARC of `SAMPLE.IMG` (MASM vs. C) and demonstrate mismatch detection on `MODIFIED.IMG`.
8. **Option 6:** Load `FAT16.IMG`, display BPB/FAT16 classification, root directory, and deleted `0xE5` candidate.
9. **Option 7:** Generate `REPORTS\REPORT01.TXT` and display its contents.
10. Verify `SAMPLE.IMG` pre-run and post-run checksums are identical.

*(Illustrative Menu Output Only)*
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
Select option: _
```

---

## Section 16 – Documentation and Submission Deliverables

* Source code (`SRC\*.C`, `INCLUDE\*.H`) and 8086 Assembly (`ASM\*.ASM`)
* Compiled 16-bit DOS executable (`BUILD\FORENSIX.EXE`) and `BUILD.BAT`
* Controlled test datasets (`TESTDATA\*.IMG`) and Python generator script
* Completed Test Matrix (`DOCS\testing.md`) and Performance Benchmark Report
* Academic Project Report, Architecture Diagrams, Flowcharts, User Manual (`DOCS\user_manual.md`)
* Presentation slides, Demonstration Script, and Git Repository with tagged `v1.0` release

---

## Section 17 – Future Enhancements (Post-v1.0)

* PNG chunk-by-chunk (`IHDR`..`IEND`) and ZIP local-header carving.
* Automated cluster-chain recovery for contiguous deleted FAT12/FAT16 files.
* Migration to `MEDIUM` memory model if code exceeds 64 KB.
* Support for FAT32 and extended partition tables (MBR).
* Porting the C/Assembly core to 32-bit protected mode (DJGPP/NASM) with SHA-256 support.

---

## Project Progress Tracker

### Completed (v1.0 Release — Verified in DOSBox Staging 0.83.0)
- [x] Project architecture, DOS 8.3 naming audit, and `SMALL` memory model lock.
- [x] Six-member responsibility matrix and 10-week schedule defined.
- [x] Core documentation baseline (`DOCS/*.md`) and `plan.md` created.
- [x] **Week 1:** Install and verify DOSBox Staging 0.83.0, Turbo C++ 3.00, and Microsoft MASM 6.11 (`C:\MASM\ML.EXE`, `/c /Cx /Zm`).
- [x] **Week 2 (Milestone 1 — Hard Gate):** Compile, link, and run `ADD86.ASM` + `TEST.C` in DOSBox (`STATUS: PASS`, `v0.1-milestone1`).
- [x] Freeze `INCLUDE\FORENSIC.H` and `INCLUDE\ASMAPI.H` in Git.
- [x] Implement Module 1 (`EVIDENCE.C`) and Module 2 (`HEXVIEW.C`) — 8/8 & 8/8 unit tests passed.
- [x] Implement Module 3 (`SIGSCAN.C`, `SCANNER.ASM`, `BITOPS.ASM`) — 5/5 passed, 100% C/MASM parity.
- [x] Implement Module 4 (`CARVING.C` for BMP, JPEG, PDF) — 8/8 passed, byte-for-byte verified.
- [x] Implement Module 5 (`CRCMGR.C`, `CRC16.ASM`) — 6/6 passed, `"123456789"` == `0xBB3D`.
- [x] Implement Module 6 (`FAT16.C` for FAT12/FAT16) — 8/8 passed, cluster-count rule & `0xE5` verified.
- [x] Implement Module 7 (`REPORTER.C`) and Module 8 (`MAIN.C`, `MENU.C`, `BUILD.BAT` + `BUILD\LINK.RSP`) — full `BUILD\FORENSIX.EXE` (`37,748` B, `_TEXT`=24.2 KB, `DGROUP`=37.7 KB, 0 warnings/errors).
- [x] Execute full 20-case Test Matrix (`20/20 PASS`), `TESTDATA\DEMO.IMG` E2E verification, 10/10 SHA-256 preservation proof, and C vs. 8086 MASM benchmarks (`BUILD\BENCH.EXE`: `9.74x` / `6.21x` scan, `2.08x` CRC-16).
- [x] Complete 12-step Live Demonstration Guide (`DOCS\DEMO_GUIDE.md`), synchronize all docs, verify clean scratch build, and freeze `v1.0-release`.

### Blocked / Open Issues
- None (0 blockers for v1.0).
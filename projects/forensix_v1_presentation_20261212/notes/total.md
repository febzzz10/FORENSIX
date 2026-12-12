# 01_title

Good morning, everyone. Today our six-member team — Febin Baiju, Gadha Anil, Emilia Gino, Felix Abraham, Gauri Nandana, and Gautham Krishna — presents FORENSIX version 1.0, a genuine 16-bit real-mode MS-DOS digital forensics and file carving executable. Built from scratch with Turbo C++ 3.00, Microsoft MASM 6.11 targeting pure 8086 assembly, and Turbo Link 5.0, the entire forensic engine compiles into a single 37,748-byte binary running inside DOSBox Staging 0.83.0 under the strict 64-kilobyte SMALL memory model. Let us begin by looking at why building forensics at this low level matters.

---

# 02_problem

In real cybersecurity investigations, analysts routinely encounter raw disk images or corrupted media where filesystem tables are damaged or deleted, making byte-level inspection essential. Modern suites like Autopsy, FTK, and Scalpel are powerful, yet their high-level interfaces hide memory layout, pattern scanning, and bitwise integrity logic behind a black box. At the same time, very few academic projects demonstrate real production-style cdecl integration between ANSI C89 and pure 8086 assembly kernels. Working inside 16-bit real-mode DOS forces us to solve hard systems constraints: data segments cap at 64 kilobytes so multi-megabyte images cannot load into RAM, and naive carvers often mutate source evidence or report raw magic-byte hits without structural validation. Our goal with FORENSIX was to expose every byte, register, and 64-kilobyte limit cleanly while maintaining strict read-only preservation.

---

# 03_overview

FORENSIX.EXE answers those challenges in a verified 37.7-kilobyte zero-warning executable that passed all 20 DOSBox test cases, preserved 100 percent of source evidence SHA-256 hashes across all 10 fixtures, and achieved up to a 9.74-times assembly speedup. Its four core capabilities cover the full static triage workflow. First, EVIDENCE.C and HEXVIEW.C provide a single read-only binary gateway with 32-bit file offsets, 4-kilobyte chunk streaming, and a 77-column hex and ASCII pager. Second, SCANNER.ASM, BITOPS.ASM, and SIGSCAN.C use hardware 8086 string instructions to detect BMP, JPEG, PDF, PNG, and ZIP headers across chunk seams. Third, CARVING.C structurally validates BMP headers, JPEG end-of-image markers, and PDF trailers before writing contiguous payloads to an isolated RECOVER directory. Finally, CRC16.ASM, FAT16.C, and REPORTER.C deliver register-level CRC-16/ARC corruption checks, FAT12 and FAT16 deleted-entry triage, and timestamped plain-text forensic reports.

---

# 04_architecture

To keep the codebase clean and maintainable across six engineers, we organized FORENSIX into four modular layers. Layer 1 handles DOS menu control and reporting in MAIN.C, MENU.C, and REPORTER.C. Layer 2 implements the five forensic analysis engines in ANSI C89: HEXVIEW, SIGSCAN, CARVING, CRCMGR, and FAT16. Those engines branch down to Layer 3, our single read-only 4-kilobyte evidence gateway in EVIDENCE.C, and Layer 4, our pure 8086 MASM 6.11 kernels in SCANNER.ASM, CRC16.ASM, and BITOPS.ASM. The C-to-MASM bridge follows four strict ABI rules under the SMALL memory model: code and data live in single 64-kilobyte segments with 16-bit near pointers; arguments push right-to-left at BP plus 4 under cdecl with caller cleanup and return values in AX; MASM exports underscore-prefixed symbols with case-preserving /Cx; and every kernel strictly preserves BP, SI, DI, segment registers, and the Direction Flag while using AX through DX as scratch registers.

---

# 05_toolchain

Moving from architecture to how the binary is built, BUILD.BAT orchestrates an authentic 1990s 16-bit DOS pipeline inside DOSBox Staging 0.83.0. On the upper track, Turbo C++ 3.00 compiles all nine ANSI C89 source modules with the -ms SMALL model flag and -w all-warnings enabled, achieving zero warnings and zero errors. On the lower track, Microsoft MASM 6.11 assembles our three pure 8086 kernels using /c /Cx /Zm into 16-bit OMF object files. Both tracks merge inside Turbo Link 5.0 through a response file, @BUILD\LINK.RSP, which bypasses MS-DOS's strict 127-character command-line limit to emit the 37,748-byte FORENSIX.EXE binary alongside FORENSIX.MAP. An external Python 3 utility, GEN_DATA.PY, generates our 10 deterministic test fixtures on the host and is never invoked by the DOS executable itself.

---

# 06_carving

Let us trace what happens byte by byte during file carving and sector scanning. FORENSIX opens the raw disk image strictly read-only and streams it in 4,096-byte chunks bridged by a 16-byte sliding overlap window, guaranteeing that signatures straddling chunk boundaries — such as offsets 0x0FFC and 0x1FFE — are never split or missed. SCANNER.ASM runs hardware REPNE SCASB to locate candidate magic bytes for BMP, JPEG, and PDF. Crucially, FORENSIX never trusts a raw signature hit alone. CARVING.C validates the full 54-byte BMP header and DIB structure, scans chunked JPEG streams for the FF D9 end-of-image marker, and verifies PDF trailers through %%EOF before writing to RECOVER. On our master DEMO.IMG fixture, this cleanly rejects the false-positive ASCII letters BM inside the FAT root-directory entry CASE01 BMP at offset 0x0628 as CARVE_INVALID_HDR, while recovering the real 246-byte BMP, 138-byte JPEG, and deleted 276-byte PDF byte-for-byte identically.

---

# 07_optimizations

Operating inside 16-bit real-mode DOS also gave us measurable low-level optimization wins. From FORENSIX.MAP, our entire code segment uses 24,207 bytes, or 36.9 percent of the 64-kilobyte limit, while DGROUP uses 37,746 bytes, or 57.6 percent, leaving over 27 kilobytes of free headroom because 4-kilobyte chunk buffers sit statically in DGROUP instead of risking 4-kilobyte DOS stack overflow. On the compute side, our BENCH.EXE benchmark verifies 100 percent C-versus-MASM output parity before timing over identical 4,096-byte buffers using the 18.2-hertz DOS BIOS tick counter. SCANNER.ASM achieves a 9.74-times speedup on no-match scans at 4,046 kilobytes per second and 6.21-times on multi-hit scans by replacing Turbo C indexed loops with hardware REPNE SCASB and REPE CMPSB. CRC16.ASM achieves a 2.08-times speedup by holding the accumulator, polynomial 0xA001, pointer, and bit counters entirely in CPU registers and branching directly on the Carry Flag via SHR AX, 1 and JNC. While absolute kilobyte-per-second figures reflect DOSBox emulation throughput rather than 1981 silicon, the architectural advantage of string instructions and register residency is clear.

---

# 08_interface

Here is how an investigator interacts with FORENSIX.EXE inside the 80-by-25 MS-DOS console. The main menu presents eight linear options covering Evidence Management, the Hexadecimal Analyzer, the MASM Signature Scanner, Contiguous File Recovery, CRC-16/ARC Integrity, FAT12 and FAT16 Analysis, Forensic Reporting, and Exit. Strict guard rails block options 2 through 7 until an image is loaded in read-only mode, and switching or closing an image resets all cached session results automatically. Walking through DEMO.IMG loads the 131,072-byte FAT12 image with CRC 0x9836, rejects the false-positive BM hit, carves all three valid payloads, flags deleted entry ?ECRET.PDF on a free cluster versus ?VERWRT.BIN on an overwritten cluster, and writes a six-section report to REPORTS\DEMO_RPT.TXT. For live demonstrations, our optional v1.1-gui desktop workbench also bridges clicks directly to the real 16-bit DOSBox executable.

---

# 09_challenges

Delivering a clean 16-bit hybrid build surfaced four concrete engineering hurdles. First, linking 12 object modules on a single command line hit MS-DOS's 127-character limit and truncated silently; we solved this deterministically with Turbo Link 5.0's response file @BUILD\LINK.RSP. Second, 16-bit integers cap at 65,535 bytes and large buffers overflow the DOS stack; we solved both with static 4-kilobyte DGROUP buffers and 32-bit unsigned long file offsets via fseek and ftell. Third, raw signatures split across 4-kilobyte seams and ASCII filenames like CASE01 BMP triggered false positives; our 16-byte sliding overlap window and strict structural header-and-footer checks eliminated both failure modes. Fourth, boot-sector ASCII labels such as FAT12 can be misleading on FAT16 volumes; FAT16.C ignores the label string and enforces Microsoft's strict cluster-count rule below and above 4,085 clusters.

---

# 10_future

We also want to be transparent about our honest v1.0 boundaries and where FORENSIX can grow next. Today, v1.0 operates exclusively on static read-only images, carves contiguous BMP, JPEG, and PDF files, and uses CRC-16/ARC strictly for accidental corruption detection rather than cryptographic authentication. Building on our modular architecture, future technical iterations can add PNG, ZIP, and DOCX carvers with fragmented cluster-chain reassembly, upgrade integrity verification to cryptographic SHA-256 chain-of-custody hashing with hardware write-blocker support, port the engine to 32-bit and 64-bit FAT32, NTFS, and ext4 volumes, and enrich the desktop workbench with cluster heatmaps. Even as v1.0 stands today, it already serves as a transparent cybersecurity and architecture teaching lab, a 37.7-kilobyte triage blueprint for legacy or embedded storage, and a deterministic 10-fixture training bench for incident-response drills.

---

# 11_team

To close, FORENSIX v1.0 was a true six-member engineering effort with clear module ownership across every layer. Febin Baiju led project integration, MAIN.C, MENU.C, REPORTER.C, BUILD.BAT, and @LINK.RSP. Gadha Anil built the read-only EVIDENCE.C gateway and 77-column HEXVIEW.C analyzer. Emilia Gino authored SCANNER.ASM, BITOPS.ASM, and SIGSCAN.C for our 9.74-times signature scanner. Felix Abraham implemented structural BMP, JPEG, and PDF validation and isolated RECOVER streaming in CARVING.C. Gauri Nandana built the register-level CRC16.ASM kernel and CRCMGR.C parity suite. And Gautham Krishna engineered FAT16.C BPB and deleted-entry analysis alongside the 20-case test suite and SHA-256 evidence preservation proof. Together we delivered a zero-warning 37.7-kilobyte 16-bit forensic executable with 20 out of 20 tests passed and 100 percent evidence preservation. Thank you — we are ready for our live DOSBox demonstration and your questions.

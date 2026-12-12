<!-- ppt-master-schema: design-spec/v1 -->
# FORENSIX v1.0 - Design Spec

## I. Project Information

| Item | Value |
| --- | --- |
| Project Name | FORENSIX v1.0 |
| Canvas Format | PPT 16:9 (`1280 × 720`) |
| Page Count | 11 |
| Primary Language | en-US |
| Target Audience | Computer science faculty, viva examiners, and technical peers evaluating a 16-bit systems engineering and digital forensics project. |
| Communication Intent | Explain the motivation, hybrid Turbo C++ 3.00 and .8086 MASM 6.11 architecture, build pipeline, file carving mechanics, low-level 16-bit optimizations, DOS CLI workflow, challenges, and 6-member team contributions of FORENSIX v1.0, backed by verified test and benchmark evidence. |
| Desired Audience Outcome | Evaluators understand how FORENSIX.EXE performs read-only forensic analysis and structurally validated file carving within 64 KB 16-bit DOS segment limits, trust the verified 20/20 test suite and 2.08x-9.74x MASM speedups, and recognize clear 6-member team ownership. |
| Core Message / Ask / Action | FORENSIX v1.0 demonstrates that authentic, read-only digital forensics and file carving can run cleanly in a 37.7 KB 16-bit DOS executable by uniting Turbo C++ 3.00 modules with pure .8086 MASM 6.11 kernels. |
| Delivery Context | Primary: 10-15 minute live presenter-led project viva and technical defense (11 slides, 6-member team). Secondary: post-viva review deck with concise slides and detailed speaker notes. |
| Artifact Afterlife | Academic defense presentation, project archive, and technical portfolio showcase with speaker notes. |
| Reading Mode | balanced |
| Content Strategy | Balanced default: faithful to the user's 11-slide structure and grounded strictly in verified FORENSIX v1.0 repository documentation and benchmarks. |
| Design Style | Forensic Terminal Lab — dark-tech cybersecurity & digital forensics aesthetic with sharp cyan/amber highlights and retro-terminal monospace accents. |
| AI Image Acquisition Path | host-native |
| Generation Mode | continuous |
| Spec Refinement | disabled |
| Speaker Notes | enabled — explicit user instruction |
| Custom Animations | disabled — final Stage-2 proactive policy |
| Narration Audio | disabled — final Stage-2 proactive policy |
| Created Date | 2026-12-12 |

## II. Canvas Specification

| Property | Value |
| --- | --- |
| Format | PPT 16:9 |
| Dimensions | 1280 × 720 |
| viewBox | `0 0 1280 720` |
| Margins | 48px left/right, 40px top/bottom |
| Content Area | `x=48..1232` (1184px), `y=40..680` (640px) |

## III. Visual Theme

### Theme Style

- **Mode**: custom
- **Mode References**: instructional
- **Mode Behavior**: Decompose FORENSIX v1.0 step-by-step across the confirmed 11-slide defense arc — from forensic motivation and modular architecture through build pipeline, byte-level carving mechanics, 16-bit optimization proof, live CLI workflow, engineering challenges, future scope, and 6-member team ownership — keeping every slide scannable with max 4-5 concise bullets and verified quantitative evidence.
- **Visual style**: custom
- **Visual Style References**: dark-tech
- **Visual Style Behavior**: Deep charcoal-navy canvas (`#0B111B`) with elevated dark-slate panels (`#131C2B`), sharp geometric framing, thin 1px divider borders (`#1E2D42`), corner terminal bracket accents, localized luminous cyan (`#00D4FF`) and amber (`#F59E0B`) highlights for active data paths and hero metrics, and monospace (`Consolas`) tags for offsets, registers, and CLI tokens.
- **Theme**: Forensic Terminal Lab — subtle retro-DOS terminal corner brackets and monospace section indices (`[01]`–`[11]`) recur across slides to unify the 16-bit heritage with modern digital forensics precision.
- **Tone**: Technical, authoritative, transparent about engineering scope and limitations.

### Color Scheme

| Role | HEX | Purpose |
| --- | --- | --- |
| Background | #0B111B | Primary deep charcoal-navy slide canvas |
| Secondary background | #131C2B | Elevated card surfaces, terminal frames, callout panels |
| Primary | #00D4FF | Sharp cyan for key highlights, active nodes, primary metrics |
| Accent | #F59E0B | Warm amber for assembly speedups, warnings, badges, key callouts |
| Secondary accent | #14B8A6 | Forensic teal for verified PASS states and secondary data series |
| Body text | #E6EDF3 | High-contrast off-white primary text |
| Secondary text | #94A3B8 | Muted slate for subtitles, captions, annotations, footers |
| Divider | #1E2D42 | Crisp structural hairlines and panel borders |

### AI Image Strategy

- **Image Rendering**: custom
- **Image Rendering References**: digital-dashboard, blueprint
- **Image Rendering Behavior**: Sleek dark cybersecurity technical illustration combining digital-dashboard UI precision with crisp blueprint schematic linework on a deep charcoal-navy `#0B111B` field. Uses uniform glowing cyan `#00D4FF` primary lines, warm amber `#F59E0B` active-path highlights, subtle dark-slate `#131C2B` module blocks, faint blueprint gridlines, and strictly minimal, short, high-contrast labels so every diagram reads cleanly on a projector.
- **Visual**: Dark charcoal-navy `#0B111B` technical schematics and retro-DOS forensic artwork with sharp cyan/amber vector precision and minimal high-contrast labels.
- **Mood**: Precision digital forensics workbench meets classic 16-bit systems engineering blueprint.

## IV. Typography System

### Font Plan

| Role | Character (Reference) | Primary | English if non-English | Fallback tail |
| --- | --- | --- | --- | --- |
| Title | Clean geometric sans-serif | Segoe UI | | sans-serif |
| Body | Clean readable sans-serif | Segoe UI | | sans-serif |
| Code | Technical retro-terminal monospace | Consolas | | monospace |

- **Title stack**: Segoe UI, sans-serif
- **Body stack**: Segoe UI, sans-serif
- **Code stack**: Consolas, monospace
- **Role rationale**: `Code` (`Consolas`) carries recurring hex offsets, DOS commands, assembly mnemonics, file names, and slide section indices.

### Font Size Hierarchy

| Purpose | Anchor Size (px) |
| --- | ---: |
| Hero | 56 |
| Title | 40 |
| Subtitle | 26 |
| Lead | 24 |
| Body | 22 |
| Annotation | 16 |
| Footnote | 14 |

## V. Layout Principles

### Deck-wide Direction

- **Hierarchy direction**: Top-left terminal kicker and crisp slide title anchor each slide, followed by dominant visual/diagram or split evidence zones, resolving into concise 4-5 point takeaways.
- **Composition tendency**: Alternate visual-led Nano Banana showcase pages (Slides 1, 4, 5, 6) with structured two-column, metric-driven, and terminal-mockup pages (Slides 2, 3, 7, 8, 9, 10, 11) so no two adjacent slides repeat the same layout.
- **Cross-page continuity**: Consistent top-left monospace index (`[02/11]`), thin cyan/amber hairline accent bar, and unobtrusive bottom footer (`FORENSIX v1.0 · 16-Bit DOS Forensic Engine`).
- **Spacing posture**: Variable by page rhythm — generous breathing space around the 4 Nano Banana visuals, crisp structured density on benchmark, CLI, and team slides.
- **Spacing anchors**: page margin 48px, block gap 24px, column gutter 28px, corner radius 6px, body leading 30px.

## VI. Icon Usage Specification

- **Primary bundled library**: tabler-outline
- **Stroke Width**: 2

| Icon Path | Suitable Scenarios |
| --- | --- |
| tabler-outline/shield-lock | Read-only evidence protection, integrity |
| tabler-outline/cpu | 8086 processor, MASM kernels, registers |
| tabler-outline/terminal-2 | DOS CLI, 80x25 console, build scripts |
| tabler-outline/file-search | Signature scanning, file carving |
| tabler-outline/binary | Raw hex dumps, byte streams, offsets |
| tabler-outline/database | Disk images, FAT12/FAT16 structures |
| tabler-outline/alert-triangle | Engineering challenges, constraints, limitations |
| tabler-outline/rocket | Future scope, roadmap |
| tabler-outline/users | 6-member team ownership |
| tabler-outline/check | Verified test passes, preservation proof |
| tabler-outline/code | Turbo C++ 3.00 source modules |
| tabler-outline/bolt | Assembly speedups, optimization |
| tabler-outline/lock | Write-protection, SHA-256 preservation |
| tabler-outline/layers-linked | Modular 4-layer architecture, linking |

## VII. Visualization Reference List

| Page | Family | Template | Usage |
| --- | --- | --- | --- |
| P07 | chart | horizontal_bar_chart | Compare verified C vs. 8086 MASM speedup factors across three benchmark workloads |

## VIII. Image Resource List

| Filename | Dimensions | Ratio | Purpose | Type | Image pattern | Crop Policy | Acquire Via | Status | Reference | text_policy | page_role |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| p01_cover.jpg | 1280x720 | 16:9 | Cover visual blending 16-bit DOS terminal aesthetics with modern digital forensics | Hero visual | Full-bleed dark backdrop with quiet left zone for title and team block | adaptive | ai | Generated | Sleek dark forensic cover artwork on #0B111B blending a glowing 16-bit DOS CRT hex terminal grid, binary sector rings, and stylized 8086 silicon circuit traces on the right half; clean dark negative space on the left half for crisp native typography; sharp cyan #00D4FF and warm amber #F59E0B accents; zero embedded text. | none | hero_page |
| p04_architecture.jpg | 1024x576 | 16:9 | Technical architecture diagram showing Turbo C++ 3.00 layers calling .8086 MASM kernels | Technical diagram | Dominant visual stage paired with concise layer bullets | no-crop | ai | Generated | Clean dark cybersecurity technical architecture diagram on #0B111B showing four stacked modular tiers: Layer 1 Control (MAIN.C, MENU.C, REPORTER.C), Layer 2 Engines (HEXVIEW, SIGSCAN, CARVING, CRCMGR, FAT16), branching down to Layer 3 Evidence Gateway (EVIDENCE.C Read-Only 4KB) and Layer 4 8086 MASM Kernels (SCANNER.ASM, CRC16.ASM, BITOPS.ASM) connected via a highlighted amber cdecl ABI bridge; crisp cyan borders, minimal short high-contrast monospace labels only. | embedded | local |
| p05_build_pipeline.jpg | 1152x512 | 9:4 | Build pipeline graphic connecting Turbo C++ 3.00, MASM 6.11, and Turbo Link 5.0 into FORENSIX.EXE | Technical diagram | Wide horizontal pipeline banner above concise build facts | no-crop | ai | Generated | Clean horizontal left-to-right build pipeline graphic on #0B111B: two parallel input tracks — top track SRC/*.C (9 files) into Turbo C++ 3.00 (-ms -w) -> .OBJ, bottom track ASM/*.ASM (3 files) into MASM 6.11 (/c /Cx /Zm) -> .OBJ — merging into Turbo Link 5.0 (@LINK.RSP) and outputting a highlighted amber binary module FORENSIX.EXE (37.7 KB); sleek dark blueprint/dashboard style, glowing cyan/amber arrows, minimal short high-contrast labels. | embedded | local |
| p06_carving_flow.jpg | 1152x512 | 9:4 | Step-by-step diagram of raw byte/sector scanning and file carving with header/footer matching | Technical diagram | Wide horizontal process flow paired with validation outcomes | no-crop | ai | Generated | Clean 5-stage horizontal forensic file carving diagram on #0B111B: (1) Raw Disk Image -> (2) 4KB Chunk + 16B Overlap -> (3) 8086 MASM Scan (REPNE SCASB) -> (4) Header/Footer Match (BMP 42 4D, JPG FF D8..FF D9, PDF %PDF..%%EOF) -> (5) Structural Validate & RECOVER/ Output (amber reject branch for false positives); crisp cyan/amber accents, minimal short high-contrast labels. | embedded | local |

## IX. Content Outline

### Part 1: Opening & Motivation

#### Slide 01 - Title Slide
- **Audience move**: Curiosity → immediate clarity on FORENSIX v1.0's identity, 16-bit hybrid stack, and 6-member team.
- **Relationships**: Project identity (parent) → subtitle, toolchain badge, and 6-member team roster (membership).
- **Composition**: Full-bleed dark Nano Banana cover artwork with left-anchored high-contrast title, tagline, toolchain strip, and compact 6-member team grid.
- **Title**: FORENSIX v1.0
- **Core message**: A 16-bit MS-DOS digital forensics and file carving executable built with Turbo C++ 3.00, Microsoft MASM 6.11, and Turbo Link 5.0.
- **Cover impact**: Binding hook — "16-Bit Real-Mode Digital Forensics & File Carving Engine (37.7 KB FORENSIX.EXE)"; adaptable left-anchored overlay over full-bleed retro-DOS/forensics hero visual.
- **Content**:
  - Tagline: Hybrid C & Pure .8086 Assembly Digital Forensics and File Recovery Engine
  - Toolchain badge: Turbo C++ 3.00 (`-ms -w`) · Microsoft MASM 6.11 (`.8086`) · Turbo Link 5.0 · DOSBox Staging 0.83.0
  - Team (6 Members): Febin Baiju (Project Lead & Integration), Gadha Anil, Emilia Gino, Felix Abraham, Gauri Nandana, Gautham Krishna
- **Images**: `p01_cover.jpg` (full-bleed hero backdrop)

#### Slide 02 - Problem Statement & Motivation
- **Audience move**: Sees forensics as a high-level GUI black box → appreciates why low-level 16-bit byte-stream forensics matters.
- **Relationships**: Four industry/educational gaps (contrast) → FORENSIX engineering motivation (link).
- **Composition**: Left narrative callout framing the forensic black-box problem paired with four crisp dark-slate problem cards on the right.
- **Title**: Problem Statement & Motivation
- **Core message**: Modern forensic suites hide byte-level mechanics; FORENSIX exposes raw evidence parsing, carving, and hardware constraints at the 16-bit metal.
- **Content**:
  - Black-box abstraction gap: Commercial suites (Autopsy, FTK, Scalpel) hide memory layout, pattern matching, and bitwise integrity logic.
  - Missing hybrid C/ASM practice: Few real-world systems demonstrate production `cdecl` ABI integration between C89 and pure `.8086` assembly.
  - Severe 16-bit memory limits: Real-mode DOS restricts code and data to 64 KB segments—multi-MB images cannot fit in RAM.
  - Preservation & validation risks: Naive carvers overwrite source evidence or mistake raw magic-byte hits for valid recovered files.

#### Slide 03 - Project Overview
- **Audience move**: Understands the problem → grasps FORENSIX.EXE's concrete capabilities and verified engineering guarantees.
- **Relationships**: Core forensic capabilities (membership) + verified build & test proof strip (link).
- **Composition**: Top verified KPI strip (`37.7 KB` EXE · `20/20` Tests · `100%` SHA-256 Preserved · `9.74x` Peak Speedup) above a 2×2 grid of core forensic capabilities.
- **Title**: Project Overview — Core Capabilities
- **Core message**: FORENSIX.EXE packs read-only hex analysis, MASM signature scanning, validated file carving, CRC-16/ARC integrity, and FAT12/16 recovery into 37.7 KB.
- **Content**:
  - Read-Only Evidence & Hex Analyzer: Single `"rb"` gateway (`EVIDENCE.C`) with 32-bit offsets, 4 KB streaming, and 77-col hex/ASCII pager.
  - 8086 MASM Signature Scanner: Hardware-accelerated `SCANNER.ASM` detects BMP, JPEG, PDF, PNG, and ZIP across chunk boundaries.
  - Validated Contiguous Carving: Structurally verifies BMP headers, JPEG `FF D9`, and PDF `%%EOF` before writing to isolated `RECOVER\`.
  - Integrity & FAT12/16 Forensics: `CRC16.ASM` (`0xA001`) corruption checks plus FAT12/16 BPB parsing and deleted `0xE5` triage.

### Part 2: Architecture, Build & Core Mechanics

#### Slide 04 - System Architecture
- **Audience move**: Knows what FORENSIX does → sees exactly how Turbo C++ 3.00 frontend layers bridge cleanly into `.8086` MASM kernels.
- **Relationships**: Layer 1 Control → Layer 2 Forensic Engines → Layer 3 Evidence Gateway & Layer 4 8086 MASM Kernels (parent + order + link via `cdecl`).
- **Composition**: Dominant Nano Banana architecture diagram on the left (65% width) paired with 4 crisp C-to-MASM ABI contract callouts on the right.
- **Title**: System Architecture — Hybrid C & .8086 MASM
- **Core message**: Four modular layers isolate DOS I/O and control in Turbo C++ 3.00 while delegating hot byte-loops to pure `.8086` MASM kernels via `cdecl`.
- **Content**:
  - 4-Layer Modular Split: Presentation (`MAIN/MENU/REPORTER`), Analysis (`HEX/SIG/CARVE/CRC/FAT16`), Gateway (`EVIDENCE.C`), and MASM Core (`SCANNER/CRC16/BITOPS`).
  - Strict `SMALL` Model ABI: Single 64 KB `CS` + 64 KB `DGROUP` (`DS = SS`); all C↔ASM pointers are 16-bit near pointers.
  - `cdecl` Stack Contract: Right-to-left args at `[BP+4..]`, caller cleanup (`RET`), 16-bit return in `AX`, 32-bit in `DX:AX`.
  - Register Discipline: MASM preserves `BP, SI, DI, DS, ES, SS, SP`, and `CLD`; uses `AX, BX, CX, DX` as scratch.
- **Images**: `p04_architecture.jpg` (dominant technical architecture diagram)

#### Slide 05 - Toolchain & Build Pipeline
- **Audience move**: Understands the runtime layers → sees how authentic 1990s 16-bit DOS tools compile and link `FORENSIX.EXE` cleanly with zero warnings.
- **Relationships**: Parallel C & ASM compilation tracks (order) → `@BUILD\LINK.RSP` & Turbo Link 5.0 merge (link) → `FORENSIX.EXE` & `FORENSIX.MAP` (order).
- **Composition**: Full-width Nano Banana build pipeline graphic on top paired with a 3-column toolchain breakdown strip below.
- **Title**: Toolchain & 16-Bit Build Pipeline
- **Core message**: `BUILD.BAT` orchestrates MASM 6.11, Turbo C++ 3.00, and Turbo Link 5.0 via `@BUILD\LINK.RSP` to produce a zero-warning 37,748-byte DOS binary.
- **Content**:
  - Microsoft MASM 6.11 (`ML.EXE`): Assembles 3 pure `.8086` kernels with `/c /Cx /Zm` into 16-bit OMF `.OBJ` modules.
  - Turbo C++ 3.00 (`TCC.EXE`): Compiles 9 ANSI C89 modules with `-ms -w` (`SMALL` model, all warnings enabled, 0 warnings/errors).
  - Turbo Link 5.0 (`@BUILD\LINK.RSP`): Response-file linking bypasses the MS-DOS 127-character CLI limit to emit `FORENSIX.EXE` (37,748 B) + `.MAP`.
  - DOSBox Staging 0.83.0 & Fixtures: Authentic real-mode execution; host Python 3 (`GEN_DATA.PY`) builds 10 deterministic test images only.
- **Images**: `p05_build_pipeline.jpg` (wide horizontal build pipeline graphic)

#### Slide 06 - Deep Dive: File Carving & Sector Scanning
- **Audience move**: Sees the build system → traces byte-by-byte how raw disk chunks become verified recovered files while false positives are rejected.
- **Relationships**: Raw Image → 4 KB Chunk + 16 B Overlap → MASM Signature Scan → Header/Footer Validation → Isolated Recovery or Rejection (order + contrast).
- **Composition**: Wide Nano Banana carving pipeline diagram on top paired with two compact evidence callout panels below (Validation Rules vs. `DEMO.IMG` False-Positive Proof).
- **Title**: Deep Dive — File Carving & Sector Scanning
- **Core message**: Chunked 4 KB streaming with 16-byte overlap catches cross-boundary signatures, while structural validation separates real files from false positives.
- **Content**:
  - Cross-Boundary Chunking: Reads 4,096-byte chunks with a 16-byte sliding overlap so signatures at offsets `4092` (`0x0FFC`) and `8190` (`0x1FFE`) never split.
  - Signature-to-Validation Pipeline: Distinguishes raw `Signature Detected` hits from structurally validated BMP (54 B + DIB), JPEG (`FF D8..FF D9`), and PDF (`%PDF..%%EOF`).
  - False-Positive Rejection (`DEMO.IMG`): Rejects ASCII `"BM"` inside FAT directory entry `"CASE01  BMP"` at `0x0628` as `CARVE_INVALID_HDR`.
  - Verified Byte-for-Byte Recovery: Streams intact `REC_0001.BMP` (246 B), `REC_0002.JPG` (138 B), and deleted `REC_0003.PDF` (276 B) into `RECOVER\`.
- **Images**: `p06_carving_flow.jpg` (wide horizontal carving flow diagram)

### Part 3: Performance, Interface & Engineering Reality

#### Slide 07 - Low-Level Optimizations & Benchmarks
- **Audience move**: Understands carving logic → sees hard quantitative proof of 16-bit memory discipline and `2.08x–9.74x` 8086 assembly speedups.
- **Relationships**: 16-bit memory budget (`_TEXT` / `DGROUP` headroom) + C vs. MASM benchmark speedup comparison (contrast).
- **Composition**: Left column showing verified `FORENSIX.MAP` 64 KB segment bars and register-level techniques; right column featuring the `horizontal_bar_chart` of verified `BENCH.EXE` speedups.
- **Title**: Low-Level Optimizations & 8086 Speedups
- **Core message**: Static `DGROUP` allocation leaves >27 KB headroom while `REPNE SCASB` and register-resident CRC loops deliver 2.08× to 9.74× speedups over C.
- **Content**:
  - Tight 64 KB Footprint (`FORENSIX.MAP`): `_TEXT` = 24,207 B (36.9% of 64 KB) · `DGROUP` = 37,746 B (57.6%, >27 KB free); static buffers avoid 4 KB stack overflow.
  - `SCANNER.ASM` (`9.74×` / `6.21×`): Uses 8086 hardware string instructions `REPNE SCASB` + `REPE CMPSB` (~4,046 KB/s vs. 415 KB/s in C).
  - `CRC16.ASM` (`2.08×`): Keeps accumulator (`AX`), poly `0xA001` (`DX`), ptr (`SI`), and counters (`CX`/`BL`) in registers with `SHR AX, 1` → `JNC`.
  - 100% C/MASM Parity: `BENCH.EXE` verifies identical hits and CRC-16 (`0x7FDF`) via BIOS ticks (`18.2 Hz`) before timing.
- **Visualization**: `masm-speedup-chart` (`chart/horizontal_bar_chart`) comparing `9.74x` (Scan No-Match), `6.21x` (Scan Multi-Hit), and `2.08x` (CRC-16/ARC)
- **Native-ready**: `masm-speedup-chart=yes`

#### Slide 08 - Interface & Execution Flow
- **Audience move**: Sees the internals → experiences the authentic 80×25 DOS CLI workflow and real `DEMO.IMG` forensic output.
- **Relationships**: 8-option DOS CLI menu (membership) → sequential investigation workflow & sample output (order).
- **Composition**: Left authentic retro-DOS 80×25 terminal frame displaying the real `FORENSIX.EXE` main menu and `DEMO.IMG` output; right 4-step workflow breakdown.
- **Title**: Interface & DOS CLI Execution Flow
- **Core message**: An 8-option 80×25 MS-DOS menu guides analysts linearly from read-only image loading through carving, FAT12/16 triage, and plain-text reporting.
- **Content**:
  - Authentic 80×25 DOS Menu: Options 1–8 cover Evidence, Hex Analyzer, MASM Scan, File Carving, CRC-16/ARC, FAT12/16, Report Export, and Exit.
  - Strict Guard Rails: Options 2–7 block until evidence loads; loading or closing an image resets all cached session state cleanly.
  - Live `DEMO.IMG` Walkthrough: Loads 131,072 B FAT12 image (`CRC 0x9836`), recovers 3 files, flags deleted `?ECRET.PDF` (`FREE`) vs. `?VERWRT.BIN` (`OVERWRITTEN`).
  - Traceable Report Output: Exports 6-section forensic report (`REPORTS\DEMO_RPT.TXT`) with DOS timestamp, CRCs, and optional `v1.1-gui` desktop workbench bridge.

#### Slide 09 - Challenges Faced & Solutions
- **Audience move**: Sees a polished tool → appreciates the real 16-bit engineering hurdles solved during development.
- **Relationships**: Four concrete 16-bit technical challenges (contrast) → verified architectural solutions (link).
- **Composition**: Clean 4-row Problem → Solution comparison grid with amber challenge markers and teal solution indicators.
- **Title**: Engineering Challenges & Solutions
- **Core message**: Every 16-bit DOS constraint—from 127-char command limits to cross-chunk signatures—was solved with deterministic systems engineering.
- **Content**:
  - MS-DOS 127-Char CLI Limit: Naive 12-`.OBJ` linking failed → Solved via Turbo Link 5.0 response file (`tcc @BUILD\LINK.RSP`).
  - 64 KB Segment & 16-Bit `int` Ceiling: Evidence exceeds 64 KB → Solved with static 4 KB `DGROUP` buffers and 32-bit `DWORD` `fseek/ftell` offsets.
  - Cross-Boundary Signatures & False Positives: Magic bytes split at 4 KB edges or appear in FAT text → Solved via 16 B overlap window + strict structural validation.
  - Misleading FAT Volume Labels: `"FAT12   "` strings lie on FAT16 images → Solved by enforcing Microsoft's cluster-count rule (`<4085` = FAT12, `>=4085` = FAT16).

### Part 4: Roadmap, Team & Conclusion

#### Slide 10 - Future Scope & Real-World Applications
- **Audience move**: Evaluates current v1.0 boundaries → sees honest limitations alongside high-value future extensions and real-world use cases.
- **Relationships**: Honest v1.0 boundaries (contrast) → Future roadmap & real-world applications (link).
- **Composition**: Balanced two-column layout — left column for Future Technical Scope (4 roadmap upgrades), right column for Real-World & Academic Applications + Honest v1.0 Scope note.
- **Title**: Future Scope & Real-World Applications
- **Core message**: Built with honest scope boundaries today, FORENSIX's modular engine extends naturally to fragmented recovery, cryptographic hashing, and forensic education.
- **Content**:
  - Expanded Carving & Filesystems: Add PNG/ZIP/DOCX carvers, fragmented cluster-chain reassembly, and FAT32/NTFS/ext4 metadata parsers.
  - Cryptographic & Live Integrity: Upgrade from accidental-corruption CRC-16/ARC to SHA-256 chain-of-custody hashing and hardware write-blocker support.
  - Cybersecurity & Systems Education: Hands-on teaching lab exposing real-mode memory, `cdecl` ABI, FAT internals, and byte-level carving mechanics.
  - Legacy & Embedded Forensics: Lightweight static triage blueprint for constrained embedded storage, legacy DOS media, and incident-response drills.

#### Slide 11 - Team Contributions & Conclusion
- **Audience move**: Ready to assess the team → sees clear 6-member ownership and leaves with the definitive verified proof of FORENSIX v1.0.
- **Relationships**: 6 team members & owned modules (membership) → unified v1.0 engineering conclusion (parent).
- **Composition**: 2×3 dark-slate team ownership grid (with monospace module tags for all 6 members) above a luminous cyan/amber conclusion banner summarizing the verified milestones.
- **Title**: Team Contributions & Conclusion
- **Core message**: Six engineers delivered a verified, zero-warning 16-bit forensic engine—20/20 tests passed, 100% evidence preserved, up to 9.74× MASM speedup.
- **Closing impact**: Binding takeaway — "FORENSIX v1.0: 37.7 KB · 20/20 Tests Passed · 100% SHA-256 Preserved · 9.74× 8086 MASM Speedup"; adaptable 6-member grid + high-contrast conclusion bar.
- **Content**:
  - Febin Baiju (Member 1 — Project Lead & Integration): `MAIN.C`, `MENU.C`, `REPORTER.C`, `BUILD.BAT`, `@LINK.RSP` & system integration.
  - Gadha Anil (Member 2 — Evidence & Hex): `EVIDENCE.C` read-only `"rb"` gateway & `HEXVIEW.C` 77-column hex/ASCII analyzer.
  - Emilia Gino (Member 3 — MASM Scanner): `SCANNER.ASM`, `BITOPS.ASM`, `SIGSCAN.C` (`REPNE SCASB` / `REPE CMPSB` engine).
  - Felix Abraham (Member 4 — File Carving): `CARVING.C` structural validation (BMP/JPEG/PDF) & isolated `RECOVER\` streaming.
  - Gauri Nandana (Member 5 — Integrity Engine): `CRC16.ASM`, `CRCMGR.C` (`0xA001` register bit-loop) & parity verification.
  - Gautham Krishna (Member 6 — FAT12/16 & QA): `FAT16.C` BPB/deleted-`0xE5` analyzer, 20-case test suite & SHA-256 preservation proof.

## X. Speaker Notes Requirements

- **Generation**: enabled
- **Filename**: match each SVG filename under `notes/`
- **Content**: Grounded strictly in verified FORENSIX v1.0 repository metrics, C-to-MASM ABI details, `DEMO.IMG` live walkthrough results, and honest scope caveats; tailored for a 6-member faculty viva defense.
- **Total duration**: 12 minutes (~1 minute per slide)
- **Notes style**: Conversational, technically crisp viva presenter script with smooth transitions between team members.
- **Presentation purpose**: Explain the motivation, hybrid Turbo C++ 3.00 and .8086 MASM 6.11 architecture, build pipeline, file carving mechanics, low-level 16-bit optimizations, DOS CLI workflow, challenges, and 6-member team contributions of FORENSIX v1.0, backed by verified test and benchmark evidence.

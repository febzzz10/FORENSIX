# Algorithms and Technical Specifications

## 1. Chunked Sliding-Window Signature Scanning

### Problem
Evidence files exceed the 64 KB 16-bit data segment limit and are read in 4,096-byte chunks. A file signature (up to 8 bytes, e.g., PNG) may begin at byte 4,093 of Chunk $N$ and end at byte 4 of Chunk $N+1$.

### Algorithm (C + MASM)
1. Define `CHUNK_SIZE = 4096` and `OVERLAP_SIZE = 16` (strictly greater than the longest signature length).
2. Read the first `CHUNK_SIZE` bytes at `base_offset = 0`.
3. For each signature in the signature table:
   * Set `pos = 0`.
   * Loop while `pos < valid_bytes`:
     * Call MASM: `rel = asm_find_signature(buf + pos, valid_bytes - pos, sig, sig_len)`.
     * If `rel == -1`, break.
     * Record absolute match offset: `abs_offset = base_offset + pos + rel`.
     * Advance `pos = pos + rel + 1` to detect multiple occurrences within the same chunk.
4. Before reading the next chunk:
   * Copy the last `OVERLAP_SIZE` bytes of `buf` to `buf[0 .. OVERLAP_SIZE - 1]`.
   * Read up to `CHUNK_SIZE - OVERLAP_SIZE` new bytes into `buf[OVERLAP_SIZE ..]`.
   * Update `base_offset += (valid_bytes - OVERLAP_SIZE)`.
5. Deduplicate any match whose `abs_offset` was already recorded in the overlap window.

### MASM Kernel (`_asm_find_signature`)
* **Guard checks:** If `signature_length == 0`, `length == 0`, `signature_length > length`, or `length > 32767`, return `-1` (`0xFFFF`) in `AX`.
* **Outer loop:** Iterate `BX` from `0` to `length - signature_length`.
* **Inner comparison:** Compare `buf[BX + k]` with `sig[k]` for `k = 0 .. signature_length - 1`. If all bytes match, return `BX` in `AX`.
* If loop finishes without a match, return `-1` in `AX`.

---

## 2. File Carving and Structural Validation

FORENSIX strictly separates **signature detection** from **validated recovery**.

* **BMP (`42 4D`):**
  1. Verify at least 54 bytes remain from candidate offset.
  2. Read 32-bit little-endian `bfSize` at offset `+2` and `bfOffBits` at offset `+10`.
  3. Validate `bfSize >= 54`, `bfOffBits >= 54`, `bfOffBits < bfSize`, and `candidate_offset + bfSize <= evidence_size`.
  4. Extract `bfSize` bytes to `RECOVER\`.
* **JPEG (`FF D8 FF`):**
  1. Scan forward from candidate offset for the End-of-Image marker `FF D9` within a configurable maximum carve size limit.
  2. Parse JPEG segment markers (`FF Ex`, `FF DB`, `FF C0`, `FF DA`) where feasible to avoid stopping prematurely on embedded thumbnails or false `FF D9` sequences.
  3. If a valid `FF D9` is found, extract bytes from `FF D8 FF` through `FF D9` inclusive.
* **PDF (`25 50 44 46 2D` / `%PDF-`):**
  1. Verify ASCII version header (e.g., `%PDF-1.x`).
  2. Scan forward for `%%EOF` marker within a maximum carve size bound.
  3. Include trailing CR/LF bytes after `%%EOF` and extract to `RECOVER\`.

---

## 3. CRC-16/ARC Checksum Algorithm

### Parameters
* **Width:** 16 bits
* **Polynomial:** $x^{16} + x^{15} + x^2 + 1$ (`0x8005`)
* **Reflected Polynomial:** `0xA001`
* **Initial Value:** `0x0000`
* **RefIn / RefOut:** `true` / `true`
* **XOROut:** `0x0000`
* **Standard Check Vector:** ASCII `"123456789"` $\rightarrow$ `0xBB3D`

### Bitwise Reflected Algorithm (Streaming Across Chunks)
To support files larger than 64 KB, the CRC routine accepts the running `crc` value from the previous chunk:

```text
For each byte B in buffer:
    crc = crc XOR (WORD)B
    Repeat 8 times:
        If (crc AND 0x0001) != 0:
            crc = (crc >> 1) XOR 0xA001
        Else:
            crc = (crc >> 1)
Return crc
```
In 8086 MASM (`_asm_crc16_update`), `SHR AX, 1` shifts the LSB into the Carry Flag (`CF`), followed by `JNC skip_xor` and `XOR AX, 0A001h`, executing tightly inside `AX`, `CX`, and `SI`.

---

## 4. FAT12 / FAT16 Determination & Parsing

1. Read Sector 0 (512 bytes) of the disk image. Verify boot signature `0x55 0xAA` at offsets `510..511`.
2. Extract BIOS Parameter Block (BPB) fields (little-endian):
   * `BytesPerSec` (offset `0x0B`, 2 bytes)
   * `SecPerClus` (offset `0x0D`, 1 byte)
   * `RsvdSecCnt` (offset `0x0E`, 2 bytes)
   * `NumFATs` (offset `0x10`, 1 byte)
   * `RootEntCnt` (offset `0x11`, 2 bytes)
   * `TotSec16` (offset `0x13`, 2 bytes) / `TotSec32` (offset `0x20`, 4 bytes)
   * `FATSz16` (offset `0x16`, 2 bytes)
3. Compute Microsoft FAT specification cluster count:
   $$\text{RootDirSectors} = \left\lfloor \frac{(\text{RootEntCnt} \times 32) + (\text{BytesPerSec} - 1)}{\text{BytesPerSec}} \right\rfloor$$
   $$\text{DataSec} = \text{TotSec} - (\text{RsvdSecCnt} + (\text{NumFATs} \times \text{FATSz16}) + \text{RootDirSectors})$$
   $$\text{CountOfClusters} = \left\lfloor \frac{\text{DataSec}}{\text{SecPerClus}} \right\rfloor$$
4. Classify filesystem strictly by cluster count (never by volume label):
   * $\text{CountOfClusters} < 4085 \implies$ **FAT12**
   * $4085 \le \text{CountOfClusters} < 65525 \implies$ **FAT16**
   * $\text{CountOfClusters} \ge 65525 \implies$ **FAT32 (Unsupported)**
5. Parse 32-byte Root Directory entries:
   * First byte `0x00`: End of directory.
   * First byte `0xE5`: **Deleted directory-entry candidate**. Extract remaining 7 filename bytes, 3-byte extension, starting cluster (`0x1A`), and file size (`0x1C`). Inspect FAT entry for the starting cluster to report whether it is free (`0x000`/`0x0000`) or potentially overwritten.
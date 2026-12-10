r"""
FORENSIX - Deterministic Test-Data & Unified Demo Image Generator
File: TOOLS/GEN_DATA.PY
Owner: Member 6 (FAT12/16 Analyzer, QA & Docs)
Purpose: External Python 3 utility (never invoked by FORENSIX.EXE) that
         deterministically builds all TESTDATA\ fixtures and DEMO.IMG,
         and outputs ground-truth SHA-256 & CRC-16/ARC manifests.
"""

import hashlib
import json
import os
import random
import struct

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TESTDATA = os.path.join(ROOT, "TESTDATA")


def crc16_arc(data: bytes) -> int:
    crc = 0x0000
    for b in data:
        crc ^= b
        for _ in range(8):
            if crc & 1:
                crc = (crc >> 1) ^ 0xA001
            else:
                crc >>= 1
    return crc & 0xFFFF


def make_valid_bmp_8x8() -> bytes:
    w, h = 8, 8
    pixels = bytearray()
    for y in range(h):
        for x in range(w):
            pixels += bytes([(x * 32) & 0xFF, (y * 32) & 0xFF, 0x80])
    bf_size = 54 + len(pixels)
    return (
        b"BM"
        + struct.pack("<IHHI", bf_size, 0, 0, 54)
        + struct.pack("<IIIHHIIIIII", 40, w, h, 1, 24, 0, len(pixels), 2835, 2835, 0, 0)
        + bytes(pixels)
    )


def make_bad_bmp() -> bytes:
    return (
        b"BM"
        + struct.pack("<IHHI", 999999, 0, 0, 54)
        + struct.pack("<IIIHHIIIIII", 99, 8, 8, 1, 24, 0, 192, 0, 0, 0, 0)
    )


def make_valid_jpeg() -> bytes:
    return (
        b"\xFF\xD8\xFF\xE0\x00\x10JFIF\x00\x01\x01\x00\x00\x01\x00\x01\x00\x00"
        + b"\xFF\xFE\x00\x12FORENSIX-JPEG-OK"
        + bytes([0x11, 0x22, 0x33, 0x44] * 24)
        + b"\xFF\xD9"
    )


def make_trunc_jpeg() -> bytes:
    return (
        b"\xFF\xD8\xFF\xE0\x00\x10JFIF\x00\x01\x01\x00\x00\x01\x00\x01\x00\x00"
        + b"\xFF\xFE\x00\x12TRUNCATED-NO-EOI"
        + bytes([0x55] * 200)
    )


def make_valid_pdf() -> bytes:
    return (
        b"%PDF-1.4\r\n"
        b"1 0 obj\r\n<< /Type /Catalog /Pages 2 0 R >>\r\nendobj\r\n"
        b"2 0 obj\r\n<< /Type /Pages /Kids [] /Count 0 >>\r\nendobj\r\n"
        b"% " + (b"A" * 120) + b"\r\n"
        b"trailer\r\n<< /Root 1 0 R >>\r\n%%EOF\r\n"
    )


def make_dir_entry(name11: bytes, attr: int, start_cluster: int, file_size: int) -> bytes:
    ent = bytearray(32)
    ent[0:11] = name11
    ent[11] = attr
    struct.pack_into("<H", ent, 26, start_cluster)
    struct.pack_into("<I", ent, 28, file_size)
    return bytes(ent)


def set_fat12(fat: bytearray, cluster: int, val: int) -> None:
    off = cluster + (cluster >> 1)
    if cluster & 1:
        fat[off] = (fat[off] & 0x0F) | ((val & 0x0F) << 4)
        fat[off + 1] = (val >> 4) & 0xFF
    else:
        fat[off] = val & 0xFF
        fat[off + 1] = (fat[off + 1] & 0xF0) | ((val >> 8) & 0x0F)


def write_fixture(name: str, data: bytes) -> dict:
    path = os.path.join(TESTDATA, name)
    with open(path, "wb") as f:
        f.write(data)
    return {
        "file": name,
        "size": len(data),
        "sha256": hashlib.sha256(data).hexdigest(),
        "crc16_arc": f"0x{crc16_arc(data):04X}",
    }


def main() -> None:
    os.makedirs(TESTDATA, exist_ok=True)
    assert crc16_arc(b"123456789") == 0xBB3D

    bmp = make_valid_bmp_8x8()
    bad_bmp = make_bad_bmp()
    jpg = make_valid_jpeg()
    trunc_jpg = make_trunc_jpeg()
    pdf = make_valid_pdf()

    manifest = []

    # 1. EVTEST.BIN & EVMOD.BIN (1-bit flip at offset 5000)
    ev = bytes(((i * 37 + (i >> 8) * 13 + 0x5A) & 0xFF) for i in range(10000))
    evmod = bytearray(ev)
    evmod[5000] ^= 0x01
    manifest.append(write_fixture("EVTEST.BIN", ev))
    manifest.append(write_fixture("EVMOD.BIN", bytes(evmod)))

    # 2. EMPTY.BIN (0 bytes)
    manifest.append(write_fixture("EMPTY.BIN", b""))

    # 3. RAND.BIN (8,192 bytes deterministic PRNG, scrubbed of accidental magic bytes)
    rng = random.Random(20261210)
    rand_buf = bytearray(rng.randrange(0, 256) for _ in range(8192))
    forbidden = [
        b"\x42\x4D",
        b"\xFF\xD8\xFF",
        b"%PDF-",
        b"\x89PNG\r\n\x1A\n",
        b"PK\x03\x04",
    ]
    for pat in forbidden:
        idx = rand_buf.find(pat)
        while idx != -1:
            rand_buf[idx] ^= 0x55
            idx = rand_buf.find(pat)
    manifest.append(write_fixture("RAND.BIN", bytes(rand_buf)))

    # 4. SIGTEST.BIN (10,240 bytes, 7 signatures incl. cross-4KB PNG & cross-8KB PDF)
    sig_buf = bytearray([0xAA] * 10240)
    for off, s in [
        (0, b"\x42\x4D"),
        (512, b"\xFF\xD8\xFF"),
        (2048, b"\x50\x4B\x03\x04"),
        (4092, b"\x89\x50\x4E\x47\x0D\x0A\x1A\x0A"),
        (6000, b"\xFF\xD8\xFF"),
        (6100, b"\xFF\xD8\xFF"),
        (8190, b"%PDF-"),
    ]:
        sig_buf[off : off + len(s)] = s
    manifest.append(write_fixture("SIGTEST.BIN", bytes(sig_buf)))

    # 5. CRVTEST.BIN (6,000 bytes: valid BMP, bad BMP, valid JPG, cross-4KB PDF, trunc JPG)
    crv = bytearray([0xAA] * 6000)
    crv[0 : len(bmp)] = bmp
    crv[512 : 512 + len(bad_bmp)] = bad_bmp
    crv[1024 : 1024 + len(jpg)] = jpg
    crv[3900 : 3900 + len(pdf)] = pdf
    crv[5000 : 5000 + len(trunc_jpg)] = trunc_jpg
    manifest.append(write_fixture("CRVTEST.BIN", bytes(crv)))

    # 6. FAT12.IMG (102,400 bytes, 195 clusters)
    bps, spc, rsvd, nfats, root_ent, fatsz, totsec = 512, 1, 1, 2, 32, 1, 200
    img12 = bytearray(totsec * bps)
    img12[0:3] = b"\xEB\x3C\x90"
    img12[3:11] = b"FORENSIX"
    struct.pack_into(
        "<HBHBHHBHHHII", img12, 11, bps, spc, rsvd, nfats, root_ent, totsec, 0xF0, fatsz, 18, 2, 0, 0
    )
    img12[54:62] = b"FAT12   "
    img12[510:512] = b"\x55\xAA"
    fat12 = bytearray(fatsz * bps)
    set_fat12(fat12, 0, 0xFF0)
    set_fat12(fat12, 1, 0xFFF)
    set_fat12(fat12, 2, 0x003)
    set_fat12(fat12, 3, 0x004)
    set_fat12(fat12, 4, 0xFFF)
    set_fat12(fat12, 5, 0x000)
    set_fat12(fat12, 6, 0xFFF)
    img12[rsvd * bps : (rsvd + fatsz) * bps] = fat12
    img12[(rsvd + fatsz) * bps : (rsvd + 2 * fatsz) * bps] = fat12
    root_off = (rsvd + nfats * fatsz) * bps
    for i, e in enumerate([
        make_dir_entry(b"FORENSIXVOL", 0x08, 0, 0),
        make_dir_entry(b"LFN_SKIPPED", 0x0F, 0, 0),
        make_dir_entry(b"ACTIVE  TXT", 0x20, 2, 1200),
        make_dir_entry(b"\xE5ELETED1DAT", 0x20, 5, 512),
        make_dir_entry(b"\xE5VERWRT BIN", 0x20, 6, 400),
        make_dir_entry(b"NEWFILE BIN", 0x20, 6, 300),
    ]):
        img12[root_off + i * 32 : root_off + (i + 1) * 32] = e
    manifest.append(write_fixture("FAT12.IMG", bytes(img12)))

    # 7. FAT16.IMG (2,119,168 bytes, 4,100 clusters, misleading 'FAT12   ' label)
    bps, spc, rsvd, nfats, root_ent, fatsz, totsec = 512, 1, 1, 2, 64, 17, 4139
    img16 = bytearray(totsec * bps)
    img16[0:3] = b"\xEB\x3C\x90"
    img16[3:11] = b"FXFAT16 "
    struct.pack_into(
        "<HBHBHHBHHHII", img16, 11, bps, spc, rsvd, nfats, root_ent, totsec, 0xF8, fatsz, 63, 16, 0, 0
    )
    img16[54:62] = b"FAT12   "
    img16[510:512] = b"\x55\xAA"
    fat16 = bytearray(fatsz * bps)
    struct.pack_into("<H", fat16, 0, 0xFFF8)
    struct.pack_into("<H", fat16, 2, 0xFFFF)
    struct.pack_into("<H", fat16, 4, 0x0003)
    struct.pack_into("<H", fat16, 6, 0xFFFF)
    struct.pack_into("<H", fat16, 8, 0x0000)
    img16[rsvd * bps : (rsvd + fatsz) * bps] = fat16
    img16[(rsvd + fatsz) * bps : (rsvd + 2 * fatsz) * bps] = fat16
    root_off16 = (rsvd + nfats * fatsz) * bps
    for i, e in enumerate([
        make_dir_entry(b"REPORT  TXT", 0x20, 2, 900),
        make_dir_entry(b"\xE5HOST   PDF", 0x20, 4, 256),
    ]):
        img16[root_off16 + i * 32 : root_off16 + (i + 1) * 32] = e
    manifest.append(write_fixture("FAT16.IMG", bytes(img16)))

    # 8. BADFS.IMG (2,048 bytes non-FAT)
    bad = bytes(((i * 73 + 0x19) & 0xFF) for i in range(2048))
    manifest.append(write_fixture("BADFS.IMG", bad))

    # 9. Unified Master Demo Image: TESTDATA\DEMO.IMG (131,072 bytes = 256 sectors, FAT12)
    # FirstDataSector = 1 + 2*1 + 4 = 7 (offset 3584); DataClusters = 249 (< 4085 -> FAT12)
    bps, spc, rsvd, nfats, root_ent, fatsz, totsec = 512, 1, 1, 2, 64, 1, 256
    demo = bytearray(totsec * bps)
    demo[0:3] = b"\xEB\x3C\x90"
    demo[3:11] = b"FXDEMO12"
    struct.pack_into(
        "<HBHBHHBHHHII", demo, 11, bps, spc, rsvd, nfats, root_ent, totsec, 0xF0, fatsz, 18, 2, 0, 0
    )
    demo[54:62] = b"FAT12   "
    demo[510:512] = b"\x55\xAA"

    dfat = bytearray(fatsz * bps)
    set_fat12(dfat, 0, 0xFF0)
    set_fat12(dfat, 1, 0xFFF)
    set_fat12(dfat, 2, 0xFFF)  # Cluster 2 (sec 7, off 3584): CASE01.BMP (active)
    set_fat12(dfat, 3, 0xFFF)  # Cluster 3 (sec 8, off 4096): PHOTO1.JPG (active)
    set_fat12(dfat, 4, 0x000)  # Cluster 4 (sec 9, off 4608): ?ECRET.PDF (deleted, FREE!)
    set_fat12(dfat, 5, 0xFFF)  # Cluster 5 (sec 10, off 5120): NOTES.TXT (active; ?VERWRT.BIN overwritten!)
    demo[rsvd * bps : (rsvd + fatsz) * bps] = dfat
    demo[(rsvd + fatsz) * bps : (rsvd + 2 * fatsz) * bps] = dfat

    droot = (rsvd + nfats * fatsz) * bps
    for i, e in enumerate([
        make_dir_entry(b"FORENSIXDM ", 0x08, 0, 0),
        make_dir_entry(b"CASE01  BMP", 0x20, 2, len(bmp)),
        make_dir_entry(b"PHOTO1  JPG", 0x20, 3, len(jpg)),
        make_dir_entry(b"\xE5ECRET  PDF", 0x20, 4, len(pdf)),
        make_dir_entry(b"\xE5VERWRT BIN", 0x20, 5, 400),
        make_dir_entry(b"NOTES   TXT", 0x20, 5, 64),
    ]):
        demo[droot + i * 32 : droot + (i + 1) * 32] = e

    # Embed real contiguous payloads in data clusters 2, 3, 4, 5
    first_data = (rsvd + nfats * fatsz + ((root_ent * 32) // bps)) * bps  # 7 * 512 = 3584
    demo[first_data + 0 * 512 : first_data + 0 * 512 + len(bmp)] = bmp
    demo[first_data + 1 * 512 : first_data + 1 * 512 + len(jpg)] = jpg
    demo[first_data + 2 * 512 : first_data + 2 * 512 + len(pdf)] = pdf
    note = b"FORENSIX DEMO NOTE: Cluster 5 was reallocated after deletion.\r\n\x00"
    demo[first_data + 3 * 512 : first_data + 3 * 512 + len(note)] = note
    manifest.append(write_fixture("DEMO.IMG", bytes(demo)))

    print(f"Generated all {len(manifest)} deterministic fixtures in TESTDATA\\:")
    for item in manifest:
        print(f"  {item['file']:<12} {item['size']:>9} B  CRC16={item['crc16_arc']}  SHA256={item['sha256'][:16]}...")


if __name__ == "__main__":
    main()

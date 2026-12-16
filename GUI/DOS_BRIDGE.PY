r"""
FORENSIX v1.1-gui - Real 16-Bit DOSBox Staging 0.83.0 Execution Bridge
File: GUI/DOS_BRIDGE.PY
Purpose: Strictly orchestrates the compiled 16-bit BUILD\FORENSIX.EXE and
         BUILD\BENCH.EXE inside DOSBox Staging 0.83.0. Zero forensic logic
         reimplemented in Python (only external SHA-256 preservation proof).
"""

import hashlib
import os
import re
import subprocess
import tempfile
import threading
import time
from pathlib import Path
from typing import Any, Dict, List, Optional, Tuple

PROJECT_ROOT = Path(__file__).resolve().parent.parent
TESTDATA_DIR = PROJECT_ROOT / "TESTDATA"
RECOVER_DIR = PROJECT_ROOT / "RECOVER"
REPORTS_DIR = PROJECT_ROOT / "REPORTS"
BUILD_DIR = PROJECT_ROOT / "BUILD"

DOSBOX_EXE = Path(
    r"C:\Users\Febin Baiju\AppData\Local\Programs\TurboCPP\runtime\dosbox\dosbox-staging-v0.83.0\dosbox.exe"
)
TURBOC_ROOT = Path(r"C:\Users\Febin Baiju\AppData\Local\TurboCPP")
MASM_ROOT = Path(r"C:\MASM")

DOS83_RE = re.compile(r"^[A-Za-z0-9_]{1,8}(\.[A-Za-z0-9_]{1,3})?$")

_EXEC_LOCK = threading.Lock()


def sha256_file(path: Path) -> str:
    """External host-side SHA-256 strictly for evidence-preservation proof."""
    h = hashlib.sha256()
    with open(path, "rb") as f:
        while True:
            chunk = f.read(65536)
            if not chunk:
                break
            h.update(chunk)
    return h.hexdigest().upper()


def validate_dos83_name(name: str) -> str:
    clean = name.strip().upper()
    if not clean or "/" in clean or "\\" in clean or ".." in clean:
        raise ValueError(f"Invalid DOS 8.3 filename: {name!r}")
    if not DOS83_RE.match(clean):
        raise ValueError(f"Filename does not conform to DOS 8.3: {name!r}")
    return clean


def resolve_testdata(name: str) -> Tuple[str, Path]:
    clean = validate_dos83_name(name)
    full = (TESTDATA_DIR / clean).resolve()
    if full.parent != TESTDATA_DIR.resolve() or not full.is_file():
        raise FileNotFoundError(f"Evidence image not found in TESTDATA\\: {clean}")
    return f"TESTDATA\\{clean}", full


def resolve_any_evidence(spec: str) -> Tuple[str, Path]:
    r"""Resolve a DOS 8.3 file strictly inside TESTDATA\ or RECOVER\."""
    raw = spec.strip().upper().replace("/", "\\")
    if raw.startswith("RECOVER\\"):
        clean = validate_dos83_name(raw.split("\\", 1)[1])
        full = (RECOVER_DIR / clean).resolve()
        if full.parent != RECOVER_DIR.resolve() or not full.is_file():
            raise FileNotFoundError(f"Recovered file not found in RECOVER\\: {clean}")
        return f"RECOVER\\{clean}", full
    if raw.startswith("TESTDATA\\"):
        raw = raw.split("\\", 1)[1]
    return resolve_testdata(raw)


def list_reports() -> List[Dict[str, Any]]:
    items: List[Dict[str, Any]] = []
    if not REPORTS_DIR.is_dir():
        return items
    for p in sorted(REPORTS_DIR.iterdir(), key=lambda x: x.stat().st_mtime, reverse=True):
        if p.is_file() and p.name.upper().endswith(".TXT") and DOS83_RE.match(p.name):
            items.append({
                "name": p.name.upper(),
                "dos_path": f"REPORTS\\{p.name.upper()}",
                "size": p.stat().st_size,
                "download_url": f"/api/reports/{p.name.upper()}",
            })
    return items


def list_recovered() -> List[Dict[str, Any]]:
    items: List[Dict[str, Any]] = []
    if not RECOVER_DIR.is_dir():
        return items
    for p in sorted(RECOVER_DIR.iterdir(), key=lambda x: x.name.upper()):
        if p.is_file() and p.name != ".gitkeep" and DOS83_RE.match(p.name):
            items.append({
                "name": p.name.upper(),
                "dos_path": f"RECOVER\\{p.name.upper()}",
                "size": p.stat().st_size,
                "preview_url": f"/api/recovered/{p.name.upper()}",
            })
    return items


def list_testdata_images() -> List[Dict[str, Any]]:
    items: List[Dict[str, Any]] = []
    if not TESTDATA_DIR.is_dir():
        return items
    priority = {"DEMO.IMG": 0, "CRVTEST.BIN": 1, "FAT12.IMG": 2, "FAT16.IMG": 3, "SIGTEST.BIN": 4}
    for p in sorted(TESTDATA_DIR.iterdir(), key=lambda x: (priority.get(x.name.upper(), 99), x.name.upper())):
        if p.is_file() and DOS83_RE.match(p.name):
            items.append({
                "name": p.name.upper(),
                "dos_path": f"TESTDATA\\{p.name.upper()}",
                "size": p.stat().st_size,
                "sha256": sha256_file(p),
                "is_demo": p.name.upper() == "DEMO.IMG",
            })
    return items


def _run_dosbox_commands(
    dos_commands: List[str],
    stdin_lines: Optional[List[str]] = None,
    timeout_sec: int = 120,
    cpu_cycles: str = "max",
) -> Dict[str, Any]:
    """Execute commands in DOSBox Staging 0.83.0 using an isolated temp dir."""
    if not DOSBOX_EXE.is_file():
        raise RuntimeError(f"DOSBox Staging executable not found at: {DOSBOX_EXE}")

    with _EXEC_LOCK:
        t0 = time.perf_counter()
        with tempfile.TemporaryDirectory(prefix="forensix_dos_") as tmp:
            tmp_path = Path(tmp)
            if stdin_lines is not None:
                in_file = tmp_path / "CMD.IN"
                in_file.write_text("\r\n".join(stdin_lines) + "\r\n", encoding="ascii")

            conf_lines = [
                "[sdl]",
                "fullscreen = false",
                "window_size = small",
                "[cpu]",
                f"cpu_cycles = {cpu_cycles}",
                "[autoexec]",
                f'mount c "{TURBOC_ROOT}"',
                f'mount d "{PROJECT_ROOT}"',
                f'mount e "{MASM_ROOT}"',
                f'mount g "{tmp_path}"',
                r"set PATH=C:\TURBOC3\BIN;E:\;%PATH%",
                "d:",
            ]
            conf_lines.extend(dos_commands)
            conf_lines.append("exit")

            conf_file = tmp_path / "RUN.CONF"
            conf_file.write_text("\r\n".join(conf_lines) + "\r\n", encoding="ascii")

            cmd = [str(DOSBOX_EXE), "--noprimaryconf", "--conf", str(conf_file)]
            proc = subprocess.run(
                cmd,
                stdout=subprocess.PIPE,
                stderr=subprocess.PIPE,
                timeout=timeout_sec,
                cwd=str(PROJECT_ROOT),
            )
            elapsed_ms = int((time.perf_counter() - t0) * 1000)

            out_file = tmp_path / "OUT.TXT"
            raw_stdout = ""
            if out_file.is_file():
                raw_stdout = out_file.read_text(encoding="cp437", errors="replace")

            return {
                "command": " ".join(dos_commands),
                "dosbox_cmd": f'dosbox.exe --noprimaryconf --conf <temp>\\RUN.CONF',
                "returncode": proc.returncode,
                "elapsed_ms": elapsed_ms,
                "raw_stdout": raw_stdout,
            }


def _run_forensix(
    stdin_lines: List[str],
    evidence_paths: Optional[List[Path]] = None,
    pre_commands: Optional[List[str]] = None,
    timeout_sec: int = 120,
) -> Dict[str, Any]:
    if not (BUILD_DIR / "FORENSIX.EXE").is_file():
        raise RuntimeError("BUILD\\FORENSIX.EXE is missing. Run BUILD.BAT first.")

    before_hashes: Dict[str, str] = {}
    for p in (evidence_paths or []):
        before_hashes[p.name.upper()] = sha256_file(p)

    cmds: List[str] = list(pre_commands or [])
    cmds.append(r"BUILD\FORENSIX.EXE < g:\CMD.IN > g:\OUT.TXT")

    res = _run_dosbox_commands(cmds, stdin_lines=stdin_lines, timeout_sec=timeout_sec)

    integrity: Dict[str, Dict[str, Any]] = {}
    all_preserved = True
    for p in (evidence_paths or []):
        key = p.name.upper()
        after = sha256_file(p)
        ok = before_hashes[key] == after
        if not ok:
            all_preserved = False
        integrity[key] = {
            "sha256_before": before_hashes[key],
            "sha256_after": after,
            "preserved": ok,
        }

    res["integrity"] = integrity
    res["all_preserved"] = all_preserved
    return res


# ---------------------------------------------------------------------------
# Strict Output Parsers (Parsing REAL 16-bit FORENSIX.EXE / BENCH.EXE stdout)
# ---------------------------------------------------------------------------

def parse_metadata(stdout: str) -> Dict[str, Any]:
    meta: Dict[str, Any] = {}
    m = re.search(r"File Path\s*:\s*(.+)", stdout)
    if m:
        meta["file_path"] = m.group(1).strip()
    m = re.search(r"Access Mode\s*:\s*(.+)", stdout)
    if m:
        meta["access_mode"] = m.group(1).strip()
    m = re.search(r"File Size\s*:\s*(\d+)\s+bytes\s+\((0x[0-9A-Fa-f]+)\)", stdout)
    if m:
        meta["file_size"] = int(m.group(1))
        meta["file_size_hex"] = m.group(2)
    m = re.search(r"4KB Chunks\s*:\s*(\d+)", stdout)
    if m:
        meta["chunks_4kb"] = int(m.group(1))
    m = re.search(r"Current Offset\s*:\s*(\d+)\s+\((0x[0-9A-Fa-f]+)\)", stdout)
    if m:
        meta["current_offset"] = int(m.group(1))
        meta["current_offset_hex"] = m.group(2)
    return meta


def parse_hex_dump(stdout: str) -> List[Dict[str, Any]]:
    rows: List[Dict[str, Any]] = []
    for line in stdout.splitlines():
        m = re.match(r"^([0-9A-F]{8}):\s+(.{49})\|(.{16})\|$", line.rstrip("\r"))
        if m:
            off_hex = m.group(1)
            hex_part = m.group(2)
            ascii_part = m.group(3)
            hex_bytes = [tok for tok in hex_part.split() if len(tok) == 2]
            rows.append({
                "offset_hex": off_hex,
                "offset_dec": int(off_hex, 16),
                "bytes": hex_bytes,
                "ascii": ascii_part[: len(hex_bytes)],
            })
    return rows


def parse_scan_results(stdout: str) -> Dict[str, Any]:
    hits: List[Dict[str, Any]] = []
    for line in stdout.splitlines():
        m = re.match(
            r"^\s*(\d+)\s+(BMP|JPEG|PDF|PNG|ZIP|UNKNOWN)\s+(0x[0-9A-Fa-f]{8})\s+(\d+)\s+(.+?)\s*$",
            line.rstrip("\r"),
        )
        if m:
            hits.append({
                "index": int(m.group(1)),
                "format": m.group(2),
                "offset_hex": m.group(3),
                "offset_dec": int(m.group(4)),
                "status": "Signature Detected (Unvalidated)",
                "raw_status": m.group(5).strip(),
            })
    engine = "8086 MASM (SCANNER.ASM)"
    m_eng = re.search(r"SIGNATURE SCAN RESULTS \(Engine:\s*(.+)\)\s*$", stdout, re.MULTILINE)
    if m_eng:
        engine = m_eng.group(1).strip()
    return {
        "engine": engine,
        "count": len(hits),
        "hits": hits,
    }


def parse_carve_summary(stdout: str) -> Dict[str, Any]:
    summary: Dict[str, Any] = {
        "candidates": 0,
        "validated": 0,
        "recovered": 0,
        "rejected": 0,
        "records": [],
    }
    m = re.search(
        r"Candidates:\s*(\d+)\s*\|\s*Validated:\s*(\d+)\s*\|\s*Recovered:\s*(\d+)\s*\|\s*Rejected:\s*(\d+)",
        stdout,
    )
    if m:
        summary["candidates"] = int(m.group(1))
        summary["validated"] = int(m.group(2))
        summary["recovered"] = int(m.group(3))
        summary["rejected"] = int(m.group(4))

    for line in stdout.splitlines():
        m_row = re.match(
            r"^\s*(\d+)\s+(BMP|JPEG|PDF|PNG|ZIP|UNKNOWN)\s+(0x[0-9A-Fa-f]{8})\s+(\d+)\s+(RECOVERED|REJECTED)\s+(.+?)\s*$",
            line.rstrip("\r"),
        )
        if m_row:
            stage = m_row.group(5)
            out_or_reason = m_row.group(6).strip()
            rec: Dict[str, Any] = {
                "index": int(m_row.group(1)),
                "format": m_row.group(2),
                "offset_hex": m_row.group(3),
                "offset_dec": int(m_row.group(3), 16),
                "size": int(m_row.group(4)),
                "stage": stage,
                "output_or_reason": out_or_reason,
                "filename": None,
                "preview_url": None,
                "crc16_masm": None,
            }
            if stage == "RECOVERED" and out_or_reason.upper().startswith("RECOVER\\"):
                fname = out_or_reason.split("\\", 1)[1].upper()
                rec["filename"] = fname
                rec["preview_url"] = f"/api/recovered/{fname}"
            summary["records"].append(rec)
    return summary


def parse_crc_report(stdout: str) -> Dict[str, Any]:
    res: Dict[str, Any] = {}
    m = re.search(r"Target\s*:\s*(.+)", stdout)
    if m:
        res["target"] = m.group(1).strip()
    m = re.search(r"Engine\s*:\s*(.+)", stdout)
    if m:
        res["engine"] = m.group(1).strip()
    m = re.search(r"CRC-16\s*:\s*0[xX]([0-9A-Fa-f]{4})", stdout)
    if m:
        res["crc16"] = "0x" + m.group(1).upper()
    m = re.search(r"Notice\s*:\s*(.+)", stdout)
    if m:
        res["notice"] = m.group(1).strip()
    res["spec"] = "CRC-16/ARC (Poly 0x8005 / Reflected 0xA001, Init 0x0000, Non-Cryptographic)"
    return res


def parse_crc_compare(stdout: str) -> Dict[str, Any]:
    res: Dict[str, Any] = {"match": False, "result_text": "UNKNOWN"}
    m = re.search(r"File A\s*:\s*(\S+)\s*->\s*0[xX]([0-9A-Fa-f]{4})", stdout)
    if m:
        res["file_a"] = m.group(1).strip()
        res["crc_a"] = "0x" + m.group(2).upper()
    m = re.search(r"File B\s*:\s*(\S+)\s*->\s*0[xX]([0-9A-Fa-f]{4})", stdout)
    if m:
        res["file_b"] = m.group(1).strip()
        res["crc_b"] = "0x" + m.group(2).upper()
    m = re.search(r"Result\s*:\s*(.+)", stdout)
    if m:
        txt = m.group(1).strip()
        res["result_text"] = txt
        res["match"] = txt.upper().startswith("MATCH")
    return res


def parse_fat_analysis(stdout: str) -> Dict[str, Any]:
    if "not a valid FAT12/FAT16 volume" in stdout:
        m_err = re.search(r"\[FAT16\]\s*(.+)", stdout)
        return {
            "valid_fat": False,
            "message": m_err.group(1).strip() if m_err else "Not a valid FAT12/FAT16 volume.",
            "bpb": None,
            "entries": [],
        }

    bpb: Dict[str, Any] = {}
    m = re.search(r'OEM Name\s*:\s*"([^"]*)"', stdout)
    if m:
        bpb["oem_name"] = m.group(1)
    m = re.search(r"Bytes / Sector\s*:\s*(\d+)", stdout)
    if m:
        bpb["bytes_per_sector"] = int(m.group(1))
    m = re.search(r"Sectors / Cluster\s*:\s*(\d+)", stdout)
    if m:
        bpb["sectors_per_cluster"] = int(m.group(1))
    m = re.search(r"Reserved Sectors\s*:\s*(\d+)", stdout)
    if m:
        bpb["reserved_sectors"] = int(m.group(1))
    m = re.search(r"Number of FATs\s*:\s*(\d+)", stdout)
    if m:
        bpb["num_fats"] = int(m.group(1))
    m = re.search(r"Root Entry Count\s*:\s*(\d+)\s*\(Root Sectors:\s*(\d+)\)", stdout)
    if m:
        bpb["root_entries"] = int(m.group(1))
        bpb["root_sectors"] = int(m.group(2))
    m = re.search(r"Sectors / FAT\s*:\s*(\d+)", stdout)
    if m:
        bpb["sectors_per_fat"] = int(m.group(1))
    m = re.search(r"Total Sectors\s*:\s*(\d+)\s*\(First Data Sector:\s*(\d+)\)", stdout)
    if m:
        bpb["total_sectors"] = int(m.group(1))
        bpb["first_data_sector"] = int(m.group(2))
    m = re.search(r"Data Clusters\s*:\s*(\d+)\s*->\s*FAT(\d+)", stdout)
    if m:
        bpb["cluster_count"] = int(m.group(1))
        bpb["fat_type"] = f"FAT{m.group(2)}"
        bpb["fat_bits"] = int(m.group(2))

    entries: List[Dict[str, Any]] = []
    for line in stdout.splitlines():
        m_e = re.match(
            r"^\s+(\S+)\s+(ACTIVE|DEL\(E5\))\s+(\d+)\s+(\d+)\s+(.+?)\s*$",
            line.rstrip("\r"),
        )
        if m_e:
            state = m_e.group(2)
            cstatus = m_e.group(5).strip()
            if state == "ACTIVE":
                kind = "active"
            elif "FREE" in cstatus.upper():
                kind = "deleted_free"
            elif "OVERWRITTEN" in cstatus.upper() or "ALLOCATED" in cstatus.upper():
                kind = "deleted_overwritten"
            else:
                kind = "deleted_invalid"
            entries.append({
                "name": m_e.group(1),
                "state": state,
                "is_deleted": state != "ACTIVE",
                "start_cluster": int(m_e.group(3)),
                "file_size": int(m_e.group(4)),
                "cluster_status": cstatus,
                "status_kind": kind,
            })

    return {
        "valid_fat": bool(bpb),
        "message": None,
        "bpb": bpb,
        "entries": entries,
        "notice": "A 0xE5 deleted entry is a candidate only; recoverability is NOT guaranteed due to overwritten clusters or fragmentation.",
    }


def parse_benchmark(stdout: str) -> Dict[str, Any]:
    parity_ok = "[PARITY OK]" in stdout
    parity_line = ""
    m_p = re.search(r"\[PARITY OK\].+", stdout)
    if m_p:
        parity_line = m_p.group(0).strip()

    rows: List[Dict[str, Any]] = []
    for line in stdout.splitlines():
        m = re.match(
            r"^\s*(A1:[^0-9]+|A2:[^0-9]+|B\s*:[^0-9]+)\s+(\d+)\s+(\d+)\s+(\d+)\s+([0-9.]+)\s+([0-9.]+)\s*$",
            line.rstrip("\r"),
        )
        if m:
            rows.append({
                "label": re.sub(r"\s+", " ", m.group(1).strip()),
                "iters": int(m.group(2)),
                "total_bytes": int(m.group(3)),
                "ticks": int(m.group(4)),
                "secs": float(m.group(5)),
                "kbps": float(m.group(6)),
            })

    speedups: List[Dict[str, Any]] = []
    for line in stdout.splitlines():
        m_s = re.match(
            r"^\s*Speedup\s+(.+?)\s*:\s*([0-9.]+)x\s*\(C=(\d+)\s+ticks\s+vs\s+MASM=(\d+)\s+ticks\)",
            line.rstrip("\r"),
        )
        if m_s:
            speedups.append({
                "name": re.sub(r"\s+", " ", m_s.group(1).strip()),
                "ratio": float(m_s.group(2)),
                "c_ticks": int(m_s.group(3)),
                "masm_ticks": int(m_s.group(4)),
            })

    return {
        "parity_ok": parity_ok,
        "parity_line": parity_line,
        "rows": rows,
        "speedups": speedups,
        "status": "PASS" if "STATUS: PASS" in stdout else "FAIL",
    }


# ---------------------------------------------------------------------------
# High-Level Orchestration Endpoints (100% Backed by DOSBox Staging 0.83.0)
# ---------------------------------------------------------------------------

def op_load_evidence(image_name: str) -> Dict[str, Any]:
    dos_path, full = resolve_testdata(image_name)
    res = _run_forensix(["1", "1", dos_path, "8"], evidence_paths=[full])
    return {
        "image": full.name.upper(),
        "metadata": parse_metadata(res["raw_stdout"]),
        "integrity": res["integrity"][full.name.upper()],
        "console": _console_meta(res),
    }


def op_hex_dump(image_name: str, offset_str: str, count: int) -> Dict[str, Any]:
    dos_path, full = resolve_testdata(image_name)
    clean_off = offset_str.strip() or "0"
    if not re.match(r"^(0[xX][0-9A-Fa-f]+|\d+)$", clean_off):
        raise ValueError("Offset must be decimal or 0xHEX.")
    count = max(1, min(int(count), 4096))
    res = _run_forensix(
        ["1", "1", dos_path, "2", "1", clean_off, str(count), "8"],
        evidence_paths=[full],
    )
    return {
        "image": full.name.upper(),
        "offset": clean_off,
        "count": count,
        "rows": parse_hex_dump(res["raw_stdout"]),
        "integrity": res["integrity"][full.name.upper()],
        "console": _console_meta(res),
    }


def op_hex_search(image_name: str, pattern: str) -> Dict[str, Any]:
    dos_path, full = resolve_testdata(image_name)
    clean_pat = pattern.strip()
    if not clean_pat or not re.match(r"^[0-9A-Fa-f\s]+$", clean_pat):
        raise ValueError("Search pattern must be hex bytes (e.g. FF D8 FF).")
    res = _run_forensix(
        ["1", "1", dos_path, "2", "2", clean_pat, "8"],
        evidence_paths=[full],
    )
    m = re.search(r"Match found at offset (0x[0-9A-Fa-f]{8}) \((\d+)\)", res["raw_stdout"])
    return {
        "image": full.name.upper(),
        "pattern": clean_pat.upper(),
        "found": bool(m),
        "offset_hex": m.group(1) if m else None,
        "offset_dec": int(m.group(2)) if m else None,
        "integrity": res["integrity"][full.name.upper()],
        "console": _console_meta(res),
    }


def op_scan_signatures(image_name: str) -> Dict[str, Any]:
    dos_path, full = resolve_testdata(image_name)
    res = _run_forensix(["1", "1", dos_path, "3", "8"], evidence_paths=[full])
    return {
        "image": full.name.upper(),
        "scan": parse_scan_results(res["raw_stdout"]),
        "integrity": res["integrity"][full.name.upper()],
        "console": _console_meta(res),
    }


def op_carve_files(image_name: str) -> Dict[str, Any]:
    dos_path, full = resolve_testdata(image_name)
    res = _run_forensix(
        ["1", "1", dos_path, "3", "4", "8"],
        evidence_paths=[full],
        pre_commands=[r"if exist RECOVER\REC_*.* del RECOVER\REC_*.*"],
    )
    carve = parse_carve_summary(res["raw_stdout"])

    # Compute real 8086 MASM CRC-16/ARC for each recovered file in one DOSBox pass
    rec_items = [r for r in carve["records"] if r["stage"] == "RECOVERED" and r["filename"]]
    if rec_items:
        crc_in = ["1", "1", dos_path]
        for r in rec_items:
            crc_in.extend(["5", "2", r["output_or_reason"]])
        crc_in.append("8")
        crc_res = _run_forensix(crc_in, evidence_paths=[full])
        crc_matches = re.findall(
            r"Target\s*:\s*(\S+)\s*\r?\n\s*Engine\s*:[^\r\n]+\r?\n\s*CRC-16\s*:\s*(0x[0-9A-Fa-f]{4})",
            crc_res["raw_stdout"],
        )
        crc_map = {t.upper(): "0x" + c[2:].upper() for t, c in crc_matches}
        for r in rec_items:
            r["crc16_masm"] = crc_map.get(r["output_or_reason"].upper())

    return {
        "image": full.name.upper(),
        "carve": carve,
        "integrity": res["integrity"][full.name.upper()],
        "console": _console_meta(res),
    }


def op_compute_crc16(image_name: str) -> Dict[str, Any]:
    dos_path, full = resolve_testdata(image_name)
    res = _run_forensix(["1", "1", dos_path, "5", "1", "8"], evidence_paths=[full])
    return {
        "image": full.name.upper(),
        "crc": parse_crc_report(res["raw_stdout"]),
        "integrity": res["integrity"][full.name.upper()],
        "console": _console_meta(res),
    }


def op_compare_crc16(image_a: str, image_b: str) -> Dict[str, Any]:
    dos_a, full_a = resolve_any_evidence(image_a)
    dos_b, full_b = resolve_any_evidence(image_b)
    res = _run_forensix(
        ["1", "1", dos_a, "5", "3", dos_b, "8"],
        evidence_paths=[full_a, full_b],
    )
    return {
        "image_a": dos_a,
        "image_b": dos_b,
        "compare": parse_crc_compare(res["raw_stdout"]),
        "integrity": res["integrity"],
        "all_preserved": res["all_preserved"],
        "console": _console_meta(res),
    }


def op_analyze_fat(image_name: str) -> Dict[str, Any]:
    dos_path, full = resolve_testdata(image_name)
    res = _run_forensix(["1", "1", dos_path, "6", "8"], evidence_paths=[full])
    return {
        "image": full.name.upper(),
        "fat": parse_fat_analysis(res["raw_stdout"]),
        "integrity": res["integrity"][full.name.upper()],
        "console": _console_meta(res),
    }


def op_full_pipeline(image_name: str, report_name: str = "GUI_DEMO.TXT") -> Dict[str, Any]:
    dos_path, full = resolve_testdata(image_name)
    clean_rpt = validate_dos83_name(report_name)
    if not clean_rpt.endswith(".TXT"):
        clean_rpt = clean_rpt.split(".")[0][:8] + ".TXT"
    dos_rpt = f"REPORTS\\{clean_rpt}"

    res = _run_forensix(
        ["1", "1", dos_path, "3", "4", "5", "1", "6", "7", dos_rpt, "8"],
        evidence_paths=[full],
        pre_commands=[r"if exist RECOVER\REC_*.* del RECOVER\REC_*.*"],
        timeout_sec=180,
    )

    rpt_file = REPORTS_DIR / clean_rpt
    report_text = rpt_file.read_text(encoding="cp437", errors="replace") if rpt_file.is_file() else ""

    carve = parse_carve_summary(res["raw_stdout"])
    # Extract recovered-file MASM CRC-16 directly from the generated report
    for m in re.finditer(r"(RECOVER\\\S+)\s*->\s*0[xX]([0-9A-Fa-f]{4})", report_text):
        rpath, rcrc = m.group(1).upper(), "0x" + m.group(2).upper()
        for rec in carve["records"]:
            if rec["output_or_reason"].upper() == rpath:
                rec["crc16_masm"] = rcrc

    return {
        "image": full.name.upper(),
        "metadata": parse_metadata(res["raw_stdout"]),
        "scan": parse_scan_results(res["raw_stdout"]),
        "carve": carve,
        "crc": parse_crc_report(res["raw_stdout"]),
        "fat": parse_fat_analysis(res["raw_stdout"]),
        "report": {
            "filename": clean_rpt,
            "dos_path": dos_rpt,
            "download_url": f"/api/reports/{clean_rpt}",
            "text": report_text,
        },
        "integrity": res["integrity"][full.name.upper()],
        "console": _console_meta(res),
    }


def op_acquire_usb(drive_letter: str = "E", out_name: str = "USB01.IMG") -> Dict[str, Any]:
    r"""Acquire a strictly read-only raw image of a removable USB volume (D-Z, <=128 MB)
    into TESTDATA\<out_name> using Windows UAC elevation (TOOLS\ACQUIRE_USB.PS1)."""
    dl = drive_letter.strip().rstrip(":").upper()
    if not re.match(r"^[D-Z]$", dl):
        raise ValueError("Drive letter must be a single removable letter D-Z.")
    clean_out = validate_dos83_name(out_name)
    out_path = (TESTDATA_DIR / clean_out).resolve()
    if out_path.parent != TESTDATA_DIR.resolve():
        raise ValueError("Invalid output path.")
    script_path = PROJECT_ROOT / "TOOLS" / "ACQUIRE_USB.PS1"
    if not script_path.is_file():
        raise RuntimeError("TOOLS\\ACQUIRE_USB.PS1 is missing.")

    with _EXEC_LOCK:
        t0 = time.perf_counter()
        with tempfile.TemporaryDirectory(prefix="forensix_usb_") as tmp:
            log_path = Path(tmp) / "acquire.log"
            ps_cmd = (
                f'$p = Start-Process -FilePath "powershell.exe" '
                f'-ArgumentList \'-NoProfile -ExecutionPolicy Bypass -File "{script_path}" '
                f'-DriveLetter {dl} -OutputPath "{out_path}" -LogPath "{log_path}"\' '
                f'-Verb RunAs -PassThru -Wait; exit $p.ExitCode'
            )
            proc = subprocess.run(
                ["powershell.exe", "-NoProfile", "-Command", ps_cmd],
                stdout=subprocess.PIPE,
                stderr=subprocess.PIPE,
                timeout=60,
                cwd=str(PROJECT_ROOT),
            )
            elapsed_ms = int((time.perf_counter() - t0) * 1000)
            log_text = log_path.read_text(encoding="ascii", errors="replace") if log_path.is_file() else ""
            if proc.returncode != 0 or not out_path.is_file():
                err = log_text.strip() or proc.stderr.decode("utf-8", errors="replace").strip() or f"UAC cancelled or failed (exit {proc.returncode})"
                raise RuntimeError(err)

            sha = sha256_file(out_path)
            size = out_path.stat().st_size
            return {
                "image": clean_out,
                "dos_path": f"TESTDATA\\{clean_out}",
                "size": size,
                "sha256": sha,
                "integrity": {"sha256_before": sha, "sha256_after": sha, "preserved": True},
                "console": {
                    "command": f"ACQUIRE_USB.PS1 -DriveLetter {dl} -> TESTDATA\\{clean_out}",
                    "dosbox_cmd": f"powershell.exe (Elevated Read-Only \\\\.\\{dl}: -> TESTDATA\\{clean_out})",
                    "returncode": 0,
                    "elapsed_ms": elapsed_ms,
                    "raw_stdout": log_text,
                },
            }


def op_run_benchmark() -> Dict[str, Any]:
    cmds: List[str] = []
    if not (BUILD_DIR / "BENCH.EXE").is_file():
        cmds.extend([
            r"tcc -c -ms -w -IINCLUDE -nBUILD SRC\BENCH.C",
            r"tcc -ms -eBUILD\BENCH.EXE BUILD\BENCH.OBJ BUILD\SIGSCAN.OBJ BUILD\CRCMGR.OBJ BUILD\EVIDENCE.OBJ BUILD\SCANNER.OBJ BUILD\CRC16.OBJ",
        ])
    cmds.append(r"BUILD\BENCH.EXE > g:\OUT.TXT")
    res = _run_dosbox_commands(cmds, stdin_lines=None, timeout_sec=120, cpu_cycles="auto")
    return {
        "benchmark": parse_benchmark(res["raw_stdout"]),
        "console": _console_meta(res),
    }


def _console_meta(res: Dict[str, Any]) -> Dict[str, Any]:
    return {
        "command": res["command"],
        "dosbox_cmd": res["dosbox_cmd"],
        "returncode": res["returncode"],
        "elapsed_ms": res["elapsed_ms"],
        "raw_stdout": res["raw_stdout"],
    }

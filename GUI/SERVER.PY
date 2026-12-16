r"""
FORENSIX v1.1-gui - Zero-Dependency Local Forensic Workbench Server
File: GUI/SERVER.PY
Purpose: Serves the dark-themed Forensic Workbench UI on 127.0.0.1 and
         routes all forensic endpoints strictly to GUI/DOS_BRIDGE.PY
         (real 16-bit BUILD\FORENSIX.EXE and BUILD\BENCH.EXE in DOSBox Staging).
"""

import argparse
import json
import mimetypes
import sys
import urllib.parse
from http import HTTPStatus
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from typing import Any, Dict

GUI_DIR = Path(__file__).resolve().parent
STATIC_DIR = GUI_DIR / "STATIC"

if str(GUI_DIR) not in sys.path:
    sys.path.insert(0, str(GUI_DIR))

import DOS_BRIDGE as bridge  # noqa: E402

mimetypes.add_type("image/bmp", ".bmp")
mimetypes.add_type("image/jpeg", ".jpg")
mimetypes.add_type("application/pdf", ".pdf")
mimetypes.add_type("text/plain; charset=utf-8", ".txt")


class ForensixHandler(BaseHTTPRequestHandler):
    server_version = "FORENSIX-Workbench/1.1"

    def log_message(self, fmt: str, *args: Any) -> None:
        sys.stdout.write(f"[FORENSIX-GUI] {self.address_string()} - {fmt % args}\n")
        sys.stdout.flush()

    def _send_json(self, payload: Dict[str, Any], status: int = HTTPStatus.OK) -> None:
        body = json.dumps(payload).encode("utf-8")
        try:
            self.send_response(status)
            self.send_header("Content-Type", "application/json; charset=utf-8")
            self.send_header("Content-Length", str(len(body)))
            self.send_header("Cache-Control", "no-store")
            self.end_headers()
            self.wfile.write(body)
        except (BrokenPipeError, ConnectionResetError, ConnectionAbortedError):
            pass

    def _send_file(self, path: Path, as_download: bool = False) -> None:
        if not path.is_file():
            self._send_json({"ok": False, "error": f"File not found: {path.name}"}, HTTPStatus.NOT_FOUND)
            return
        data = path.read_bytes()
        ctype, _ = mimetypes.guess_type(str(path))
        if not ctype:
            ctype = "application/octet-stream"
        try:
            self.send_response(HTTPStatus.OK)
            self.send_header("Content-Type", ctype)
            self.send_header("Content-Length", str(len(data)))
            self.send_header("Cache-Control", "no-store")
            if as_download:
                self.send_header("Content-Disposition", f'attachment; filename="{path.name}"')
            self.end_headers()
            self.wfile.write(data)
        except (BrokenPipeError, ConnectionResetError, ConnectionAbortedError):
            pass

    def _read_json_body(self) -> Dict[str, Any]:
        length = int(self.headers.get("Content-Length", "0"))
        if length <= 0:
            return {}
        raw = self.rfile.read(length)
        return json.loads(raw.decode("utf-8"))

    def do_GET(self) -> None:
        parsed = urllib.parse.urlparse(self.path)
        route = parsed.path
        qs = urllib.parse.parse_qs(parsed.query)
        download = qs.get("download", ["0"])[0] == "1"

        try:
            if route == "/" or route == "/index.html":
                self._send_file(STATIC_DIR / "INDEX.HTML")
                return

            if route.startswith("/static/"):
                rel = route[len("/static/"):]
                if "/" in rel or "\\" in rel or ".." in rel:
                    self._send_json({"ok": False, "error": "Invalid static path"}, HTTPStatus.BAD_REQUEST)
                    return
                target = (STATIC_DIR / rel.upper()).resolve()
                if not target.is_file():
                    target = (STATIC_DIR / rel).resolve()
                if target.parent != STATIC_DIR.resolve():
                    self._send_json({"ok": False, "error": "Forbidden"}, HTTPStatus.FORBIDDEN)
                    return
                self._send_file(target)
                return

            if route == "/api/status":
                self._send_json({
                    "ok": True,
                    "version": "1.0 (Workbench v1.2)",
                    "engine": "Turbo C++ 3.00 (-ms) + 8086 MASM 6.11 | SMALL Model",
                    "emulator": "DOSBox Staging 0.83.0",
                    "port": self.server.server_port,
                    "forensix_exe": (bridge.BUILD_DIR / "FORENSIX.EXE").is_file(),
                    "bench_exe": (bridge.BUILD_DIR / "BENCH.EXE").is_file(),
                    "dosbox_ready": bridge.DOSBOX_EXE.is_file(),
                    "images": bridge.list_testdata_images(),
                    "reports": bridge.list_reports(),
                    "recovered": bridge.list_recovered(),
                })
                return

            if route == "/api/images":
                self._send_json({"ok": True, "images": bridge.list_testdata_images()})
                return

            if route.startswith("/api/recovered/"):
                fname = bridge.validate_dos83_name(route[len("/api/recovered/"):])
                target = (bridge.RECOVER_DIR / fname).resolve()
                if target.parent != bridge.RECOVER_DIR.resolve():
                    self._send_json({"ok": False, "error": "Forbidden"}, HTTPStatus.FORBIDDEN)
                    return
                self._send_file(target, as_download=download)
                return

            if route.startswith("/api/reports/"):
                fname = bridge.validate_dos83_name(route[len("/api/reports/"):])
                target = (bridge.REPORTS_DIR / fname).resolve()
                if target.parent != bridge.REPORTS_DIR.resolve():
                    self._send_json({"ok": False, "error": "Forbidden"}, HTTPStatus.FORBIDDEN)
                    return
                self._send_file(target, as_download=download)
                return

            self._send_json({"ok": False, "error": f"Unknown route: {route}"}, HTTPStatus.NOT_FOUND)
        except Exception as exc:
            self._send_json({"ok": False, "error": str(exc)}, HTTPStatus.BAD_REQUEST)

    def do_POST(self) -> None:
        parsed = urllib.parse.urlparse(self.path)
        route = parsed.path

        try:
            body = self._read_json_body()

            if route == "/api/load":
                data = bridge.op_load_evidence(body.get("image", ""))
                self._send_json({"ok": True, **data})
                return

            if route == "/api/hex":
                data = bridge.op_hex_dump(
                    body.get("image", ""),
                    str(body.get("offset", "0")),
                    int(body.get("count", 256)),
                )
                self._send_json({"ok": True, **data})
                return

            if route == "/api/hex/search":
                data = bridge.op_hex_search(body.get("image", ""), body.get("pattern", ""))
                self._send_json({"ok": True, **data})
                return

            if route == "/api/scan":
                data = bridge.op_scan_signatures(body.get("image", ""))
                self._send_json({"ok": True, **data})
                return

            if route == "/api/carve":
                data = bridge.op_carve_files(body.get("image", ""))
                self._send_json({"ok": True, **data})
                return

            if route == "/api/crc":
                data = bridge.op_compute_crc16(body.get("image", ""))
                self._send_json({"ok": True, **data})
                return

            if route == "/api/crc/compare":
                data = bridge.op_compare_crc16(
                    body.get("image_a", ""),
                    body.get("image_b", ""),
                )
                self._send_json({"ok": True, **data})
                return

            if route == "/api/fat":
                data = bridge.op_analyze_fat(body.get("image", ""))
                self._send_json({"ok": True, **data})
                return

            if route in ("/api/report", "/api/pipeline"):
                data = bridge.op_full_pipeline(
                    body.get("image", ""),
                    body.get("report_name", "GUI_DEMO.TXT"),
                )
                self._send_json({"ok": True, **data})
                return

            if route == "/api/usb/acquire":
                data = bridge.op_acquire_usb(
                    body.get("drive", "E"),
                    body.get("out_name", "USB01.IMG"),
                )
                self._send_json({"ok": True, **data})
                return

            if route == "/api/benchmark":
                data = bridge.op_run_benchmark()
                self._send_json({"ok": True, **data})
                return

            self._send_json({"ok": False, "error": f"Unknown endpoint: {route}"}, HTTPStatus.NOT_FOUND)
        except FileNotFoundError as exc:
            self._send_json({"ok": False, "error": str(exc)}, HTTPStatus.NOT_FOUND)
        except ValueError as exc:
            self._send_json({"ok": False, "error": str(exc)}, HTTPStatus.BAD_REQUEST)
        except Exception as exc:
            self._send_json({"ok": False, "error": str(exc)}, HTTPStatus.INTERNAL_SERVER_ERROR)


def main() -> None:
    parser = argparse.ArgumentParser(description="FORENSIX v1.1-gui Local Forensic Workbench Server")
    parser.add_argument("--host", default="127.0.0.1", help="Bind host (default 127.0.0.1)")
    parser.add_argument("--port", type=int, default=8765, help="Bind port (default 8765)")
    args = parser.parse_args()

    httpd = ThreadingHTTPServer((args.host, args.port), ForensixHandler)
    print(f"[FORENSIX-GUI] Forensic Workbench listening at http://{args.host}:{args.port}")
    print(f"[FORENSIX-GUI] 16-bit Engine : {bridge.BUILD_DIR / 'FORENSIX.EXE'}")
    print(f"[FORENSIX-GUI] DOSBox Runtime: {bridge.DOSBOX_EXE}")
    sys.stdout.flush()
    try:
        httpd.serve_forever()
    except KeyboardInterrupt:
        print("\n[FORENSIX-GUI] Shutting down cleanly.")
    finally:
        httpd.server_close()


if __name__ == "__main__":
    main()

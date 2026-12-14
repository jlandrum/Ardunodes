#!/usr/bin/env python3
"""Serve the editor pack, and optionally proxy the board so the browser
never shares the UNO's single HTTP socket with a status poll.

  python3 scripts/editor_server.py --port 8765 --board http://192.168.4.67
"""
import argparse
import json
import os
import socket
import threading
import time
import urllib.error
import urllib.request
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer


BOARD = ""
BOARD_LOCK = threading.Lock()
STATUS = b'{"running":false}'
STATUS_CV = threading.Condition()
STOP = threading.Event()
LAST_PATH = ""
LAST_PROGRAM = {}
LAST_LOCK = threading.Lock()
BOARD_BODY_MAX = 3900


def lan_ip():
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    try:
        sock.connect(("8.8.8.8", 80))
        return sock.getsockname()[0]
    except OSError:
        return "127.0.0.1"
    finally:
        sock.close()


def board_url(path):
    return BOARD.rstrip("/") + path


def board_request(path, data=None, method=None, timeout=1.5):
    if not BOARD:
        raise RuntimeError("no board")
    body = None if data is None else (data if isinstance(data, bytes) else data.encode("utf-8"))
    req = urllib.request.Request(board_url(path), data=body, method=method or ("POST" if body is not None else "GET"))
    if body is not None:
        req.add_header("Content-Type", "application/json")
    with BOARD_LOCK:
        with urllib.request.urlopen(req, timeout=timeout) as res:
            return res.status, res.read()


def load_last_program():
    global LAST_PROGRAM
    if not LAST_PATH:
        return
    try:
        with open(LAST_PATH, "r", encoding="utf-8") as fh:
            obj = json.load(fh)
        if isinstance(obj, dict):
            LAST_PROGRAM = obj
    except (OSError, ValueError):
        LAST_PROGRAM = {}


def save_last_program(obj):
    global LAST_PROGRAM
    if not isinstance(obj, dict):
        return
    LAST_PROGRAM = obj
    if not LAST_PATH:
        return
    try:
        with open(LAST_PATH, "w", encoding="utf-8") as fh:
            json.dump(obj, fh, separators=(",", ":"))
    except OSError:
        pass


def merge_program(incoming):
    with LAST_LOCK:
        prev = LAST_PROGRAM if isinstance(LAST_PROGRAM, dict) else {}
        out = dict(prev)
        if isinstance(incoming, dict):
            for key, value in incoming.items():
                if key != "graph":
                    out[key] = value
            graph = incoming.get("graph")
            if isinstance(graph, dict) and graph.get("nodes"):
                out["graph"] = graph
        out["kind"] = "asm"
        save_last_program(out)
        return out


def board_payload(program):
    raw = json.dumps(program, separators=(",", ":")).encode("utf-8")
    if len(raw) <= BOARD_BODY_MAX:
        return raw
    slim = {"kind": "asm", "hex": program.get("hex", "")}
    return json.dumps(slim, separators=(",", ":")).encode("utf-8")


def poll_board():
    global STATUS
    while not STOP.is_set():
        if BOARD:
            try:
                _, raw = board_request("/api/status", timeout=1.0)
                with STATUS_CV:
                    STATUS = raw
                    STATUS_CV.notify_all()
            except (urllib.error.URLError, TimeoutError, OSError, RuntimeError):
                pass
        STOP.wait(0.1)


class EditorHandler(SimpleHTTPRequestHandler):
    def end_headers(self):
        self.send_header("Access-Control-Allow-Origin", "*")
        self.send_header("Access-Control-Allow-Methods", "GET, POST, OPTIONS")
        self.send_header("Access-Control-Allow-Headers", "Content-Type")
        self.send_header("Access-Control-Allow-Private-Network", "true")
        self.send_header("Cross-Origin-Resource-Policy", "cross-origin")
        self.send_header("Cache-Control", "no-store")
        super().end_headers()

    def do_OPTIONS(self):
        self.send_response(204)
        self.end_headers()

    def do_GET(self):
        path = self.path.split("?", 1)[0]
        if path == "/api/health":
            self._json(200, {"ok": True, "gateway": bool(BOARD), "board": BOARD})
            return
        if path == "/api/stream":
            self._stream()
            return
        if path == "/api/program":
            self._program_get()
            return
        if path.startswith("/api/"):
            self._proxy("GET")
            return
        super().do_GET()

    def do_POST(self):
        path = self.path.split("?", 1)[0]
        if path == "/api/message":
            self._program_post()
            return
        if self.path.startswith("/api/"):
            self._proxy("POST")
            return
        self.send_error(404)

    def _read_body(self):
        n = int(self.headers.get("Content-Length") or 0)
        if n < 0 or n > 65536:
            return b""
        return self.rfile.read(n) if n else b""

    def _json(self, code, obj):
        raw = json.dumps(obj).encode("utf-8")
        self.send_response(code)
        self.send_header("Content-Type", "application/json")
        self.send_header("Content-Length", str(len(raw)))
        self.end_headers()
        self.wfile.write(raw)

    def _proxy(self, method, data=None, timeout=None):
        if not BOARD:
            self._json(502, {"ok": False, "error": "gateway has no --board"})
            return
        path = self.path
        if data is None:
            data = self._read_body() if method == "POST" else None
        wait = timeout if timeout is not None else (8.0 if method == "POST" else 2.0)
        try:
            status, raw = board_request(path, data=data, method=method, timeout=wait)
        except Exception as exc:
            self._json(502, {"ok": False, "error": str(exc)})
            return
        self.send_response(status)
        self.send_header("Content-Type", "application/json")
        self.send_header("Content-Length", str(len(raw)))
        self.end_headers()
        self.wfile.write(raw)

    def _program_get(self):
        with LAST_LOCK:
            saved = dict(LAST_PROGRAM) if LAST_PROGRAM else {}
        board_obj = None
        if BOARD:
            try:
                _, raw = board_request("/api/program", timeout=2.0)
                board_obj = json.loads(raw.decode("utf-8"))
            except Exception:
                board_obj = None
        if isinstance(board_obj, dict) and board_obj.get("graph") and board_obj["graph"].get("nodes"):
            with LAST_LOCK:
                save_last_program(board_obj)
            self._json(200, board_obj)
            return
        if saved.get("graph") and saved["graph"].get("nodes"):
            if isinstance(board_obj, dict) and board_obj.get("hex"):
                saved["hex"] = board_obj["hex"]
                saved["kind"] = "asm"
            self._json(200, saved)
            return
        if isinstance(board_obj, dict):
            self._json(200, board_obj)
            return
        self._json(200, saved or {"kind": "asm"})

    def _program_post(self):
        raw = self._read_body()
        incoming = {}
        try:
            incoming = json.loads(raw.decode("utf-8") if raw else "{}")
        except ValueError:
            incoming = {}
        program = merge_program(incoming)
        if not BOARD:
            self._json(200, {"ok": True, "stored": True})
            return
        payload = board_payload(program)
        try:
            status, reply = board_request("/api/message", data=payload, method="POST", timeout=8.0)
        except Exception as exc:
            self._json(200, {"ok": True, "stored": True, "board": str(exc)})
            return
        self.send_response(status)
        self.send_header("Content-Type", "application/json")
        self.send_header("Content-Length", str(len(reply)))
        self.end_headers()
        self.wfile.write(reply)

    def _stream(self):
        self.send_response(200)
        self.send_header("Content-Type", "text/event-stream")
        self.send_header("Connection", "keep-alive")
        self.send_header("X-Accel-Buffering", "no")
        self.end_headers()
        last = None
        try:
            while not STOP.is_set():
                with STATUS_CV:
                    STATUS_CV.wait(timeout=1.0)
                    payload = STATUS
                if payload == last:
                    self.wfile.write(b": ping\n\n")
                else:
                    self.wfile.write(b"data: " + payload + b"\n\n")
                    last = payload
                self.wfile.flush()
        except BrokenPipeError:
            pass

    def log_message(self, format, *args):
        super().log_message(format, *args)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", type=int, default=8765)
    parser.add_argument("--dir", default=os.path.join(os.path.dirname(__file__), "..", "editor"))
    parser.add_argument("--board", default=os.environ.get("ARDUNODES_BOARD", ""),
                        help="Board origin, e.g. http://192.168.4.67")
    args = parser.parse_args()
    global BOARD, LAST_PATH
    BOARD = args.board.rstrip("/")
    root = os.path.abspath(args.dir)
    LAST_PATH = os.path.join(os.path.dirname(os.path.abspath(__file__)), "last-program.json")
    load_last_program()
    os.chdir(root)
    if BOARD:
        threading.Thread(target=poll_board, name="board-poll", daemon=True).start()
    server = ThreadingHTTPServer(("0.0.0.0", args.port), EditorHandler)
    ip = lan_ip()
    print("Editor pack at", root)
    print("Local:  http://127.0.0.1:%d/" % args.port)
    print("LAN:    http://%s:%d/" % (ip, args.port))
    if BOARD:
        print("Gateway: browser -> this server ->", BOARD)
        print("Weather/NAS later: POST /api/var {\"var\":1,\"value\":72} (slots 1-8)")
    else:
        print("No --board; pack only. Add --board http://BOARD_IP for a low-latency gateway.")
    print("Point the board at the LAN URL (USB: python3 scripts/device.py editor http://%s:%d)" % (ip, args.port))
    try:
        server.serve_forever()
    finally:
        STOP.set()
        with STATUS_CV:
            STATUS_CV.notify_all()


if __name__ == "__main__":
    main()

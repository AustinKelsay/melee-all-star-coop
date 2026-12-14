"""Pure-Python ephemeral signaling server matching the Vercel /api/rooms contract.

Used for local testing, LAN play without internet signaling, or self-hosting.
"""
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import hmac
import json
import re
import secrets
import threading
import time

ALPHABET = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789"
BUILD_RE = re.compile(r"^[0-9a-f]{24}$")
MAX_SDP_BYTES = 16384


def normalize_code(raw: str) -> str | None:
    cleaned = raw.strip().upper()
    if cleaned.startswith("HEART-"):
        cleaned = cleaned[6:]
    cleaned = re.sub(r"[^A-Z0-9]", "", cleaned)
    if len(cleaned) != 4 or any(ch not in ALPHABET for ch in cleaned):
        return None
    return cleaned


def is_valid_sdp(sdp: object) -> bool:
    if not isinstance(sdp, str) or not sdp or len(sdp) > MAX_SDP_BYTES:
        return False
    if not sdp.startswith("v=0\r\n"):
        return False
    media = [line.split(" ", 1)[0] for line in sdp.splitlines() if line.startswith("m=")]
    return media == ["m=application"]


class RoomStore:
    def __init__(self):
        self._lock = threading.Lock()
        self._rooms: dict[str, dict] = {}

    def _prune(self, now: float):
        expired = [k for k, v in self._rooms.items() if v["expires_at"] <= now]
        for k in expired:
            del self._rooms[k]

    def create(self, build: str, lan: bool = False, ttl: int = 300) -> dict:
        if not isinstance(build, str) or not BUILD_RE.match(build):
            raise ValueError("Expected a valid 24-hex build stamp")
        now = time.monotonic()
        with self._lock:
            self._prune(now)
            for _ in range(16):
                code = "".join(secrets.choice(ALPHABET) for _ in range(4))
                if code not in self._rooms:
                    token = secrets.token_hex(16)
                    self._rooms[code] = {
                        "code": code,
                        "build": build,
                        "lan": bool(lan),
                        "host_token": token,
                        "guest_token": None,
                        "stage": "waiting",
                        "offer": None,
                        "answer": None,
                        "expires_at": now + ttl,
                    }
                    return {
                        "code": code,
                        "displayCode": f"HEART-{code}",
                        "hostToken": token,
                        "expiresIn": ttl,
                    }
        raise RuntimeError("Could not allocate room code")

    def join(self, raw_code: str, build: str, ttl: int = 180) -> tuple[int, dict]:
        code = normalize_code(raw_code)
        if not code:
            return 400, {"error": "Invalid room code"}
        if not isinstance(build, str) or not BUILD_RE.match(build):
            return 400, {"error": "Expected a valid 24-hex build stamp"}
        now = time.monotonic()
        with self._lock:
            self._prune(now)
            room = self._rooms.get(code)
            if not room:
                return 404, {"error": "Room not found or expired"}
            if room["build"] != build:
                return 409, {"error": "Campaign builds differ. Update both players to the same version."}
            if room["guest_token"]:
                return 409, {"error": "This room already has two players."}
            token = secrets.token_hex(16)
            room["guest_token"] = token
            room["stage"] = "joined"
            room["expires_at"] = now + ttl
            return 200, {
                "code": code,
                "displayCode": f"HEART-{code}",
                "guestToken": token,
                "build": room["build"],
                "lan": room["lan"],
            }

    def get(self, raw_code: str, token: str) -> tuple[int, dict]:
        code = normalize_code(raw_code)
        if not code:
            return 400, {"error": "Invalid room code"}
        now = time.monotonic()
        with self._lock:
            self._prune(now)
            room = self._rooms.get(code)
            if not room:
                return 404, {"error": "Room not found or expired"}
            is_host = bool(token) and hmac.compare_digest(token, room["host_token"])
            is_guest = bool(token and room["guest_token"]) and hmac.compare_digest(token, room["guest_token"])
            if not is_host and not is_guest:
                return 403, {"error": "Unauthorized room token"}
            return 200, {
                "code": code,
                "displayCode": f"HEART-{code}",
                "stage": room["stage"],
                "build": room["build"],
                "lan": room["lan"],
                "guestJoined": bool(room["guest_token"]),
                "offer": room["offer"] if is_guest else bool(room["offer"]),
                "answer": room["answer"] if is_host else bool(room["answer"]),
            }

    def signal(self, raw_code: str, token: str, action: str, sdp: object, ttl: int = 120) -> tuple[int, dict]:
        code = normalize_code(raw_code)
        if not code:
            return 400, {"error": "Invalid room code"}
        if not is_valid_sdp(sdp):
            return 400, {"error": "Expected a data-only WebRTC session description"}
        now = time.monotonic()
        with self._lock:
            self._prune(now)
            room = self._rooms.get(code)
            if not room:
                return 404, {"error": "Room not found or expired"}
            if action == "offer":
                if not token or not hmac.compare_digest(token, room["host_token"]):
                    return 403, {"error": "Only the host can publish an offer"}
                if not room["guest_token"]:
                    return 409, {"error": "Wait for guest to join before publishing an offer"}
                room["offer"] = sdp
                room["stage"] = "offered"
                room["expires_at"] = now + ttl
                return 200, {"ok": True, "stage": room["stage"]}
            if action == "answer":
                if not token or not room["guest_token"] or not hmac.compare_digest(token, room["guest_token"]):
                    return 403, {"error": "Only the guest can publish an answer"}
                if not room["offer"]:
                    return 409, {"error": "Wait for host offer before publishing an answer"}
                room["answer"] = sdp
                room["stage"] = "answered"
                room["expires_at"] = now + ttl
                return 200, {"ok": True, "stage": room["stage"]}
            return 400, {"error": "Unknown action"}

    def delete(self, raw_code: str, token: str) -> tuple[int, dict]:
        code = normalize_code(raw_code)
        if not code:
            return 400, {"error": "Invalid room code"}
        now = time.monotonic()
        with self._lock:
            self._prune(now)
            room = self._rooms.get(code)
            if not room:
                return 404, {"error": "Room not found or expired"}
            is_host = bool(token) and hmac.compare_digest(token, room["host_token"])
            is_guest = bool(token and room["guest_token"]) and hmac.compare_digest(token, room["guest_token"])
            if not is_host and not is_guest:
                return 403, {"error": "Unauthorized room token"}
            del self._rooms[code]
            return 200, {"ok": True}


def make_handler(store: RoomStore):
    class Handler(BaseHTTPRequestHandler):
        def log_message(self, format, *args):
            return

        def _send(self, status: int, payload: dict):
            raw = json.dumps(payload).encode("utf-8")
            self.send_response(status)
            self.send_header("Content-Type", "application/json")
            self.send_header("Cache-Control", "no-store")
            self.send_header("Content-Length", str(len(raw)))
            self.end_headers()
            self.wfile.write(raw)

        def _read_json(self) -> dict | None:
            length = int(self.headers.get("Content-Length") or "0")
            if length > 32768:
                self._send(413, {"error": "Payload too large"})
                return None
            raw = self.rfile.read(length) if length else b"{}"
            try:
                data = json.loads(raw.decode("utf-8"))
                return data if isinstance(data, dict) else {}
            except (UnicodeDecodeError, json.JSONDecodeError):
                self._send(400, {"error": "Invalid JSON"})
                return None

        def do_GET(self):
            path = self.path.split("?", 1)[0].rstrip("/")
            if path == "/api/health":
                return self._send(200, {"ok": True, "service": "last-heart-signal"})
            if path.startswith("/api/rooms/"):
                code = path[len("/api/rooms/"):]
                status, data = store.get(code, self.headers.get("X-Room-Token", ""))
                return self._send(status, data)
            self._send(404, {"error": "Not found"})

        def do_POST(self):
            path = self.path.split("?", 1)[0].rstrip("/")
            body = self._read_json()
            if body is None:
                return
            if path == "/api/rooms":
                try:
                    data = store.create(body.get("build", ""), bool(body.get("lan", False)))
                    return self._send(201, data)
                except ValueError as err:
                    return self._send(400, {"error": str(err)})
                except RuntimeError as err:
                    return self._send(503, {"error": str(err)})
            if path.startswith("/api/rooms/"):
                code = path[len("/api/rooms/"):]
                action = body.get("action", "")
                if action == "join":
                    status, data = store.join(code, body.get("build", ""))
                    return self._send(status, data)
                if action in ("offer", "answer"):
                    status, data = store.signal(code, self.headers.get("X-Room-Token", ""), action, body.get("sdp"))
                    return self._send(status, data)
                return self._send(400, {"error": "Unknown action (expected join, offer, or answer)"})
            self._send(404, {"error": "Not found"})

        def do_DELETE(self):
            path = self.path.split("?", 1)[0].rstrip("/")
            if path.startswith("/api/rooms/"):
                code = path[len("/api/rooms/"):]
                status, data = store.delete(code, self.headers.get("X-Room-Token", ""))
                return self._send(status, data)
            self._send(404, {"error": "Not found"})

    return Handler


class LocalSignalServer:
    """In-process background HTTP signaling server for tests and LAN."""
    def __init__(self, host: str = "127.0.0.1", port: int = 0):
        self.store = RoomStore()
        self.httpd = ThreadingHTTPServer((host, port), make_handler(self.store))
        self.host, self.port = self.httpd.server_address[:2]
        self._thread = threading.Thread(target=self.httpd.serve_forever, daemon=True)

    @property
    def url(self) -> str:
        return f"http://{self.host}:{self.port}"

    def start(self):
        self._thread.start()
        return self

    def stop(self):
        self.httpd.shutdown()
        self.httpd.server_close()


if __name__ == "__main__":
    import argparse
    parser = argparse.ArgumentParser(description="Run a local Last Heart signaling server")
    parser.add_argument("--host", default="0.0.0.0")
    parser.add_argument("--port", type=int, default=8787)
    args = parser.parse_args()
    srv = LocalSignalServer(args.host, args.port).start()
    print(f"Last Heart signaling server listening on {srv.url}", flush=True)
    try:
        while True:
            time.sleep(3600)
    except KeyboardInterrupt:
        srv.stop()

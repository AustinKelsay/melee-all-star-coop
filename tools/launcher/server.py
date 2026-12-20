"""Loopback-only asyncio HTTP + SSE server for The Last Heart cross-platform GUI launcher."""
import asyncio
import hmac
import json
import os
from pathlib import Path
import secrets
import shutil
import subprocess
import sys
from urllib.parse import parse_qs, urlparse
import webbrowser

import records

from .config import ROOT, pick_iso_dialog
from .session import LauncherController
from .signal_client import SignalClient

UI_DIR = Path(__file__).resolve().parent / "ui"


def _open_path(path: Path):
    if sys.platform == "win32":
        os.startfile(str(path))
    else:
        opener = "open" if sys.platform == "darwin" else "xdg-open"
        subprocess.Popen([opener, str(path)], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)


def open_replays(records_root=None) -> dict:
    path = (records_root or ROOT / ".local") / "arena"
    try:
        path.mkdir(parents=True, exist_ok=True)
        _open_path(path)
    except OSError:
        return {"ok": False, "path": str(path), "message": f"Could not open the replays folder. Check {path}."}
    return {"ok": True, "path": str(path), "message": "Opening the replays folder."}


def open_guide() -> dict:
    name = "The_Last_Heart_Player_Guide.pdf"
    for folder in (ROOT / "dist", ROOT, ROOT.parent):
        path = folder / name
        if path.is_file():
            break
    else:
        return {"ok": False, "path": "", "message": f"Player Guide not found. Look for {name} in the release."}
    try:
        _open_path(path)
    except OSError:
        return {"ok": False, "path": str(path), "message": f"Could not start the PDF viewer. Open {path} manually."}
    return {"ok": True, "path": str(path), "message": "Opening the Player Guide in your PDF viewer."}


class LauncherServer:
    def __init__(self, controller: LauncherController, *, host: str = "127.0.0.1", port: int = 0,
                 records_root: Path | None = None):
        self.controller = controller
        self.host = host
        self.port = port
        self.records_root = records_root or controller.records_root
        self.token = secrets.token_urlsafe(24)
        self._server: asyncio.AbstractServer | None = None
        self._shutdown_event = asyncio.Event()
        self._window_timeout: asyncio.TimerHandle | None = None
        self._window_grace: float | None = None
        self._windows = 0

    @property
    def url(self) -> str:
        return f"http://{self.host}:{self.port}"

    @property
    def entry_url(self) -> str:
        return f"{self.url}/?token={self.token}"

    async def start(self):
        self._server = await asyncio.start_server(self._handle_client, self.host, self.port)
        sock = self._server.sockets[0]
        self.port = sock.getsockname()[1]
        return self

    def request_shutdown(self):
        self._shutdown_event.set()

    def watch_window(self, *, grace=5.0):
        self._window_grace = grace
        # Release the desktop lock even if the browser fails before connecting.
        self._window_timeout = asyncio.get_running_loop().call_later(60, self.request_shutdown)

    async def stop(self):
        self.request_shutdown()
        if self._window_timeout:
            self._window_timeout.cancel()
        await self.controller.disconnect()
        if self._server:
            self._server.close()
            await self._server.wait_closed()
            self._server = None

    async def wait_closed(self):
        await self._shutdown_event.wait()

    def _allowed_hosts(self) -> set[str]:
        return {f"127.0.0.1:{self.port}", f"localhost:{self.port}"}

    def _allowed_origins(self) -> set[str]:
        return {f"http://127.0.0.1:{self.port}", f"http://localhost:{self.port}"}

    def _check_token(self, provided: str) -> bool:
        return bool(provided) and hmac.compare_digest(provided, self.token)

    async def _send_response(
        self,
        writer: asyncio.StreamWriter,
        status: int,
        reason: str,
        body: bytes,
        content_type: str = "application/json; charset=utf-8",
    ):
        headers = (
            f"HTTP/1.1 {status} {reason}\r\n"
            f"Content-Type: {content_type}\r\n"
            f"Content-Length: {len(body)}\r\n"
            "Cache-Control: no-store\r\n"
            "X-Content-Type-Options: nosniff\r\n"
            "Connection: close\r\n\r\n"
        ).encode("ascii")
        writer.write(headers + body)
        await writer.drain()

    async def _send_json(self, writer: asyncio.StreamWriter, status: int, payload: dict):
        reason = {200: "OK", 400: "Bad Request", 403: "Forbidden", 404: "Not Found", 405: "Method Not Allowed", 500: "Internal Server Error"}.get(status, "OK")
        await self._send_response(writer, status, reason, json.dumps(payload).encode("utf-8"))

    async def _handle_client(self, reader: asyncio.StreamReader, writer: asyncio.StreamWriter):
        try:
            request_line = await asyncio.wait_for(reader.readline(), timeout=10.0)
            if not request_line:
                return
            parts = request_line.decode("iso-8859-1", errors="replace").strip().split(" ")
            if len(parts) < 2:
                await self._send_json(writer, 400, {"error": "Malformed request"})
                return
            method, target = parts[0].upper(), parts[1]

            headers: dict[str, str] = {}
            header_count = 0
            while True:
                line = await asyncio.wait_for(reader.readline(), timeout=10.0)
                if not line or line in (b"\r\n", b"\n"):
                    break
                header_count += 1
                if header_count > 64:
                    await self._send_json(writer, 400, {"error": "Too many headers"})
                    return
                decoded = line.decode("iso-8859-1", errors="replace")
                if ":" in decoded:
                    k, v = decoded.split(":", 1)
                    headers[k.strip().lower()] = v.strip()

            host = headers.get("host", "")
            if host not in self._allowed_hosts():
                await self._send_json(writer, 403, {"error": "Forbidden host"})
                return

            origin = headers.get("origin", "")
            if origin and origin not in self._allowed_origins():
                await self._send_json(writer, 403, {"error": "Forbidden origin"})
                return

            parsed = urlparse(target)
            path = parsed.path
            qs = parse_qs(parsed.query)
            header_token = headers.get("x-launcher-token", "")
            token = header_token if method != "GET" else (header_token or qs.get("token", [""])[0])

            if method == "GET" and path == "/favicon.ico":
                icon = ROOT / "tools/desktop/heart.svg"
                if icon.is_file():
                    await self._send_response(writer, 200, "OK", icon.read_bytes(), "image/svg+xml")
                else:
                    await self._send_response(writer, 204, "No Content", b"", "text/plain; charset=utf-8")
                return

            if method == "GET" and path == "/":
                if not self._check_token(token):
                    await self._send_response(writer, 403, "Forbidden", b"Forbidden: launch via The Last Heart.", "text/plain; charset=utf-8")
                    return
                html = (UI_DIR / "index.html").read_text(encoding="utf-8").replace("__LAUNCHER_TOKEN__", self.token)
                await self._send_response(writer, 200, "OK", html.encode("utf-8"), "text/html; charset=utf-8")
                return

            if not self._check_token(token):
                await self._send_json(writer, 403, {"error": "Invalid launcher token"})
                return

            if method == "GET" and path == "/api/state":
                await self._send_json(writer, 200, self.controller.snapshot())
                return

            if method == "GET" and path == "/api/records":
                summary = await asyncio.to_thread(records.career_summary, self.records_root)
                return await self._send_json(writer, 200, summary)

            if method == "GET" and path == "/api/events":
                await self._handle_sse(reader, writer)
                return

            if method != "POST":
                await self._send_json(writer, 405, {"error": "Method not allowed"})
                return

            raw_length = headers.get("content-length")
            if raw_length is None or raw_length == "":
                length = 0
            else:
                try:
                    length = int(raw_length)
                except ValueError:
                    await self._send_json(writer, 400, {"error": "Invalid Content-Length"})
                    return
            if length < 0 or length > 131072:
                await self._send_json(writer, 400, {"error": "Payload too large"})
                return
            raw_body = await reader.readexactly(length) if length else b"{}"
            try:
                body = json.loads(raw_body.decode("utf-8")) if raw_body else {}
                if not isinstance(body, dict):
                    body = {}
            except (UnicodeDecodeError, json.JSONDecodeError):
                await self._send_json(writer, 400, {"error": "Invalid JSON body"})
                return

            await self._dispatch_post(writer, path, body)
        except (asyncio.IncompleteReadError, ConnectionResetError, BrokenPipeError, TimeoutError):
            return
        except Exception as exc:
            try:
                await self._send_json(writer, 500, {"error": str(exc)})
            except Exception:
                pass
        finally:
            try:
                writer.close()
                await writer.wait_closed()
            except Exception:
                pass

    async def _handle_sse(self, reader: asyncio.StreamReader, writer: asyncio.StreamWriter):
        header = (
            "HTTP/1.1 200 OK\r\n"
            "Content-Type: text/event-stream; charset=utf-8\r\n"
            "Cache-Control: no-store\r\n"
            "Connection: keep-alive\r\n\r\n"
        ).encode("ascii")
        q = self.controller.subscribe()
        self._windows += 1
        if self._window_timeout:
            self._window_timeout.cancel()
        eof = asyncio.create_task(reader.read(1))
        update = asyncio.create_task(q.get())
        try:
            writer.write(header)
            writer.write(f"data: {json.dumps(self.controller.snapshot())}\n\n".encode("utf-8"))
            await writer.drain()
            while not self._shutdown_event.is_set():
                done, _ = await asyncio.wait((eof, update), timeout=15, return_when=asyncio.FIRST_COMPLETED)
                if eof in done:
                    break
                if update in done:
                    writer.write(f"data: {json.dumps(update.result())}\n\n".encode("utf-8"))
                    update = asyncio.create_task(q.get())
                else:
                    writer.write(b": keepalive\n\n")
                await writer.drain()
        except (ConnectionResetError, BrokenPipeError):
            pass
        finally:
            self.controller.unsubscribe(q)
            self._windows -= 1
            if not self._windows and self._window_grace is not None and not self._shutdown_event.is_set():
                self._window_timeout = asyncio.get_running_loop().call_later(self._window_grace, self.request_shutdown)
            eof.cancel()
            update.cancel()
            await asyncio.gather(eof, update, return_exceptions=True)

    async def _dispatch_post(self, writer: asyncio.StreamWriter, path: str, body: dict):
        try:
            if path == "/api/prefs":
                res = await self.controller.update_prefs(body)
                return await self._send_json(writer, 200, res)
            if path == "/api/refresh":
                await self.controller.refresh_env()
                return await self._send_json(writer, 200, self.controller.snapshot())
            if path in ("/api/check-update", "/api/apply-update"):
                result = self.controller.start_update(install=path == "/api/apply-update")
                return await self._send_json(writer, 200, result)
            if path == "/api/install-game":
                return await self._send_json(writer, 200, self.controller.install_game())
            if path == "/api/bench-ai":
                return await self._send_json(writer, 200, await self.controller.benchmark_pro_ai())
            if path == "/api/install-bosses-plus":
                return await self._send_json(writer, 200, self.controller.install_bosses_plus())
            if path == "/api/install-bosses":
                return await self._send_json(writer, 200, self.controller.install_bosses())
            if path == "/api/install-plus":
                return await self._send_json(writer, 200, self.controller.install_plus())
            if path == "/api/open-replays":
                return await self._send_json(writer, 200, await asyncio.to_thread(open_replays, self.records_root))
            if path == "/api/sky":
                sky = await asyncio.to_thread(records.set_sky, self.records_root, body.get("sky"))
                return await self._send_json(writer, 200, {"sky": sky})
            if path == "/api/open-guide":
                return await self._send_json(writer, 200, await asyncio.to_thread(open_guide))
            if path == "/api/pick-iso":
                initial = str(Path(self.controller.prefs["disc"]).parent) if self.controller.prefs["disc"] else ""
                picked = await asyncio.to_thread(pick_iso_dialog, initial)
                if picked:
                    await self.controller.update_prefs({"disc": picked})
                return await self._send_json(writer, 200, {"picked": picked or "", "state": self.controller.snapshot()})
            if path == "/api/test-signal":
                url = str(body.get("url") or self.controller.prefs["signal_url"]).strip()
                client = SignalClient(url)
                health = await client.health()
                return await self._send_json(writer, 200, {"ok": bool(health.get("ok")), "health": health})
            if path == "/api/local":
                res = await self.controller.open_local(str(body.get("kind", "solo")))
                return await self._send_json(writer, 200, res)
            if path == "/api/host":
                res = await self.controller.start_host(
                    method=str(body.get("method", "room")),
                    lan=body.get("lan"),
                )
                return await self._send_json(writer, 200, res)
            if path == "/api/host/direct-answer":
                res = await self.controller.complete_host_direct(str(body.get("code", "")))
                return await self._send_json(writer, 200, res)
            if path == "/api/join":
                res = await self.controller.start_join(
                    method=str(body.get("method", "room")),
                    code=str(body.get("code", "")),
                )
                return await self._send_json(writer, 200, res)
            if path == "/api/return-to-lobby":
                res = await self.controller.return_to_lobby()
                return await self._send_json(writer, 200, res)
            if path == "/api/disconnect":
                res = await self.controller.disconnect()
                return await self._send_json(writer, 200, res)
            if path == "/api/config":
                res = await self.controller.update_config(
                    body.get("patch") or {},
                    reset_mode=body.get("resetMode"),
                )
                return await self._send_json(writer, 200, res)
            if path == "/api/report":
                return await self._send_json(writer, 200, await self.controller.save_report())
            if path == "/api/run-code/copy":
                return await self._send_json(writer, 200, await self.controller.copy_run_code())
            if path == "/api/run-code":
                return await self._send_json(writer, 200, await self.controller.apply_run_code(body.get("code")))
            if path == "/api/daily":
                return await self._send_json(writer, 200, await self.controller.apply_daily())
            if path == "/api/preset":
                return await self._send_json(writer, 200, await self.controller.apply_preset(body.get("id")))
            if path == "/api/favorite":
                res = await self.controller.favorite(body.get("action"), body.get("slot"), body.get("name"))
                return await self._send_json(writer, 200, res)
            if path == "/api/load-seed":
                state = await self.controller.load_seed(body.get("config"), body.get("mode"))
                return await self._send_json(writer, 200, state)
            if path == "/api/boss-rush":
                return await self._send_json(writer, 200, await self.controller.apply_boss_rush())
            if path == "/api/ready":
                res = await self.controller.set_ready(bool(body.get("ready", False)))
                return await self._send_json(writer, 200, res)
            if path == "/api/launch":
                res = await self.controller.launch_run(practice_fight=int(body.get("practiceFight", 0) or 0))
                return await self._send_json(writer, 200, res)
            if path == "/api/shutdown":
                await self._send_json(writer, 200, {"ok": True})
                self.request_shutdown()
                return
            await self._send_json(writer, 404, {"error": "Unknown API endpoint"})
        except ValueError as err:
            await self._send_json(writer, 400, {"error": str(err)})


def open_app_window(url: str):
    """Open the launcher in a chromeless app window when a Chromium browser exists, else default browser."""
    candidates = (
        ["msedge", "chrome", "brave"] if sys.platform == "win32"
        else ["chromium", "google-chrome", "google-chrome-stable", "brave", "microsoft-edge"]
    )
    for name in candidates:
        exe = shutil.which(name)
        if exe:
            try:
                subprocess.Popen(
                    [exe, f"--app={url}", "--window-size=1040,760"],
                    stdout=subprocess.DEVNULL,
                    stderr=subprocess.DEVNULL,
                )
                return
            except OSError:
                pass
    webbrowser.open(url)

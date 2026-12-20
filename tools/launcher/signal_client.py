"""Stdlib HTTP client for the ephemeral Last Heart room-code signaling API."""
import asyncio
import json
import re
import urllib.error
from urllib.parse import urlsplit
import urllib.request

from native.invite import BUILD_MISMATCH

ROOM_CODE_RE = re.compile(r"^[A-Z0-9]{4}$")
LOOPBACK_HOSTS = ("127.0.0.1", "localhost", "::1")
MAX_RESPONSE_BYTES = 65536
MAX_ERROR_BYTES = 8192


class SignalError(ValueError):
    """Actionable user-facing error from the signaling service."""


def _validate_url(url: str, *, allow_loopback: bool = False) -> str:
    parts = urlsplit(url)
    if not parts.hostname or (parts.scheme != "https" and not (
            allow_loopback and parts.scheme == "http" and parts.hostname in LOOPBACK_HOSTS)):
        raise SignalError("Signaling server URL must use https:// (or http:// on localhost).")
    return url


class _SignalRedirects(urllib.request.HTTPRedirectHandler):
    def __init__(self, allow_loopback: bool = False):
        super().__init__()
        self.allow_loopback = allow_loopback

    def redirect_request(self, req, fp, code, msg, headers, newurl):
        return super().redirect_request(
            req, fp, code, msg, headers, _validate_url(newurl, allow_loopback=self.allow_loopback)
        )


def _normalize_room_code(code: str) -> str:
    clean = str(code).strip().upper()
    if clean.startswith("HEART-"):
        clean = clean[6:]
    if not ROOM_CODE_RE.fullmatch(clean):
        raise SignalError("Room codes are 4 letters or numbers (e.g. HEART-ABCD).")
    return clean


def _request_sync(
    url: str,
    *,
    method: str = "GET",
    body: dict | None = None,
    token: str = "",
    timeout: float = 10.0,
    allow_loopback: bool = False,
) -> dict:
    _validate_url(url, allow_loopback=allow_loopback)
    data = json.dumps(body).encode("utf-8") if body is not None else None
    headers = {"Accept": "application/json"}
    if data is not None:
        headers["Content-Type"] = "application/json"
    if token:
        headers["X-Room-Token"] = token
    req = urllib.request.Request(url, data=data, headers=headers, method=method)
    opener = urllib.request.build_opener(_SignalRedirects(allow_loopback))
    try:
        with opener.open(req, timeout=timeout) as resp:
            raw_bytes = resp.read(MAX_RESPONSE_BYTES + 1)
            if len(raw_bytes) > MAX_RESPONSE_BYTES:
                raise SignalError("Signaling server response was too large.")
            raw = raw_bytes.decode("utf-8")
            parsed = json.loads(raw) if raw else {}
            if not isinstance(parsed, dict):
                raise SignalError("Invalid response from signaling server.")
            return parsed
    except SignalError:
        raise
    except (UnicodeDecodeError, json.JSONDecodeError) as err:
        raise SignalError("Invalid response from signaling server.") from err
    except urllib.error.HTTPError as err:
        msg = f"Signaling server error ({err.code})"
        try:
            payload = json.loads(err.read(MAX_ERROR_BYTES).decode("utf-8", errors="replace"))
            if isinstance(payload, dict) and payload.get("error"):
                msg = str(payload["error"])[:240]
        except Exception:
            pass
        finally:
            err.close()
        if "builds differ" in msg.lower():
            msg = BUILD_MISMATCH
        raise SignalError(msg) from err
    except urllib.error.URLError as err:
        raise SignalError(f"Could not reach signaling server ({err.reason}). Check URL or use Direct Code.") from err
    except TimeoutError as err:
        raise SignalError("Signaling server timed out.") from err


class SignalClient:
    def __init__(self, base_url: str):
        base = base_url.strip().rstrip("/")
        _validate_url(base, allow_loopback=True)
        self.base = base
        self._allow_loopback = urlsplit(base).scheme == "http"

    async def _call(self, path: str, *, method: str = "GET", body: dict | None = None, token: str = "", timeout: float = 10.0) -> dict:
        return await asyncio.to_thread(
            _request_sync,
            f"{self.base}{path}",
            method=method,
            body=body,
            token=token,
            timeout=timeout,
            allow_loopback=self._allow_loopback,
        )

    async def health(self) -> dict:
        return await self._call("/api/health", timeout=5.0)

    async def create_room(self, build: str, *, lan: bool = False) -> dict:
        return await self._call("/api/rooms", method="POST", body={"build": build, "lan": lan})

    async def join_room(self, code: str, build: str) -> dict:
        clean = _normalize_room_code(code)
        return await self._call(f"/api/rooms/{clean}", method="POST", body={"action": "join", "build": build})

    async def get_room(self, code: str, token: str) -> dict:
        clean = _normalize_room_code(code)
        return await self._call(f"/api/rooms/{clean}", method="GET", token=token)

    async def send_signal(self, code: str, token: str, kind: str, sdp: str) -> dict:
        clean = _normalize_room_code(code)
        return await self._call(f"/api/rooms/{clean}", method="POST", body={"action": kind, "sdp": sdp}, token=token)

    async def delete_room(self, code: str, token: str) -> None:
        try:
            clean = _normalize_room_code(code)
            await self._call(f"/api/rooms/{clean}", method="DELETE", token=token, timeout=4.0)
        except SignalError:
            pass

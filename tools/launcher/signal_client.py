"""Stdlib HTTP client for the ephemeral Last Heart room-code signaling API."""
import asyncio
import json
import urllib.error
import urllib.request

from native.invite import BUILD_MISMATCH


class SignalError(ValueError):
    """Actionable user-facing error from the signaling service."""


def _request_sync(url: str, *, method: str = "GET", body: dict | None = None, token: str = "", timeout: float = 10.0) -> dict:
    data = json.dumps(body).encode("utf-8") if body is not None else None
    headers = {"Accept": "application/json"}
    if data is not None:
        headers["Content-Type"] = "application/json"
    if token:
        headers["X-Room-Token"] = token
    req = urllib.request.Request(url, data=data, headers=headers, method=method)
    try:
        with urllib.request.urlopen(req, timeout=timeout) as resp:
            raw = resp.read().decode("utf-8")
            return json.loads(raw) if raw else {}
    except urllib.error.HTTPError as err:
        msg = f"Signaling server error ({err.code})"
        try:
            payload = json.loads(err.read().decode("utf-8"))
            if isinstance(payload, dict) and payload.get("error"):
                msg = str(payload["error"])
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
        if not base.startswith(("http://", "https://")):
            raise SignalError("Signaling server URL must start with https:// or http://")
        self.base = base

    async def _call(self, path: str, *, method: str = "GET", body: dict | None = None, token: str = "", timeout: float = 10.0) -> dict:
        return await asyncio.to_thread(
            _request_sync,
            f"{self.base}{path}",
            method=method,
            body=body,
            token=token,
            timeout=timeout,
        )

    async def health(self) -> dict:
        return await self._call("/api/health", timeout=5.0)

    async def create_room(self, build: str, *, lan: bool = False) -> dict:
        return await self._call("/api/rooms", method="POST", body={"build": build, "lan": lan})

    async def join_room(self, code: str, build: str) -> dict:
        clean = code.strip().upper()
        if clean.startswith("HEART-"):
            clean = clean[6:]
        return await self._call(f"/api/rooms/{clean}", method="POST", body={"action": "join", "build": build})

    async def get_room(self, code: str, token: str) -> dict:
        return await self._call(f"/api/rooms/{code}", method="GET", token=token)

    async def send_signal(self, code: str, token: str, kind: str, sdp: str) -> dict:
        return await self._call(f"/api/rooms/{code}", method="POST", body={"action": kind, "sdp": sdp}, token=token)

    async def delete_room(self, code: str, token: str) -> None:
        try:
            await self._call(f"/api/rooms/{code}", method="DELETE", token=token, timeout=4.0)
        except SignalError:
            pass

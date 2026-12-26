"""Persistent WebRTC room manager, local Solo/Couch launcher, and live state hub."""
import asyncio
import base64
import json
import os
from pathlib import Path
import shutil
import socket
import sys
import time
import zlib

from aiortc import RTCConfiguration, RTCIceServer, RTCPeerConnection, RTCSessionDescription

from native import diagnostics, preflight, pro_ai, relay
from native.invite import BUILD_MISMATCH, classic_settings

from . import updater
from .config import DEFAULT_PREFS, ROOT, check_environment, load_prefs, model_base, save_prefs
from .modes import (
    MODES, PRESETS, can_train_partner, catalog_payload, daily_challenge, decode_run_code, default_config,
    encode_run_code, encounter_mask, normalize_config, random_seed, summarize, to_classic_spec, true_solo,
)
from .signal_client import SignalClient, SignalError

GEN_TAG = 0xFE


def encode_direct_code(prefix: str, build: str, sdp: str, lan: bool = False) -> str:
    data = base64.urlsafe_b64encode(zlib.compress(sdp.encode("utf-8"), 9)).decode("ascii")
    return f"{prefix}.{build}.{int(bool(lan))}.{data}"


def decode_direct_code(raw: str, expected_prefix: str, expected_build: str) -> tuple[str, bool]:
    text = raw.strip()
    if len(text) > 8192:
        raise ValueError("Connection code is too long.")
    parts = text.split(".")
    if len(parts) != 4:
        raise ValueError("Expected a complete direct connection code.")
    prefix, build, lan_flag, data = parts
    if prefix != expected_prefix or lan_flag not in ("0", "1"):
        raise ValueError(f"Expected a {expected_prefix} direct code.")
    if build != expected_build:
        raise ValueError(BUILD_MISMATCH)
    decoder = zlib.decompressobj()
    try:
        raw_bytes = decoder.decompress(base64.b64decode(data.encode("ascii"), altchars=b"-_", validate=True), 32768)
    except Exception as exc:
        raise ValueError("Damaged connection code.") from exc
    if not decoder.eof or decoder.unused_data:
        raise ValueError("Connection code exceeds maximum size.")
    try:
        sdp = raw_bytes.decode("utf-8")
    except UnicodeDecodeError as exc:
        raise ValueError("Damaged connection code.") from exc
    if not sdp.startswith("v=0\r\n") or [l.split()[0] for l in sdp.splitlines() if l.startswith("m=")] != ["m=application"]:
        raise ValueError("Expected a data-only WebRTC invitation.")
    return sdp, lan_flag == "1"


def _linux_x11_wrapper() -> list[str]:
    """Handle XWayland setups where /tmp/.X11-unix/X0_ is the live display socket."""
    if sys.platform != "linux":
        return []
    x0 = Path("/tmp/.X11-unix/X0")
    x0_alt = Path("/tmp/.X11-unix/X0_")
    if not x0.exists() and x0_alt.exists() and shutil.which("bwrap"):
        return [
            "bwrap", "--bind", "/", "/", "--dev-bind", "/dev", "/dev",
            "--tmpfs", "/tmp/.X11-unix", "--ro-bind", str(x0_alt), str(x0), "--",
        ]
    return []


SOLO_RULES = ("partner", "partner_level", "partner_mode", "solo_scaling")


class LauncherController:
    """Owns launcher state, local launches, signaling, persistent WebRTC lobby, and SSE notifications."""

    def __init__(self, *, prefs_path: Path | None = None, records_root: Path | None = None,
                 game_launcher=None, stun_servers=None):
        self.records_root = (records_root or ROOT / ".local").resolve()
        self._prefs_path = prefs_path
        self._game_launcher = game_launcher  # Optional injectable async hook for tests
        self._stun_servers = stun_servers    # Optional override (e.g. [] for loopback tests)
        self.prefs = load_prefs(prefs_path) if prefs_path else load_prefs()
        self.env = check_environment(self.prefs["disc"])
        self._reset_update()
        self._refresh_lock = asyncio.Lock()
        self.plus_install = dict(running=False, percent=0, status="", error="")
        self.boss_install = self.plus_install.copy()
        self.boss_plus_install = self.plus_install.copy()
        self.peer_boss_tier = self.active_boss_tier = 0
        self.peer_heavy_ok = self.active_heavy_ok = False
        self.bench_running = False
        self.bench_error = ""
        self.game_install = dict(running=False, percent=0, status="", error="")
        self._install_task: asyncio.Task | None = None
        self._subscribers: set[asyncio.Queue] = set()
        self._bg_tasks: set[asyncio.Task] = set()
        self._negotiation: asyncio.Task | None = None

        # Active session / room state
        self.view = "home"  # home | connecting | lobby | playing
        self.play_kind = "solo"  # solo | couch | host | join
        self.connect_method = "room"  # room | direct
        self.room_code = ""
        self.display_code = ""
        self.status_text = ""
        self.error_text = ""
        self.direct_offer_code = ""
        self.direct_answer_code = ""
        self.rtt_ms: int | None = None
        self.peer_connected = False
        self.peer_models: int | None = None
        self.peer_platform = ""
        self.config = normalize_config(self.prefs["config"])
        self.config_rev = 1
        self.last_changed: list[str] = []
        self.host_ready = False
        self.guest_ready = False
        self.active_gen: int | None = None
        self.next_gen = 1
        self.last_seen_gen = 0
        self.launch_in_progress = False
        self._game_task: asyncio.Task | None = None
        self._finish_lock = asyncio.Lock()
        self.active_spec = ""
        self.last_run_note = ""

        # Live WebRTC & subprocess handles
        self._pc: RTCPeerConnection | None = None
        self._arena_ch = None
        self._lobby_ch = None
        self._probe: preflight.PeerCheck | None = None
        self._closed_event: asyncio.Event | None = None
        self._signal_code = ""
        self._signal_token = ""
        self._signal_client: SignalClient | None = None
        self._game_proc: asyncio.subprocess.Process | None = None
        self._local_task: asyncio.Task | None = None
        self._game_pipe: socket.socket | None = None
        self._relay_receive = None
        self._win_transports: list = []

    def _save_prefs(self, **changes):
        prefs = {**self.prefs, **changes}
        self.prefs = save_prefs(prefs, self._prefs_path) if self._prefs_path else save_prefs(prefs)

    async def refresh_env(self) -> dict:
        # Disc and model verification can take seconds. Keep the lobby responsive.
        async with self._refresh_lock:
            disc = self.prefs["disc"]
            env = await asyncio.to_thread(check_environment, disc)
            if disc == self.prefs["disc"]:
                self.env = env
                self._emit()
        return self.env

    def _reset_update(self):
        self._release = None
        hint = "Ready to check" if self.prefs["update_url"] else "Add a release URL to check for updates"
        self.update = dict(current=updater.APP_VERSION, status=hint, running=False, percent=0,
                           available=False, version="", notes="", error="", installed=False)

    def _require_current(self):
        if self.update["installed"] or (self.update["running"] and self._release is not None):
            raise ValueError("Finish the update and restart the launcher first.")

    def start_update(self, *, install=False):
        self._require_current()
        if self.update["running"]:
            return self.snapshot()
        if install:
            if not self._release:
                raise ValueError("Check for updates first.")
            if self.view != "home" or self._pc or self.launch_in_progress or any(
                    task["running"] for task in (self.plus_install, self.boss_install, self.boss_plus_install, self.game_install)):
                raise ValueError("Return Home and finish other downloads before installing.")
        else:
            self._reset_update()
            if not self.prefs["update_url"]:
                self._emit()
                return self.snapshot()
        self.update.update(running=True, status="Downloading" if install else "Checking for updates…",
                           percent=0, error="")
        self._spawn(self._run_update(install))
        self._emit()
        return self.snapshot()

    async def _run_update(self, install):
        loop = asyncio.get_running_loop()

        def report(stage, percent):
            self.update.update(status=stage, percent=percent)
            self._emit()

        try:
            if install:
                await asyncio.to_thread(updater.apply, self._release, ROOT,
                                        lambda *args: loop.call_soon_threadsafe(report, *args))
                self.update.update(status="Update installed. Close and reopen the launcher.",
                                   installed=True, available=False, percent=100)
            else:
                release = await asyncio.to_thread(updater.check, self.prefs["update_url"])
                self._release = release
                if release:
                    self.update.update(status=f"v{release.version} available", available=True,
                                       version=release.version, notes=release.notes)
                else:
                    self.update.update(status="Up to date")
        except Exception as exc:
            self.update.update(error=str(exc)[:240], status="Update failed" if install else "Check failed")
        finally:
            self.update["running"] = False
            self._emit()

    def install_plus(self) -> dict:
        return self._install_pack("plus")

    def install_bosses(self) -> dict:
        return self._install_pack("boss")

    def install_bosses_plus(self) -> dict:
        return self._install_pack("boss_plus")

    def _pack_ready(self, pack):
        return self.env.get("models", 0) >= 2 if pack == "plus" else self.env.get(pack + "_models", False)

    def _install_pack(self, pack) -> dict:
        self._require_current()
        if pack == "boss_plus" and not self.env.get("boss_models"):
            raise ValueError("Install RL Bosses Core first.")
        state = {"plus": self.plus_install, "boss": self.boss_install, "boss_plus": self.boss_plus_install}[pack]
        if state["running"]:
            return self.snapshot()
        if self.env.get("models", 0) < 1:
            raise ValueError("Install the base game files and four Pro AI fighters first.")
        label = {"plus": "Pro AI+", "boss": "RL Boss pack", "boss_plus": "RL Bosses+"}[pack]
        if self._pack_ready(pack):
            state.update(running=False, percent=100, status=f"{label} already installed.", error="")
        else:
            state.update(running=True, percent=0, status="Checking base fighters…", error="")
            self._spawn(self._download_pack(pack, label, state))
        self._emit()
        return self.snapshot()

    @staticmethod
    def _install_progress(update):
        loop = asyncio.get_running_loop()
        last_step = None
        last_update = 0

        def progress(event):
            # Throttle in the worker, always forwarding fighter and stage changes.
            nonlocal last_step, last_update
            step = event["stage"], event.get("index")
            now = time.monotonic()
            if step != last_step or now - last_update >= 0.1:
                last_step, last_update = step, now
                loop.call_soon_threadsafe(update, event)

        return progress

    def install_game(self) -> dict:
        self._require_current()
        if self.game_install["running"]:
            return self.snapshot()
        if self.env.get("gameOk"):
            self.game_install = dict(running=False, percent=100, status="Game files already installed.", error="")
        elif not self.env.get("needsFirstSetup"):
            raise ValueError("Game file installation requires the portable Windows release.")
        else:
            self.game_install = dict(running=True, percent=0, status="Preparing game files…", error="")
            self._install_task = self._spawn(self._install_game())
        self._emit()
        return self.snapshot()

    async def _install_game(self):
        from native import guest

        def update(event):
            stage = event["stage"]
            if stage == "downloading":
                status = f"Downloading game files · {event.get('bytes', 0) / 1_000_000:.1f} MB"
            else:
                status = {"verifying": "Verifying SHA-256…", "extracting": "Extracting game files…",
                          "ready": "Checking installation…"}.get(stage, stage.capitalize())
            self.game_install = dict(running=True, percent=min(99, event["percent"]), status=status, error="")
            self._emit()

        try:
            await asyncio.to_thread(guest.setup, progress=self._install_progress(update))
            await self.refresh_env()
            if not self.env.get("gameOk"):
                raise ValueError("Could not verify game files. Extract a fresh Windows ZIP and retry.")
        except Exception as exc:
            self.game_install = dict(running=False, percent=0, status="", error=f"Game install failed. {exc}")
        else:
            self.game_install = dict(running=False, percent=100, status="Game files installed.", error="")
        self._emit()
        if self.peer_connected and not self.game_install["error"]:
            self._send_hello()

    async def _download_pack(self, pack, label, state):
        def update(event):
            if event["stage"] == "ready":
                status = "Refreshing fighters…"
            else:
                status = f"{event['stage'].capitalize()} {event['fighter']} ({event['index']}/{event['total']})"
            state.update(running=True, percent=min(99, event["percent"]), status=status, error="")
            self._emit()

        try:
            install = {"plus": pro_ai.prepare_plus, "boss": pro_ai.install_bosses,
                       "boss_plus": pro_ai.install_bosses_plus}[pack]
            await asyncio.to_thread(install, model_base(), None,
                                    windows=sys.platform == "win32", progress=self._install_progress(update))
            await self.refresh_env()
            if not self._pack_ready(pack):
                if pack != "plus":
                    raise ValueError("Could not verify all RL Boss policies.")
                raise ValueError("Could not verify all seven fighters. Check the base game files and retry.")
        except Exception as exc:
            reason = ("Repair the base game files and four Pro AI fighters first."
                      if isinstance(exc, pro_ai.BaseUnavailable) else str(exc) or "Please retry.")
            state.update(running=False, percent=0, status="", error=f"{label} install failed. {reason}")
        else:
            state.update(running=False, percent=100, status=f"{label} installed.", error="")
        self._emit()
        if self.peer_connected and not state["error"]:
            self._send_hello()
        if pack == "boss" and not state["error"]:
            self.auto_benchmark()

    def auto_benchmark(self):
        bench = self.prefs["ai_bench"]
        if (self.env.get("gameOk") and self.env.get("buildOk") and self.env.get("boss_models")
                and self.prefs["heavy_ai"] == "auto" and not self.bench_running and not self.launch_in_progress
                and not (bench and bench.get("heavyTested") is True)):
            self._spawn(self.benchmark_pro_ai(automatic=True))

    async def benchmark_pro_ai(self, *, automatic=False):
        if self.bench_running:
            return self.snapshot()
        if self.launch_in_progress or not self.env.get("models"):
            if automatic:
                return self.snapshot()
            raise ValueError("Install Pro AI and finish the current Run before testing.")
        self.bench_running = True
        self.bench_error = ""
        self._emit()
        try:
            result = await asyncio.to_thread(pro_ai.benchmark_pro_ai, model_base(), windows=sys.platform == "win32")
            self._save_prefs(ai_bench=result)
        except (OSError, ValueError) as exc:
            self.bench_error = str(exc)
            try:
                self._save_prefs(ai_bench=None)
            except OSError:
                self.prefs.update(ai_bench=None, allow_heavy_ai=self.prefs["heavy_ai"] == "on")
            if not automatic:
                raise ValueError(self.bench_error) from exc
        finally:
            self.bench_running = False
            if self.peer_connected:
                self._send_hello()
            self._emit()
        return self.snapshot()

    @property
    def mutual_models(self) -> int:
        local = int(self.env.get("models", 0))
        if self.play_kind in ("host", "join") and self.peer_models is not None:
            return min(local, int(self.peer_models))
        return local

    @property
    def local_bosses(self) -> bool:
        return bool(self.env.get("boss_models") and os.getenv("MELEE_PRO_AI_BOSS", "1") == "1")

    @property
    def boss_tier(self) -> int:
        if not self.local_bosses:
            return 0
        return 2 if self.env.get("boss_plus_models") else 1

    @property
    def mutual_boss_tier(self) -> int:
        if self.play_kind in ("host", "join"):
            return min(self.boss_tier, self.peer_boss_tier)
        return self.boss_tier

    @property
    def mutual_bosses(self) -> bool:
        return self.mutual_boss_tier > 0

    @property
    def allow_heavy_ai(self) -> bool:
        return self.prefs["allow_heavy_ai"] and os.getenv("MELEE_PRO_AI_HEAVY", "1") == "1"

    @property
    def mutual_heavy_ok(self) -> bool:
        return self.allow_heavy_ai and (self.play_kind not in ("host", "join") or self.peer_heavy_ok)

    def _launch_ai(self, spec):
        tier = self.mutual_boss_tier if pro_ai.selected(spec) and self.config["boss_mode"] != "off" else 0
        return dict(bosses=bool(tier), boss_tier=tier, heavy_ok=bool(tier and self.mutual_heavy_ok))

    def snapshot(self) -> dict:
        return {
            "update": self.update.copy(),
            "view": self.view,
            "playKind": self.play_kind,
            "connectMethod": self.connect_method,
            "roomCode": self.room_code,
            "displayCode": self.display_code,
            "statusText": self.status_text,
            "errorText": self.error_text,
            "directOfferCode": self.direct_offer_code,
            "directAnswerCode": self.direct_answer_code,
            "rttMs": self.rtt_ms,
            "peerConnected": self.peer_connected,
            "peerModels": self.peer_models,
            "peerPlatform": self.peer_platform,
            "mutualModels": self.mutual_models,
            "plusInstall": self.plus_install.copy(),
            "boss_models": bool(self.env.get("boss_models")),
            "boss_install": self.boss_install.copy(),
            "boss_plus_models": bool(self.env.get("boss_plus_models")),
            "boss_plus_install": self.boss_plus_install.copy(),
            "boss_tier": self.boss_tier,
            "mutualBossTier": self.mutual_boss_tier,
            "mutualHeavyOk": self.mutual_heavy_ok,
            "ai_bench": self.prefs["ai_bench"],
            "allow_heavy_ai": self.allow_heavy_ai,
            "benchRunning": self.bench_running,
            "benchError": self.bench_error,
            "mutualBosses": self.mutual_bosses,
            "gameInstall": self.game_install,
            "favorites": self.prefs["favorites"],
            "config": self.config,
            "configRev": self.config_rev,
            "lastChanged": self.last_changed,
            "summary": summarize(self.config, mutual_models=self.mutual_models, play_kind=self.play_kind),
            "hostReady": self.host_ready,
            "guestReady": self.guest_ready,
            "activeGen": self.active_gen,
            "activeSpec": self.active_spec,
            "launchInProgress": self.launch_in_progress,
            "lastRunNote": self.last_run_note,
            "prefs": {
                "disc": self.prefs["disc"],
                "signal_url": self.prefs["signal_url"],
                "update_url": self.prefs["update_url"],
                **{key: self.prefs[key] for key in DEFAULT_PREFS},
                "ai_bench": self.prefs["ai_bench"],
                "allow_heavy_ai": self.allow_heavy_ai,
            },
            "env": self.env,
            "catalog": catalog_payload(self.mutual_models),
        }

    def subscribe(self) -> asyncio.Queue:
        q: asyncio.Queue = asyncio.Queue(maxsize=32)
        self._subscribers.add(q)
        return q

    def unsubscribe(self, q: asyncio.Queue):
        self._subscribers.discard(q)

    def _emit(self):
        payload = self.snapshot()
        for q in list(self._subscribers):
            if q.full():
                try:
                    q.get_nowait()
                except asyncio.QueueEmpty:
                    pass
            try:
                q.put_nowait(payload)
            except asyncio.QueueFull:
                pass

    def _spawn(self, coro) -> asyncio.Task:
        task = asyncio.create_task(coro)
        self._bg_tasks.add(task)
        task.add_done_callback(self._bg_tasks.discard)
        return task

    def _ice_config(self, lan: bool) -> RTCConfiguration:
        if self._stun_servers is not None:
            return RTCConfiguration(iceServers=self._stun_servers)
        return RTCConfiguration(
            iceServers=[] if lan else [RTCIceServer("stun:stun.l.google.com:19302")]
        )

    def _set_error(self, message: str, *, back_to: str | None = None):
        self.error_text = str(message)
        if back_to:
            self.view = back_to
        self._emit()

    async def update_prefs(self, updates: dict) -> dict:
        # Saving a guest's local preferences must not persist the host's config.
        allowed = ("disc", "signal_url", "update_url", *DEFAULT_PREFS)
        if "update_url" in updates and (self.update["running"] or self.update["installed"]):
            raise ValueError("Finish the update first.")
        self._save_prefs(**{key: updates[key] for key in allowed if key in updates})
        if "update_url" in updates:
            self._reset_update()
        if "disc" in updates:
            self.env = check_environment(self.prefs["disc"])
        if "heavy_ai" in updates:
            self.auto_benchmark()
            if self.peer_connected:
                self._send_hello()
        self._emit()
        return self.snapshot()

    async def open_local(self, kind: str) -> dict:
        if kind not in ("solo", "couch"):
            raise ValueError("Expected solo or couch")
        await self.disconnect()
        self.play_kind = kind
        self.view = "lobby"
        self.error_text = ""
        self.status_text = "Ready to start"
        self.host_ready = False
        self.guest_ready = False
        self._emit()
        return self.snapshot()

    async def _require_ready_disc(self):
        self._require_current()
        await self.refresh_env()
        self._require_current()
        if not self.env["buildOk"]:
            raise ValueError("Campaign build mismatch. Check Setup → Updates or rebuild the Linux host.")
        if not self.env["disc"]["ok"]:
            raise ValueError(self.env["disc"]["message"])
        # Automatic first launch and the Setup drawer share a single worker.
        if not self.env["gameOk"] and self.env["needsFirstSetup"]:
            self.install_game()
        if self.game_install["running"]:
            await asyncio.shield(self._install_task)
            if self.game_install["error"]:
                raise ValueError(self.game_install["error"])
        if not self.env["gameOk"]:
            raise ValueError("Game files missing. Run setup or extract a fresh Windows ZIP.")

    # --- Online signaling & WebRTC setup ---

    async def start_host(self, *, method: str = "room", lan: bool | None = None) -> dict:
        await self.disconnect()
        self.error_text = ""
        self.play_kind = "host"
        self.config_rev = max(1, self.config_rev)
        self.connect_method = method
        use_lan = self.prefs["lan"] if lan is None else bool(lan)
        await self._require_ready_disc()

        if method == "room":
            if not self.prefs["signal_url"]:
                raise ValueError("Set your Signaling Server URL first (or switch to Direct Code).")
            client = SignalClient(self.prefs["signal_url"])
            room = await client.create_room(self.env["build"], lan=use_lan)
            self._require_current()
            self._signal_client = client
            self._signal_code = room["code"]
            self._signal_token = room["hostToken"]
            self.room_code = room["code"]
            self.display_code = room["displayCode"]
            self.view = "connecting"
            self.status_text = "Waiting for your friend to join…"
            self._emit()
            self._negotiation = self._spawn(self._host_room_flow(use_lan))
            return self.snapshot()

        if method == "direct":
            self.view = "connecting"
            self.status_text = "Preparing direct invite code..."
            self._emit()
            await self._create_peer_connection(is_host=True, lan=use_lan)
            assert self._pc is not None
            await self._pc.setLocalDescription(await self._pc.createOffer())
            self.direct_offer_code = encode_direct_code("LHHOST", self.env["build"], self._pc.localDescription.sdp, lan=use_lan)
            self.status_text = "Send the HOST code to your friend, then paste their JOIN code below."
            self._emit()
            return self.snapshot()

        raise ValueError("Unknown connection method")

    async def complete_host_direct(self, join_code: str) -> dict:
        if self.play_kind != "host" or self.connect_method != "direct" or not self._pc:
            raise ValueError("Start a Direct Code host session first.")
        sdp, _ = decode_direct_code(join_code, "LHJOIN", self.env["build"])
        self.status_text = "Connecting directly to your friend..."
        self.error_text = ""
        self._emit()
        await self._pc.setRemoteDescription(RTCSessionDescription(sdp, "answer"))
        self._negotiation = self._spawn(self._direct_room_flow())
        return self.snapshot()

    async def start_join(self, *, method: str = "room", code: str = "") -> dict:
        await self.disconnect()
        self.error_text = ""
        self.play_kind = "join"
        self.config_rev = 0  # The first host snapshot establishes this room’s revision.
        self.connect_method = method
        await self._require_ready_disc()

        if method == "room":
            if not self.prefs["signal_url"]:
                raise ValueError("Set your Signaling Server URL first (or switch to Direct Code).")
            if not code.strip():
                raise ValueError("Enter your friend's 4-letter room code.")
            client = SignalClient(self.prefs["signal_url"])
            joined = await client.join_room(code, self.env["build"])
            self._require_current()
            self._signal_client = client
            self._signal_code = joined["code"]
            self._signal_token = joined["guestToken"]
            self.room_code = joined["code"]
            self.display_code = joined["displayCode"]
            self.view = "connecting"
            self.status_text = f"Joined {self.display_code}. Waiting for the host…"
            self._emit()
            self._negotiation = self._spawn(self._guest_room_flow(bool(joined.get("lan", False))))
            return self.snapshot()

        if method == "direct":
            sdp, lan = decode_direct_code(code, "LHHOST", self.env["build"])
            self.view = "connecting"
            self.status_text = "Creating direct reply code..."
            self._emit()
            await self._create_peer_connection(is_host=False, lan=lan)
            assert self._pc is not None
            await self._pc.setRemoteDescription(RTCSessionDescription(sdp, "offer"))
            await self._pc.setLocalDescription(await self._pc.createAnswer())
            self.direct_answer_code = encode_direct_code("LHJOIN", self.env["build"], self._pc.localDescription.sdp, lan=lan)
            self.status_text = "You’ll connect when the host enters your reply."
            self._emit()
            self._negotiation = self._spawn(self._direct_room_flow())
            return self.snapshot()

        raise ValueError("Unknown connection method")

    async def _create_peer_connection(self, *, is_host: bool, lan: bool):
        pc = RTCPeerConnection(self._ice_config(lan))
        arena = pc.createDataChannel("arena", negotiated=True, id=0, ordered=False, maxRetransmits=0)
        lobby = pc.createDataChannel("lobby", negotiated=True, id=1, ordered=True)
        closed = asyncio.Event()
        self._arena_open = asyncio.Event()
        self._lobby_open = asyncio.Event()

        arena.on("open", self._arena_open.set)
        lobby.on("open", self._lobby_open.set)
        arena.on("close", closed.set)
        lobby.on("close", closed.set)

        @pc.on("connectionstatechange")
        def on_state():
            if pc.connectionState in ("closed", "failed"):
                closed.set()

        def send_arena(packet: bytes):
            if arena.readyState == "open" and arena.bufferedAmount < 65536:
                arena.send(packet)

        probe = preflight.PeerCheck(send_arena)

        @arena.on("message")
        def on_arena_message(packet):
            if probe.receive(packet):
                return
            if isinstance(packet, bytes) and len(packet) > 3 and packet[0] == GEN_TAG:
                if self.active_gen is not None and packet[1] == (self.active_gen & 0xFF):
                    if self._relay_receive:
                        self._relay_receive(packet[2:])

        # Keep ordered Channel 1 messages ordered even when teardown has to await a child.
        messages = asyncio.Lock()

        @lobby.on("message")
        async def on_lobby_message(raw):
            async with messages:
                if lobby is self._lobby_ch and isinstance(raw, str) and len(raw) <= 16384:
                    await self._handle_lobby_message(raw)

        self._pc = pc
        self._arena_ch = arena
        self._lobby_ch = lobby
        self._probe = probe
        self._closed_event = closed
        self._spawn(self._watch_peer_disconnect(closed))

    def _send_lobby(self, payload: dict):
        if self._lobby_ch and self._lobby_ch.readyState == "open":
            self._lobby_ch.send(json.dumps(payload))

    def _send_hello(self):
        self._send_lobby({
            "type": "hello",
            "build": self.env["build"],
            "models": int(self.env.get("models", 0)),
            "boss_models": self.local_bosses,
            "boss_tier": self.boss_tier,
            "heavy_ok": self.allow_heavy_ai,
            "platform": sys.platform,
        })

    def _send_arena_framed(self, packet: bytes):
        if self.active_gen is None or not self._arena_ch or self._arena_ch.readyState != "open":
            return
        if self._arena_ch.bufferedAmount < 65536:
            self._arena_ch.send(bytes([GEN_TAG, self.active_gen & 0xFF]) + packet)

    async def _host_room_flow(self, lan: bool):
        try:
            assert self._signal_client is not None
            # 1) Wait for guest to claim the room BEFORE gathering ICE (eliminates 90s paste rush!)
            for _ in range(500):  # ~5 minutes
                if self.view != "connecting":
                    return
                state = await self._signal_client.get_room(self._signal_code, self._signal_token)
                if state.get("guestJoined"):
                    break
                await asyncio.sleep(0.6)
            else:
                raise SignalError("Room expired before your friend joined. Create a fresh room.")

            self.status_text = "Friend joined. Connecting…"
            self._emit()
            await self._create_peer_connection(is_host=True, lan=lan)
            assert self._pc is not None
            await self._pc.setLocalDescription(await self._pc.createOffer())
            await self._signal_client.send_signal(self._signal_code, self._signal_token, "offer", self._pc.localDescription.sdp)
            self.status_text = "Connecting to your friend…"
            self._emit()

            for _ in range(100):  # ~60 seconds for automated guest answer
                if self.view != "connecting":
                    return
                state = await self._signal_client.get_room(self._signal_code, self._signal_token)
                answer = state.get("answer")
                if isinstance(answer, str) and answer:
                    await self._pc.setRemoteDescription(RTCSessionDescription(answer, "answer"))
                    break
                await asyncio.sleep(0.5)
            else:
                raise SignalError("Timed out waiting for friend's reply. Try a fresh room.")

            await self._await_peer_ready()
        except asyncio.CancelledError:
            return
        except Exception as exc:
            await self._cleanup_connection(keep_error=str(exc))

    async def _guest_room_flow(self, lan: bool):
        try:
            assert self._signal_client is not None
            offer = None
            for _ in range(100):
                if self.view != "connecting":
                    return
                state = await self._signal_client.get_room(self._signal_code, self._signal_token)
                cand = state.get("offer")
                if isinstance(cand, str) and cand:
                    offer = cand
                    break
                await asyncio.sleep(0.5)
            if not offer:
                raise SignalError("Timed out waiting for host offer. Try joining again.")

            self.status_text = "Host found. Connecting…"
            self._emit()
            await self._create_peer_connection(is_host=False, lan=lan)
            assert self._pc is not None
            await self._pc.setRemoteDescription(RTCSessionDescription(offer, "offer"))
            await self._pc.setLocalDescription(await self._pc.createAnswer())
            await self._signal_client.send_signal(self._signal_code, self._signal_token, "answer", self._pc.localDescription.sdp)
            await self._await_peer_ready()
        except asyncio.CancelledError:
            return
        except Exception as exc:
            await self._cleanup_connection(keep_error=str(exc))

    async def _direct_room_flow(self):
        try:
            await self._await_peer_ready()
        except Exception as exc:
            await self._cleanup_connection(keep_error=str(exc))

    async def _await_peer_ready(self):
        assert self._closed_event is not None and self._probe is not None
        self.status_text = "Opening a direct connection…"
        self._emit()
        async def _wait_both():
            await self._arena_open.wait()
            await self._lobby_open.wait()

        both_open = asyncio.create_task(_wait_both())
        closed_wait = asyncio.create_task(self._closed_event.wait())
        try:
            await asyncio.wait([both_open, closed_wait], timeout=45, return_when=asyncio.FIRST_COMPLETED)
        finally:
            both_open.cancel()
            closed_wait.cancel()
            await asyncio.gather(both_open, closed_wait, return_exceptions=True)
        if not (self._arena_open.is_set() and self._lobby_open.is_set()) or self._closed_event.is_set():
            raise ValueError("No direct connection established. Try a fresh room or enable LAN/Tailscale mode.")

        # Room code is no longer needed once direct P2P is open — delete immediately.
        if self._signal_client and self._signal_code and self._signal_token:
            await self._signal_client.delete_room(self._signal_code, self._signal_token)
            self._signal_client = None

        self.status_text = "Checking connection speed…"
        self._emit()
        rtt = await self._probe.measure(self._closed_event)
        self.rtt_ms = rtt
        self.peer_connected = True
        self.view = "lobby"
        self.error_text = ""
        self.status_text = f"Connected directly ({rtt} ms)"
        self._send_hello()
        if self.play_kind == "host":
            self._send_lobby({
                "type": "config",
                "rev": self.config_rev,
                "config": self.config,
                "changed": [],
            })
        self._emit()

    async def _watch_peer_disconnect(self, closed: asyncio.Event):
        await closed.wait()
        if self._closed_event is not closed:
            return
        await self._cleanup_connection(keep_error="Partner disconnected.")

    # --- Lobby editing, readiness & persistent relaunch ---

    async def save_report(self) -> dict:
        try:
            path, summary = await asyncio.to_thread(diagnostics.export_latest, ROOT)
        except OSError as exc:
            raise ValueError(f"Could not save the playtest report. {exc}") from exc
        return {"ok": True, "path": str(path), "summary": summary}

    async def copy_run_code(self) -> dict:
        if self.view != "lobby" or self.launch_in_progress:
            raise ValueError("Open the lobby before copying a Run Code.")
        if self.play_kind == "join" and not self.config_rev:
            raise ValueError("Waiting for the host’s settings. Try again in a moment.")
        if self.config["seed"] == "random":
            if self.play_kind == "join":
                # The guest can request a draw, never supply a seed or settings.
                rev = self.config_rev
                updates = self.subscribe()
                try:
                    self._send_lobby({"type": "pin_seed", "rev": rev})
                    async with asyncio.timeout(5):
                        while self.view == "lobby" and self.config_rev == rev:
                            await updates.get()
                except TimeoutError as exc:
                    raise ValueError("Host did not confirm the Run Code. Try again.") from exc
                finally:
                    self.unsubscribe(updates)
                if self.view != "lobby" or self.config["seed"] == "random":
                    raise ValueError("Lobby changed. Copy the Run Code again.")
            else:
                await self.update_config({"seed": random_seed()})
        return {"code": encode_run_code(self.config, resolve_seed=False, play_kind=self.play_kind), "rev": self.config_rev}

    async def apply_run_code(self, code: str) -> dict:
        cfg = decode_run_code(code)
        if cfg["partner_mode"] == "none" and self.play_kind != "solo":
            raise ValueError("Open Solo Run to load a True Solo Run Code.")
        return await self.update_config(cfg if self.play_kind == "solo" else self._keep_solo_rules(cfg),
                                        note="Run Code loaded.")

    def _keep_solo_rules(self, cfg: dict) -> dict:
        # A route change must not silently add or remove a teammate.
        return {**cfg, **{k: self.config[k] for k in SOLO_RULES}}

    async def apply_daily(self) -> dict:
        challenge = daily_challenge()
        title = challenge["title"]
        if true_solo(self.config, self.play_kind):
            title = title.replace("Boss Duo", "Boss")
        return await self.update_config(self._keep_solo_rules(challenge["config"]), note=title)

    async def apply_boss_rush(self) -> dict:
        return await self.apply_preset("boss_rush")

    async def apply_preset(self, preset_id: str) -> dict:
        if not isinstance(preset_id, str) or preset_id not in PRESETS:
            raise ValueError("Choose a known run preset.")
        cfg = self._keep_solo_rules(PRESETS[preset_id]())
        title = {"boss_rush": "Boss Rush", "launch_party": "Launch Party Chaos", "ironman_pro": "Ironman Pro"}
        finale = "Boss" if true_solo(cfg, self.play_kind) else "Boss Duo"
        return await self.update_config(cfg, note=f"{title[preset_id]} · {cfg['length']} fights · {finale} finale")

    async def favorite(self, action: str, slot: int, name: str = "") -> dict:
        if type(slot) is not int or not 0 <= slot < 3:
            raise ValueError("Choose favorite slot 1, 2 or 3.")
        slots = list(self.prefs["favorites"])
        while len(slots) <= slot:
            slots.append({})
        if action == "save":
            slots[slot] = {"name": name, "config": self.config}
        elif action == "delete":
            slots[slot] = {}
        elif action == "load":
            if not slots[slot]:
                raise ValueError("That favorite slot is empty.")
            return await self.update_config(slots[slot]["config"], note=f"Loaded favorite {slot + 1}.")
        else:
            raise ValueError("Choose save, load or delete.")
        self._save_prefs(favorites=slots)
        self._emit()
        return self.snapshot()

    async def load_seed(self, config: dict, recorded_mode: str | None = None) -> dict:
        if self.view not in ("home", "lobby") or self.launch_in_progress:
            raise ValueError("Load a seed from Home or the lobby.")
        if self.play_kind == "join" and self.peer_connected:
            raise ValueError("Only the host can change online run settings.")
        cfg = normalize_config(config)
        if cfg["seed"] == "random":
            raise ValueError("Choose a recorded run with a valid seed.")
        if recorded_mode == "solo" and self.view == "lobby" and self.play_kind == "host":
            raise ValueError("Leave the online room to load a Solo Run.")
        if recorded_mode == "local":
            if self.view == "home" or self.play_kind == "solo":
                await self.open_local("couch")
        elif self.view == "home" or (self.play_kind == "couch" and recorded_mode == "solo"):
            await self.open_local("solo")
        if recorded_mode and recorded_mode != "solo":
            for key in SOLO_RULES:
                cfg[key] = self.config[key]
        return await self.update_config(cfg, note=f"Loaded seed {cfg['seed']}.")

    async def update_config(self, patch: dict, *, reset_mode: str | None = None, note: str = "") -> dict:
        if self.play_kind == "join":
            raise ValueError("Only the host can change online run settings.")
        if self.launch_in_progress or self.view == "playing":
            raise ValueError("Finish or close the active game before changing settings.")
        prev = dict(self.config)
        mode = reset_mode or patch.get("mode", prev["mode"])
        if reset_mode or mode != prev["mode"]:
            # Enter and leave the shorter Boss Rush route at the destination's
            # default length. Explicit lengths (including saved codes) win below.
            length = None if mode != prev["mode"] and "bossrush" in (mode, prev["mode"]) else prev["length"]
            merged = default_config(mode, length=length, difficulty=prev["difficulty"])
            for key in ("roster", "walk", *SOLO_RULES):
                merged[key] = prev[key]
        else:
            merged = dict(prev)
        merged.update(patch or {})
        # Persist before publishing the revision or withdrawing either player's Ready.
        self._save_prefs(config=merged)
        self.config = self.prefs["config"]
        changed = [k for k in self.config if self.config[k] != prev.get(k)]
        self.last_changed = changed
        self.last_run_note = note
        self.config_rev += 1
        self.host_ready = False
        self.guest_ready = False
        if self.play_kind == "host" and self.peer_connected:
            self._send_lobby({
                "type": "config",
                "rev": self.config_rev,
                "config": self.config,
                "changed": changed,
                "note": note,
            })
        self._emit()
        return self.snapshot()

    async def set_ready(self, ready: bool) -> dict:
        if self.launch_in_progress:
            return self.snapshot()
        if self.view != "lobby" or not self.peer_connected:
            raise ValueError("Not in a connected online lobby.")
        val = bool(ready)
        if val and self.bench_running:
            raise ValueError("Wait for the AI speed test to finish before launching.")
        if self.play_kind == "host":
            self.host_ready = val
        elif self.play_kind == "join":
            self.guest_ready = val
        self._send_lobby({"type": "ready", "rev": self.config_rev, "ready": val})
        self._emit()
        if self.play_kind == "host" and self.host_ready and self.guest_ready:
            await self.launch_run()
        return self.snapshot()

    async def _handle_lobby_message(self, raw: str):
        if len(raw) > 16384:
            return
        try:
            msg = json.loads(raw)
        except json.JSONDecodeError:
            return
        if not isinstance(msg, dict):
            return
        kind = msg.get("type")
        if kind == "hello":
            if msg.get("build") != self.env["build"]:
                await self._cleanup_connection(keep_error=BUILD_MISMATCH)
                return
            models = msg.get("models", 0)
            tier = msg.get("boss_tier", int(msg.get("boss_models") is True))
            self.peer_models = models if type(models) is int and 0 <= models <= 2 else 0
            self.peer_boss_tier = tier if type(tier) is int and 0 <= tier <= 2 else 0
            self.peer_heavy_ok = msg.get("heavy_ok") is True
            self.peer_platform = str(msg.get("platform", ""))[:32]
            self._emit()
        elif kind == "pin_seed" and self.play_kind == "host":
            if (self.view == "lobby" and not self.launch_in_progress and self.config["seed"] == "random"
                    and type(msg.get("rev")) is int and msg["rev"] == self.config_rev):
                await self.copy_run_code()
        elif kind == "config" and self.play_kind == "join":
            rev = msg.get("rev")
            if self.launch_in_progress or type(rev) is not int or rev < self.config_rev:
                return
            self.config = normalize_config(msg.get("config"))
            self.config_rev = rev
            raw_changed = msg.get("changed")
            self.last_changed = ([k for k in raw_changed if isinstance(k, str) and k in self.config][:20]
                                 if isinstance(raw_changed, list) else [])
            self.last_run_note = str(msg.get("note") or "")[:120]
            self.host_ready = False
            self.guest_ready = False
            self._emit()
        elif kind == "ready":
            if (self.launch_in_progress or self.view not in ("connecting", "lobby")
                    or type(msg.get("rev")) is not int or msg["rev"] != self.config_rev
                    or type(msg.get("ready")) is not bool):
                return
            val = bool(msg.get("ready"))
            if self.play_kind == "host":
                self.guest_ready = val
                self._emit()
                if self.host_ready and self.guest_ready:
                    await self.launch_run()
            elif self.play_kind == "join":
                self.host_ready = val
                self._emit()
        elif kind == "launch" and self.play_kind == "join":
            gen, rev = msg.get("gen"), msg.get("rev")
            if (self.view != "lobby" or not self.peer_connected or self.launch_in_progress
                    or type(gen) is not int or gen <= self.last_seen_gen
                    or type(rev) is not int or rev != self.config_rev):
                return
            self.last_seen_gen = gen
            if not self.guest_ready or self.bench_running:
                self.host_ready = self.guest_ready = False
                reason = ("Partner is running an AI speed test."
                          if self.bench_running else "Partner is not ready yet.")
                self._send_lobby({"type": "launch_failed", "gen": gen, "reason": reason})
                self._emit()
                return
            try:
                raw_spec = msg.get("spec")
                if not isinstance(raw_spec, str) or not raw_spec:
                    raise ValueError("Missing run settings.")
                spec = classic_settings(raw_spec, generate=False)
                # Only the random seed can differ from the agreed preview.
                config = self.config.copy()
                if config["seed"] == "random":
                    config["seed"] = spec.split("-")[2]
                ai = self._launch_ai(spec)
                tier = msg.get("boss_tier", 0)
                if (spec != to_classic_spec(config, mutual_models=self.mutual_models, play_kind=self.play_kind)
                        or type(tier) is not int or tier != ai["boss_tier"]
                        or msg.get("bosses", False) is not ai["bosses"]
                        or msg.get("heavy_ok", None if tier else False) is not ai["heavy_ok"]
                        or msg.get("walk") is not config["walk"]
                        or msg.get("team") is not (config["roster"] == "doubles")):
                    raise ValueError("The host's launch differs from the lobby settings.")
            except ValueError as exc:
                self.host_ready = self.guest_ready = False
                reason = f"{exc} Review the rules and ready up again."
                self._send_lobby({"type": "launch_failed", "gen": gen, "reason": reason})
                self._set_error(reason)
                return
            self._begin_game(spec, gen=gen)
        elif kind in ("run_ended", "launch_failed"):
            if type(msg.get("gen")) is not int or msg["gen"] != self.active_gen:
                return
            if kind == "launch_failed":
                reason = str(msg.get("reason") or "Check game files and try again.")[:500]
                await self._finish_game(error=f"Partner could not start the game. {reason}", notify=False)
            else:
                await self._finish_game(note="Partner returned to the lobby.", notify=False)

    async def launch_run(self, *, practice_fight: int = 0) -> dict:
        if self.launch_in_progress:
            return self.snapshot()
        if self.bench_running:
            raise ValueError("Wait for the AI speed test to finish before launching.")
        if self.view != "lobby":
            raise ValueError("Open a lobby before launching a run.")
        if practice_fight and (self.play_kind not in ("solo", "couch") or
                               MODES[self.config["mode"]]["campaign"] != "classic" or
                               not 1 <= practice_fight <= self.config["length"]):
            raise ValueError("Choose a fight in local All-Star or Doubles for practice.")
        if self.play_kind in ("solo", "couch"):
            spec = to_classic_spec(self.config, mutual_models=self.mutual_models, play_kind=self.play_kind)
            self._begin_game(spec, practice_fight=practice_fight)
            return self.snapshot()

        if self.play_kind != "host" or not self.peer_connected:
            raise ValueError("Only the host launches the online run once both players are ready.")
        if not self.guest_ready:
            return await self.set_ready(True)

        spec = to_classic_spec(self.config, mutual_models=self.mutual_models, play_kind=self.play_kind)
        gen = self.next_gen
        self.next_gen += 1
        self._send_lobby({
            "type": "launch", "gen": gen, "rev": self.config_rev, "spec": spec,
            **self._launch_ai(spec),
            "walk": self.config["walk"], "team": self.config["roster"] == "doubles",
        })
        self._begin_game(spec, gen=gen)
        return self.snapshot()

    def _begin_game(self, spec: str, *, gen: int | None = None, practice_fight: int = 0):
        # Reserve synchronously, before a second Ready packet or HTTP request can run.
        self.launch_in_progress = True
        self.active_gen = gen
        self.active_spec = spec
        ai = self._launch_ai(spec)
        self.active_boss_tier = ai["boss_tier"]
        self.active_heavy_ok = ai["heavy_ok"]
        self.view = "playing"
        self.status_text = f"Run #{gen} · {self.rtt_ms} ms" if gen else "Local game"
        self.error_text = self.last_run_note = ""
        self._game_task = self._spawn(self._run_game(spec, gen, practice_fight))
        self._emit()

    async def _run_game(self, spec, gen, practice_fight):
        try:
            await self._require_ready_disc()
            if gen is None:
                await self._run_local_game(spec=spec, practice_fight=practice_fight)
            else:
                await self._start_online_game(gen=gen, spec=spec, walk=self.config["walk"],
                                              team=self.config["roster"] == "doubles")
        except Exception as exc:
            await self._finish_game(error=f"Could not run the game. {exc} Check Setup and try again.")
        else:
            await self._finish_game(note="Run finished. Adjust the rules or play again.")

    async def _start_online_game(self, *, gen: int, spec: str, walk: bool, team: bool):
        seat = 1 if self.play_kind == "join" else 0
        if sys.platform == "win32":
            from native.windows import GAME
            pro_ai.ready(spec, GAME, windows=True)
        else:
            pro_ai.ready(spec)

        if self._game_launcher is not None:
            await self._game_launcher(seat=seat, gen=gen, spec=spec, walk=walk, team=team, send=self._send_arena_framed)
            return

        disc = Path(self.prefs["disc"]).resolve()
        if sys.platform == "win32":
            from native.windows import launch as win_launch
            self._relay_receive = await self._bind_windows_relay(seat)
            await self._spawn_game(win_launch(disc, seat, False, spec, walk=walk, team=team,
                                              records_root=self.records_root,
                                              from_launcher=True, bosses=self.active_boss_tier,
                                              heavy_ok=self.active_heavy_ok, volume=self.prefs["volume"]))
        else:
            pipe, endpoint = socket.socketpair(type=socket.SOCK_DGRAM)
            self._game_pipe = pipe
            self._relay_receive = relay.forward(pipe, self._send_arena_framed)
            cmd = _linux_x11_wrapper() + [str(ROOT / "tools/arena/play.sh"), str(disc), "--pair", spec]
            env = dict(
                os.environ,
                SELECT="doubles" if team else "grid",
                COOP_NATIVE_SEAT=str(seat),
                COOP_FROM_LAUNCHER="1",
                LAST_HEART_RECORDS_ROOT=str(self.records_root),
                MELEE_PRO_AI_BOSS=str(int(bool(self.active_boss_tier))),
                MELEE_PRO_AI_BOSS_TIER=str(self.active_boss_tier),
                MELEE_PRO_AI_HEAVY=str(int(self.active_heavy_ok)),
                COOP_VOLUME=str(self.prefs["volume"]),
                SANCTUARY="walk" if walk else "menu",
            )
            if self.prefs.get("fullscreen"):
                env["COOP_FULLSCREEN"] = "1"
            with endpoint:
                await self._spawn_game(asyncio.create_subprocess_exec(
                    *cmd, stdin=endpoint, stdout=asyncio.subprocess.PIPE, env=env
                ))
            line = (await self._game_proc.stdout.readline()).decode("utf-8", errors="ignore").strip()
            if not line.startswith("Local co-op logs: "):
                raise ValueError("The game launcher could not start.")

        await self._wait_for_game()

    async def _bind_windows_relay(self, seat: int):
        loop = asyncio.get_running_loop()
        table = []
        self._win_transports = []
        for index, (game_port, relay_port) in enumerate(relay.routes(seat)):
            route = relay.Route(index, game_port, self._send_arena_framed)
            transport, _ = await loop.create_datagram_endpoint(lambda r=route: r, local_addr=("127.0.0.1", relay_port))
            self._win_transports.append(transport)
            table.append(route)

        def receive(packet: bytes):
            if relay.valid(packet):
                route = table[packet[0]]
                route.transport.sendto(packet[1:], route.game)

        return receive

    async def return_to_lobby(self) -> dict:
        if self.view != "playing":
            raise ValueError("There is no active game to close.")
        await self._finish_game(note="Returned to lobby. Ready for another run.")
        return self.snapshot()

    async def _finish_game(self, *, note="", error="", notify=True):
        # Either endpoint may finish while the other is still spawning its child.
        # Keep the slot reserved until the worker, process and relay are all gone.
        task = self._game_task
        async with self._finish_lock:
            if task is None or task is not self._game_task:
                return
            if notify and self.active_gen is not None:
                self._send_lobby({"type": "launch_failed" if error else "run_ended",
                                  "gen": self.active_gen, "reason": error or "closed"})
            if task is not asyncio.current_task():
                task.cancel()
                await asyncio.gather(task, return_exceptions=True)
            await self._stop_game_process()
            self._game_task = None
            self.active_gen = None
            self.active_spec = ""
            self.launch_in_progress = self.host_ready = self.guest_ready = False
            self.last_run_note = note
            self.error_text = error
            self.view = "lobby"
            self.status_text = f"Connected directly ({self.rtt_ms} ms)" if self.peer_connected else "Ready to start"
            self._emit()

    async def _spawn_game(self, launch):
        # Cancellation between OS process creation and receiving its handle must
        # still leave the child owned by _stop_game_process on both platforms.
        async def register():
            result = await launch
            self._game_proc = result[0] if isinstance(result, tuple) else result

        spawning = asyncio.create_task(register())
        try:
            await asyncio.shield(spawning)
        except asyncio.CancelledError:
            await asyncio.gather(spawning, return_exceptions=True)
            raise

    async def _wait_for_game(self):
        status = await self._game_proc.wait()
        if isinstance(status, int) and status:
            raise ValueError(f"Game exited with status {status}. Check the session logs.")

    async def _run_local_game(self, *, spec: str, practice_fight: int = 0):
        solo = self.play_kind == "solo"
        alone = true_solo(self.config, self.play_kind)
        team = not alone and self.config["roster"] == "doubles"
        if self._game_launcher is not None:
            await self._game_launcher(seat=0, gen=0, spec=spec, walk=bool(self.config["walk"]),
                                      team=team, send=None)
            return

        disc = Path(self.prefs["disc"]).resolve()
        partner_mode = self.config["partner_mode"] if solo else None
        partner, level = self.config["partner"], self.config["partner_level"]
        if partner_mode == "pro" and not can_train_partner(partner, self.mutual_models):
            partner_mode, level = "cpu", 7
        mask = encounter_mask(self.config, self.mutual_models)
        if sys.platform == "win32":
            from native.windows import launch_local
            if pro_ai.selected(spec) and self.mutual_models < (2 if pro_ai.expanded(spec) else 1):
                raise ValueError("The selected Pro AI pack is unavailable. Check Setup and retry.")
            while True:
                self._local_task = asyncio.create_task(launch_local(
                    disc, spec, solo=solo, walk=self.config["walk"], team=team, records_root=self.records_root,
                    fullscreen=self.prefs.get("fullscreen", False), practice_fight=practice_fight,
                    partner=partner, partner_level=level, partner_mode=partner_mode,
                    rule_preset=self.config["mode"], rule_mask=mask,
                    from_launcher=True, bosses=self.active_boss_tier, heavy_ok=self.active_heavy_ok,
                    pro_pack=self.mutual_models, volume=self.prefs["volume"]))
                status = await self._local_task
                # Reselect keeps the launcher's frozen rules and resolved seed.
                if status == 86 and team:
                    team = False
                elif status != 85:
                    if status:
                        raise ValueError(f"Game exited with status {status}. Check the session logs.")
                    return

        env = dict(
            os.environ,
            SELECT="doubles" if team else "grid",
            COOP_FROM_LAUNCHER="1",
            LAST_HEART_RECORDS_ROOT=str(self.records_root),
            MELEE_PRO_AI_BOSS=str(int(bool(self.active_boss_tier))),
            MELEE_PRO_AI_BOSS_TIER=str(self.active_boss_tier),
            MELEE_PRO_AI_HEAVY=str(int(self.active_heavy_ok)),
            COOP_VOLUME=str(self.prefs["volume"] if not os.getenv("COOP_FRONT_DIR") or self.prefs["chimes"] else 0),
            # The compact campaign spec omits the UI tab and dormant encounter choices.
            COOP_RULE_PRESET=self.config["mode"],
            COOP_RULE_MASK=str(mask),
            SANCTUARY="walk" if self.config["walk"] else "menu",
        )
        if self.prefs.get("fullscreen"):
            env["COOP_FULLSCREEN"] = "1"
        if solo:
            flag = "--solo"
            env["PARTNER"] = partner_mode
            if alone:
                env["SOLO_SCALING"] = self.config["solo_scaling"]
            if level == "pro":
                level = 7  # Numeric CPU fallback expected by play.sh.
        else:
            flag = ""
            env.pop("PARTNER", None)
        args = [str(ROOT / "tools/arena/play.sh"), str(disc), flag, spec]
        fight_arg = str(practice_fight) if practice_fight else ""
        if solo and not alone:
            args.extend([fight_arg, f"{partner}/{level}"])
        elif fight_arg:
            args.append(fight_arg)
        cmd = _linux_x11_wrapper() + args
        endpoint = getattr(self, "session_endpoint", None)
        if endpoint is not None:
            env["COOP_SESSION_PIPE"] = "1"
        await self._spawn_game(asyncio.create_subprocess_exec(*cmd, env=env, stdin=endpoint))
        await self._wait_for_game()

    async def _stop_game_process(self):
        if self._local_task is not None:
            self._local_task.cancel()
            await asyncio.gather(self._local_task, return_exceptions=True)
            self._local_task = None
        self._relay_receive = None
        if self._game_pipe is not None:
            try:
                asyncio.get_running_loop().remove_reader(self._game_pipe.fileno())
            except Exception:
                pass
            try:
                self._game_pipe.close()
            except OSError:
                pass
            self._game_pipe = None
        for transport in self._win_transports:
            try:
                transport.close()
            except Exception:
                pass
        self._win_transports = []
        if self._game_proc is not None and self._game_proc.returncode is None:
            try:
                self._game_proc.terminate()
                await asyncio.wait_for(self._game_proc.wait(), timeout=5)
            except Exception:
                try:
                    self._game_proc.kill()
                except ProcessLookupError:
                    pass
                await self._game_proc.wait()
        self._game_proc = None

    async def _cleanup_connection(self, *, keep_error: str = ""):
        self._closed_event = None
        self._lobby_ch = None
        negotiation, self._negotiation = self._negotiation, None
        if negotiation and negotiation is not asyncio.current_task():
            negotiation.cancel()
            await asyncio.gather(negotiation, return_exceptions=True)
        await self._finish_game(notify=False)
        self.last_seen_gen = 0
        self.last_run_note = ""
        if self._signal_client and self._signal_code and self._signal_token:
            await self._signal_client.delete_room(self._signal_code, self._signal_token)
        self._signal_client = None
        self._signal_code = ""
        self._signal_token = ""
        if self._pc is not None:
            pc = self._pc
            self._pc = None
            try:
                await pc.close()
            except Exception:
                pass
        self._arena_ch = None
        self._probe = None
        self.peer_connected = False
        self.peer_models = None
        self.peer_boss_tier = 0
        self.peer_heavy_ok = False
        self.peer_platform = ""
        self.rtt_ms = None
        self.room_code = ""
        self.display_code = ""
        self.direct_offer_code = ""
        self.direct_answer_code = ""
        self.host_ready = False
        self.guest_ready = False
        self.active_gen = None
        self.view = "home"
        self.status_text = ""
        self.error_text = keep_error
        self._emit()

    async def disconnect(self) -> dict:
        await self._cleanup_connection(keep_error="")
        return self.snapshot()

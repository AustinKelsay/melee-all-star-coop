"""Launch The Last Heart cross-platform GUI launcher."""
import argparse
import asyncio
import os
from pathlib import Path
import signal

from .server import LauncherServer, open_app_window
from .session import LauncherController


async def run(args):
    data_dir = Path(args.data_dir).resolve() if args.data_dir else None
    if data_dir:
        data_dir.mkdir(parents=True, exist_ok=True)
    controller = LauncherController(records_root=data_dir,
                                    prefs_path=(data_dir / "launcher-prefs.json") if data_dir else None)
    if args.signal_url:
        await controller.update_prefs({"signal_url": args.signal_url})
    if args.disc:
        await controller.update_prefs({"disc": args.disc})

    server = LauncherServer(controller, port=args.port)
    await server.start()
    controller.auto_benchmark()
    print(f"The Last Heart Launcher running at {server.entry_url}", flush=True)
    loop = asyncio.get_running_loop()
    for sig in (signal.SIGINT, signal.SIGTERM):
        try:
            loop.add_signal_handler(sig, server.request_shutdown)
        except (NotImplementedError, ValueError):
            pass

    try:
        if not args.no_browser:
            # Chromium may hand the URL to an existing process and exit immediately.
            # Track the authenticated window's event stream instead of that process.
            server.watch_window()
            open_app_window(server.entry_url)
        await server.wait_closed()
    finally:
        await server.stop()


def main():
    parser = argparse.ArgumentParser(description="The Last Heart cross-platform GUI launcher")
    parser.add_argument("--port", type=int, default=0, help="Local loopback port (default: auto)")
    parser.add_argument("--no-browser", action="store_true", help="Do not open a browser window")
    parser.add_argument("--signal-url", default="", help="Override signaling server URL")
    parser.add_argument("--disc", default="", help="Override Melee NTSC 1.02 ISO path")
    parser.add_argument("--data-dir", default=os.getenv("LAST_HEART_DATA_DIR", ""),
                        help="Isolated data directory for launcher preferences and career records")
    args = parser.parse_args()
    try:
        asyncio.run(run(args))
    except KeyboardInterrupt:
        pass


if __name__ == "__main__":
    main()

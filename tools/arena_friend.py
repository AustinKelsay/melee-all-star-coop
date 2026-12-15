"""Offline checks for two players preparing a private Arena baseline."""
import argparse
import hashlib
import json
from pathlib import Path
import struct
import tempfile

from arena_replay import frames

DISC = "0de05981a34156b9cedcef73c73d4244ac05cf6149ab3c9cfed917698819e464"
WINDOWS = "d2588f23fe858206ae4a959eaf641b45f57d749c0e43b577a76f487850abbbe5"
LINUX = "180196fcfa829ce67ac28b1801d529e9b06923223926a94fef86dda8b27d5c44"
VERIFY_CACHE = Path(__file__).resolve().parents[1] / ".local" / "verify-cache.json"
_CACHE_LIMIT = 128
_CACHE_BYTES = 256 * 1024


def _read_cache(cache):
    try:
        with cache.open("rb") as stream:
            data = stream.read(_CACHE_BYTES + 1)
        if len(data) <= _CACHE_BYTES:
            entries = json.loads(data)
            if isinstance(entries, dict) and len(entries) <= _CACHE_LIMIT:
                return entries
    except (OSError, ValueError, RecursionError):
        pass
    return {}


def _remember(cache, entries, key, entry):
    entries.pop(key, None)
    if len(entries) >= _CACHE_LIMIT:
        del entries[next(iter(entries))]
    entries[key] = entry
    try:
        cache.parent.mkdir(parents=True, exist_ok=True)
        with tempfile.TemporaryDirectory(dir=cache.parent) as tmp:
            staged = Path(tmp) / cache.name
            staged.write_text(json.dumps(entries), encoding="utf-8")
            staged.replace(cache)
    except (OSError, RecursionError):
        pass  # Cache failures must not invalidate a successful hash.


def verify(path, expected, label, *, cache=None):
    """Only interactive checks may reuse a digest. Setup always reads every byte."""
    if cache is not None:
        path = Path(path).resolve()
        stat = path.stat()
        entry = dict(size=stat.st_size, mtime_ns=stat.st_mtime_ns, sha256=expected)
        entries = _read_cache(cache)
        if entries.get(str(path)) == entry:
            return

    digest = hashlib.sha256()
    with open(path, "rb") as file:
        for block in iter(lambda: file.read(1024*1024), b""):
            digest.update(block)
    if digest.hexdigest() != expected:
        raise ValueError(f"{label} differs from the tested reference")
    if cache is not None:
        _remember(cache, entries, str(path), entry)


def signature(states):
    if {p for _, p in states} != set(range(4)):
        raise ValueError("Expected a four-player replay")
    start = min(f for f, _ in states)
    if start >= 0 or max(f for f, _ in states) < 0 or any((start, p) not in states for p in range(4)):
        raise ValueError("Missing countdown or fight")
    digest = hashlib.sha256()
    for (frame, port), state in sorted(states.items()):
        digest.update(struct.pack(">iBBHffffB", frame, port, *state))
    return digest.hexdigest()[:20]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    sub = parser.add_subparsers(dest="command", required=True)
    setup = sub.add_parser("setup")
    setup.add_argument("disc", type=Path)
    release = setup.add_mutually_exclusive_group()
    release.add_argument("--windows", type=Path, help="Original v1.0.70 Windows ZIP")
    release.add_argument("--linux", type=Path, help="Original v1.0.70 Linux archive")
    replay = sub.add_parser("results")
    replay.add_argument("matches", nargs=2, type=Path)
    args = parser.parse_args()
    if args.command == "setup":
        verify(args.disc, DISC, "Disc image")
        print("Disc image matches the playtest reference.")
        if args.windows:
            verify(args.windows, WINDOWS, "Windows archive")
            print("Windows archive matches Melee Unlocked 1.0.70.")
        elif args.linux:
            verify(args.linux, LINUX, "Linux archive")
            print("Linux archive matches Melee Unlocked 1.0.70.")
        else:
            print("Check your release version separately. Target v1.0.70.")
    else:
        for number, path in enumerate(args.matches, 1):
            if path.stat().st_size > 128*1024*1024:
                raise ValueError("Use a single uncompressed match replay under 128 MiB")
            print(f"Fight {number}  {signature(frames(path.read_bytes()))}")


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError, struct.error) as error:
        raise SystemExit("Check incomplete. " + (error.strerror if isinstance(error, OSError) else str(error)))

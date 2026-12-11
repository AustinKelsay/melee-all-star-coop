"""A compatibility stamp and bounded one-use WebRTC offers for native games."""
import base64
import hashlib
from pathlib import Path
import zlib


def version():
    root = Path(__file__).resolve().parents[2]
    digest = hashlib.sha256(b"native-1/v1.0.70")
    for pattern in ("src/*.hpp", "src/run.cpp", "tools/arena/*.cpp", "tools/arena/*.hpp",
                    "tools/arena/host.patch", "tools/native/relay.py", "tools/native/seat.py"):
        for path in sorted(root.glob(pattern)):
            digest.update(path.read_bytes().replace(b"\r\n", b"\n"))
    return digest.hexdigest()[:24]


def invite(sdp, build, lan, practice, reply):
    prefix = 'JOIN' if reply else 'HOST'
    data = base64.urlsafe_b64encode(zlib.compress(sdp.encode(), 9)).decode()
    return f"{prefix}.{build}.{int(lan)}{int(practice)}.{data}"


def parse(code, build, reply):
    if len(code) > 8192:
        raise ValueError("Invitation too long")
    prefix, stamp, mode, data = code.split(".")
    if prefix != ('JOIN' if reply else 'HOST') or mode not in ('00', '01', '10', '11'):
        raise ValueError("Expected the complete native connection code")
    if stamp != build:
        raise ValueError("Campaign builds differ. Update both players to the same version.")
    decoder = zlib.decompressobj()
    try:
        raw = decoder.decompress(base64.b64decode(data, altchars=b'-_', validate=True), 32768)
    except zlib.error as exc:
        raise ValueError("Damaged invitation") from exc
    if not decoder.eof or decoder.unused_data or not raw.startswith(b'v=0\r\n') or [
            line.split()[0] for line in raw.splitlines() if line.startswith(b'm=')] != [b'm=application']:
        raise ValueError("Expected a data-only game invitation")
    return raw.decode(), mode[0] == '1', mode[1] == '1'


if __name__ == '__main__':
    print(version())

"""A compatibility stamp and bounded one-use WebRTC offers for native games."""
import base64
import hashlib
from pathlib import Path
import re
import secrets
import zlib


def version():
    root = Path(__file__).resolve().parents[2]
    digest = hashlib.sha256(b"native-1/v1.0.70")
    for pattern in ("src/*.hpp", "src/run.cpp", "tools/arena/*.cpp", "tools/arena/*.hpp",
                    "tools/arena/host.patch", "tools/native/relay.py", "tools/native/seat.py",
                    "tools/native/invite.py", "tools/native/play.py", "tools/native/windows.py"):
        for path in sorted(root.glob(pattern)):
            digest.update(path.read_bytes().replace(b"\r\n", b"\n"))
    return digest.hexdigest()[:24]


def classic_settings(spec, *, generate=False):
    if not spec:
        return None
    if generate and spec.count('-') == 1:
        spec += '-' + str(secrets.randbits(32))
    match = re.fullmatch(r'(7|13|25)-(easy|normal|hard|veryhard)-([0-9]{1,10})', spec)
    if not match or int(match[3]) >= 2**32:
        raise ValueError('Classic needs 7, 13 or 25 fights, easy/normal/hard/veryhard and a 32-bit seed')
    return spec


def invite(sdp, build, lan, practice, reply, classic=None):
    prefix = 'JOIN' if reply else 'HOST'
    data = base64.urlsafe_b64encode(zlib.compress(sdp.encode(), 9)).decode()
    suffix = ':' + classic_settings(classic) if classic else ''
    return f"{prefix}.{build}.{int(lan)}{int(practice)}{suffix}.{data}"


def parse(code, build, reply):
    if len(code) > 8192:
        raise ValueError("Invitation too long")
    prefix, stamp, mode, data = code.split(".")
    mode, sep, spec = mode.partition(':')
    if sep and not spec:
        raise ValueError("Missing Classic settings")
    classic = classic_settings(spec)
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
    return raw.decode(), mode[0] == '1', mode[1] == '1', classic


if __name__ == '__main__':
    import sys
    try:
        print(classic_settings(sys.argv[1], generate=True) if len(sys.argv)>1 else version())
    except ValueError as error:
        sys.exit(str(error))

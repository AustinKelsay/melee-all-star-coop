"""A compatibility stamp and bounded one-use WebRTC offers for native games."""
import base64
import hashlib
from pathlib import Path
import re
import secrets
import sys
import zlib


BUILD_MISMATCH = "Campaign builds differ. Both players should open Setup → Updates and install the same release."


def object_library(root, platform):
    lib = root/"engine/melee_game.dll" if platform == "win32" else root/".local/entities/game/melee_game.so"
    return lib if lib.is_file() and lib.with_suffix(".snapexcl").is_file() else None


def version(*, objects=None):
    root = Path(__file__).resolve().parents[2]
    digest = hashlib.sha256(b"native-1/v1.0.70")
    if objects is None:
        objects = object_library(root, sys.platform) is not None
    digest.update(b"room-objects-v4" if objects else b"stock")
    for pattern in ("src/*.hpp", "src/run.cpp", "tools/arena/*.cpp", "tools/arena/*.hpp",
                    "tools/arena/host.patch", "tools/arena/linux-scan.patch", "tools/arena/game-select.patch", "tools/arena/team-select.patch", "tools/arena/rules-hand.patch", "tools/arena/scene.patch", "tools/arena/music.patch", "tools/arena/pro-ai.patch", "tools/arena/objects.patch", "tools/arena/room_objects.inc", "tools/arena/campaign_ui.inc", "tools/arena/glyphs.py", "tools/arena/upgrade.py", "tools/desktop/home.hpp", "tools/desktop/menu.hpp", "tools/arena/engine.py", "tools/arena/headers.py", "tools/native/relay.py", "tools/native/seat.py",
                    "tools/native/pro_ai.py", "tools/native/invite.py", "tools/native/play.py", "tools/native/windows.py"):
        for path in sorted(root.glob(pattern)):
            digest.update(path.read_bytes().replace(b"\r\n", b"\n"))
    return digest.hexdigest()[:24]


# Field 12 and v9 career records use Classic::modifiers() order.
BOSS_MODES = ("bosses", "off", "all")
PRO_SPEEDS = ("standard", "chill", "fast")
LAUNCH_MODES = ("standard", "spicy", "party")
MODIFIER_TOKENS = ("", "ff0", "kb125", "ff0:kb125", "kb150", "ff0:kb150")


def modifier_token(friendly_fire, launch):
    return MODIFIER_TOKENS[2 * LAUNCH_MODES.index(launch) + (not friendly_fire)]


def classic_settings(spec, *, generate=False):
    if not spec:
        return None
    fields = spec.split('-')
    if generate and len(fields) == 2:
        fields.append('random')
    if generate and len(fields) >= 3 and fields[2] == 'random':
        fields[2] = str(secrets.randbits(32))
    if (not 3 <= len(fields) <= 15 or len(fields) == 13 or fields[0] not in ('7', '13', '25')
            or fields[1] not in ('easy', 'normal', 'hard', 'veryhard')
            or not re.fullmatch(r'[0-9]{1,10}', fields[2]) or int(fields[2]) >= 2**32):
        raise ValueError('Classic needs 7, 13 or 25 fights, easy/normal/hard/veryhard and a 32-bit seed')
    options = (('stages', ('curated', 'competitive', 'home', 'variety', 'chaos')),
               ('AI', ('competitive', 'vanilla', 'progressive', 'pro', 'adaptive', 'pro+', 'adaptive+', 'dynamic', 'dynamic+')),
               ('items', ('off', 'classic', 'curated', 'scrambles')),
               ('lineup', ('shuffle', 'themed', 'captains')),
               ('goals', ('classic', 'teamwork', 'off', 'doubles')),
               ('finale', ('elite', 'encore', 'boss')))
    for value, (rule, allowed) in zip(fields[3:9], options):
        if value not in allowed:
            raise ValueError(f"Classic {rule} must be one of {', '.join(allowed)}")
    if len(fields) == 10 and fields[9] not in ('adventure', 'roguelike', 'bossrush'):
        raise ValueError('Campaign mode must be adventure, roguelike or bossrush')
    if len(fields) == 15 and fields[14] not in ('1v1', 'outnumbered'):
        raise ValueError('Invalid Solo scaling')
    if len(fields) >= 14:
        if (fields[12] not in BOSS_MODES or fields[13] not in PRO_SPEEDS
                or fields[12:] == ["bosses", "standard"]):
            raise ValueError('Invalid Classic AI controls')
    if len(fields) >= 12:
        tokens = MODIFIER_TOKENS[1:] + (("std",) if len(fields) >= 14 else ())
        if (fields[11] not in tokens or fields[10].endswith(':f')
                or fields[2] != str(int(fields[2]))):
            raise ValueError('Invalid Classic modifiers')
    if len(fields) >= 11:
        if fields[9] not in ('classic', 'adventure', 'roguelike', 'bossrush'):
            raise ValueError('Invalid campaign mode')
        if len(fields) >= 12 and fields[10] == 'off':
            return '-'.join(fields)
        if not re.fullmatch(r'(occasional|mixed|frequent)(?::(?:[1-9a-f]|[1-7][0-9a-f]))?', fields[10]):
            raise ValueError('Invalid special frequency or encounter mask')
        if fields[10].endswith(':f'):  # Original four types have no suffix.
            fields[10] = fields[10][:-2]
    return '-'.join(fields)


def campaign_name(spec):
    """Return a safe human-readable label for a validated campaign spec."""
    if not spec:
        return 'Rehearsal'
    fields = classic_settings(spec).split('-')
    return fields[9].title() if len(fields) >= 10 else 'Classic'


def invite(sdp, build, lan, practice, reply, classic=None, *, walk=False, team=False):
    if classic and len(classic.split("-")) == 15:
        raise ValueError("True Solo is local only")
    if team and (practice or not classic):
        raise ValueError("Team select requires live Classic")
    if walk and not classic:
        raise ValueError("The playable Sanctuary requires Classic")
    prefix = 'JOIN' if reply else 'HOST'
    data = base64.urlsafe_b64encode(zlib.compress(sdp.encode(), 9)).decode()
    suffix = ':' + classic_settings(classic) if classic else ''
    if walk:
        suffix = 'w' + suffix
    if team:
        suffix = "t" + suffix
    return f"{prefix}.{build}.{int(lan)}{int(practice)}{suffix}.{data}"


def parse(code, build, reply, *, with_team=False):
    if len(code) > 8192:
        raise ValueError("Invitation too long")
    prefix, stamp, mode, data = code.split(".")
    mode, sep, spec = mode.partition(':')
    walk = mode.endswith("w")
    if walk:
        mode = mode[:-1]
    team = with_team and mode.endswith("t")
    if team:
        mode = mode[:-1]
        if mode.endswith("1") or not spec:
            raise ValueError("Team select requires live Classic")
    if (sep or walk) and not spec:
        raise ValueError("Missing Classic settings")
    classic = classic_settings(spec)
    if classic and len(classic.split("-")) == 15:
        raise ValueError("True Solo is local only")
    if prefix != ('JOIN' if reply else 'HOST') or mode not in ('00', '01', '10', '11'):
        raise ValueError("Expected the complete native connection code")
    if stamp != build:
        raise ValueError(BUILD_MISMATCH)
    decoder = zlib.decompressobj()
    try:
        raw = decoder.decompress(base64.b64decode(data, altchars=b'-_', validate=True), 32768)
    except zlib.error as exc:
        raise ValueError("Damaged invitation") from exc
    if not decoder.eof or decoder.unused_data or not raw.startswith(b'v=0\r\n') or [
            line.split()[0] for line in raw.splitlines() if line.startswith(b'm=')] != [b'm=application']:
        raise ValueError("Expected a data-only game invitation")
    parsed = raw.decode(), mode[0] == '1', mode[1] == '1', classic, walk
    return parsed + (team,) if with_team else parsed


def matching_reply(code, build, expected):
    """Check all host settings before using the guest's session description."""
    answer, *settings = parse(code, build, True, with_team=True)
    if tuple(settings) != expected:
        raise ValueError("The reply is for another mode")
    return answer


def local_settings(spec, partner, scaling):
    fields = classic_settings(spec, generate=True).split('-')
    if partner == "none":
        if len(fields) == 15:
            return "-".join(fields)
        defaults = ["curated", "competitive", "off", "shuffle", "classic", "elite",
                    "classic", "off", "std", "bosses", "standard"]
        fields[2] = str(int(fields[2]))
        fields.extend(defaults[len(fields)-3:])
        fields.append(scaling)
    elif partner not in ("cpu", "pro") or len(fields) == 15:
        raise ValueError("Incompatible partner and Solo format")
    return classic_settings("-".join(fields))


if __name__ == '__main__':
    import sys
    try:
        print(local_settings(*sys.argv[1:]) if len(sys.argv)==4 else
              classic_settings(sys.argv[1], generate=True) if len(sys.argv)>1 else version())
    except ValueError as error:
        sys.exit(str(error))

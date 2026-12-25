"""Pack the Windows guest build instructions and source only."""
from pathlib import Path
import zipfile

ROOT = Path(__file__).resolve().parents[2]


def pack(output):
    output.parent.mkdir(parents=True, exist_ok=True)
    with zipfile.ZipFile(output, 'w', zipfile.ZIP_DEFLATED) as archive:
        for name in ('Setup.cmd', 'Join.cmd', 'START-HERE.txt'):
            text = (ROOT/'tools/native/windows'/name).read_text()
            archive.writestr(name, text.replace('\n', '\r\n'))
        for pattern in ('src/*.hpp', 'src/run.cpp', 'tools/arena/*.cpp', 'tools/arena/*.hpp',
                        'tools/arena/host.patch', 'tools/arena/linux-scan.patch', 'tools/arena/game-select.patch', 'tools/arena/team-select.patch', 'tools/arena/rules-hand.patch', 'tools/arena/scene.patch', 'tools/arena/music.patch', 'tools/arena/pro-ai.patch', "tools/arena/objects.patch", "tools/arena/room_objects.inc", "tools/arena/campaign_ui.inc", "tools/arena/glyphs.py", "tools/arena/upgrade.py", "tools/desktop/home.hpp", "tools/desktop/menu.hpp", "tools/arena/engine.py", "tools/arena/headers.py",
                        'tools/arena_friend.py', 'tools/arena_replay.py', 'tools/records.py', 'tools/playtest_report.py',
                        'tools/native/diagnostics.py', 'tools/native/preflight.py',
                        'tools/native/report.py', 'tools/native/seat.py', 'tools/native/play.py', 'tools/native/relay.py',
                        'tools/native/pro_ai.py', 'tools/native/invite.py', 'tools/native/build_windows.py', 'tools/native/windows.py'):
            for source in sorted(ROOT.glob(pattern)):
                archive.write(source, source.relative_to(ROOT))


if __name__ == '__main__':
    pack(ROOT/'dist/last-heart-native-windows.zip')

"""Migrate earlier private patches without resetting the local port checkout."""
from pathlib import Path
import subprocess


def upgrade(tree):
    # Update only the earlier private host edits. Keep the upstream checkout
    # and any unrelated changes intact when rebuilding an installed copy.
    for name, changes in (
        ("runtime/hle/phillip_ai.cpp", [('if (const char* plus = std::getenv("MELEE_PRO_AI_BOSS_PLUS_DIR"))',
                                        'if (const char* plus = coop_probe::plus_directory())')]),
        ("app/source_host.cpp", [('std::getenv("COOP_PAIR") || coop_probe::enrage_fight()',
                                  'local_play::paired() || coop_probe::enrage_fight()')]),
        ("runtime/hle/slippi_arena.cpp", [
            ("bool duo_ready() {", "unsigned last_edited_game = ~0u;\nbool duo_ready() {"),
            ("  static unsigned edited = ~0u;\n  if (edited !=", "  if (last_edited_game !="),
            ("    edited = g_room.games;", "    last_edited_game = g_room.games;")]),
    ):
        unit = tree/"port"/name
        if unit.exists():
            data = unit.read_text()
            if all(data.count(old) == 1 for old, _ in changes):
                for old, new in changes:
                    data = data.replace(old, new)
                unit.write_text(data)
    patch = Path(__file__).with_name("objects.patch").read_bytes()
    args = ['git', 'apply', '--reverse']
    for base, version in ((patch, b'v3'), (patch, b'v2'), (patch.split(b'--- a/port/runtime/gx')[0], b'v1')):
        legacy = base.replace(b'last_heart_bind_v4', b'last_heart_bind_' + version)
        if not subprocess.run([*args, '--check'], cwd=tree, input=legacy,
                              stderr=subprocess.DEVNULL).returncode:
            subprocess.run(args, cwd=tree, input=legacy, check=True)
            break


if __name__ == '__main__':
    upgrade(Path.cwd())

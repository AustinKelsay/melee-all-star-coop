"""Remove only the exact previous Rest hook before applying its ABI update."""
from pathlib import Path
import subprocess


def upgrade(tree):
    patch = Path(__file__).with_name("objects.patch").read_bytes()
    args = ['git', 'apply', '--reverse']
    for base, version in ((patch, b'v2'), (patch.split(b'--- a/port/runtime/gx')[0], b'v1')):
        legacy = base.replace(b'last_heart_bind_v3', b'last_heart_bind_' + version)
        if not subprocess.run([*args, '--check'], cwd=tree, input=legacy,
                              stderr=subprocess.DEVNULL).returncode:
            subprocess.run(args, cwd=tree, input=legacy, check=True)
            break


if __name__ == '__main__':
    upgrade(Path.cwd())

"""Remove only the exact previous Rest hook before applying its ABI update."""
from pathlib import Path
import subprocess


def upgrade(tree):
    patch = Path(__file__).with_name("objects.patch").read_bytes()
    legacy = patch.split(b'--- a/port/runtime/gx')[0].replace(b'last_heart_bind_v2', b'last_heart_bind_v1')
    args = ['git', 'apply', '--reverse']
    if not subprocess.run([*args, '--check'], cwd=tree, input=legacy,
                          stderr=subprocess.DEVNULL).returncode:
        subprocess.run(args, cwd=tree, input=legacy, check=True)


if __name__ == '__main__':
    upgrade(Path.cwd())

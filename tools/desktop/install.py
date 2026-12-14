"""Install a per-user menu entry pointing to this checkout."""
import os
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

source = Path(__file__).resolve().parent
apps = Path(os.getenv("XDG_DATA_HOME") or Path.home() / ".local/share") / "applications"
apps.mkdir(parents=True, exist_ok=True)
entry = apps / "last-heart-coop.desktop"
if entry.exists() and "X-LastHeart-Managed=true" not in entry.read_text().splitlines():
    raise SystemExit(f"Refusing to replace an unrelated launcher at {entry}")
if any(c in str(source) for c in '\n\r"\\$`%'):
    raise SystemExit("Use a simple checkout path for the desktop shortcut")
with TemporaryDirectory(dir=apps) as temp:
    path = Path(temp) / entry.name
    path.write_text(f"""[Desktop Entry]
Type=Application
Name=The Last Heart
Comment=Play solo, share a screen or open a private online room
Keywords=Melee;All-Star;Co-op;
Categories=Game;ActionGame;
Exec="{source}/launch"
Icon={source}/heart.svg
Terminal=false
Actions=Practice;SDL;
X-LastHeart-Managed=true

[Desktop Action Practice]
Name=Practice Heart voting
Exec="{source}/launch" --practice

[Desktop Action SDL]
Name=Open SDL menu
Exec="{source}/launch" --sdl
""")
    subprocess.run(["desktop-file-validate", path], check=True)
    path.replace(entry)
print(entry)

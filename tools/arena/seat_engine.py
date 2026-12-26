"""Build the headless seat with a separate 64 MiB console window on Linux."""
from engine import UP, PORT, OUT, run, sources
import os
import shutil

# This only changes address constants. Bit masks, physical address conversion,
# emulated instructions, game rules and the visible build keep their values.
def alternate(source):
    root = OUT / "second-source"
    mirror = root / "sourceport"
    mirror.mkdir(parents=True, exist_ok=True)
    for folder in (UP, PORT):
        for item in folder.iterdir():
            if item.name.startswith(".") or item in (PORT, PORT/"game", PORT/"tools", PORT/"cmake"):
                continue
            dest = root/item.relative_to(UP)
            if not dest.exists() and not dest.is_symlink():
                dest.symlink_to(item)
    for d in ("game", "tools", "cmake"):
        shutil.copytree(PORT/d, mirror/d, dirs_exist_ok=True, symlinks=True)
    for name in ("game/CMakeLists.txt", "cmake/game-linux-layout.ld", "tools/check_elf_load.py", "tools/check_game_image.py",
                 "game/shim/mu_os.c", "game/shim/mu_entry.c", "game/shim/mu_exclusions.c",
                 "game/shim/mu_dvd.c"):
        path = mirror/name
        data = path.read_bytes()
        for addr in (b"80000000", b"80010000", b"82800000", b"84000000", b"86000000"):
            data = data.replace(addr, b"9"+addr[1:])
        path.write_bytes(data)
    console = OUT / "second-console"
    shutil.copytree(source, console, dirs_exist_ok=True, symlinks=True)
    clocks = console/"libs/dolphin/include/dolphin/os.h"
    header = clocks.read_bytes()
    # Clock registers are in the low console page. Keep the usual high
    # bit for OS cached/physical conversions of actual 32-bit pointers.
    for reg in (b"0x00F8", b"0x00FC"):
        header = header.replace(b"OS_BASE_CACHED | "+reg, b"0x90000000u | "+reg)
    clocks.write_bytes(header)
    build = OUT / "second"
    run("cmake", "-S", mirror/"game", "-B", build, "-G", "Ninja", "-DMELEE_DECOMP_DIR="+str(console),
        "-DCMAKE_BUILD_TYPE=Release", "-DMELEE_CPU_BASELINE=AVX2", "-DYOUGAME_AGENT_TEST_HOOK=OFF",
        "-DYOUGAME_RANKED_BRANCH=ON", "-DMELEE_DOUBLES=ON", "-DMELEE_SQUAD_STRIKE=ON")
    run("cmake", "--build", build, "--target", "melee_game", "-j", os.environ.get("JOBS","6"))


if __name__ == "__main__":
    os.environ["PATH"] = str(UP.parent/"env/bin")+":"+os.environ["PATH"]
    alternate(sources())

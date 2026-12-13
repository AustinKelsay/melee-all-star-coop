"""Check local Phillip policies for the two campaign hosts. Never fetch assets."""
import argparse
import json
from pathlib import Path
import shutil
import tempfile
from zipfile import ZipFile, BadZipFile

from arena_friend import verify, WINDOWS

LOCAL = Path(__file__).resolve().parents[2] / ".local"
CACHE = LOCAL / "pro-ai"
RELEASE = "MeleeUnlocked-1.0.70"
LINUX = "6c1585d1bbf45b0712ea4a21b705c5fcb4ba04ff2e30f1fbf81a49faf658638f"
DLL = "0c42dc4e278f0968fdf9ebf1b1e54a74c657a9942e70803e453c91993451cf4c"
CATALOG = "6471fb0c132d5f9ff557478c040f1ff7e51a78c357c31526871b8d070bd658e1"
BUNDLED = ("fox_d18_imitation_v3.onnx", "falco_d18_mang0_v1.onnx",
           "marth_d18_imitation_v3.onnx", "yoshi_d18_imitation_v3.onnx")


def check(root, *, windows=False):
    runtime = "onnxruntime.dll" if windows else "libonnxruntime.so"
    verify(root / runtime, DLL if windows else LINUX, runtime)
    models = root / "ProAI"
    catalog = models / "catalog.json"
    verify(catalog, CATALOG, "Pro AI catalog")
    entries = {m["file"]: m for m in json.loads(catalog.read_bytes())["models"]}
    for name in BUNDLED:
        verify(models / name, entries[name]["sha256"], name)
    # The engine ranks every present catalog entry, including cached upgrades.
    if any((models / name).exists() for name in entries.keys() - set(BUNDLED)):
        raise ValueError("Pro AI directory contains an unexpected model")


def selected(spec):
    fields = spec.split("-") if spec else []
    return len(fields) > 4 and fields[4] in ("pro","adaptive")


def ready(spec, root=CACHE, *, windows=False, optional=False, partner=False):
    required = partner or selected(spec)
    if not required and not (optional and root.exists()):
        return False
    try:
        check(root, windows=windows)
    except (OSError, ValueError) as error:
        if not required:
            return False
        fix = ("Re-extract the guest in a new folder and run Check.cmd."
               if windows else "Run make pro-ai-setup with the tested ONNX runtime.")
        raise ValueError(f"Pro AI unavailable ({error}). {fix}") from error
    return True


def prepare(root, archive, runtime):
    verify(archive, WINDOWS, "Windows archive")
    verify(runtime, LINUX, "Linux ONNX Runtime 1.32.0")
    root.parent.mkdir(exist_ok=True, parents=True)
    with tempfile.TemporaryDirectory(dir=root.parent) as tmp:
        new = Path(tmp) / "new"
        models = new / "ProAI"
        models.mkdir(parents=True)
        shutil.copyfile(runtime, new / "libonnxruntime.so")
        with ZipFile(archive) as source:
            for name in ("catalog.json", *BUNDLED):
                with source.open(f"{RELEASE}/ProAI/{name}") as data, (models / name).open("wb") as out:
                    shutil.copyfileobj(data, out)
        check(new)
        old = Path(tmp) / "old"
        if root.exists():
            root.rename(old)
        try:
            new.rename(root)
        except OSError:
            if old.exists():
                old.rename(root)
            raise


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--runtime", type=Path, help="Prepare from this Linux ONNX Runtime and the cached Windows ZIP")
    parser.add_argument("--rules", help="Verify a launch and report availability to the local settings menu")
    parser.add_argument("--optional", action="store_true")
    parser.add_argument("--partner", action="store_true")
    args = parser.parse_args()
    if args.rules:
        try:
            print(int(ready(args.rules, optional=args.optional, partner=args.partner)))
        except ValueError as error:
            raise SystemExit(str(error))
        return
    try:
        if args.runtime:
            prepare(CACHE, LOCAL / "arena/windows.zip", args.runtime)
        check(CACHE)
    except (OSError, ValueError, BadZipFile) as error:
        raise SystemExit(f"Pro AI unavailable ({error}). Run make pro-ai-setup ONNX=/path/to/libonnxruntime.so.1.32.0")
    print("Pro AI ready offline for Fox, Falco, Marth and Yoshi.")


if __name__ == "__main__":
    main()

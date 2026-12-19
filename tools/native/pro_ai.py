"""Verify local Phillip policies. Only explicit pack setup can fetch files."""
import argparse
import json
import math
import os
import subprocess
import time
from pathlib import Path
import shutil
import sys
import tempfile
from zipfile import ZipFile, BadZipFile

from arena_friend import VERIFY_CACHE, WINDOWS, verify

LOCAL = Path(__file__).resolve().parents[2] / ".local"
CACHE = LOCAL / "pro-ai"
PLUS = LOCAL / "pro-ai-plus"
BOSSES = LOCAL / "pro-ai-bosses"
BOSSES_PLUS = LOCAL / "pro-ai-bosses-plus"
BOSS_MODELS = (
    "fox_d21_v6.2.onnx", "marth_d21_v6.2.onnx",
    "falco_d18_mang0_vsfox_b70.onnx", "falco_d18_mang0_vsmarth_b70.onnx",
    "fox_d18_cody_vsfox_rl3b70.onnx", "marth_d18_zain_vsfox_b70.onnx",
    "yoshi_d18_amsa_vsmarth_mtb50.onnx",
)
# One specialist per available pairing, preferring named policies. Only Falcon uses d21.
# Core owns the other five d18 specialists and both v6.2 generalists.
BOSS_PLUS_MODELS = (
    "fox_d18_vs_dk.onnx",
    "fox_d18_vs_falco_v4.onnx",
    "fox_d18_vs_ics.onnx",
    "fox_d18_vs_peach_v3.onnx",
    "fox_d18_vs_pikachu.onnx",
    "fox_d18_vs_puff_v3.onnx",
    "fox_d18_vs_samus_v3.onnx",
    "fox_d18_vs_sheik_v3.onnx",
    "fox_d18_vs_yoshi_v3.onnx",
    "fox_delay_18_vs_falcon.onnx",
    "marth_d18_ditto_v3.onnx",
    "marth_d18_vs_falcon.onnx",
    "marth_d18_vs_ics.onnx",
    "marth_d18_vs_peach.onnx",
    "marth_d18_vs_pikachu.onnx",
    "marth_d18_vs_puff_v3.onnx",
    "marth_d18_vs_samus.onnx",
    "marth_d18_vs_sheik_v3.onnx",
    "marth_d18_vs_yoshi_v3.onnx",
    "yoshi_d18_ditto.onnx",
    "yoshi_d18_vs_falco.onnx",
    "yoshi_d18_vs_falcon.onnx",
    "yoshi_d18_vs_fox_v3.onnx",
    "yoshi_d18_vs_peach_v3.onnx",
    "yoshi_d18_vs_puff.onnx",
    "yoshi_d18_vs_sheik_v4.onnx",
    "falco_d18_mang0_vsfalco_b70.onnx",
    "falco_d18_mang0_vsfalcon_more50.onnx",
    "falco_d18_mang0_vssheik_b70.onnx",
    "fox_d18_cody_vsmarth_rl3b50.onnx",
    "marth_d18_zain_vsfalco_more50.onnx",
    "luigi_d18_rapmonster_vsfox_b70.onnx",
    "sheik_d18_jmook_vsfox_b30.onnx",
    "cptfalcon_d21_wizzrobe_vsfox_b30.onnx",
    "sheik_d18_jmook_vsfalco_b50.onnx",
    "sheik_d18_jmook_vsmarth_b70.onnx",
)
PHILLIP_D18 = "https://huggingface.co/vladfi/phillip-models/resolve/ccd1088e7540c57e3a82cb6068358e14873f01c2/"
PHILLIP = "https://huggingface.co/vladfi/phillip-models/resolve/efc56850da0c1f1313bea968b10533cd3b22c652/"
RELEASE = "MeleeUnlocked-1.0.70"
LINUX = "6c1585d1bbf45b0712ea4a21b705c5fcb4ba04ff2e30f1fbf81a49faf658638f"
DLL = "0c42dc4e278f0968fdf9ebf1b1e54a74c657a9942e70803e453c91993451cf4c"
CATALOG = "6471fb0c132d5f9ff557478c040f1ff7e51a78c357c31526871b8d070bd658e1"
BUNDLED = ("fox_d18_imitation_v3.onnx", "falco_d18_mang0_v1.onnx",
           "marth_d18_imitation_v3.onnx", "yoshi_d18_imitation_v3.onnx")
FIGHTERS = {
    "luigi_d18_rapmonster_v1_b50.onnx": "Luigi",
    "sheik_d18_jmook_v1_b50.onnx": "Sheik",
    "cptfalcon_d21_wizzrobe_v1_b50.onnx": "Captain Falcon",
}
EXTRA = tuple(FIGHTERS)


def check_policies(models, allowed, *, cached=False):
    """The game ranks every installed catalog entry, including cached upgrades."""
    catalog = models / "catalog.json"
    cache = VERIFY_CACHE if cached else None
    verify(catalog, CATALOG, "Pro AI catalog", cache=cache)
    entries = {m["file"]: m for m in json.loads(catalog.read_bytes())["models"]}
    for name in allowed:
        verify(models / name, entries[name]["sha256"], name, cache=cache)
    if any((models / name).exists() for name in entries.keys() - set(allowed)):
        raise ValueError("Pro AI directory contains an unexpected model")
    return entries


def check(root, *, windows=False, cached=False):
    runtime = "onnxruntime.dll" if windows else "libonnxruntime.so"
    verify(root / runtime, DLL if windows else LINUX, runtime, cache=VERIFY_CACHE if cached else None)
    return check_policies(root / "ProAI", BUNDLED, cached=cached)


class BaseUnavailable(ValueError):
    """The base install needs repair before a model pack can be used."""


def require_base(root, *, windows, cached=False):
    try:
        return check(root, windows=windows, cached=cached)
    except (OSError, ValueError) as error:
        fix = ("Re-extract the guest in a new folder and run Check.cmd."
               if windows else "Run make pro-ai-setup with the tested ONNX runtime.")
        raise BaseUnavailable(f"Pro AI unavailable ({error}). {fix}") from error


def style(spec):
    fields = spec.split("-") if spec else []
    return fields[4] if len(fields)>4 else ""


def expanded(spec):
    return style(spec) in ("pro+", "adaptive+", "dynamic+")


def selected(spec):
    return style(spec) in ("pro", "adaptive", "dynamic") or expanded(spec)


def ready(spec, root=CACHE, *, windows=False, optional=False, partner=False, plus=PLUS, cached=False):
    """0 disables trained seats, 1 allows the base four, 2 also allows the Plus roster."""
    required = partner or selected(spec)
    if not required and not (optional and root.exists()):
        return 0
    try:
        require_base(root, windows=windows, cached=cached)
    except BaseUnavailable:
        if required:
            raise
        return 0
    if expanded(spec) or (optional and plus.is_dir()):
        try:
            check_policies(plus / "ProAI", BUNDLED+EXTRA, cached=cached)
            return 2
        except (OSError, ValueError) as error:
            if expanded(spec):
                fix = "Run Models.cmd." if windows else "Run make pro-ai-plus MODELS=/path/to/files."
                raise ValueError(f"Pro Plus unavailable ({error}). {fix}") from error
    return 1


def publish_cache(tmp, root):
    old = tmp / "old"
    if root.exists():
        root.rename(old)
    try:
        (tmp / "new").rename(root)
    except OSError:
        if old.exists():
            old.rename(root)
        raise


def _report(progress, stage, name, done, size, index=1, total=1):
    if progress is not None:
        progress(dict(stage=stage, file=name, fighter=FIGHTERS.get(name, name.split("_")[0].title()),
                      index=index, total=total, bytes=done, totalBytes=size,
                      percent=100 if stage == "ready" else min(99, done * 100 // size)))


def download(entry, dest, progress=None):
    """Stream a single catalog file, leaving any previous copy intact on failure."""
    from urllib.request import urlopen
    url = entry["source"]
    release = "https://github.com/hero88go/melee-unlocked/releases/download/content-1/"
    if url not in (release + dest.name, PHILLIP + dest.name, PHILLIP_D18 + dest.name):
        raise ValueError("Unexpected policy source")
    if progress is None:
        print("Downloading", dest.name, flush=True)
    size = entry["size"]
    received = 0
    _report(progress, "downloading", dest.name, received, size)
    with tempfile.TemporaryDirectory(dir=dest.parent) as tmp:
        part = Path(tmp) / dest.name
        with urlopen(url, timeout=90) as response, part.open("wb") as out:
            while chunk := response.read(min(65536, size - received + 1)):
                received += len(chunk)
                if received > size:
                    break
                out.write(chunk)
                _report(progress, "downloading", dest.name, received, size)
        if received != size:
            raise ValueError(f"Wrong download size for {dest.name}")
        if "sha256" in entry:
            _report(progress, "verifying", dest.name, received, size)
            verify(part, entry["sha256"], dest.name)
        part.replace(dest)
    _report(progress, "ready", dest.name, received, size)


def prepare_plus(base, source, plus=PLUS, *, windows=False, progress=None):
    _install(base, source, plus, BUNDLED, EXTRA, windows, progress)


def install_bosses(base=CACHE, source=None, bosses=BOSSES, *, windows=False, progress=None):
    _install(base, source, bosses, (), BOSS_MODELS, windows, progress)


def install_bosses_plus(base=CACHE, source=None, plus=BOSSES_PLUS, *, windows=False, progress=None):
    _install(base, source, plus, (), BOSS_PLUS_MODELS, windows, progress)


def boss_plus_ready(plus=BOSSES_PLUS, *, cached=False):
    try:
        check_policies(plus / "ProAI", BOSS_PLUS_MODELS, cached=cached)
        return True
    except (OSError, ValueError):
        return False


def boss_ready(bosses=BOSSES, *, cached=False):
    try:
        check_policies(bosses / "ProAI", BOSS_MODELS, cached=cached)
        return True
    except (OSError, ValueError):
        return False


def _install(base, source, destination, bundled, extra, windows, progress):
    """Stage a complete policy folder. Pass None only during explicit online setup."""
    catalog = require_base(base, windows=windows)
    destination.parent.mkdir(exist_ok=True, parents=True)
    with tempfile.TemporaryDirectory(dir=destination.parent) as tmp:
        models = Path(tmp) / "new" / "ProAI"
        models.mkdir(parents=True)
        for name in ("catalog.json", *bundled):
            shutil.copyfile(base / "ProAI" / name, models / name)
        size = sum(catalog[name]["size"] for name in extra)
        done = 0

        def on_file(event):
            # Only the published pack is ready. Accumulate bytes across unequal file sizes.
            if event["stage"] != "ready":
                _report(progress, event["stage"], event["file"], done + event["bytes"], size, index, len(extra))

        for index, name in enumerate(extra, 1):
            if source is None:
                download(catalog[name], models / name, progress=on_file if progress is not None else None)
            else:
                shutil.copyfile(source / name, models / name)
                _report(progress, "verifying", name, done + catalog[name]["size"], size, index, len(extra))
                verify(models / name, catalog[name]["sha256"], name)
            done += catalog[name]["size"]
        check_policies(models, bundled+extra)
        publish_cache(Path(tmp), destination)
    _report(progress, "ready", name, done, size, index, len(extra))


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
        publish_cache(Path(tmp), root)


def boss_summary(catalog, files):
    policies = [catalog[name] for name in files]
    pairs = {(model["character"], opponent) for model in policies for opponent in model["opponents"]}
    if len({m["sha256"] for m in policies}) != len(files) or any(m["kind"] != "rl" for m in policies):
        raise ValueError("Invalid RL Boss collection")
    return f"{len(files)} policies, {len(pairs)} distinct matchups, {sum(m['size'] for m in policies):,} bytes"


def heavy_safe(ms, p95):
    return 0 < ms < 10 and 0 < p95 < 14


def benchmark_pro_ai(base=CACHE, *, windows=False, bosses=BOSSES):
    """Run the game's own CPU session and decoder without booting a game."""
    require_base(base, windows=windows, cached=False)
    heavy = boss_ready(bosses, cached=False)
    env = {k: v for k, v in os.environ.items() if not k.startswith(("COOP_", "MELEE_", "YOUGAME_"))}
    env.update(MELEE_PRO_AI_DIR=str((base / "ProAI").resolve()), MELEE_PRO_AI_NO_DOWNLOAD="1")
    if heavy:
        env.update(MELEE_PRO_AI_BOSS="1", MELEE_PRO_AI_BOSS_DIR=str((bosses / "ProAI").resolve()))
    try:
        with tempfile.TemporaryDirectory(dir=base.parent) as tmp:
            folder = Path(tmp)
            if windows:
                # After a portable update the cached game executable can still
                # predate the benchmark switch until the first actual launch.
                packaged = LOCAL.parent / "host.exe"
                program = base / "melee_source.exe"
                if packaged.is_file():
                    program = folder / "melee_source.exe"
                    shutil.copyfile(packaged, program)
                    shutil.copyfile(base / "onnxruntime.dll", folder / "onnxruntime.dll")
                    needed = {"msvcp140.dll", "msvcp140_1.dll", "vcruntime140.dll",
                              "vcruntime140_1.dll", "vcruntime140_threads.dll", "concrt140.dll"}
                    for entry in base.iterdir():
                        if entry.is_file() and entry.name.lower() in needed:
                            shutil.copyfile(entry, folder / entry.name)
            else:
                # Runtime discovery intentionally resolves /proc/self/exe. Keep
                # the verified library beside a disposable copy of the host.
                program = folder / "melee_source"
                shutil.copy(LOCAL / "host/port/linux/full/melee_source", program)
                (folder / "libonnxruntime.so").symlink_to((base / "libonnxruntime.so").resolve())
                env["LD_LIBRARY_PATH"] = str(LOCAL / "deps/usr/lib")
            subprocess.run([program.resolve(), "--bench-pro-ai"], cwd=folder, env=env, check=True,
                           timeout=12, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
            ms, p95 = map(float, (folder / "ai-bench.txt").read_text().split())
            if not all(math.isfinite(v) and v > 0 for v in (ms, p95)):
                raise ValueError("Invalid inference timings")
    except (OSError, ValueError, subprocess.SubprocessError) as exc:
        raise ValueError("Pro AI Speed Test failed. Check the game and policy installation.") from exc
    # A light measurement alone cannot qualify a machine for heavy policies.
    return dict(ms=ms, p95Ms=p95, heavySafe=heavy and heavy_safe(ms, p95),
                testedAt=int(time.time()), heavyTested=heavy)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    action = parser.add_mutually_exclusive_group()
    action.add_argument("--add", type=Path, help="Install the three extra policies from a local folder")
    action.add_argument("--download-plus", action="store_true", help="Install Luigi, Sheik and Captain Falcon from the pinned catalog")
    action.add_argument("--download-bosses-plus", action="store_true")
    action.add_argument("--add-bosses-plus", type=Path)
    action.add_argument("--check-bosses-plus", action="store_true")
    action.add_argument("--download-bosses", action="store_true")
    action.add_argument("--add-bosses", type=Path)
    action.add_argument("--check-bosses", action="store_true")
    action.add_argument("--runtime", type=Path, help="Prepare from this Linux ONNX Runtime and the cached Windows ZIP")
    action.add_argument("--rules", help="Verify a launch and report availability to the local settings menu")
    parser.add_argument("--optional", action="store_true")
    parser.add_argument("--partner", action="store_true")
    parser.add_argument("--cached", action="store_true", help="Reuse unchanged files for --rules launch checks")
    args = parser.parse_args()
    if args.check_bosses_plus:
        if not boss_plus_ready(cached=args.cached):
            raise SystemExit("RL Bosses+ unavailable. Run make pro-ai-bosses-plus or use Setup.")
        return
    if args.add_bosses_plus is not None or args.download_bosses_plus:
        windows = sys.platform == "win32"
        base = LOCAL / "arena" / RELEASE if windows else CACHE
        try:
            if not boss_ready():
                raise ValueError("Install RL Bosses Core first.")
            install_bosses_plus(base, args.add_bosses_plus, windows=windows)
        except (OSError, ValueError) as exc:
            raise SystemExit(f"RL Bosses+ unavailable ({exc}).")
        print(f"RL Bosses+ ready. {len(BOSS_PLUS_MODELS)} additional policies.")
        return
    if args.check_bosses:
        if not boss_ready(cached=args.cached):
            raise SystemExit("RL Boss pack unavailable. Run make pro-ai-bosses or use Setup.")
        return
    if args.add_bosses is not None or args.download_bosses:
        windows = sys.platform == "win32"
        base = LOCAL / "arena" / RELEASE if windows else CACHE
        try:
            install_bosses(base, args.add_bosses, windows=windows)
        except (OSError, ValueError) as exc:
            raise SystemExit(f"RL Boss pack unavailable ({exc}).")
        print("RL Boss pack ready for supported Fox, Falco, Marth and Yoshi matchups.")
        return
    if args.rules:
        try:
            print(int(ready(args.rules, optional=args.optional, partner=args.partner, cached=args.cached)))
        except ValueError as error:
            raise SystemExit(str(error))
        return
    if args.add is not None or args.download_plus:
        windows = sys.platform=="win32"
        base = LOCAL / "arena" / RELEASE if windows else CACHE
        try:
            prepare_plus(base, args.add, windows=windows)
        except BaseUnavailable as exc:
            raise SystemExit(str(exc))
        except (ValueError, OSError) as exc:
            fix = ("Drop a folder with all three original model files onto Models.cmd or retry the download."
                   if windows else "Check all three model files and retry make pro-ai-plus.")
            raise SystemExit(f"Pro Plus unavailable ({exc}). {fix}")
        print("Pro+, Dynamic+ and Adaptive+ ready offline. Luigi, Sheik and Captain Falcon join the four base models.")
        return
    try:
        if args.runtime:
            prepare(CACHE, LOCAL / "arena/windows.zip", args.runtime)
        catalog = check(CACHE)
    except (OSError, ValueError, BadZipFile) as error:
        raise SystemExit(f"Pro AI unavailable ({error}). Run make pro-ai-setup ONNX=/path/to/libonnxruntime.so.1.32.0")
    print("Pro AI ready offline for Fox, Falco, Marth and Yoshi.")
    if PLUS.is_dir():
        try:
            check_policies(PLUS / "ProAI", BUNDLED+EXTRA)
        except (OSError,ValueError) as exc:
            raise SystemExit(f"Optional Plus pack unavailable ({exc}). Base models remain available.")
        print("Pro+, Dynamic+ and Adaptive+ ready offline for Luigi, Sheik and Captain Falcon.")
    for label, root, files in (("Core", BOSSES, BOSS_MODELS), ("Bosses+", BOSSES_PLUS, BOSS_PLUS_MODELS)):
        status = "not installed"
        if root.is_dir():
            try:
                check_policies(root / "ProAI", files)
            except (OSError, ValueError) as exc:
                raise SystemExit(f"Optional {label} pack unavailable ({exc}).")
            status = "verified"
        print(f"RL {label} ({status}) — {boss_summary(catalog, files)}")
    print("Combined catalog —", boss_summary(catalog, BOSS_MODELS + BOSS_PLUS_MODELS))


if __name__ == "__main__":
    main()

"""Prepare the host declarations from the pinned upstream symbol map, without translating a disc."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path("port/recomp").resolve()))
from recomp import SymbolMap, c_ident

out = Path("port/generated")
out.mkdir(exist_ok=True)


def emit(name, lines):
    path = out / name
    text = "\n".join(lines + ["}", ""])
    if not path.exists() or path.read_text() != text:
        path.write_text(text)


symbols = SymbolMap("port/recomp/GALE01_symbols.txt")
names = {line.partition("#")[0].strip() for line in Path("port/recomp/hle_list.txt").read_text().splitlines()}
decls = ["#pragma once", '#include "ppc.h"', "namespace hle {"]
for name in sorted(names & symbols.by_name.keys()):
    decls.append(f"void {name}(ppc::Context&, uint8_t*);")
emit("hle_decls.h", decls)

addresses = ["#pragma once", "#include <cstdint>", "namespace gs {"]
seen = set()
for addr, name in sorted(symbols.names.items()):
    key = c_ident(name)
    if key in seen:
        key += f"_{addr:08X}"
    seen.add(key)
    addresses.append(f"constexpr uint32_t {key} = {addr}u;")
emit("guest_symbols.h", addresses)


# Hook the same mixer in both pinned hosts, preserving their different
# line endings. Keep the original menu sound and output device paths.
for source in ("port/linux/full/audio_sdl.cpp", "port/runtime/host/audio.cpp"):
    path = Path(source)
    original = data = path.read_bytes()
    newline = b"\r\n" if b"\r\n" in data else b"\n"
    for anchor, addition in (
        (b'#include "audio.h"', b'#include "room_audio.hpp"'),
        (b'  if (const int kind = g_ui_sound_request.exchange(0)) {',
         b'  room_audio::mix(out, frames, volume, rate);'),
    ):
        if data.count(anchor) != 1:
            sys.exit(f"Unexpected audio host in {path}")
        if addition + newline + anchor not in data:
            data = data.replace(anchor, addition + newline + anchor)
    if original != data:
        path.write_bytes(data)

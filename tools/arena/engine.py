"""Build the optional Sanctuary libraries without altering the release."""
from pathlib import Path
import os
import sys
import shutil
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]
LOCAL = ROOT / ".local"
UP = LOCAL / "upstream"
PORT = UP / "sourceport"
BASE = PORT / "extern/melee"
OUT = LOCAL / "entities"
HERE = Path(__file__).resolve().parent
PIN = "039c4bf4ca33338c35d21901ad19b7ede19d19ad"


def run(*args, **kw):
    subprocess.run(args, check=True, **kw)


def sources():
    if not (BASE / ".git").exists():
        run("git", "-C", UP, "submodule", "update", "--init", "--depth=1", "sourceport/extern/melee")
    head = subprocess.check_output(["git", "-C", BASE, "rev-parse", "HEAD"], text=True).strip()
    if head != PIN:
        raise RuntimeError("Expected the pinned v1.0.70 game sources")
    console = OUT / "console"
    if not console.exists():
        with tempfile.TemporaryDirectory(dir=OUT) as tmp:
            with tempfile.TemporaryFile() as archive:
                run("git", "-C", BASE, "archive", PIN, stdout=archive)
                archive.seek(0)
                run("tar", "-xf", "-", cwd=tmp, stdin=archive)
            for name in ("melee-native", "meleevs-native", "movement-assists-native",
                         "squad-falcon-20xx-native", "squad-random-stage-switches"):
                data = (PORT / "patches" / (name+".patch")).read_bytes()
                if name == "meleevs-native":
                    # An earlier upstream patch added the replay-tag test on this context line.
                    original = b"         || mu_code_tag(*slot) == 1"
                    fixed = next(line for line in (Path(tmp)/"src/melee/if/ifnametag.c").read_bytes().splitlines()
                                 if line.startswith(original))
                    data = data.replace(original+b"\n", fixed+b"\n")
                run("git", "apply", "--ignore-space-change", "--whitespace=nowarn", "-", input=data,
                    cwd=tmp, env=dict(os.environ, GIT_CEILING_DIRECTORIES=str(OUT)))
            Path(tmp).rename(console)
    stage = console / "src/melee/gr/grheal.c"
    code = stage.read_text()
    if '#include "room_objects.inc"' not in code:
        for anchor, insertion in (
            ("void stageGObj0_OnInit(Ground_GObj* gobj)", '#include "room_objects.inc"\n\n'),
            ("    for (i = 0; i < grHeal_804D6AF0[0]->x0;", "    if (rest_start(gobj)) return;\n"),
            ("        if (gm_80473A18._94[0] %", """        if (rest_hooks.scene && rest_hooks.scene(&rest_scene)) {
            rest_trophies(gobj);
            mpJointSetCb1(0, gp, onJointCollision);
            gp->u.flatzone2.xC4 = 0;
            return;
        }
""")):
            if code.count(anchor) != 1:
                raise RuntimeError(f"Unexpected Rest stage near {anchor}")
            code = code.replace(anchor, insertion+anchor)
        stage.write_text(code)
    frame = console / "src/melee/gm/gmscene.c"
    code = frame.read_text()
    anchor = "        HSD_GObj_80390FC0();"
    if "last_heart_frame();" not in code:
        if code.count(anchor) != 1:
            raise RuntimeError("Unexpected game render loop")
        frame.write_text(code.replace(anchor, anchor+"\n        { extern void last_heart_frame(void); last_heart_frame(); }"))
    # Sample actual hit capsules at the same point as each replay post-frame.
    # Lighting is presentation only. Leave the underlying stage color intact.
    for path, anchor, replacement in (
        ("melee/mn/mncharsel.c", "#include <mu_friends4_css.inc>", """#include <mu_friends4_css.inc>

// A finished battle restores the local pick. Use the roster's own door
// update to return the coin without generating a Back button press.
void last_heart_clear_pick(void)
{
    if (!mu_lobby_css() || !mnCharSel_804D6CB0 || !mnCharSel_804A0BD0[0] ||
        mnCharSel_804A0BD0[0]->x5 != 0) return;
    MuLobbySeat seat = {0};
    seat.kind = MU_LOBBY_KIND_HUMAN;
    seat.hover_ch = MU_LOBBY_NONE;
    mu_f4_draw(mnCharSel_804D6CB0, 0, &seat);
}"""),
        ("melee/mn/mncharsel.c", "        animateJoint(mnCharSel_804D6CC0, joint, ALL_TYPE_MASK, anim_frame);",
         """        animateJoint(mnCharSel_804D6CC0, joint, ALL_TYPE_MASK, anim_frame);
        if (arg0 == 0 && mu_lobby_css()) {
            extern int last_heart_individual(void);
            HSD_JObj* indicator;
            lb_80011E24(mnCharSel_804D6CC0, &indicator, joint, -1);
            if (last_heart_individual()) HSD_JObjSetFlags(indicator, JOBJ_HIDDEN);
            else HSD_JObjClearFlags(indicator, JOBJ_HIDDEN);
        }"""),
        # Hovering off the grid sends no packet. Read the current CSS state
        # locally instead of keeping the last network hover on screen.
        ("melee/mn/mncharsel.c", "#include <mu_vs_cpu_picker.inc>", """#include <mu_vs_cpu_picker.inc>

int last_heart_hover(int seat)
{
    if (!mu_f4.view_ok || !mu_lobby_css()) return 0;
    /* The held coin uses a placeholder icon in the random corners.
     * Follow the native portrait's visibility, not that placeholder. */
    const CSSDoor* door = &mnCharSel_803F0DFC.doors[seat];
    const unsigned icon = door->sel_icon_prev;
    if (door->p_kind != Gm_PKind_Human || icon >= CSS_NONE) return 0;
    const unsigned fighter = icons[icon].char_kind;
    return fighter < 26 ? fighter + 1 : 0;
}"""),
        # The room uses an internal scene change to settle a split vote.
        # Keep the native event and animation, but hide combat banners there.
        ("melee/if/if_2F6E.c",
         "static void mu_rui_banner_render(HSD_GObj* gobj, intptr_t pass)\n{",
         """static void mu_rui_banner_render(HSD_GObj* gobj, intptr_t pass)
{
    extern int last_heart_room_tags(void);
    if (last_heart_room_tags()) return;"""),
        ("melee/if/ifnametag.c",
         "static void NameTag_RenderCallback(HSD_GObj* gobj, intptr_t pass)\n{",
         """static void NameTag_RenderCallback(HSD_GObj* gobj, intptr_t pass)
{
    extern int last_heart_room_tags(void);
    if (last_heart_room_tags() && *(u8*) HSD_GObjGetUserData(gobj) < 2) return;"""),
        ("melee/ft/fighter.c", "    mu_replay_post_frame(fp);",
         "    { extern void last_heart_attack(Fighter*); last_heart_attack(fp); }\n    mu_replay_post_frame(fp);"),
        ("sysdolphin/baselib/lobj.c", "        HSD_LObjSetup(lobj, lobj->color, lobj->shininess);",
         "        extern GXColor last_heart_light(GXColor);\n        HSD_LObjSetup(lobj, last_heart_light(lobj->color), lobj->shininess);")
    ):
        unit = console / "src" / path
        code = unit.read_text()
        if replacement not in code:
            if code.count(anchor) != 1:
                raise RuntimeError("Unexpected private game source " + path)
            unit.write_text(code.replace(anchor, replacement))
    # Only the rebuilt private game has the Solo outfit hook. The headless
    # seat copies this shim too, so both consoles record the same costume.
    unit = PORT / "game/shim/mu_online.c"
    code = unit.read_text()
    anchor = "    mu_online.start_data = data;"
    if "last_heart_outfit(" not in code:
        if code.count(anchor) != 1:
            raise RuntimeError("Unexpected online match setup")
        unit.write_text(code.replace(anchor, """#if __has_include(<melee/gr/room_objects.hpp>)
    if (data->rules.is_teams) {
        extern int last_heart_outfit(int fighter, int team_color);
        data->players[0].color = last_heart_outfit(data->players[0].ckind, data->players[0].color);
    }
#endif
""" + anchor))
    from glyphs import atlas
    font = stage.parent / "campaign_font.inc"
    data = atlas()
    if not font.exists() or font.read_text() != data:
        font.write_text(data)
    for name in ("room_objects.inc", "room_objects.hpp", "campaign_ui.inc"):
        src, dst = HERE / name, stage.parent / name
        if not dst.exists() or dst.read_bytes() != src.read_bytes():
            shutil.copyfile(src, dst)
    return console


if __name__ == "__main__":
    OUT.mkdir(exist_ok=True)
    os.environ["PATH"] = str(LOCAL / "env/bin")+":"+os.environ["PATH"]
    windows = sys.argv[1:] == ["--windows"]
    build = OUT / ("windows" if windows else "game")
    toolchain = []
    if windows:
        os.environ["PATH"] = str(OUT / "mingw/usr/bin")+":"+os.environ["PATH"]
        toolchain = ["-DCMAKE_SYSTEM_NAME=Windows", "-DCMAKE_SYSTEM_PROCESSOR=x86_64",
                     "-DCMAKE_C_COMPILER=x86_64-w64-mingw32-gcc",
                     "-DCMAKE_CXX_COMPILER=x86_64-w64-mingw32-g++"]
    run("cmake", "-S", PORT/"game", "-B", build, "-G", "Ninja", "-DMELEE_DECOMP_DIR="+str(sources()), *toolchain,
        "-DCMAKE_BUILD_TYPE=Release", "-DMELEE_CPU_BASELINE=AVX2", "-DYOUGAME_AGENT_TEST_HOOK=OFF",
        "-DYOUGAME_RANKED_BRANCH=ON", "-DMELEE_DOUBLES=ON", "-DMELEE_SQUAD_STRIKE=ON")
    run("cmake", "--build", build, "--target", "melee_game", "-j", os.environ.get("JOBS","6"))

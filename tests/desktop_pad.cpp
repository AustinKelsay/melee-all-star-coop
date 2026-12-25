// Stand in for the USB adapter inside a private display with no input devices.
#include "gc_adapter.h"
#include <SDL.h>
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace linux_gc {
static SDL_Joystick* pad;
static int visits;

void initialize() {
    if (SDL_GetHintBoolean(SDL_HINT_JOYSTICK_HIDAPI_GAMECUBE,SDL_TRUE)) {
        std::fputs("SDL GameCube driver still enabled alongside the USB reader\n",stderr);
        std::exit(1);
    }
    assert(SDL_NumJoysticks()==0);
    assert(SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER,
            SDL_CONTROLLER_AXIS_MAX, SDL_CONTROLLER_BUTTON_MAX, 0)==0);
    ++visits;
    pad=SDL_JoystickOpen(0);
    assert(pad);
}

unsigned poll(MuPadStatus out[4]) {
    // Carry A in from the desktop, release it, use port 4 to select couch
    // and First run, then change the roster and launch with an SDL pad.
    static int ticks;
    assert(++ticks<300);
    if (std::getenv("TEST_HOME_INPUT")) {
        if (visits==1) {
            // Carry A through startup, choose Couch on port 4, then
            // disconnect and use the SDL controller to start the Run.
            if (ticks<12) out[3].button=0x100;
            if (ticks>=20 && ticks<26) out[3].stick_y=-80;
            assert(SDL_JoystickSetVirtualButton(pad,SDL_CONTROLLER_BUTTON_START,ticks>=40)==0);
            return ticks<30?8:0;
        }
        // Hold Start across the transition. Re-arm, back out, then quit.
        assert(visits==2);
        if (ticks<57) out[3].button=0x1000;
        if ((ticks>=65 && ticks<72) || ticks>=82) out[3].button=0x200;
        return 8;
    }
    // Repeat the one-page guide from a fresh launch on virtual GC port 1.
    // Hold each input for several polls to catch accidental double-steps.
    if (const auto* mode=std::getenv("TEST_BOSS_CAMPAIGN")) {
        const bool rogue=std::strcmp(mode,"roguelike")==0;
        assert(rogue || std::strcmp(mode,"adventure")==0);
        if ((ticks>=15 && ticks<20) || (rogue && ticks>=25 && ticks<30)) out[0].button=0x10;
        if ((ticks>=35 && ticks<40) || (ticks>=45 && ticks<50)) out[0].stick_x=85;
        if (ticks>=55) out[0].button=0x100;
        return 1;
    }
    if (std::getenv("COOP_MENU_LAST")) {
        // The adapter may complete its first poll after the window gets focus.
        if (ticks<12) return 0;
        if (ticks<26) out[3].button=0x200;
        if (ticks==28) {
            // Recreating the SDL surface during startup can replay a held
            // keyboard key on focus gain, with repeat set to zero.
            SDL_Event focus{},key{};
            focus.type=SDL_WINDOWEVENT;
            focus.window.event=SDL_WINDOWEVENT_FOCUS_GAINED;
            key.type=SDL_KEYDOWN;
            key.key.keysym.sym=SDLK_g;
            assert(SDL_PushEvent(&focus)==1 && SDL_PushEvent(&key)==1);
        }
        if (ticks>=33 && ticks<39) out[3].button=0x10;
        assert(SDL_JoystickSetVirtualButton(pad,SDL_CONTROLLER_BUTTON_A,ticks>=44)==0);
        return 8;
    }
    if (ticks<15) out[3].button=0x100;
    if (ticks>=18 && ticks<22) out[3].button=0x400; // hold X for fullscreen
    if (ticks>=25 && ticks<30) out[3].stick_y=-85;
    if (ticks>=35 && ticks<40) out[3].button=0x2;
    const bool test_campaign=std::getenv("TEST_CAMPAIGN_INPUT");
    if (test_campaign && ticks>=31 && ticks<34) out[3].button=0x10; // GameCube Z
    assert(SDL_JoystickSetVirtualButton(pad,SDL_CONTROLLER_BUTTON_RIGHTSHOULDER,
                                        test_campaign && ticks>=53 && ticks<58)==0);
    assert(SDL_JoystickSetVirtualButton(pad,SDL_CONTROLLER_BUTTON_Y,ticks>=45 && ticks<50)==0);
    assert(SDL_JoystickSetVirtualButton(pad,SDL_CONTROLLER_BUTTON_START,ticks>=63)==0);
    // Unplug the adapter before the SDL pad takes over.
    return ticks>=42?0:8;
}

void shutdown() {
    assert(!SDL_GameControllerFromInstanceID(SDL_JoystickInstanceID(pad)));
    SDL_JoystickClose(pad);
    assert(SDL_JoystickDetachVirtual(0)==0);
    std::puts("released");
}
}

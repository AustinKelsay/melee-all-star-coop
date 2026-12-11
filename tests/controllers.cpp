// Integration check for the two local input streams, with no physical devices.
#include "play.hpp"
#include "host.h"
#include <SDL.h>
#include <cassert>
#include <cstdlib>
#include <cstdio>

namespace host {
uint32_t gcadapter_poll(PadState*) { return 0; }
}

int main() {
    assert(SDL_Init(SDL_INIT_GAMECONTROLLER) == 0);
    SDL_Joystick* pads[2];
    for (int i = 0; i < 2; ++i) {
        const auto id = SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER,
            SDL_CONTROLLER_AXIS_MAX, SDL_CONTROLLER_BUTTON_MAX, 0);
        assert(id == i && SDL_IsGameController(i));
        pads[i] = SDL_JoystickOpen(id);
        assert(pads[i]);
    }
    bool keys[256]{};
    host::PadState out{};
    auto read = [&](bool guest) {
        if (guest) setenv("COOP_GUEST", "1", 1);
        else unsetenv("COOP_GUEST");
        local_play::poll(keys, out, true, true);
    };
    read(false);
    for (int i = 0; i < 2; ++i) {
        assert(SDL_JoystickSetVirtualAxis(pads[i], SDL_CONTROLLER_AXIS_LEFTX, i ? 32767 : -32767) == 0);
        const auto button = i ? SDL_CONTROLLER_BUTTON_B : SDL_CONTROLLER_BUTTON_A;
        assert(SDL_JoystickSetVirtualButton(pads[i], button, 1) == 0);
    }
    SDL_GameControllerUpdate();
    read(false);
    assert(out.stick_x < -45 && out.button == 256);
    read(true);
    assert(out.stick_x > 45 && out.button == 512);

    // SDL renumbers the remaining device. It must still drive only P2.
    assert(SDL_JoystickDetachVirtual(0) == 0);
    SDL_GameControllerUpdate();
    read(false);
    assert(out.button == 0 && out.stick_x == 0);
    read(true);
    assert(out.stick_x > 45 && out.button == 512);
    std::puts("PASS independent virtual pads and P1 disconnect");
}

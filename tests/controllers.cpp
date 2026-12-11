// Integration check for the two local input streams, with no physical devices.
#include "play.hpp"
#include "view.hpp"
#include "stream.hpp"
#include "host.h"
#include <SDL.h>
#include <cassert>
#include <cstdlib>
#include <cstdio>

namespace host {
uint32_t gcadapter_poll(PadState* pad) {
    if (!std::getenv("COOP_NATIVE")) return 0;
    pad[3].stick_y = -73;
    pad[3].button = 512;
    return 8;
}
}

int main() {
    if (std::getenv("COOP_NATIVE")) {
        host::PadState out{};
        bool keys[256]{};
        local_play::poll(keys, out, true, true);
        assert(out.stick_y == -73 && out.button == 512);
        campaign::Run run;
        uint8_t fighter = 0;
        local_play::tick(1, 0, fighter, run, {}, [](const auto&){return true;});
        const auto v = local_play::snapshot();
        assert(v.inputs[1].port == 4 && !v.inputs[0].pad);
        local_play::network(81, 12, 6, 7, 0, false);
        auto net = local_play::snapshot().link;
        assert(net.ping == 81 && net.rollbacks == 12 && net.depth == 6 && net.stalls == 7);
        assert(net.status() == std::string("LIVE"));
        local_play::network(81, 12, 6, 18, 11, false);
        assert(local_play::snapshot().link.status() == std::string("WAITING"));
        local_play::network(82, 12, 6, 18, 0, true);
        assert(local_play::snapshot().link.status() == std::string("DESYNC"));
        local_play::network(0, 0, 0, 0, 0, false);
        net = local_play::snapshot().link;
        assert(net.status() == std::string("SYNCING") && net.depth == 0 && net.stalls == 0);
        std::puts("PASS live connection sample and next fight reset");
        std::puts("PASS native guest controls P2 with local adapter port 4");
        return 0;
    }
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
    campaign::Run run;
    uint8_t fighter = 0;
    auto menu = [&] {
        read(false);
        local_play::tick(0, 0, fighter, run, {});
        return local_play::snapshot();
    };
    auto v = menu();
    assert(v.inputs[0].pad && v.inputs[1].pad && !v.inputs[0].active);
    for (int i = 0; i < 2; ++i) {
        assert(SDL_JoystickSetVirtualAxis(pads[i], SDL_CONTROLLER_AXIS_LEFTX, i ? 32767 : -32767) == 0);
        const auto button = i ? SDL_CONTROLLER_BUTTON_B : SDL_CONTROLLER_BUTTON_A;
        assert(SDL_JoystickSetVirtualButton(pads[i], button, 1) == 0);
    }
    SDL_GameControllerUpdate();
    v = menu();
    assert(v.inputs[0].active && v.panel.locked[0] && !v.panel.locked[1]);
    assert(out.stick_x < -45 && out.button == 256);
    read(true);
    assert(out.stick_x > 45 && out.button == 512);

    // SDL renumbers the remaining device. It must still drive only P2.
    assert(SDL_JoystickDetachVirtual(0) == 0);
    SDL_GameControllerUpdate();
    v = menu();
    assert(!v.inputs[0].pad && !v.panel.locked[0] && v.inputs[1].pad);
    assert(out.button == 0 && out.stick_x == 0);
    read(true);
    assert(out.stick_x > 45 && out.button == 512);
    std::puts("PASS independent virtual pads and P1 disconnect");

    // A stalled remote guest must not leave a direction or attack held.
    static coop_stream::Page page{};
    page.pad = 0x5a0100;
    page.heartbeat = coop_stream::now();
    out = {};
    assert(coop_stream::sample(page, &out) && out.stick_x == 90 && out.button == 256);
    page.heartbeat -= 251000000;
    out = {};
    assert(!coop_stream::sample(page, &out) && !out.stick_x && !out.button);
    std::puts("PASS stale guest controls released");
}

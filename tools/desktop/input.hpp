#pragma once
#include "menu.hpp"
#include <SDL.h>

namespace launcher {
inline int stick(int x,int y) {
    return (x<-50?left:x>50?right:0) | (y<-50?down:y>50?up:0);
}
inline int buttons(SDL_GameController* pad) {
    auto button=[&](SDL_GameControllerButton b) { return SDL_GameControllerGetButton(pad,b); };
    return stick(SDL_GameControllerGetAxis(pad,SDL_CONTROLLER_AXIS_LEFTX)/320,
                -SDL_GameControllerGetAxis(pad,SDL_CONTROLLER_AXIS_LEFTY)/320) |
        (button(SDL_CONTROLLER_BUTTON_DPAD_UP)?up:0) | (button(SDL_CONTROLLER_BUTTON_DPAD_DOWN)?down:0) |
        (button(SDL_CONTROLLER_BUTTON_DPAD_LEFT)?left:0) | (button(SDL_CONTROLLER_BUTTON_DPAD_RIGHT)?right:0) |
        (button(SDL_CONTROLLER_BUTTON_A)?choose:0) | (button(SDL_CONTROLLER_BUTTON_B)?back:0) |
        (button(SDL_CONTROLLER_BUTTON_X)?display:0) |
        (button(SDL_CONTROLLER_BUTTON_RIGHTSHOULDER)?campaign:0) |
        (button(SDL_CONTROLLER_BUTTON_Y)?toggle:0) | (button(SDL_CONTROLLER_BUTTON_START)?start:0);
}
inline int keyboard(SDL_Keycode key) {
    switch (key) {
        case SDLK_UP: case SDLK_w: return up;
        case SDLK_DOWN: case SDLK_s: return down;
        case SDLK_LEFT: case SDLK_a: return left;
        case SDLK_RIGHT: case SDLK_d: return right;
        case SDLK_RETURN: case SDLK_f: case SDLK_p: return choose;
        case SDLK_ESCAPE: case SDLK_g: return back;
        case SDLK_F11: return display;
        case SDLK_z: return campaign;
        case SDLK_y: return toggle;
        default: return 0;
    }
}
}

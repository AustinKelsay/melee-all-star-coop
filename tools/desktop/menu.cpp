// Linux local launcher. Release every input device before the game opens.
#include "menu.hpp"
#include "gc_adapter.h"
#include <SDL.h>
#include <librsvg/rsvg.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>

namespace launcher {
constexpr unsigned white=0xfffaf1, gold=0xffd579, dim=0xc1c4df, ink=0x11132d;
constexpr int first=170, stride=78;

void draw(SDL_Window* window, RsvgHandle* icon, const Menu& m, bool pad, unsigned gc_mask) {
    auto target=SDL_GetWindowSurface(window);
    if (!target || target->w<=0 || target->h<=0) return;
    const Viewport view(target->w,target->h);
    auto surface=cairo_image_surface_create(CAIRO_FORMAT_RGB24,target->w,target->h);
    auto c=cairo_create(surface);
    auto color=[&](unsigned rgb,double alpha=1) {
        cairo_set_source_rgba(c,(rgb>>16)/255.,((rgb>>8)&255)/255.,(rgb&255)/255.,alpha);
    };
    auto box=[&](int x,int y,int w,int h,unsigned rgb) {
        color(rgb); cairo_rectangle(c,x,y,w,h); cairo_fill(c);
    };
    auto text=[&](int x,int y,int size,unsigned rgb,const char* s,bool bold=true,bool align_right=false) {
        cairo_select_font_face(c,"DejaVu Sans",CAIRO_FONT_SLANT_NORMAL,
                               bold?CAIRO_FONT_WEIGHT_BOLD:CAIRO_FONT_WEIGHT_NORMAL);
        cairo_set_font_size(c,size);
        cairo_text_extents_t ext;
        cairo_text_extents(c,s,&ext);
        color(rgb);
        cairo_move_to(c,x-(align_right?ext.x_advance:0),y);
        cairo_show_text(c,s);
    };
    auto sky=cairo_pattern_create_linear(0,0,target->w,target->h);
    cairo_pattern_add_color_stop_rgb(sky,0,.035,.045,.125);
    cairo_pattern_add_color_stop_rgb(sky,.65,.15,.12,.30);
    cairo_pattern_add_color_stop_rgb(sky,1,.34,.185,.405);
    cairo_set_source(c,sky);
    cairo_paint(c);
    cairo_pattern_destroy(sky);
    cairo_save(c);
    cairo_scale(c,double(target->w)/width,double(target->h)/height);
    for (int i=1;i<=225;++i) {
        auto x=(i*73+i*i*11)%width, y=(i*139+i*i*7)%height;
        color(white,.14+.1*(i%5));
        cairo_arc(c,x,y,i%17?.8:1.5,0,6.284);
        cairo_fill(c);
    }
    cairo_restore(c);
    cairo_translate(c,view.left,view.top);
    cairo_scale(c,view.scale,view.scale);
    if (icon) {
        RsvgRectangle bounds{58,42,96,96};
        rsvg_handle_render_document(icon,c,&bounds,nullptr);
    }
    text(178,78,16,gold,"LOCAL PLAY");
    text(175,122,42,white,"The Last Heart");
    text(899,105,16,dim,input_label(gc_mask,pad).c_str(),true,true);
    if (m.row!=2) {
        text(65,155,14,dim,"CAMPAIGN");
        text(185,155,20,gold,campaigns[m.mode].label);
        text(345,155,15,white,campaigns[m.mode].description,false);
        text(893,155,14,gold,gc_mask?"Z   Change":pad?"RB   Change":"Z   Change",true,true);
    }
    const char* titles[]={"Solo + CPU","Couch co-op","Rehearsal"};
    const char* details[]={"One player and a CPU teammate","Two players on this screen","Original two-fight co-op"};
    for (int i=0;i<3;++i) {
        const int y=first+i*stride;
        const bool active=m.row==i;
        const auto fg=active?ink:white;
        box(60,y,840,66,active?gold:ink);
        box(60,y,6,66,active?white:0x534a80);
        text(90,y+42,25,fg,titles[i]);
        text(377,y+41,19,active?ink:dim,details[i],false);
        if (active) text(869,y+42,27,ink,"›",true,true);
    }
    if (m.row==2) {
        text(65,456,19,dim,"Play both fights together and decide how to use one shared Heart.",false);
        text(65,486,14,dim,"2 fights  ·  Local co-op rehearsal  ·  No career credit",false);
    } else {
        text(65,432,13,dim,"ROUTE");
        text(65,462,21,white,("‹    "+std::string(routes[m.route].label)+"    ›").c_str());
        text(275,461,15,dim,routes[m.route].tagline,false);
        text(65,489,14,dim,routes[m.route].rules,false);
        text(515,432,13,dim,"CHARACTER SELECT");
        text(515,462,21,white,m.native?"Melee Doubles":"Fast Grid");
        text(893,462,16,gold,m.native?"Y   Fast Grid":"Y   Doubles",true,true);
        text(515,489,14,campaigns[m.mode].career?gold:dim,campaigns[m.mode].career_note,false);
    }
    box(60,505,840,1,0x62578d);
    text(65,548,17,white,pad?"↑ ↓   Players":"W S   Players");
    if (m.row!=2) text(216,548,17,white,pad?"← →   Route":"A D   Route");
    text(385,548,17,white,pad?(m.fullscreen?"X   Windowed":"X   Fullscreen")
                              :(m.fullscreen?"F11   Windowed":"F11   Fullscreen"));
    text(893,548,17,gold,pad?"B   Quit       A   Play":"Esc   Quit       Enter   Play",true,true);
    cairo_destroy(c);
    cairo_surface_flush(surface);
    auto pixels=SDL_CreateRGBSurfaceWithFormatFrom(cairo_image_surface_get_data(surface),target->w,target->h,
                   32,cairo_image_surface_get_stride(surface),SDL_PIXELFORMAT_RGB888);
    if (pixels) {
        SDL_BlitSurface(pixels,nullptr,target,nullptr);
        SDL_FreeSurface(pixels);
        SDL_UpdateWindowSurface(window);
    }
    cairo_surface_destroy(surface);
}

int stick(int x,int y) {
    return (x<-50?left:x>50?right:0) | (y<-50?down:y>50?up:0);
}
int buttons(SDL_GameController* pad) {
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
int keyboard(SDL_Keycode key) {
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
int click(Menu& m,int x,int y,bool pad) {
    if (x<60 || x>=900 || y>=height) return 0;
    if (m.row!=2 && y>=130 && y<166) return campaign;
    if (y>=first && y<first+3*stride && (y-first)%stride<66) {
        m.row=(y-first)/stride;
        return choose;
    }
    if (y>=416 && y<500) return x>=505?toggle:x<98?left:right;
    if (y>=513 && x>=375 && x<555) return display;
    if (y>=513 && x>=(pad?700:640)) return x<(pad?800:755)?back:choose;
    return 0;
}

int run() {
    const bool hardware=!std::getenv("COOP_VIRTUAL");
    // Match the game's input setup. Only linux_gc should claim the adapter.
    SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI_GAMECUBE,"0");
    if (SDL_Init(SDL_INIT_VIDEO | (hardware?SDL_INIT_GAMECONTROLLER:0))) return 1;
    auto window=SDL_CreateWindow("The Last Heart",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,
                                 width,height,SDL_WINDOW_SHOWN);
    if (!window) return 1;
    auto icon=rsvg_handle_new_from_file("tools/desktop/heart.svg",nullptr);
    if (hardware) linux_gc::initialize();
    std::vector<SDL_GameController*> pads;
    const auto* last=std::getenv("COOP_MENU_LAST");
    Menu menu=Menu::returning(last?last:"");
    if (menu.fullscreen && SDL_SetWindowFullscreen(window,SDL_WINDOW_FULLSCREEN_DESKTOP)!=0) {
        std::fprintf(stderr,"Could not restore fullscreen: %s\n",SDL_GetError());
        menu.fullscreen=false;
    }
    unsigned gc_mask=0;
    bool dirty=true, pad_hint=false, done=false;
    while (!done) {
        SDL_Event event;
        int keys=0;
        while (SDL_PollEvent(&event)) {
            if (event.type==SDL_QUIT) { done=true; menu.cancelled=true; break; }
            if (event.type==SDL_WINDOWEVENT) {
                dirty=true;
                // X11 may deliver focus loss, focus gain and a fresh-looking
                // G keydown together when SDL recreates the surface.
                if (event.window.event==SDL_WINDOWEVENT_FOCUS_GAINED ||
                    event.window.event==SDL_WINDOWEVENT_FOCUS_LOST) menu.armed=false;
            }
            if (event.type==SDL_CONTROLLERDEVICEADDED) {
                if (auto p=SDL_GameControllerOpen(event.cdevice.which)) {
                    pads.push_back(p);
                    menu.armed=false;
                }
            }
            if (event.type==SDL_KEYDOWN && !event.key.repeat) keys|=keyboard(event.key.keysym.sym);
            if (event.type==SDL_MOUSEBUTTONDOWN && event.button.button==SDL_BUTTON_LEFT) {
                int w,h;
                SDL_GetWindowSize(window,&w,&h);
                if (w<=0 || h<=0) continue;
                const Viewport view(w,h);
                keys|=click(menu,view.menu_x(event.button.x),view.menu_y(event.button.y),pad_hint);
            }
        }
        if (done) break;
        int input=0;
        if (hardware) {
            MuPadStatus ports[4]{};
            auto mask=linux_gc::poll(ports);
            // A returning pad can reconnect with Back still down.
            if (mask&~gc_mask) menu.armed=false;
            for (int i=0;i<4;++i) if (mask&(1<<i))
                input|=(ports[i].button&(choose|back|start|display|toggle|campaign|15)) | stick(ports[i].stick_x,ports[i].stick_y);
            pads.erase(std::remove_if(pads.begin(),pads.end(),[](auto p) {
                if (SDL_GameControllerGetAttached(p)) return false;
                SDL_GameControllerClose(p);
                return true;
            }),pads.end());
            for (auto p:pads) input|=buttons(p);
            const bool connected=mask || !pads.empty();
            if (connected!=pad_hint || mask!=gc_mask) {
                pad_hint=connected;
                gc_mask=mask;
                dirty=true;
            }
        }
        if (!(SDL_GetWindowFlags(window)&SDL_WINDOW_INPUT_FOCUS) ||
            (!menu.armed && SDL_GetKeyboardState(nullptr)[SDL_GetScancodeFromKey(SDLK_g)]))
            menu.armed=false;
        else {
            dirty|=menu.armed && (keys||input);
            const bool before=menu.fullscreen;
            done=menu.step(input|keys);
            if (before!=menu.fullscreen) {
                if (SDL_SetWindowFullscreen(window,menu.fullscreen?SDL_WINDOW_FULLSCREEN_DESKTOP:0)!=0) {
                    std::fprintf(stderr,"Could not switch display mode: %s\n",SDL_GetError());
                    menu.fullscreen=before;
                }
            }
        }
        if (dirty) { draw(window,icon,menu,pad_hint,gc_mask); dirty=false; }
        SDL_Delay(12);
    }
    for (auto p:pads) SDL_GameControllerClose(p);
    if (hardware) linux_gc::shutdown();
    if (icon) g_object_unref(icon);
    // The compositor can also fullscreen the launcher without SDL's shortcut.
    int w,h;
    SDL_GetWindowSize(window,&w,&h);
    SDL_Rect bounds;
    if (SDL_GetDisplayBounds(SDL_GetWindowDisplayIndex(window),&bounds)==0 &&
        w==bounds.w && h==bounds.h && (w!=width || h!=height))
        menu.fullscreen=true;
    SDL_DestroyWindow(window);
    std::puts(menu.command().c_str());
    return 0;
}
}
int main() {
    const int status=launcher::run();
    if (status) std::fprintf(stderr,"Local menu failed: %s\n",SDL_GetError());
    SDL_Quit();
    return status;
}

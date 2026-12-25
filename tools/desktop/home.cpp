// The local campaign owns one X11 window, including every roster re-entry.
#include "home.hpp"
#include "input.hpp"
#include "gc_adapter.h"
#include "../arena/room_audio.hpp"
#include <cairo.h>
#include <SDL_syswm.h>
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>
#include <sstream>
#include <vector>
#include <cerrno>

namespace launcher {
constexpr unsigned white=0xfafcff, gold=0xffdc57, aqua=0x75f4f6, dim=0xb1cbe6, ink=0x06112b;
constexpr double pi=3.14159265359;
struct Paint {
    cairo_t* c;
    void color(unsigned rgb,double a=1) {
        cairo_set_source_rgba(c,(rgb>>16)/255.,((rgb>>8)&255)/255.,(rgb&255)/255.,a);
    }
    void label(double x,double y,int size,unsigned rgb,const std::string& s,int limit,
               bool italic=false,bool center=false) {
        cairo_save(c);
        cairo_select_font_face(c,"DejaVu Sans",italic?CAIRO_FONT_SLANT_OBLIQUE:CAIRO_FONT_SLANT_NORMAL,CAIRO_FONT_WEIGHT_BOLD);
        cairo_set_font_size(c,size);
        cairo_text_extents_t e;
        cairo_text_extents(c,s.c_str(),&e);
        cairo_translate(c,x,y);
        if (e.x_advance>limit) cairo_scale(c,limit/e.x_advance,1);
        color(rgb);
        cairo_move_to(c,center?-e.x_advance/2:0,0);
        cairo_show_text(c,s.c_str()); cairo_new_path(c);
        cairo_restore(c);
    }
    void panel(double x,double y,double w,double h,bool hot) {
        cairo_move_to(c,x+16,y); cairo_line_to(c,x+w,y);
        cairo_line_to(c,x+w-16,y+h); cairo_line_to(c,x,y+h); cairo_close_path(c);
        auto g=cairo_pattern_create_linear(0,y,0,y+h);
        cairo_pattern_add_color_stop_rgb(g,0,hot?1:.18,hot?.99:.36,hot?.72:.62);
        cairo_pattern_add_color_stop_rgb(g,.17,hot?1:.08,hot?.85:.21,hot?.29:.43);
        cairo_pattern_add_color_stop_rgb(g,1,hot?.97:.02,hot?.54:.06,hot?.05:.18);
        cairo_set_source(c,g); cairo_fill_preserve(c); cairo_pattern_destroy(g);
        color(hot?white:0x7bace7); cairo_set_line_width(c,hot?2:1); cairo_stroke(c);
        if (hot) {
            color(gold); cairo_move_to(c,x-22,y+13); cairo_line_to(c,x-4,y+h/2);
            cairo_line_to(c,x-22,y+h-13); cairo_fill(c);
        }
    }
    void jewel(double x,double y,double t) {
        cairo_save(c); cairo_translate(c,x,y+5*sin(t*2));
        auto glow=cairo_pattern_create_radial(0,0,0,0,0,160);
        cairo_pattern_add_color_stop_rgba(glow,0,.67,.23,.65,.65);
        cairo_pattern_add_color_stop_rgba(glow,1,.05,.55,.95,0);
        cairo_set_source(c,glow); cairo_paint(c); cairo_pattern_destroy(glow);
        for (int i=0;i<3;++i) {
            cairo_save(c); cairo_rotate(c,-.38+i*.12); cairo_scale(c,1,.35+.10*i);
            color(i==1?gold:aqua,i==1?.88:.4);
            cairo_set_line_width(c,i==1?4:1.4);
            cairo_arc(c,0,0,132+i*8,t*.5+i,t*.5+i+5.6); cairo_stroke(c);
            cairo_arc(c,140*cos(t+i),140*sin(t+i),5,0,2*pi); cairo_fill(c);
            cairo_restore(c);
        }
        cairo_scale(c,1.8+.06*sin(t*2),1.8);
        auto face=[&](unsigned rgb,std::initializer_list<std::pair<int,int>> pts) {
            for (auto [a,b]:pts) cairo_line_to(c,a,b);
            cairo_close_path(c); color(rgb); cairo_fill_preserve(c);
            cairo_set_line_width(c,.6); cairo_stroke(c);
        };
        face(0xe32053,{{-47,-14},{-24,-35},{0,-20},{24,-35},{47,-14},{47,5},{0,43},{-47,5}});
        face(0xff9cab,{{-47,-14},{-24,-35},{0,-20},{-22,-4}});
        face(0xff718a,{{0,-20},{24,-35},{47,-14},{22,-4}});
        face(0xff476b,{{-22,-4},{0,-20},{22,-4},{0,43}});
        face(0x991a44,{{-47,5},{-22,-4},{0,43}});
        face(0xb51847,{{47,5},{22,-4},{0,43}});
        face(0xfff6d1,{{-33,-31},{-31,-19},{-22,-17},{-31,-15},{-33,-4},{-35,-15},{-44,-17},{-35,-19}});
        cairo_restore(c);
    }
};

char** summary=nullptr; // Preset summaries supplied by launcher.home
constexpr int first=140, stride=66;
void draw(SDL_Window* window,const Home& h,bool pad,unsigned mask,bool busy,const std::string& error) {
    auto dst=SDL_GetWindowSurface(window);
    if (!dst || dst->w<=0 || dst->h<=0) return;
    const Viewport v(dst->w,dst->h);
    auto surface=cairo_image_surface_create(CAIRO_FORMAT_RGB24,dst->w,dst->h);
    auto c=cairo_create(surface);
    Paint p{c};
    double t=SDL_GetTicks64()*.001;
    auto bg=cairo_pattern_create_linear(0,0,dst->w*.15,dst->h);
    cairo_pattern_add_color_stop_rgb(bg,0,.01,.025,.09);
    cairo_pattern_add_color_stop_rgb(bg,.58,.035,.15,.35);
    cairo_pattern_add_color_stop_rgb(bg,1,.012,.035,.12);
    cairo_set_source(c,bg); cairo_paint(c); cairo_pattern_destroy(bg);
    cairo_translate(c,v.left,v.top); cairo_scale(c,v.scale,v.scale);
    for (int i=1;i<220;++i) {
        p.color(white,.38+.28*sin(t+i)); cairo_arc(c,(i*47+i*i*29)%1259-150,(i*131)%619-15,i%15?.8:1.9,0,2*pi); cairo_fill(c);
    }
    p.color(0x427dc1,.38); cairo_set_line_width(c,.9);
    for(int i=-19;i<20;++i) { cairo_move_to(c,703+24*i,369); cairo_line_to(c,703+115*i,630); }
    for(int i=0;i<11;++i) { cairo_move_to(c,-300,369+i*i*2.8); cairo_rel_line_to(c,1600,0); }
    cairo_stroke(c);
    const bool home=h.page==Page::home;
    p.label(65,49,15,aqua,"THE LAST HEART",260,true);
    p.label(60,104,48,ink,home?"PLAY":h.party?"COUCH CO-OP":"SOLO RUN",550,true);
    p.label(60,99,48,white,home?"PLAY":h.party?"COUCH CO-OP":"SOLO RUN",550,true);
    p.label(800,51,15,dim,input_label(mask,pad),227,false,true);
    p.jewel(718,239,t);
    const char* entries[]={"Solo Run","Couch Co-op","More Options"};
    const char* rows[]={"Select Fighter","Mode","Length","Difficulty","Format"};
    const char* names[]={"All-Star","Adventure","Roguelike","Boss Rush"};
    const char* modes[]={"Fight through the roster.","Pick a safe or risky path.","Collect upgrades as you go.","Face elite rivals from the start."};
    const char* difficulty[]={"Easy","Normal","Hard","Very Hard"};
    const char* formats[]={"1 vs 1","Outnumbered","CPU Partner"};
    const char* hints[]={"One rival at a time.","Build up to 1 vs 3.","Team up for 2 vs 2."};

    const std::string values[]={"",names[h.mode],std::to_string(Home::lengths[h.length])+" fights",difficulty[h.difficulty],formats[h.format]};
    for(int i=0;i<h.count();++i) {
        const bool hot=h.row==i;
        const int x=60+(hot?17:0), y=first+stride*i+(home?40:0);
        p.panel(x,y,430,54,hot);
        p.label(x+28,y+36,home||!i?25:19,hot?ink:white,home?entries[i]:i==0 && h.party?"Select Fighters":rows[i],i&&!home?148:360,true);
        if (!home && i) p.label(x+292,y+35,20,hot?ink:white,"‹  "+values[i]+"  ›",219,false,true);
    }
    if (!error.empty()) p.label(480,496,17,gold,error,862,false,true);
    if(busy) {
        p.label(718,403,28,gold,"GET READY",345,true,true);
        p.label(718,440,18,white,"Opening fighter select…",340,false,true);
    } else if(home) {
        const char* sub[]={"One player","Two players","Full launcher"};
        const char* tip[]={"Play alone or with a CPU.","Share a screen and your Hearts.","Online, Career, rules and setup."};
        p.label(718,403,28,gold,sub[h.row],342,true,true);
        p.label(718,440,17,white,tip[h.row],349,false,true);
    } else {

        p.label(718,385,26,gold,names[h.mode],342,true,true);
        p.label(718,414,17,white,h.row==4?hints[h.format]:modes[h.mode],360,false,true);
        p.label(718,448,16,aqua,std::string(summary[h.length])+"   /   "+summary[3+h.difficulty],356,false,true);
    }
    p.color(ink,.92); cairo_rectangle(c,-300,513,1600,148); cairo_fill(c);
    p.color(0x6093cb); cairo_rectangle(c,-300,513,1600,2); cairo_fill(c);
    p.label(62,553,16,white,pad?"X   Fullscreen":"F11   Fullscreen",176);
    p.label(330,553,16,dim,home?(pad?"B   Quit":"Esc   Quit"):(pad?"B   Back":"Esc   Back"),145);
    p.label(607,553,16,gold,home?(pad?"A   Select":"Enter   Select"):(pad?"← →   Change      Start   Play":"← →   Change      P   Play"),300);
    cairo_destroy(c); cairo_surface_flush(surface);
    auto pixels=SDL_CreateRGBSurfaceWithFormatFrom(cairo_image_surface_get_data(surface),dst->w,dst->h,
                32,cairo_image_surface_get_stride(surface),SDL_PIXELFORMAT_RGB888);
    if (pixels) {
        SDL_BlitSurface(pixels,nullptr,dst,nullptr); SDL_FreeSurface(pixels); SDL_UpdateWindowSurface(window);
    }
    cairo_surface_destroy(surface);
}

struct Devices {
    bool hardware=!std::getenv("COOP_VIRTUAL");
    std::vector<SDL_GameController*> pads;
    unsigned mask=0;
    bool pad() const { return mask || !pads.empty(); }
    void open() {
        if (!hardware) return;
        SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER);
        linux_gc::initialize();
    }
    void close() {
        if (!hardware) return;
        for (auto p:pads) SDL_GameControllerClose(p);
        pads.clear(); mask=0;
        linux_gc::shutdown();
        SDL_QuitSubSystem(SDL_INIT_GAMECONTROLLER);
        SDL_FlushEvent(SDL_CONTROLLERDEVICEADDED);
    }
    int poll(Home& h) {
        if (!hardware) return 0;
        MuPadStatus ports[4]{};
        auto connected=linux_gc::poll(ports);
        if (connected!=mask) h.armed=false;
        mask=connected;
        int keys=0;
        for(int i=0;i<4;++i) if(mask&(1<<i))
            keys|=(ports[i].button&(choose|back|start|display|15)) | stick(ports[i].stick_x,ports[i].stick_y);
        pads.erase(std::remove_if(pads.begin(),pads.end(),[](auto p) {
            if (SDL_GameControllerGetAttached(p)) return false;
            SDL_GameControllerClose(p); return true;
        }),pads.end());
        for(auto p:pads) keys|=buttons(p);
        return keys;
    }
};

// SDL filters ConfigureNotify for windows owned by another process.
// Resize our direct game child from the parent when the compositor tiles it.
void fit_game(SDL_Window* window) {
    SDL_SysWMinfo wm{};
    SDL_VERSION(&wm.version);
    if (!SDL_GetWindowWMInfo(window,&wm) || wm.subsystem!=SDL_SYSWM_X11) return;
    auto d=wm.info.x11.display;
    Window root,parent,*children=nullptr;
    unsigned count=0;
    int w,h;
    SDL_GetWindowSize(window,&w,&h);
    if (w<32 || h<32 || !XQueryTree(d,wm.info.x11.window,&root,&parent,&children,&count)) return;
    for(unsigned i=0;i<count;++i) XResizeWindow(d,children[i],w,h);
    if(children) XFree(children);
    XFlush(d);
}

pid_t launch(SDL_Window* window,const Home& h) {
    SDL_SysWMinfo wm{};
    SDL_VERSION(&wm.version);
    if(!SDL_GetWindowWMInfo(window,&wm) || wm.subsystem!=SDL_SYSWM_X11) return -1;
    std::vector<std::string> args={".local/remote-env/bin/python","-m","launcher.home",
        std::to_string(wm.info.x11.window)};
    std::istringstream spec(h.args());
    for (std::string item;spec>>item;) args.push_back(item);
    std::vector<char*> argv;
    for(auto& a:args) argv.push_back(a.data());
    argv.push_back(nullptr);
    posix_spawnattr_t attr;
    posix_spawnattr_init(&attr);
    posix_spawnattr_setflags(&attr,POSIX_SPAWN_SETPGROUP);
    posix_spawnattr_setpgroup(&attr,0);
    pid_t pid;
    int result=posix_spawn(&pid,argv[0],nullptr,&attr,argv.data(),environ);
    posix_spawnattr_destroy(&attr);
    return result?-1:pid;
}

int run(bool full) {
    SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI_GAMECUBE,"0");
    if (SDL_Init(SDL_INIT_VIDEO)) return 1;
    auto window=SDL_CreateWindow("The Last Heart",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,
        1152,648,SDL_WINDOW_SHOWN|SDL_WINDOW_RESIZABLE);
    if(!window) return 1;
    SDL_SetWindowMinimumSize(window,640,400);
    int volume=std::getenv("COOP_VOLUME")?std::atoi(std::getenv("COOP_VOLUME")):35;
    SDL_AudioDeviceID sound=0;
    if(volume && SDL_InitSubSystem(SDL_INIT_AUDIO)==0) {
        SDL_AudioSpec audio{};
        audio.freq=48000; audio.format=AUDIO_F32SYS; audio.channels=2; audio.samples=512;
        audio.userdata=&volume;
        audio.callback=[](void* state,Uint8* stream,int n) {
            SDL_memset(stream,0,n);
            room_audio::device.mix(reinterpret_cast<float*>(stream),n/(2*sizeof(float)),*static_cast<int*>(state),48000);
        };
        sound=SDL_OpenAudioDevice(nullptr,0,&audio,nullptr,0);
        if(sound) SDL_PauseAudioDevice(sound,0);
    }
    Home h;
    if(full) h.fullscreen=SDL_SetWindowFullscreen(window,SDL_WINDOW_FULLSCREEN_DESKTOP)==0;
    Devices devices;
    devices.open();
    pid_t pid=0;
    std::string error;
    bool quit=false, more=false;
    Uint64 next=0;
    while(!quit) {
        SDL_Event event;
        int keys=0;
        bool repaint=false;
        while(SDL_PollEvent(&event)) {
            if(event.type==SDL_QUIT) { quit=true; break; }
            if(event.type==SDL_WINDOWEVENT) {
                if(pid && event.window.event==SDL_WINDOWEVENT_SIZE_CHANGED) fit_game(window);
                repaint=true;
                if(event.window.event==SDL_WINDOWEVENT_FOCUS_GAINED ||
                   event.window.event==SDL_WINDOWEVENT_FOCUS_LOST) h.armed=false;
            }
            if(pid) continue;
            if(event.type==SDL_CONTROLLERDEVICEADDED && devices.hardware) {
                if(auto p=SDL_GameControllerOpen(event.cdevice.which)) devices.pads.push_back(p);
                h.armed=false;
            }
            if(event.type==SDL_KEYDOWN && !event.key.repeat)
                keys|=event.key.keysym.sym==SDLK_p?start:keyboard(event.key.keysym.sym);
            if(event.type==SDL_MOUSEBUTTONDOWN && h.armed) {
                int w,hgt; SDL_GetWindowSize(window,&w,&hgt);
                Viewport v(w,hgt);
                int x=v.menu_x(event.button.x),y=v.menu_y(event.button.y)-first-(h.page==Page::home?40:0);
                if(event.button.button==SDL_BUTTON_RIGHT) keys|=back;
                else if(event.button.button==SDL_BUTTON_LEFT && x>=60 && x<507 && y>=0 && y/stride<h.count() && y%stride<54) {
                    h.row=y/stride;
                    keys|=h.page==Page::run && h.row && x<365?left:choose;
                }
            }
        }
        if(quit) break;
        if(pid) {
            int status=0;
            auto result=waitpid(pid,&status,WNOHANG);
            if(!result || (result<0 && errno==EINTR)) {
                if(repaint) draw(window,h,false,0,true,"");
                SDL_Delay(20); continue;
            }
            if(result<0 || !WIFEXITED(status) || WEXITSTATUS(status)!=0)
                error="Could not start. Check the game files in More Options  /  Setup.";
            pid=0;
            devices.open(); h.armed=false; h.row=0;
            next=0;
        }
        keys|=devices.poll(h);
        if(!(SDL_GetWindowFlags(window)&SDL_WINDOW_INPUT_FOCUS)) h.armed=false;
        else {
            const bool before=h.fullscreen;
            const bool pressed=keys && h.armed;
            auto response=h.step(keys);
            if(pressed) {
                error.clear(); next=0;
                room_audio::play(keys&back?room_audio::cancel:response==Response::play?
                    room_audio::ready:keys&choose?room_audio::confirm:room_audio::cursor);
            }
            if(h.fullscreen!=before && SDL_SetWindowFullscreen(window,h.fullscreen?SDL_WINDOW_FULLSCREEN_DESKTOP:0))
                h.fullscreen=before;
            if(response==Response::quit || response==Response::full) { more=response==Response::full; break; }
            if(response==Response::play) {
                draw(window,h,devices.pad(),devices.mask,true,"");
                devices.close();
                pid=launch(window,h);
                if(pid>0) continue;
                pid=0; devices.open(); error="Could not start the local game.";
            }
        }
        if(repaint || SDL_GetTicks64()>=next) {
            draw(window,h,devices.pad(),devices.mask,false,error);
            next=SDL_GetTicks64()+30;
        }
        SDL_Delay(7);
    }
    if(pid>0) { kill(-pid,SIGTERM); waitpid(pid,nullptr,0); }
    else devices.close();
    if(sound) SDL_CloseAudioDevice(sound);
    SDL_DestroyWindow(window);
    return more?10:0;
}
}

int main(int argc,char** argv) {
    if (argc!=9) return 1;
    launcher::summary=argv+2;
    int status=launcher::run(std::string(argv[1])=="1");
    if(status==1) std::fprintf(stderr,"Home: %s\n",SDL_GetError());
    SDL_Quit();
    return status;
}

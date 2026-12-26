// The local campaign owns one X11 window, including every roster re-entry.
#include "home.hpp"
#include "input.hpp"
#include "gc_adapter.h"
#include "../arena/room_audio.hpp"
#include <cairo.h>
#include <SDL_syswm.h>
#include <spawn.h>
#include <sys/wait.h>
#include <sys/socket.h>
#include <unistd.h>
#include <sstream>
#include <fstream>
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
    const bool online=h.page==Page::online, joining=h.page==Page::code, room=h.page==Page::room;
    const char* title=home?"PLAY":online?"ONLINE CO-OP":joining?"JOIN ROOM":room?"PRIVATE ROOM":
                      h.page==Page::host?"CREATE ROOM":h.party?"COUCH CO-OP":"SOLO RUN";
    p.label(65,49,15,aqua,"THE LAST HEART",260,true);
    p.label(60,104,48,ink,title,650,true);
    p.label(60,99,48,white,title,650,true);
    p.label(800,51,15,dim,input_label(mask,pad),227,false,true);
    p.jewel(718,239,t);
    const char* entries[]={"Solo Run","Couch Co-op","Online Co-op","More Options"};
    const char* network[]={"Create Room","Join Room"};
    const char* rows[]={"Select Fighter","Mode","Length","Difficulty","Format"};
    const char* names[]={"All-Star","Adventure","Roguelike","Boss Rush"};
    const char* modes[]={"Fight through the roster.","Pick a safe or risky path.","Collect upgrades as you go.","Face elite rivals from the start."};
    const char* difficulty[]={"Easy","Normal","Hard","Very Hard"};
    const char* formats[]={"1 vs 1","Outnumbered","CPU Partner"};
    const char* hints[]={"One rival at a time.","Build up to 1 vs 3.","Team up for 2 vs 2."};

    const std::string values[]={"",names[h.mode],std::to_string(Home::lengths[h.length])+" fights",difficulty[h.difficulty],formats[h.format]};
    if (joining) {
        for (int i=0;i<36;++i) {
            const bool hot=h.cursor==i && h.code.size()<4;
            int x=63+72*(i%6), y=first+47*(i/6);
            p.panel(x,y,70,44,hot);
            p.label(x+35,y+30,21,hot?ink:white,std::string(1,Home::alphabet[i]),55,false,true);
        }
        const bool complete=h.code.size()==4;
        p.panel(63,429,430,46,complete);
        p.label(278,460,21,complete?ink:dim,complete?"Join Room":"Enter four characters",380,true,true);
    } else if(room) {
        p.label(65,169,18,aqua,h.connection(),426);
        p.label(63,227,43,gold,h.connected?(h.ready()?"YOU’RE READY":"READY UP"):h.roomCode.empty()?"CONNECTING…":"HEART-"+h.roomCode,435,true);
        p.label(66,269,19,white,h.roomRules.empty()?"Opening private room…":h.roomRules,447);
        for(int i=0;i<2;++i) {
            const bool me=h.hosting==(i==0), ready=i?h.guestReady:h.hostReady;
            p.panel(64,300+67*i,430,54,me && h.connected);
            p.label(94,335+67*i,19,me && h.connected?ink:white,std::string(i?"Guest":"Host")+(me?"   (you)":""),185);
            p.label(392,335+67*i,18,me && h.connected?ink:ready?aqua:dim,ready?"READY":"WAITING",145,false,true);
        }
    } else for(int i=0;i<h.count();++i) {
        const bool hot=h.row==i;
        const int x=60+(hot?17:0), y=first+stride*i+(home?40:0);
        p.panel(x,y,430,54,hot);
        const char* key=home?entries[i]:online?network[i]:i?rows[i]:
                        h.page==Page::host?"Create Room":h.party?"Select Fighters":rows[0];
        p.label(x+28,y+36,!h.setup()||!i?25:19,hot?ink:white,key,i&&h.setup()?148:360,true);
        if (h.setup() && i) p.label(x+292,y+35,20,hot?ink:white,"‹  "+values[i]+"  ›",219,false,true);
    }
    if (!error.empty()) p.label(480,496,17,gold,error,862,false,true);
    if(busy) {
        p.label(718,403,28,gold,"GET READY",345,true,true);
        p.label(718,440,18,white,"Opening fighter select…",340,false,true);
    } else if (joining) {
        std::string slots;
        for(unsigned i=0;i<4;++i) slots+=(i<h.code.size()?h.code.substr(i,1):"_")+"  ";
        p.label(718,398,18,aqua,"ROOM CODE",330,true,true);
        p.label(730,450,40,gold,slots,335,true,true);
    } else if (room) {
        p.label(718,403,24,gold,h.connected?(h.hosting?"You’re Player 1":"You’re Player 2"):h.hosting?"Invite a friend":"Joining…",345,true,true);
        p.label(718,440,17,white,h.connected?"Next up → Fighter Select":h.hosting?"Share your code privately.":"Waiting for the host.",345,false,true);
    } else if (online) {
        p.label(718,403,26,gold,h.row?"Join a friend":"Host a Run",342,true,true);
        p.label(718,440,17,white,h.row?"Enter your friend’s room code.":"Choose rules and get a code.",345,false,true);
    } else if(home) {
        const char* sub[]={"One player","Two players","Play online","Full launcher"};
        const char* tip[]={"Play alone or with a CPU.","Share a screen and your Hearts.","Host or join a private room.","Career, direct codes and setup."};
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
    const char* cancel=home?"Quit":room?"Leave":joining && !h.code.empty()?"Erase":"Back";
    p.label(330,553,16,dim,std::string(pad?"B   ":"Esc   ")+cancel,150);
    const char* action=room?(!h.connected?"":h.ready()?"Cancel Ready":"Ready Up"):
                       joining?(h.code.size()==4?"Join Room":"Add character"):"Select";
    const auto hint=h.setup()?std::string(pad?"← →   Change     Start   ":"← →   Change     P   ")+(h.page==Page::host?"Host":"Play"):
                    *action?std::string(pad?"A   ":"Enter   ")+action:"";
    p.label(607,553,16,gold,hint,301);
    if(busy && std::getenv("COOP_GAME_MENU")) {
        // The parent stays mapped while the seats release and reopen the adapter.
        p.color(0x091328); cairo_paint(c);
        p.color(0x182e52); cairo_rectangle(c,-300,188,1600,146); cairo_fill(c);
        p.color(0xffcf59); cairo_rectangle(c,-300,330,1600,4); cairo_fill(c);
        p.label(480,260,42,white,"THE LAST HEART",700,true,true);
        p.label(480,389,20,gold,"GET READY",390,true,true);
    }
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

pid_t launch(SDL_Window* window,const Home& h,int input=-1,bool front=false) {
    SDL_SysWMinfo wm{};
    SDL_VERSION(&wm.version);
    if(!SDL_GetWindowWMInfo(window,&wm) || wm.subsystem!=SDL_SYSWM_X11) return -1;
    std::vector<std::string> args={".local/remote-env/bin/python","-m","launcher.home",
        std::to_string(wm.info.x11.window)};
    std::istringstream spec(front?"front":h.args());
    for (std::string item;spec>>item;) args.push_back(item);
    std::vector<char*> argv;
    for(auto& a:args) argv.push_back(a.data());
    argv.push_back(nullptr);
    posix_spawnattr_t attr;
    posix_spawnattr_init(&attr);
    posix_spawnattr_setflags(&attr,POSIX_SPAWN_SETPGROUP);
    posix_spawnattr_setpgroup(&attr,0);
    pid_t pid;
    posix_spawn_file_actions_t actions;
    posix_spawn_file_actions_init(&actions);
    if (input>=0) posix_spawn_file_actions_adddup2(&actions,input,STDIN_FILENO);
    int result=posix_spawn(&pid,argv[0],&actions,&attr,argv.data(),environ);
    posix_spawn_file_actions_destroy(&actions);
    posix_spawnattr_destroy(&attr);
    return result?-1:pid;
}

// The controller process owns the connection across Runs. A private
// packet socket passes only room summaries and explicit player actions.
struct Room {
    int fd=-1;
    pid_t pid=0;
    bool playing=false, leaving=false;
    Uint64 deadline=0;
    void send_key(const char* key) {
        if(fd>=0) send(fd,key,strlen(key),MSG_NOSIGNAL|MSG_DONTWAIT);
    }
    bool open(SDL_Window* window,Home& h) {
        int pair[2];
        if(socketpair(AF_UNIX,SOCK_SEQPACKET|SOCK_CLOEXEC,0,pair)) return false;
        pid=launch(window,h,pair[1]);
        close(pair[1]);
        if(pid<=0) { close(pair[0]); return false; }
        fd=pair[0]; h.page=Page::room;
        return true;
    }
    void leave() {
        if (leaving) return;
        leaving=true;
        send_key("leave");
        deadline=SDL_GetTicks64()+2500;
    }
    void update(Home& h,Devices& devices,std::string& error) {
        char buf[512];
        ssize_t size;
        while((size=recv(fd,buf,sizeof(buf),MSG_DONTWAIT))>0) {
            if(leaving) continue;
            std::istringstream in(std::string(buf,size));
            std::string state, code;
            bool failed=false;
            if(!(in>>state>>code>>h.hostReady>>h.guestReady>>h.ping>>failed)) continue;
            std::getline(in>>std::ws,h.roomRules);
            h.roomCode=code=="-"?"":code;
            h.connected=state=="lobby";
            if(failed) error="Launch interrupted. Check your game files and try again.";
            if(playing!=(state=="playing")) {
                playing=!playing;
                if(playing) { devices.close(); send_key("released"); }
                else {
                    devices.open();
                    std::fprintf(stderr,"Quick play: returned to connected lobby\n");
                }
                h.armed=false;
            }
        }
        if(leaving && SDL_GetTicks64()>=deadline) kill(-pid,SIGTERM);
        int status=0;
        if(waitpid(pid,&status,WNOHANG)==pid) {
            if(playing) devices.open();
            if(!leaving) error=(!WIFEXITED(status) || WEXITSTATUS(status))?
                "Could not connect. Check the room code, game build and connection.":"Your friend disconnected.";
            close(fd); *this={}; h.leave();
        }
    }
    void shutdown() {
        if(fd<0) return;
        leave();
        while(waitpid(pid,nullptr,WNOHANG)==0) {
            if(SDL_GetTicks64()>=deadline) { kill(-pid,SIGTERM); waitpid(pid,nullptr,0); break; }
            SDL_Delay(15);
        }
        close(fd);
    }
};

int run(bool full) {
    SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI_GAMECUBE,"0");
    // Keyboard focus belongs to the embedded child during play.
    SDL_SetHint(SDL_HINT_VIDEO_MINIMIZE_ON_FOCUS_LOSS,"0");
    if (SDL_Init(SDL_INIT_VIDEO)) return 1;
    SDL_Rect bounds{0,0,1152,648};
    SDL_GetDisplayUsableBounds(0,&bounds);
    auto window=SDL_CreateWindow("The Last Heart",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,
        std::min(bounds.w,1152),std::min(bounds.h,648),SDL_WINDOW_SHOWN|SDL_WINDOW_RESIZABLE);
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
    // Only the outer SDL window can enter desktop fullscreen.
    char display[]="/tmp/last-heart-screen-XXXXXX";
    const bool live=mkdtemp(display)!=nullptr;
    if(live) setenv("COOP_DISPLAY_DIR",display,1);
    const auto request=std::string(display)+"/fullscreen";
    int windowed_w,windowed_h;
    SDL_GetWindowSize(window,&windowed_w,&windowed_h);
    Home h;
    Room room;
    if(full) h.fullscreen=SDL_SetWindowFullscreen(window,SDL_WINDOW_FULLSCREEN_DESKTOP)==0;
    Devices devices;
    devices.open();
    pid_t pid=0;
    std::string error;
    bool quit=false, more=false, returning=false;
    Uint64 next=0;
    if(const auto* flag=std::getenv("COOP_GAME_MENU"); flag && std::string(flag)=="1") {
        draw(window,h,devices.pad(),devices.mask,true,"");
        devices.close();
        pid=launch(window,h,-1,true);
        if(pid<=0) { devices.open(); pid=0; }
    }
    while(!quit) {
        if(live && pid && access(request.c_str(),F_OK)==0) {
            int enabled;
            if(std::ifstream(request)>>enabled) {
                unlink(request.c_str());
                if(enabled && !h.fullscreen) {
                    SDL_GetWindowSize(window,&windowed_w,&windowed_h);
                    SDL_Rect screen;
                    if(SDL_GetDisplayBounds(SDL_GetWindowDisplayIndex(window),&screen)==0)
                        SDL_SetWindowSize(window,screen.w,screen.h);
                }
                if(SDL_SetWindowFullscreen(window,enabled?SDL_WINDOW_FULLSCREEN_DESKTOP:0)==0) {
                    h.fullscreen=enabled;
                    if(!enabled) SDL_SetWindowSize(window,windowed_w,windowed_h);
                    fit_game(window);
                    std::fprintf(stderr,"Home fullscreen %d\n",enabled);
                } else std::fprintf(stderr,"Home fullscreen failed: %s\n",SDL_GetError());
            }
        }
        SDL_Event event;
        int keys=0;
        bool repaint=false;
        while(SDL_PollEvent(&event)) {
            if(event.type==SDL_QUIT) { quit=true; break; }
            if(event.type==SDL_WINDOWEVENT) {
                if((pid || room.playing) && event.window.event==SDL_WINDOWEVENT_SIZE_CHANGED) fit_game(window);
                repaint=true;
                if(event.window.event==SDL_WINDOWEVENT_FOCUS_GAINED ||
                   event.window.event==SDL_WINDOWEVENT_FOCUS_LOST) h.armed=false;
            }
            if(pid || room.playing || room.leaving) continue;
            if(event.type==SDL_CONTROLLERDEVICEADDED && devices.hardware) {
                if(auto p=SDL_GameControllerOpen(event.cdevice.which)) devices.pads.push_back(p);
                h.armed=false;
            }
            if(event.type==SDL_KEYDOWN && !event.key.repeat) {
                const auto key=event.key.keysym.sym;
                // The game uses G to leave the roster. X11 can synthesize
                // another G press as focus changes. Escape leaves a room.
                if(h.page==Page::room && key==SDLK_g) continue;
                if(h.page==Page::code && ((key>=SDLK_a && key<=SDLK_z) || (key>=SDLK_0 && key<=SDLK_9))) {
                    h.type(key);
                    repaint=true;
                } else keys|=key==SDLK_BACKSPACE?back:key==SDLK_p?start:keyboard(key);
            }
            if(event.type==SDL_MOUSEBUTTONDOWN && h.armed) {
                int w,hgt; SDL_GetWindowSize(window,&w,&hgt);
                Viewport v(w,hgt);
                int x=v.menu_x(event.button.x),y=v.menu_y(event.button.y)-first-(h.page==Page::home?40:0);
                if(event.button.button==SDL_BUTTON_RIGHT) keys|=back;
                else if(event.button.button==SDL_BUTTON_LEFT && h.page==Page::code) {
                    if(x>=63 && x<495 && y>=0 && y<282 && h.code.size()<4) {
                        h.cursor=(x-63)/72+6*(y/47); keys|=choose;
                    } else if(x>=63 && x<493 && y>=289 && y<=335 && h.code.size()==4) keys|=choose;
                } else if(event.button.button==SDL_BUTTON_LEFT && h.page==Page::room) {
                    if(x>=64 && x<=494 && y>=160 && y<281) keys|=choose;
                } else if(event.button.button==SDL_BUTTON_LEFT && x>=60 && x<507 && y>=0 && y/stride<h.count() && y%stride<54) {
                    h.row=y/stride;
                    keys|=h.setup() && h.row && x<365?left:choose;
                }
            }
        }
        if(quit) break;
        if(room.fd>=0) {
            const bool playing=room.playing;
            room.update(h,devices,error);
            if(playing!=room.playing) {
                repaint=true;
                returning=!room.playing;
            }
            if(room.playing || room.leaving) {
                if(repaint) draw(window,h,false,0,true,"");
                SDL_Delay(15); continue;
            }
        }
        if(pid) {
            int status=0;
            auto result=waitpid(pid,&status,WNOHANG);
            if(!result || (result<0 && errno==EINTR)) {
                if(repaint) draw(window,h,false,0,true,"");
                SDL_Delay(20); continue;
            }
            if(result>0 && WIFEXITED(status) && WEXITSTATUS(status)==11) h.page=Page::online;
            else if(result>0 && WIFEXITED(status) && (WEXITSTATUS(status)==10 || WEXITSTATUS(status)==12)) {
                more=WEXITSTATUS(status)==10;
                pid=0;
                break;
            } else if(result<0 || !WIFEXITED(status) || WEXITSTATUS(status)!=0)
                error="Could not start. Check the game files in More Options  /  Setup.";
            pid=0;
            devices.open(); h.armed=false; h.row=0; returning=true;
            next=0;
        }
        keys|=devices.poll(h);
        // A held Back can reappear as a fresh X11 press after focus
        // returns from the embedded game. Wait for a physical release.
        if(returning && (SDL_GetWindowFlags(window)&SDL_WINDOW_INPUT_FOCUS)) {
            const auto* held=SDL_GetKeyboardState(nullptr);
            returning=held[SDL_SCANCODE_G] || held[SDL_SCANCODE_ESCAPE] || (keys&back);
        }
        if(returning || !(SDL_GetWindowFlags(window)&SDL_WINDOW_INPUT_FOCUS)) h.armed=false;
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
            if(response==Response::connect && !room.open(window,h))
                error="Could not open a room.";
            if(response==Response::leave) {
                std::fprintf(stderr,"Quick play: leave requested\n");
                room.leave();
            }
            if(response==Response::ready) room.send_key(h.ready()?"cancel":"ready");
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
    room.shutdown();
    if(pid>0) { kill(-pid,SIGTERM); waitpid(pid,nullptr,0); }
    else if(!room.playing) devices.close();
    if(live) {
        unlink(request.c_str());
        unlink((request+".tmp").c_str());
        rmdir(display);
    }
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

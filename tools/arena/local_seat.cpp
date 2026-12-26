// Linux quick play. Keep the two independently confirmed Arena simulations
// in one process. Only the visible runtime owns the display, audio and pads.
// The port and game library both use process globals. A separate link map
// gives the second runtime private globals, TLS and its own libc environment.
#include <cstdio>
#include <cstdlib>
#include <dlfcn.h>
#include <link.h>
#include <thread>
#include <vector>
#include <string>

namespace {
[[noreturn]] void failed(const char* what) {
    const char* error=dlerror();
    std::fprintf(stderr,"continuous: %s: %s\n",what,error?error:"initialization failed");
    std::_Exit(83);
}
template<typename T> T symbol(void* library,const char* name) {
    auto value=reinterpret_cast<T>(dlsym(library,name));
    if(!value) failed(name);
    return value;
}
}

void last_heart_start_seat() {
    if(!std::getenv("COOP_CONTINUOUS")) return;
    void* libc=dlmopen(LM_ID_NEWLM,"libc.so.6",RTLD_NOW|RTLD_LOCAL);
    Lmid_t id;
    if(!libc || dlinfo(libc,RTLD_DI_LMID,&id)) failed("seat namespace");
    auto set=symbol<decltype(&setenv)>(libc,"setenv");
    auto unset=symbol<decltype(&unsetenv)>(libc,"unsetenv");
    // Adding a guest-only key first detaches the new libc environment array.
    if(set("COOP_GUEST","1",1)) failed("seat environment");
    for(auto name:{"COOP_HOME","COOP_FRONT","COOP_HOME_PARENT","YOUGAME_EMBED","YOUGAME_EMBED_PARENT",
                   "COOP_TROPHIES","COOP_SKY","COOP_BEST","COOP_FIGHTER_CLEARS","COOP_APP_MENU"})
        unset(name);
    set("MELEE_NO_GC_ADAPTER","1",1);
    set("SDL_AUDIODRIVER","dummy",1);
    auto log=symbol<decltype(&fopen)>(libc,"fopen")("/work/1/output","w");
    if(!log) failed("seat log");
    *symbol<FILE**>(libc,"stderr")=log;
    symbol<decltype(&setbuf)>(libc,"setbuf")(log,nullptr);
    auto seat=dlmopen(id,"/liblast_heart_seat.so",RTLD_NOW|RTLD_LOCAL);
    if(!seat) failed("seat runtime");
    auto start=symbol<int(*)(int,char**)>(seat,"main");
    std::thread([start] {
        // Threads share the visible seat's working directory. Keep the boot
        // save separate too, or one console can mount the other's partial card.
        std::vector<std::string> args={"/game/melee_source","--iso","/disc.iso","--headless","--hidden",
            "--volume","0","--script","/work/1/input.txt","--replay-dir","/work/1","--log-file","/work/1/port.log",
            "--card-dir","/work/1/User/GC/CardA","--user-dir","/work/1/user","--settings-path","/work/1/settings.ini","--load-settings",
            "--time-base","1","--arena-test","1/2/44000"};
        std::vector<char*> argv;
        for(auto& arg:args) argv.push_back(arg.data());
        argv.push_back(nullptr);
        start(int(args.size()),argv.data());
        failed("seat exited");
    }).detach();
    std::fprintf(stderr,"continuous: local seats share one process\n");
}

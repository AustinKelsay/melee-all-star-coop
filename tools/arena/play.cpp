#include "play.hpp"
#include "../gx/gx_shader.h"
#include "shop_models.hpp"
#include "probe.hpp"
#include "view.hpp"
#include "result_prompt.hpp"
#include "campaign_page.hpp"
#include "decision_prompt.hpp"
#include "roster_prompt.hpp"
#include "pair.hpp"
#include "team_select.hpp"
#include "host.h"
#include "../hle/slippi_arena.h"
#include "audio.h"
#include "room_audio.hpp"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <fstream>
#include <sstream>
#include <chrono>
#ifdef _WIN32
#include <windows.h>
#undef hyper
namespace host { bool campaign_xinput(int, PadState&); }
#else
#include "stream.hpp"
#include "scan.hpp"
#include <SDL.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <unistd.h>
#endif

namespace local_play {
using namespace campaign;
static std::atomic<int> remote_seat{-1};
bool guest() { return room_options().guest || remote_seat==1; }
bool paired() {
    static const bool value = std::getenv("COOP_PAIR") != nullptr;
    return value || remote_seat>=0;
}
static bool continuous() {
    static const bool live=std::getenv("COOP_CONTINUOUS")!=nullptr;
    return live;
}
static std::atomic<bool> local_solo{true};
bool solo() {
    if(continuous()) return local_solo;
    static const bool value = enabled() && !paired() && std::getenv("COOP_SOLO");
    return value;
}
namespace {
using Pad = host::PadState;
// The window supplies two physical pad streams. Only the game processes exchange
// match inputs and confirmed votes over Arena. This page has one writer.
struct Shared {
    uint64_t pads[2];
    unsigned votes[2], fighters[2], start, online[2], challenge, continued;
    unsigned team_color, costume_steps, epoch, seed, solo, walk, abandoned;
    unsigned level, pro_partner, length, difficulty, stages, ai, items, lineup, goals, finale, fight;
    unsigned mode, special, twist_mask, friendly_fire, launch, boss_mode, pro_speed, solo_format;
    uint64_t partner_command;
};
PeerMenu peer;
Packet sent_menu;
Shared& shared() {
    // Two-window rehearsals have independent memory and input devices.
    static Shared private_seat{};
    if (paired()) return private_seat;
    static_assert(sizeof(Shared)<=4096 && alignof(Shared)>=8 && sizeof(unsigned)==4);
    static Shared* s = [] {
#ifdef _WIN32
        const char* path=std::getenv("COOP_SEATS_FILE");
        HANDLE file=path ? CreateFileA(path,GENERIC_READ|GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,
                                      nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr) : INVALID_HANDLE_VALUE;
        if (file==INVALID_HANDLE_VALUE) {
            std::fprintf(stderr,"Cannot open co-op controls (Windows error %lu)\n",GetLastError());
            std::exit(1);
        }
        HANDLE mapping=CreateFileMappingA(file,nullptr,PAGE_READWRITE,0,4096,nullptr);
        void* p=mapping ? MapViewOfFile(mapping,FILE_MAP_ALL_ACCESS,0,0,4096) : nullptr;
        auto error=GetLastError();
        if (mapping) CloseHandle(mapping);
        CloseHandle(file); // the view owns the mapping until process exit
        if (!p) { std::fprintf(stderr,"Cannot map co-op controls (Windows error %lu)\n",error); std::exit(1); }
#else
        int fd = open("/work/seats", O_RDWR);
        void* p = mmap(nullptr, 4096, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
        close(fd);
        if (p == MAP_FAILED) { std::perror("co-op controls"); std::exit(1); }
#endif
        return static_cast<Shared*>(p);
    }();
    return *s;
}
#if defined(_MSC_VER) && !defined(__clang__)
// Native MSVC builds of the source kit lack GCC's atomic builtins.
unsigned read(unsigned& v) { return InterlockedCompareExchange(reinterpret_cast<LONG*>(&v),0,0); }
uint64_t read(uint64_t& v) { return InterlockedCompareExchange64(reinterpret_cast<LONG64*>(&v),0,0); }
void write(unsigned& v,unsigned n) { InterlockedExchange(reinterpret_cast<LONG*>(&v),n); }
void write(uint64_t& v,uint64_t n) { InterlockedExchange64(reinterpret_cast<LONG64*>(&v),n); }
#else
static_assert(__atomic_always_lock_free(4,nullptr) && __atomic_always_lock_free(8,nullptr));
template<class T> T read(const T& v) { return __atomic_load_n(&v, __ATOMIC_ACQUIRE); }
template<class T> void write(T& v, T n) { __atomic_store_n(&v, n, __ATOMIC_RELEASE); }
#endif
unsigned offset = 0;
std::mutex guard;
// A reselect opens a new room. Only Solo's CPU comes back preselected.
View view=[] {
    View initial;
    initial.setup.models=model_pack();
    initial.setup.bosses=coop_probe::bosses_enabled();
    if (const auto* tab=std::getenv("COOP_RULE_PRESET"))
        for (unsigned i=0;i<std::size(Setup::preset_ids);++i)
            if (Setup::preset_ids[i]==tab) initial.setup.applied=Setup::Preset(i);
    if (const auto* mask=std::getenv("COOP_RULE_MASK")) {
        const auto bits=std::strtoul(mask,nullptr,10);
        if (bits<=all_twists) initial.setup.dormant_mask=std::uint8_t(bits);
    }
    if (std::getenv("COOP_RETURN_CPU") && solo()) {
        const char* cpu=std::getenv("COOP_RETURN_CPU");
        unsigned partner, level;
        if (cpu && std::sscanf(cpu,"%u/%u",&partner,&level)==2 && partner<26 && level>=1 && level<=9) {
            initial.panel.fighter[1]=partner;
            initial.setup.saved_level=level;
        }
    }
    initial.setup.saved_pro=solo() && !assist() && std::getenv("COOP_PRO_PARTNER") &&
        initial.setup.can_train(initial.panel.fighter[1]);
    return initial;
}();
Pads controls;
RoomGuide guide;
std::array<bool,2> inspect{}, shield{};
std::array<Input, 2> inputs{};
bool in_match = false, in_intro = false;
thread_local bool showing_intro = false;
thread_local RestCamera presented_camera;
Latest<Link> links;
Latest<std::shared_ptr<const View>> frames{std::make_shared<const View>(view)};

void publish_view() {
    frames.publish(std::make_shared<const View>(view));
}

TeamSelect team;
Pad partner{};
coop_probe::PartnerCommands commands;
bool released[2]{}, held[2]{true,true};
bool touched[2]{};
bool over_rules=false;
unsigned reset_partner=0;

// The installed roster sees raw controls before the campaign handles
// its guide. Cover both hands from the opening shortcut through release.
bool roster_guide() {
    if (view.roster_guide().blocking()) return true;
    if (!view.classic || view.single) return false;
    return shield[0] || shield[1] ||
           (!branching(view.classic->mode) && (inspect[0] || inspect[1]));
}

void team_pad(Pad& out,const Pad& pad,unsigned i) {
    out={};
    const auto& b=controls[i];
    if (view.panel.locked[i] || view.setup.open ||
        controls[0].settings || controls[i].settings || inspect[i] || shield[i]) {
        released[i]=false;
        return;
    }
    if (!b.busy()) released[i]=true;
    if (!released[i] || roster_guide()) return;
    out.stick_x=pad.stick_x;
    out.stick_y=pad.stick_y;
    out.button=pad.button & (view.panel.placed[i] ? 0x200 : 0x100);
    if (out.button==0x100) touched[i]=true;
}

void team_update(Panel& menu, const Pads& input) {
    Pads actions{};
    for (unsigned i=0;i<2;++i) {
        auto& a=actions[i];
        const auto& b=input[i];
        a.select=true;
        a.goal=b.goal;
        a.previous_color=b.previous_color;
        a.next_color=b.next_color;
        if (view.reconnect[0] || view.reconnect[1]) continue;
        if (released[i] && !held[i] && b.start && menu.placed[i] && !b.confirm && !b.back) {
            if (paired() || solo()) a.start=true;
            else if (menu.placed[1-i] && !input[1-i].back) actions[0].start=actions[1].start=true;
        }
    }
    if (solo()) menu.update_solo(actions[0],false,nullptr,view.true_solo());
    else menu.update(actions,false);
}

// The installed Direct roster reports a pick only while the coin is down.
// Keep Start inside Classic. Passing it to Direct would open code entry.
struct GameSelect {
    bool visible=false, released=false, held_start=true, lifting=false, audible=false;
    bool active() const {
        if(continuous()) return (!guest() || paired()) && room_options().game_select;
        return team_select() || (solo() && !guest() && room_options().game_select);
    }

    void route(Pad& out, const Pad& pad) {
        out={};
        const auto& b=controls[0];
        const bool blocked=view.setup.open || b.settings || inspect[0] || shield[0];
        if (blocked) released=false;
        else if (!b.busy()) released=true;
        if (!b.back) lifting=false;
        if (blocked || !released || roster_guide()) return;
        out.stick_x=pad.stick_x;
        out.stick_y=pad.stick_y;
        float x=0,y=0;
        const bool hand=slippi::arena::css_hand(&x,&y);
        // Keep the glove above the noninteractive status panel and name tag.
        // The lowest portrait extends to about -1.5 in game coordinates.
        if (hand && y < -2 && out.stick_y < 0) out.stick_y=0;
        if (hand && y < -3 && x > -16 && out.stick_x > 0) out.stick_x=0;
        if (!hand || y > -4) out.button=pad.button & 0x100;
        // With the coin up the campaign owns hold-B. Direct can otherwise
        // put the coin back down while the player is trying to leave.
        static const bool home=std::getenv("COOP_HOME");
        if (b.back && !lifting && (!home || view.panel.placed[0])) {
            out.button=0x200;
            lifting=view.panel.placed[0]; // do not also hold B to leave after lifting
        }
        if (b.left || b.right || b.up || b.down || out.button) audible=true;
    }

    void update(Panel& menu, Buttons b) {
        uint8_t fighter=0, costume=0;
        const bool down=visible && slippi::arena::css_pick(&fighter,&costume) && fighter<26;
        if (down!=menu.placed[0] || (down && menu.fighter[0]!=fighter))
            std::fprintf(stderr,"play: game coin %d\n",down ? int(fighter) : -1);
        menu.placed[0]=down;
        if (down) menu.fighter[0]=fighter;
        Buttons actions{};
        actions.select=true;
        actions.start=down && released && !held_start && b.start && !b.back && !b.confirm;
        actions.goal=b.goal;
        actions.previous_color=b.previous_color;
        actions.next_color=b.next_color;
        menu.update_solo(actions,false,nullptr,view.true_solo());
    }
} selector;

// Repeat only while choosing fighters or editing settings. Never repeat a
// confirmation or a Heart vote, and never modify the raw match controls.
void scroll(Buttons& b, unsigned index) {
    using namespace std::chrono;
    struct Held { int direction = 0; steady_clock::time_point repeat{}; };
    static Held held[2];
    auto& h = held[index];
    const int next = int(b.right) - int(b.left) + 3*(int(b.down)-int(b.up));
    const auto now = steady_clock::now();
    if (next != h.direction) {
        h.direction = next;
        h.repeat = now + milliseconds(420);
    } else if (next && now >= h.repeat) {
        b.left = b.right = b.up = b.down = false;
        h.repeat = now + milliseconds(125);
    }
}

Pad keyboard(const bool* k, unsigned i) {
    // Keyboard event state is local to the visible game window.
    const int map[2][13] = {
        {'A','D','S','W','F','G','H','R','T','1','2','3','4'},
        {VK_LEFT,VK_RIGHT,VK_DOWN,VK_UP,'J','K','L','U','I','7','8','9','0'}
    };
    // Both hosts deliver virtual-key codes. Leave J/K/L with P2 on a shared
    // keyboard unless the players explicitly switch to the keypad layout.
    static bool keypad=false, held_zero=false;
    if (!i && !paired() && !solo()) {
        if (k[VK_NUMPAD0] && !held_zero) keypad=!keypad;
        held_zero=k[VK_NUMPAD0];
    }
    auto down = [&](int n) {
        if (n>=4 && n<=6) {
            if (i && (keypad || k[VK_NUMPAD0+n-3])) return k[VK_NUMPAD0+n-3];
            if (!i && (solo() || keypad) && k[map[1][n]]) return true;
        }
        return k[map[i][n]];
    };
    Pad p{};
    p.stick_x = 90 * (down(1) - down(0));
    p.stick_y = 90 * (down(3) - down(2));
    p.sub_x = 90 * (down(10) - down(9));
    p.sub_y = 90 * (down(12) - down(11));
    p.button = down(4)*0x100 | down(5)*0x200 | down(6)*0x400 | down(7)*0x40 | down(8)*0x10;
    if (down(7)) p.trig_l = 255;
    if (!i && (!paired() || team_select())) {
        if (k['E']) { p.button |= 0x20; p.trig_r = 255; }
        if (k['P']) p.button |= 0x1000;
    }
    return p;
}

#ifdef _WIN32
void read_controllers(Pad (&players)[2]) {
    // Reserve physical slots across disconnects. Never move P2 to P1 on unplug.
    static int source[2]={-1,-1};
    Pad pads[8]{};
    unsigned connected=host::gcadapter_poll(pads);
    for (int i=0;i<4;++i)
        if (host::campaign_xinput(i,pads[4+i])) connected|=1u<<(4+i);
    for (unsigned i=0;i<(solo()?1u:2u);++i) {
        int& id=source[i];
        if (id<0) {
            for (int j=0;j<8;++j)
                if (j!=source[1-i] && (connected & (1u<<j))) { id=j; break; }
        }
        inputs[i]={};
        if (id<0 || !(connected & (1u<<id))) continue;
        players[i]=pads[id];
        inputs[i].pad=true;
        if (id<4) inputs[i].port=unsigned(id+1);
        else inputs[i].id=id-4;
    }
}
#else
Pad controller(SDL_GameController* device) {
    auto axis = [&](SDL_GameControllerAxis a) { return SDL_GameControllerGetAxis(device, a); };
    auto stick = [](int v) { return int8_t(std::abs(v) < 6000 ? 0 : v / 320); };
    Pad p{};
    p.stick_x = stick(axis(SDL_CONTROLLER_AXIS_LEFTX));
    p.stick_y = stick(-axis(SDL_CONTROLLER_AXIS_LEFTY));
    p.sub_x = stick(axis(SDL_CONTROLLER_AXIS_RIGHTX));
    p.sub_y = stick(-axis(SDL_CONTROLLER_AXIS_RIGHTY));
    p.trig_l = axis(SDL_CONTROLLER_AXIS_TRIGGERLEFT)/128;
    p.trig_r = axis(SDL_CONTROLLER_AXIS_TRIGGERRIGHT)/128;
    if (p.trig_l > 220) p.button |= 0x40;
    if (p.trig_r > 220) p.button |= 0x20;
    const SDL_GameControllerButton buttons[] = {SDL_CONTROLLER_BUTTON_A, SDL_CONTROLLER_BUTTON_B,
        SDL_CONTROLLER_BUTTON_X, SDL_CONTROLLER_BUTTON_Y, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER,
        SDL_CONTROLLER_BUTTON_LEFTSHOULDER, SDL_CONTROLLER_BUTTON_DPAD_LEFT, SDL_CONTROLLER_BUTTON_DPAD_RIGHT,
        SDL_CONTROLLER_BUTTON_DPAD_UP, SDL_CONTROLLER_BUTTON_DPAD_DOWN, SDL_CONTROLLER_BUTTON_START};
    const int bits[] = {256,512,1024,2048,16,16,1,2,8,4,0x1000};
    for (unsigned n=0; n<std::size(buttons); ++n) if (SDL_GameControllerGetButton(device, buttons[n])) p.button |= bits[n];
    return p;
}

// SDL device indices shift on disconnect. Keep the open handles and physical
// adapter ports assigned to their seats so a teammate never drives both pads.
void read_controllers(Pad (&players)[2]) {
    struct Seat {
        int port = -1;
        SDL_GameController* pad = nullptr;
        SDL_JoystickID id = -1;
    };
    static Seat seats[2];
    static const bool sdl = SDL_WasInit(SDL_INIT_GAMECONTROLLER) ||
                            SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER) == 0;
    Pad gc[4]{};
    unsigned mask = host::gcadapter_poll(gc);
    const auto connected = mask;
    for (auto& seat : seats) {
        if (seat.port >= 0) mask &= ~(1u << seat.port);
        if (seat.pad && !SDL_GameControllerGetAttached(seat.pad)) {
            SDL_GameControllerClose(seat.pad);
            seat = {};
        }
    }
    for (unsigned i = 0; i < 2; ++i) {
        if (i == 1 && (solo() || paired() || coop_stream::page())) break;
        auto& seat = seats[i];
        if (seat.port < 0 && !seat.pad) {
            if (mask) {
                for (int p = 0; p < 4; ++p) if (mask & (1u << p)) {
                    seat.port = p;
                    mask &= ~(1u << p);
                    break;
                }
            } else if (sdl) {
                // Avoid blocking on a slow open in the background scanner.
                std::unique_lock<std::mutex> scan(scan_mutex(),std::try_to_lock);
                const int count=scan ? SDL_NumJoysticks() : 0;
                for (int n = 0; n < count; ++n) {
                    const auto id = SDL_JoystickGetDeviceInstanceID(n);
                    if (id < 0 || id == seats[1-i].id || !SDL_IsGameController(n)) continue;
                    if (auto* device = SDL_GameControllerOpen(n)) {
                        seat.pad = device;
                        seat.id = id;
                        break;
                    }
                }
            }
        }
        inputs[i] = {};
        if (seat.port >= 0 && (connected & (1u << seat.port))) {
            players[i] = gc[seat.port];
            inputs[i].port = unsigned(seat.port + 1);
        }
        else if (seat.pad) players[i] = controller(seat.pad);
        inputs[i].id = seat.id;
        inputs[i].pad = seat.pad || inputs[i].port;
    }
}
#endif
}

bool receive_menu(const Packet& packet) {
    if (!paired() || packet.empty() || packet[0]!=menu_kind) return false;
    if (!peer.receive(packet, guest())) std::fprintf(stderr, "play: rejected menu packet\n");
    return true;
}

bool enabled() {
    static const bool live = std::getenv("COOP_WINDOW") != nullptr;
    return live;
}
bool team_select() {
    // The game chooses Direct or the two-door lobby only once on scene entry.
    // Keep the second door available and change its occupant between Runs.
    if(continuous()) return true;
    static const bool active=enabled() && (!guest() || paired()) && !assist() && std::getenv("COOP_TEAM_SELECT");
    return active;
}
// Use Melee's per-port cursor report. The shared Arena hand also follows P2
// on the couch, which must never make a P1 portrait click open Rules.
void roster_hand(unsigned port,int16_t x10,int16_t y10) {
    if (!enabled() || port!=(paired()?unsigned(guest()):0u)) return;
    over_rules=y10>=226 && x10>=-155 && x10<=(team_select()?360:236);
}
void partner_pad(Pad& out) {
    if (team_select() && selector.visible && !paired() && !solo()) out=partner;
}
bool lobby_command(const uint8_t* p,uint32_t n,Packet& q) {
    std::lock_guard<std::mutex> lock(guard);
    team.owner=guest();
    team.paired=paired();
    team.solo=solo();
    const bool started=read(shared().start)!=0;
    // The installed room can carry a default fighter into door two.
    // Let the empty remote door draw first, returning the coin to its glove.
    if (!n) return false;
    if (!started && !solo() && !touched[1] &&
        (*p==MU_LOBBY_OP_LOCAL_PICK || (guest() && *p==MU_LOBBY_OP_PICK))) {
        reset_partner=4;
        q.assign(1,1);
        return true;
    }
    if (n==1 && (*p==MU_LOBBY_OP_READ || *p==MU_LOBBY_OP_PEEK)) {
        // Mirror the confirmed roster into the hidden console's native doors.
        // It has no hand or scripted player to drop a coin on Direct.
        if(continuous() && guest() && !paired()) {
            team.paired=true;
            team.solo=false;
            for(unsigned i=0;i<2;++i) view.panel.fighter[i]=read(shared().fighters[i]);
        }
        auto v=team.room(view.panel,view.setup.saved_level,started,view.setup.saved_pro);
        if (continuous() && !guest() && solo() && (!view.classic || view.true_solo())) v.seats[1]={};
        if (reset_partner && !started) {
            --reset_partner;
            v.mode=MU_LOBBY_M_DOUBLES;
            v.my_seat=0;
            v.seats[1].kind=MU_LOBBY_KIND_HUMAN;
        }
        q.resize(MU_LOBBY_VIEW_SIZE);
        return mu_lobby_view_encode(&v,q.data(),q.size())==q.size();
    }
    const bool ok=!started && team.accept(view.panel,p,n,view.setup.saved_pro,view.setup.plus());
    if (continuous() && ok && (*p==MU_LOBBY_OP_PICK || *p==MU_LOBBY_OP_UNPICK))
        std::fprintf(stderr,"play: game coin %d\n",view.panel.placed[guest()]?int(view.panel.fighter[guest()]):-1);
    if (ok && (*p==MU_LOBBY_OP_UNPICK || *p==MU_LOBBY_OP_LOCAL_UNPICK))
        view.reconnect[*p==MU_LOBBY_OP_LOCAL_UNPICK || guest()]=false;
    if (*p!=MU_LOBBY_OP_HOVER && *p!=MU_LOBBY_OP_LOCAL_HOVER &&
        (ok || (*p!=MU_LOBBY_OP_CPU_PICK && *p!=MU_LOBBY_OP_SEAT)))
        std::fprintf(stderr,"play: team event %u accepted %d coins %d %d\n",*p,ok,
            view.panel.placed[0]?int(view.panel.fighter[0]):-1,view.panel.placed[1]?int(view.panel.fighter[1]):-1);
    if (ok && (*p==MU_LOBBY_OP_PICK || *p==MU_LOBBY_OP_LOCAL_PICK || *p==MU_LOBBY_OP_CPU_PICK ||
               *p==MU_LOBBY_OP_UNPICK || *p==MU_LOBBY_OP_LOCAL_UNPICK))
        publish_view();
    q.assign(1,ok);
    return true;
}
unsigned team_color() { return read(shared().team_color); }
int solo_costume_steps() { return int(read(shared().costume_steps)); }
unsigned teammate_level() { return read(shared().level); }
unsigned model_pack() {
    static const unsigned models=[] {
        const auto value=std::getenv("COOP_PRO_AI");
        const std::string_view pack(value ? value : "");
        return pack=="2" ? 2u : pack=="1" ? 1u : 0u;
    }();
    return models;
}
const Pilot* partner_to_warm() {
    if (!solo() || assist()) return nullptr;
    auto& s=shared();
    if (read(s.start))
        return trained_partner() ? pilot_for(read(s.fighters[1]),model_pack()==2) : nullptr;
    // Before Ready, each seat knows the launch choice. The visible roster
    // can change it and publishes the final pick when both coins lock.
    std::lock_guard<std::mutex> lock(guard);
    return view.setup.saved_pro ? pilot_for(view.panel.fighter[1],view.setup.plus()) : nullptr;
}
bool trained_partner() { return solo() && !assist() && read(shared().pro_partner); }
std::array<unsigned,2> locked_fighters() {
    auto& picks=shared().fighters;
    return {read(picks[0]),read(picks[1])};
}
unsigned policy_opponents() {
    if (!read(shared().start)) return 0;
    // Convert locked menu IDs to the internal post-frame kinds in catalog.json.
    // Zelda can transform into Sheik. No other Zelda matchup is installed.
    constexpr unsigned kinds[]={2,3,1,24,4,5,6,17,0,18,16,8,9,12,10,15,13,14,7,7,22,20,21,26,23,25};
    unsigned mask=0;
    const auto picks=locked_fighters();
    for (unsigned i=0;i<(read(shared().solo_format)?1u:2u);++i)
        if (picks[i]<std::size(kinds)) mask|=1u<<kinds[picks[i]];
    return mask;
}
bool assist() {
    static const bool practice=enabled() && std::getenv("COOP_PRACTICE");
    return practice;
}
unsigned base() { return offset; }
void present_camera(RestCamera camera) { presented_camera=camera; }
// The UI runs on the renderer. The simulation can enter the splash
// while queued frames still show a background coin or the old portal.
void present_scene(unsigned major, unsigned minor) {
    showing_intro=major==8 && minor==4;
    presented_camera={};
}
RenderFrame render_frame() {
    auto state=frames.read();
    const bool intro=showing_intro && (state->intro || (state->classic && state->combat_screen()));
    return {std::move(state),links.read(),presented_camera,intro};
}

void network(unsigned ping, uint64_t rollbacks, unsigned depth, uint64_t stalls, unsigned waiting, bool desync) {
    std::lock_guard<std::mutex> lock(guard);
    links.publish({ping,rollbacks,depth,stalls,waiting,desync});
}

static launcher::Home front;
static bool at_home=true, choosing=false, wait_release=false, refreshing=false;
static unsigned generation=0;
static bool walk_stage=true;
static CampaignPage library_page{};
static bool library_pending;
static unsigned missing_pads;
struct Pause {
    enum Page { menu, review, settings, confirm } page=menu;
    int owner=-1, row=0, frames=0, send=0;
    bool armed=false, accept=false, exit=false, restart=false;
    bool exit_accepted=false;
    bool active() const { return owner>=0; }
};
static Pause pause_menu;

static std::string pad_notice() {
    return std::string(missing_pads==3?"P1 + P2":missing_pads&1?"P1":"P2")+" disconnected. Reconnect or use keyboard.";
}

static void pause_page(CampaignPage& p) {
    const auto& m=pause_menu;
    if(m.page==Pause::settings && library_page.kind) { p=library_page; return; }
    p.kind=LH_MAIN;
    p.section=30+m.page;
    line(p,0,view.single?"PRACTICE PAUSED":"RUN PAUSED");
    const auto progress="Fight "+std::to_string(view.encounter)+" / "+std::to_string(view.total)+
        "     /     "+std::to_string(view.hearts)+(view.hearts==1?" Heart":" Hearts");
    line(p,1,progress);
    if(m.exit_accepted) {
        line(p,1,m.restart?"RETURNING TO FIGHTER SELECT":"RETURNING HOME");
        p.cursor=-1;
        line(p,15,progress);
        return;
    }
    if(m.page==Pause::review) {
        p.rows=3;
        p.cursor=-1;
        line(p,2,"Cleared"); line(p,3,std::to_string(view.cleared));
        line(p,4,"Team KOs"); line(p,5,std::to_string(view.score.team_kos));
        line(p,6,"Goals met"); line(p,7,std::to_string(view.goals_met));
        if(view.classic) {
            line(p,15,std::string(view.classic->label())+"     /     "+view.classic->stage_label());
            line(p,16,"Seed   "+std::to_string(view.classic->seed));
        }
        line(p,17,inputs[0].pad?"B   Back":"G   Back");
        return;
    }
    if(m.page==Pause::confirm) {
        p.rows=2;
        p.cursor=m.accept;
        line(p,2,"Cancel");
        line(p,4,m.restart?"Restart from Setup":"Quit to Home");
        line(p,15,m.restart?"Start over with the original seed and setup?":"End this Run and return to Home?");
        line(p,16,"Current progress will be lost.");
    } else {
        p.rows=5;
        p.cursor=m.row;
        line(p,2,"Resume"); line(p,4,"Review Run"); line(p,6,"Audio & Display");
        line(p,8,view.single?"Restart Practice":"Restart Run"); line(p,10,"Quit to Home");
        line(p,15,missing_pads?pad_notice():"Paused by P"+std::to_string(m.owner+1));
        line(p,16,m.row==3?"Return to fighter select with the same seed.":"");
    }
    line(p,17,inputs[0].pad?"A   Select      B   Back       Start   Resume":"F   Select      G   Back       P   Resume");
}

static void live_audio() {
    int volume, sounds;
    if(std::rename("/tmp/front/audio","/tmp/front/apply-audio")!=0) return;
    if(std::ifstream("/tmp/front/apply-audio")>>volume>>sounds) {
        host::audio_set_volume(volume);
        room_audio::enabled=bool(sounds);
        std::fprintf(stderr,"continuous: audio %d sounds %d\n",volume,sounds);
    }
    std::remove("/tmp/front/apply-audio");
}
static bool front_active() {
    static const bool requested=std::getenv("COOP_FRONT") && std::getenv("COOP_HOME") && !paired() && !guest();
    return requested && at_home && room_objects::bound;
}

void game_page(CampaignPage* page) {
    if (guest() && !paired()) return;
    std::unique_lock<std::mutex> lock(guard);
    auto& m=pause_menu;
    const bool paused=continuous() && !paired() && in_match && page->paused>0 && page->paused<=2 && !view.walking;
    if(paused && !m.active()) {
        m.owner=page->paused-1;
        std::fprintf(stderr,"continuous: paused by P%d\n",m.owner+1);
    } else if(!paused && m.active() && !m.exit) {
        std::fprintf(stderr,"continuous: resumed\n");
        m={};
    }
    if(m.active()) {
        // A no-contest can outlast the input retry timer. Once VS accepts
        // it, keep the requested destination until tick sees the roster.
        if(m.exit && page->no_contest && !m.exit_accepted) {
            m.exit_accepted=true;
            std::fprintf(stderr,"continuous: exit accepted %s\n",m.restart?"restart":"home");
        }
        ++m.frames;
        pause_page(*page);
    } else if (front_active()) {
        if(refreshing && !std::ifstream("/tmp/front/refresh")) {
            refreshing=false;
            front.engine=false;
        }
        if(!front.engine || (front.records[0].empty() && std::getenv("COOP_SESSION_PIPE"))) {
            std::ifstream file("/tmp/front/career");
            if(file>>front.medals>>front.clears) {
                std::string header;
                std::getline(file,header);
                front.unlocked_skies=1;
                std::istringstream(header)>>front.unlocked_skies;
                for(auto& row:front.records) std::getline(file,row);
            }
            front.engine=true;
        }
        if(front.page==launcher::Page::library && library_page.kind) *page=library_page;
        else main_page(*page,front,inputs[0].pad);
        page->reset_roster=continuous();
    }
    else campaign_page(*page,view,solo(),continuous());
    if(page->kind==LH_FIGHT && view.native) {
        const auto link=links.read();
        line(*page,8,std::string(link.status())+"    "+std::to_string(link.ping)+" ms    "+
             std::to_string(link.rollbacks)+" rollbacks    "+std::to_string(link.depth)+"f peak    "+
             std::to_string(link.stalls)+" stalls");
        page->section=link.desync?2:link.waiting>=6 || !link.ping?1:0;
    }
    if(missing_pads && !m.active()) {
        if(page->kind==LH_FIGHT) { line(*page,8,pad_notice()); page->section=2; }
        else if(page->kind==LH_MAIN) line(*page,16,pad_notice());
        else if(page->kind==LH_SELECT) {
            line(*page,7,missing_pads==3?"Both pads disconnected":missing_pads&1?"P1 disconnected":"P2 disconnected");
            line(*page,8,"Reconnect or use keyboard");
        }
    }
    static int kind=-1,section=-1,age=0,result_age=0;
    static std::string title;
    const char* heading=page->kind==LH_MAIN?page->text[1]:page->text[0];
    if((page->kind==LH_MAIN || page->kind==LH_CHOICE || page->kind==LH_CAREER) && title!=heading) {
        title=heading;
        age=0;
    }
    if(kind!=page->kind || (kind==LH_MAIN && section!=page->section)) {
        // Recap is a held overlay. Returning to the same result must not
        // replay the wipe, count from zero, or restart its unlock sequence.
        if(page->kind==LH_RECAP && kind>=LH_WIN && kind<=LH_OVER) result_age=age;
        bool returning=kind==LH_RECAP && page->kind>=LH_WIN && page->kind<=LH_OVER;
        kind=page->kind;
        section=page->section;
        age=returning?std::max(45,result_age):0;
    }
    page->age=age++;
    page->gamepad=inputs[view.seat==1?1:0].pad;
    // Lock-in motion belongs to a seat. Moving the other hand never replays it.
    static int previous[2]{},locked_at[2]{};
    for(int i=0;i<2;++i) {
        int id=page->kind==LH_SELECT && (page->count&(1<<i))?page->model[i]:0;
        if(id!=previous[i]) { locked_at[i]=page->age; previous[i]=id; }
        if(page->kind==LH_SELECT) page->stats[i]=id?page->age-locked_at[i]:0;
    }
    page->widen=gx::true_widescreen_active()?gx::true_widescreen_factor():1.f;
    page->cue=room_objects::cue.exchange(0);
    if(!room_audio::enabled) page->cue=-page->cue;
    const bool warm=view.game_over && view.total && view.encounter==view.total;
    if(warm || (page->kind>=LH_WIN && page->kind<=LH_OVER))
        for(unsigned i=0;i<view.players();++i) page->model[i]=view.panel.fighter[i]+1;
    if(warm) page->team[0]=page->team[1]=view.true_solo()?1:1+view.panel.team_color%3;
    lock.unlock();
    if(warm) {
        CampaignPage preload{};
        preload.kind=LH_WIN;
        preload.age=-1;
        std::copy_n(page->model,2,preload.model);
        preload.team_costume=page->team_costume;
        preload.outfit=page->outfit;
        std::copy_n(page->team,2,preload.team);
        live_models(&preload);
    } else if((page->kind>=LH_WIN && page->kind<=LH_OVER) || page->kind==LH_MAP || page->kind==LH_TROPHY ||
            page->kind==LH_SELECT || page->kind==LH_RECAP || (page->kind==LH_LOAD && page->players))
        live_models(page);
    else if(page->kind==LH_CHOICE || page->kind==LH_GUIDE) shop_models(*page);
    if (room_objects::page.exchange(page->kind)!=page->kind)
        std::fprintf(stderr,"Last Heart game page %d\n",page->kind);
}

// The parent owns networking. Publish complete commands and read only the
// public room summary. A fresh front can resume after returning from a match.
static bool front_command(const std::string& command) {
    if(std::ifstream("/tmp/front/command")) return false;
    std::ofstream file("/tmp/front/command.tmp");
    file<<command<<'\n';
    file.close();
    return file && std::rename("/tmp/front/command.tmp","/tmp/front/command")==0;
}
static bool front_status() {
    static bool first=true;
    if(!first && front.page!=launcher::Page::room) return false;
    std::ifstream file("/tmp/front/status");
    std::string role,state,code;
    if(!(file>>role)) return false;
    first=false;
    if(role=="closed") {
        if(!std::ifstream("/tmp/front/command")) {
            file>>state;
            const auto code=front.code;
            front.leave();
            front.failed=true;
            front.reason=state=="build"?"Different builds. Update both games.":state=="code"?"Room missing or expired. Check the code.":
                state=="full"?"Room full. Ask for a fresh code.":state=="peer"?"Partner left. Create a fresh room.":
                state=="timeout"?"Connection timed out. Try again.":"Room service unavailable. Check the connection.";
            if(!front.hosting && code.size()==4) {
                front.page=launcher::Page::code;
                front.code=code;
            } else if(front.hosting) {
                front.page=launcher::Page::host;
                front.row=0;
            }
        }
        return false;
    }
    if(role=="idle" || !(file>>state>>code)) return false;
    if(state=="playing") return true;
    const bool was_connected=front.connected;
    front.hosting=role=="host";
    front.page=launcher::Page::room;
    front.connected=state=="lobby";
    front.roomCode=code=="-"?"":code;
    file>>front.hostReady>>front.guestReady>>front.ping>>front.failed;
    std::getline(file>>std::ws,front.roomRules);
    std::string rules;
    if(std::getline(file,rules)) front.roomRules+="\n"+rules;
    if(!was_connected && front.connected) {
        std::fprintf(stderr,"Last Heart room connected\n");
        menu_sound(2);
    }
    return false;
}

// The engine profile worker keeps file IO off the input thread. Older builds
// use the same one-action interface with a desktop worker.
static void library_action(int mask,const char* opening=nullptr) {
    namespace l=launcher;
    std::string action=opening?opening:mask&l::back?"b":mask&l::start?"start":
        mask&l::choose?"a":mask&l::up?"up":mask&l::down?"down":mask&l::left?"left":
        mask&l::right?"right":mask&l::toggle?"x":"y";
#ifndef _WIN32
    if(action=="y" && library_page.section==22) {
        char* clip=SDL_GetClipboardText();
        std::string code=clip?clip:"";
        SDL_free(clip);
        if(code.size()<=64 && code.rfind("LHRUN.",0)==0 &&
           code.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_.")==std::string::npos)
            action="paste "+code;
    }
#endif
    std::ofstream file("/tmp/front/action.tmp");
    file<<(inputs[0].pad?"pad ":"keys ")<<action;
    file.close();
    library_pending=file && std::rename("/tmp/front/action.tmp","/tmp/front/action")==0;
    if(!library_pending) front.page=l::Page::options;
}

static void library_response(std::string& request) {
    std::ifstream file("/tmp/front/panel");
    std::string state;
    if(!(file>>state)) return;
    std::remove("/tmp/front/panel");
    library_pending=false;
    if(state=="play") { request="library"; return; }
    library_page={};
    if(state=="career") { front.page=launcher::Page::career; return; }
    if(state=="paused") { pause_menu.page=Pause::menu; return; }
    if(state=="close") { front.page=launcher::Page::options; return; }
    auto& p=library_page;
    p.kind=LH_MAIN;
    file>>p.rows>>p.cursor;
    p.rows=std::clamp(p.rows,0,5);
    p.section=p.rows?int(launcher::Page::library):22;
    std::string label;
    std::getline(file,label);
    for(int i=0;i<18 && std::getline(file,label);++i) line(p,i,label);
#ifndef _WIN32
    if(state=="copy" && !SDL_SetClipboardText(p.text[15])) line(p,16,"Copied. Return to Custom Run to play this seed.");
#endif
    std::fprintf(stderr,"Last Heart library %s, row %d\n",p.text[1],p.cursor);
}

static void front_input(Buttons b,const bool* keys) {
    namespace l=launcher;
    static std::string request;
    static int delay=0;
    if(choosing) return;
    if(library_pending) library_response(request);
    if(library_pending) return;
    if(request.empty() && front_status()) {
        if(std::getenv("COOP_SESSION_PIPE")) return;
        request="paired";
    }
    if(!request.empty()) {
        if(continuous() && (request=="library" || request.find(' ')!=std::string::npos)) {
            std::ofstream file("/tmp/front/launch.tmp");
            file<<request;
            file.close();
            choosing=file && !std::rename("/tmp/front/launch.tmp","/tmp/front/launch");
            delay=0;
            request.clear();
            return;
        }
        if(++delay<8) return;
        if(auto* file=std::fopen("/tmp/front/request","w")) {
            std::fprintf(file,"%s\n",request.c_str());
            std::fclose(file);
            std::_Exit(87);
        }
        return;
    }
    const bool typing=front.page==l::Page::code;
    static bool held[128]{};
    for(const char* ch=l::Home::alphabet;*ch;++ch) {
        const unsigned k=*ch;
        if(typing && keys[k] && !held[k] && front.code.size()<4) {
            front.reason.clear();
            front.type(k);
            menu_sound(1);
        }
        held[k]=keys[k];
    }
    const int mask=(b.up || keys[VK_UP]?l::up:0)|(b.down || keys[VK_DOWN]?l::down:0)|
        (b.left || keys[VK_LEFT]?l::left:0)|(b.right || keys[VK_RIGHT]?l::right:0)|
        (b.confirm || keys[13]?l::choose:0)|(b.back || keys[27] || (typing && keys[8])?l::back:0)|
        (b.start?l::start:0)|(!typing && b.settings?l::campaign:0)|(!typing && (b.goal || keys['X'])?l::toggle:0);
    if(mask && front.armed) menu_sound(mask&l::back?3:mask&(l::choose|l::start)?2:1);
    if(typing && (mask&l::back)) front.reason.clear();
    const bool quick_start=continuous() && front.page==l::Page::home;
    const char* opening=front.page==l::Page::career?"history":front.page==l::Page::library?nullptr:"open";
    switch(front.step(mask)) {
    case l::Response::library: library_action(mask,opening); break;
    case l::Response::sky:
        if(!refreshing) {
            std::ofstream("/tmp/front/refresh.tmp")<<"sky";
            refreshing=!std::rename("/tmp/front/refresh.tmp","/tmp/front/refresh");
        }
        break;
    case l::Response::connect:
        if(front_command(front.args())) {
            front.page=l::Page::room;
            front.failed=false;
            front.reason.clear();
        }
        break;
    case l::Response::ready: front_command(front.ready()?"cancel":"ready"); break;
    case l::Response::leave:
        if(front_command("leave")) front.leave();
        break;
    case l::Response::full: request="more"; break;
    case l::Response::quit: request="quit"; break;
    case l::Response::play:
        request=front.args();
        if(quick_start) front.return_home(); // Keep Home visible until the roster is ready.
        break;
    default: break;
    }
}

// Drive the original pause routine with synchronized buttons. Only the
// pausing port can unpause. Either teammate can navigate or request it.
static void pause_input(Pad (&players)[2],const bool* keys) {
    namespace l=launcher;
    auto& m=pause_menu;
    int mask=0;
    for(const auto& b:controls) {
        mask|=(b.up?l::up:0)|(b.down?l::down:0)|(b.left?l::left:0)|(b.right?l::right:0)|
            (b.confirm?l::choose:0)|(b.start?l::start:0)|(b.back?l::back:0);
    }
    if(keys[13]) mask|=l::choose;
    if(keys[27]) mask|=l::back;
    if(keys[VK_UP]) mask|=l::up;
    if(keys[VK_DOWN]) mask|=l::down;
    if(keys[VK_LEFT]) mask|=l::left;
    if(keys[VK_RIGHT]) mask|=l::right;
    controls={};
    players[0]=players[1]={};
    if(library_pending) {
        std::string ignored;
        library_response(ignored);
        if(library_pending) return;
    }
    if(m.send) {
        // The native pause timer ignores the first ten ticks. Keep a short
        // pulse, then require a new press if the game rejected the command.
        if(m.exit_accepted) return;
        if(m.frames>=14 && m.send>1) {
            players[m.owner].button=m.exit?0x1160:0x1000;
            --m.send;
            if(m.send==1) m.frames=0;
        } else if(m.send==1 && m.frames>90) {
            m.send=0;
            m.exit=false;
            m.accept=false;
        }
        return;
    }
    if(!mask) { m.armed=true; return; }
    if(!m.armed) return;
    m.armed=false;
    menu_sound(mask&l::back?3:mask&(l::choose|l::start)?2:1);
    if(mask&l::start) {
        m.send=5;
        library_page={};
    } else if(m.page==Pause::settings) library_action(mask);
    else if(m.page==Pause::review) {
        if(mask&(l::choose|l::back)) m.page=Pause::menu;
    } else if(m.page==Pause::confirm) {
        if(mask&(l::up|l::down|l::left|l::right)) m.accept=!m.accept;
        if(mask&l::back || (mask&l::choose && !m.accept)) m.page=Pause::menu;
        else if(mask&l::choose) { m.exit=true; m.send=5; }
    } else if(mask&l::back) m.send=5;
    else if(mask&(l::up|l::down)) m.row=(m.row+(mask&l::up?4:1))%5;
    else if(mask&l::choose) {
        if(!m.row) m.send=5;
        else if(m.row==1) m.page=Pause::review;
        else if(m.row==2) {
            m.page=Pause::settings;
            library_page={};
            library_action(0,"pause");
        } else {
            m.page=Pause::confirm;
            m.accept=false;
            m.restart=m.row==3;
        }
    }
}

void poll(const bool* keys, Pad& out, bool online, bool fight) {
    // Direct entry has no input script waiting on a scene. Read the engine
    // here instead of relying on the script runner to sample the current scene.
    if(continuous()) {
        uint32_t major, minor, frame;
        host::current_scene(&major,&minor,&frame);
        online=major==8;
        fight=minor==2;
    }
    auto& s = shared();
    const bool in_fight = online && fight;
    if (online) write(s.online[guest()], 1u);
    if (!guest() || paired()) {
        // Keep automated navigation silent. Only unmute the visible game.
        if (selector.visible && !online && !read(s.start)) {
            // Native Back leaves Direct. Reopen the same private route on the
            // fallback selector, without ever exposing the online main menu.
            std::fprintf(stderr,"play: native Back to grid\n");
            std::_Exit(86);
        }
        selector.visible=selector.active() && online && !fight && !read(s.start);
        in_match = in_fight;
        in_intro = false;
        if (online && !fight && view.classic && !coop_probe::walking()) {
            // Slippi minor 04 is the game's Classic VS splash. Minor 00 is
            // automated character selection and must stay hidden and quiet.
            uint32_t major, minor, frame;
            host::current_scene(&major,&minor,&frame);
            in_intro = major==8 && minor==4;
        }
        const unsigned previous_pads=unsigned(inputs[0].pad)+2*unsigned(inputs[1].pad);
        const unsigned prior_missing=missing_pads;
        Pad players[2]{};
        if (continuous() && paired()) {
            // The device that readied in Home stays assigned to its owner,
            // including an SDL pad when this console becomes the guest.
            read_controllers(players);
            if(guest()) {
                players[1]=players[0];
                inputs[1]=inputs[0];
                players[0]={};
                inputs[0]={};
            }
        } else if (paired() && room_options().native) {
            const auto seat = unsigned(guest());
            inputs[seat] = {};
            Pad gc[4]{};
            const auto mask = host::gcadapter_poll(gc);
            for (unsigned port=0; port<4; ++port) {
                if (!(mask & (1u << port))) continue;
                players[seat] = gc[port];
                inputs[seat].port = port + 1;
                inputs[seat].pad = true;
                break;
            }
            static unsigned previous = 5;
            if (previous != inputs[seat].port) {
                previous = inputs[seat].port;
                std::fprintf(stderr, "play: local GC port %u\n", previous);
            }
        }
        else if (!paired()) read_controllers(players);
        for (unsigned i=0; i<2; ++i) {
            if ((solo() && i==1) || (paired() && i != unsigned(guest()))) continue;
            auto& p = players[i];
            bool remote = false;
#ifndef _WIN32
            remote = i == 1 && coop_stream::page();
            if (remote) {
                inputs[i] = {};
                inputs[i].remote = true;
                inputs[i].pad = coop_stream::sample(*coop_stream::page(), &p);
                inputs[i].id = inputs[i].pad ? -2 : -1;
            }
#endif
            Pad kb = remote || (front_active() && front.page==launcher::Page::code) ? Pad{} : keyboard(keys,paired()?0:i);
            if (kb.stick_x || kb.stick_y) { p.stick_x=kb.stick_x; p.stick_y=kb.stick_y; }
            if (kb.sub_x || kb.sub_y) { p.sub_x=kb.sub_x; p.sub_y=kb.sub_y; }
            if (kb.trig_l) p.trig_l=kb.trig_l;
            if (kb.trig_r) p.trig_r=kb.trig_r;
            p.button |= kb.button;
            controls[i] = {p.stick_x < -45 || bool(p.button & 1), p.stick_x > 45 || bool(p.button & 2),
                           bool(p.button & 256), bool(p.button & 512), bool(p.button & 1024),
                           p.stick_y > 45 || bool(p.button & 8), p.stick_y < -45 || bool(p.button & 4),
                           bool(p.button & 2048) || ((!i || paired()) && keys['Y']),
                           bool(p.button & 0x1000),p.sub_x < -45,p.sub_x > 45};
            if (view.setup.open || view.setup.releasing()) {
                controls[i].previous_color |= (p.button & 0x40) || p.trig_l>160;
                controls[i].next_color |= (p.button & 0x20) || p.trig_r>160;
            }
            shield[i] = (p.button & 0x60) || p.trig_l>160 || p.trig_r>160;
            inputs[i].active = p.button || std::abs(p.stick_x)>35 || std::abs(p.stick_y)>35 ||
                               std::abs(p.sub_x)>35 || std::abs(p.sub_y)>35 || p.trig_l>60 || p.trig_r>60;
        }
        if(continuous()) {
            if(at_home || pause_menu.active()) live_audio();
            for(unsigned i=0;i<2;++i) {
                const unsigned bit=1u<<i;
                if((solo() && i) || (paired() && i!=unsigned(guest())) || inputs[i].pad || inputs[i].active)
                    missing_pads&=~bit;
                else if(previous_pads & bit) missing_pads|=bit;
            }
        }
        if(front_active()) {
            const int menu=room_objects::page;
            const bool active=menu==LH_MAIN || menu==LH_TROPHY || menu==LH_CAREER;
            host::audio_set_muted(!active);
            if(active) front_input(controls[0],keys);
            controls={};
            // Fallback builds still navigate to the lobby on startup.
            if(online) out={};
            return;
        }
        if(wait_release) {
            wait_release=controls[0].busy() || controls[1].busy();
            controls={};
            if(online) out={};
            return;
        }
        if(continuous() && !paired() && in_fight && !coop_probe::walking()) {
            if(pause_menu.active()) pause_input(players,keys);
            else if(missing_pads & ~prior_missing) players[0].button=0x1000;
        }
        // Observe the local pad without changing the game's button stream.
        // Track held directions through menus so only combat taps count.
        if (solo()) {
            const int frame=in_fight ? coop_probe::partner_combat_frame() : -1;
            commands.update(coop_probe::next_game(),frame,players[0].button);
            write(s.partner_command,commands.packed());
        }
        bool muted=false;
        const auto owner=paired()?unsigned(guest()):0u;
        inspect[owner]=(players[owner].button & 0x10) || keys['Q'];
        if ((solo() || paired()) && inspect[owner] && view.panel.screen==Screen::lobby) {
            controls[owner].left |= keys[VK_LEFT];
            controls[owner].right |= keys[VK_RIGHT];
        }
        if (!solo() && !paired()) inspect[1]=(players[1].button & 0x10) || keys['O'];
        view.rules_hover=selector.visible && over_rules && !view.panel.locked[owner];
        if (view.rules_hover && !view.setup.open && controls[owner].confirm)
            controls[owner].settings=true;
        if (selector.visible && team_select()) {
            team_pad(out,players[owner],owner);
            if (!paired() && !solo()) team_pad(partner,players[1],1);
            if (out.button || partner.button) selector.audible=true;
        } else if (selector.visible) selector.route(out,players[0]);
        const bool roster_audio=selector.visible && (selector.audible || view.setup.open) &&
                                !view.gallery.open && !view.preview.open;
        const auto ending=coop_probe::ending();
        const bool walking=in_fight && coop_probe::walking() && ending==coop_probe::Ending::none;
        const bool audible=in_fight && ending!=coop_probe::Ending::portal &&
                           (!walking || coop_probe::room().started);
        host::audio_set_muted(!audible && !in_intro && !roster_audio);
        static unsigned captured[2]{};
        if (walking) {
            muted=guide.update(controls,inspect,view.total,view.encounter+1,0,view.itinerary.data(),true,
                               {inputs[0].active,inputs[1].active});
        } else guide={};
        for (unsigned i=0; i<2; ++i) {
            if ((solo() && i==1) || (paired() && i!=unsigned(guest()))) continue;
            auto p=muted ? Pad{} : players[i];
            if (walking && view.hearts)
                p.button=coop_probe::room().room_buttons(i,p.button,captured[i]);
            else captured[i]=0;
            uint64_t packed;
            static_assert(offsetof(Pad, analog_a) == sizeof packed);
            std::memcpy(&packed, &p, sizeof packed);
            write(s.pads[i], packed);
        }
    }
    if (in_fight && guest() && coop_probe::pro_partner_active()) {
        coop_probe::partner_input(out,read(s.partner_command));
    } else if (in_fight && (!assist() || coop_probe::walking())) {
        const auto packed = read(s.pads[guest()]);
        out = {};
        std::memcpy(&out, &packed, sizeof packed);
    }
}

// Local shared memory must carry all five shop choices under the same ballot.
constexpr unsigned vote_stride=8;
static_assert(Market::reroll<vote_stride);
int vote(unsigned player, unsigned ballot) {
    const unsigned v = read(shared().votes[player]);
    return v/vote_stride==ballot ? int(v%vote_stride) : -1;
}

// Called on the visible seat before replacing the previous panel and bag.
// Only the agreed purchase changes the inventory, never a pending vote.
static void combat_sounds(const Run& run,Screen next) {
    if (!enabled() || !run.classic()) return;
    if (run.mode()==Mode::roguelike && run.phase()==Phase::rest) {
        const auto& prior=view.journey.inventory;
        const auto& bag=run.journey().inventory;
        if (bag.next_tonic!=Tonic::none && bag.next_tonic!=prior.next_tonic)
            room_audio::play(room_audio::tonic);
        if (bag.owned!=prior.owned && !bag.new_synergies(prior).empty())
            room_audio::play(room_audio::synergy);
    }
    // One fanfare for the whole board, including any new career unlocks.
    if (next==Screen::victory && view.panel.screen!=next && !run.single())
        room_audio::play(room_audio::victory_mvp);
    if (next==Screen::loading && run.phase()==Phase::fight) {
        // Loading also covers the Sanctuary. Key the VS alert to the
        // attempt so an intro redraw stays quiet but a continue can ring.
        static EncounterId alerted{};
        const auto id=run.id();
        const auto twist=run.upcoming().twist;
        if ((twist==Twist::blitz || twist==Twist::hyper) &&
            (id.run!=alerted.run || id.encounter!=alerted.encounter)) {
            alerted=id;
            room_audio::play(room_audio::twist_alert);
        }
    }
}

static void reset_lobby(unsigned games) {
    auto& s=shared();
    write(s.start,0u);
    write(s.continued,0u);
    write(s.challenge,0u);
    for(int i=0;i<2;++i) {
        write(s.votes[i],0u);
        write(s.pads[i],uint64_t(0));
        released[i]=touched[i]=false;
        held[i]=true;
    }
    write(s.partner_command,uint64_t(0));
    write(s.pro_partner,0u);
    offset=games;
    coop_probe::reset_local_rounds();
    pause_menu={}; missing_pads=0;
    selector={}; team={}; commands={}; partner={}; reset_partner=0;
    guide={}; controls={}; inputs={}; inspect={}; shield={};
    over_rules=false;
    wait_release=true;
    ++generation;
}

// Run on the simulation thread, under the same lock as the roster controls.
// The second seat receives the final configuration at Ready, after rule edits.
static void choose_run(unsigned games,Run& run) {
    if(!choosing) return;
    std::ifstream file("/tmp/front/route");
    if(!file) return;
    choosing=false;
    std::remove("/tmp/front/route");
    unsigned fight,cpu,level,mask,walk;
    std::string spec,kind,roster,partner_type,preset;
    if(!(file>>spec>>fight>>kind>>roster>>cpu>>level>>partner_type>>preset>>mask>>walk)) {
        front.failed=true;
        std::fprintf(stderr,"continuous: invalid selection\n");
        return;
    }
    auto c=Classic::parse(spec);
    reset_lobby(games);
    local_solo=kind=="solo";
    room_options().game_select=c.true_solo() || roster=="doubles";
    walk_stage=walk;
    coop_probe::set_walk(walk_stage);
    run=fight ? Run::single_fight(c,fight) : Run(c);
    view=View{};
    view.setup.models=model_pack();
    view.setup.bosses=coop_probe::bosses_enabled();
    for(unsigned i=0;i<std::size(Setup::preset_ids);++i)
        if(preset==Setup::preset_ids[i]) view.setup.applied=Setup::Preset(i);
    view.setup.dormant_mask=uint8_t(mask);
    view.panel.fighter[1]=cpu;
    view.setup.saved_level=level;
    view.setup.saved_pro=solo() && partner_type=="pro" && view.setup.can_train(cpu);
    char bar;
    unsigned medals,clears;
    if(file>>medals>>bar>>clears>>bar) {
        room_options().career.emplace(medals,clears);
        std::getline(file,room_options().best);
    }
    at_home=false;
    std::fprintf(stderr,"continuous: roster %s %u seed %u practice %u\n",kind.c_str(),c.length,c.seed,fight);
}

static void return_home(unsigned games) {
    reset_lobby(games);
    view=View{};
    local_solo=true;
    front.return_home();
    library_page={};
    at_home=true;
    // Refresh the summary even if the player
    // goes straight to the collection after finishing a Run.
    refreshing=bool(std::ofstream("/tmp/front/refresh"));
    publish_view();
    std::fprintf(stderr,"continuous: home\n");
}

// Called on the simulation thread before Arena reads room traffic. Return
// -1 to keep the current links, 0/1 for local, 2/3 for remote, 4 to park.
int session_change(Run& run) {
    if(!continuous()) return -1;
    const bool hidden=room_options().guest;
    static bool remote=false;
    const bool requested=std::getenv("COOP_SESSION_PIPE") && std::ifstream("/tmp/front/online").good();
    // A no-contest has no winner. Arena keeps its game number and cached
    // opponent plan in that case. Retire both local links before reusing it.
    static unsigned retired=0;
    if(!remote && !requested && read(shared().abandoned)!=retired) {
        uint32_t major,minor,frame;
        host::current_scene(&major,&minor,&frame);
        if(major!=8 || minor!=0) return -1;
        retired=read(shared().abandoned);
        coop_probe::reset_local_rounds();
        offset=0;
        std::fprintf(stderr,"continuous: retired local match seat %d\n",int(hidden));
        return hidden?1:0;
    }
    if(remote==requested) return -1;
    std::lock_guard<std::mutex> lock(guard);
    if(in_match) return -1;
    if(hidden) {
        remote=requested;
        coop_probe::reset_local_rounds();
        return remote?4:1;
    }
    int seat=0,walk=0,tier=-1,heavy=-1;
    std::string spec;
    if(requested && !(std::ifstream("/tmp/front/online")>>seat>>spec>>walk>>tier>>heavy)) return -1;
    remote=requested;
    peer={};
    sent_menu.clear();
    coop_probe::room_tier=tier;
    coop_probe::room_heavy=heavy;
    remote_seat=remote?seat:-1;
    room_options().native=remote;
    room_options().game_select=true;
    if(remote) {
        shared()={};
        reset_lobby(0);
        local_solo=false;
        coop_probe::set_walk(walk);
        run=Run(Classic::parse(spec));
        view=View{};
        view.setup.models=model_pack();
        view.setup.bosses=coop_probe::bosses_enabled();
        at_home=false;
        front.connected=false;
        std::fprintf(stderr,"continuous: online seat %d seed %u\n",seat,run.classic()->seed);
        return 2+seat;
    }
    return_home(0);
    front.page=launcher::Page::room;
    front.row=0;
    std::fprintf(stderr,"continuous: lobby restored\n");
    return 0;
}

bool tick(unsigned seat, unsigned games, uint8_t& fighter, Run& run, const Score& score, const Send& send) {
    auto& s = shared();
    auto id = run.id();
    if (!seat || paired()) {
        std::lock_guard<std::mutex> lock(guard);
        if(pause_menu.exit && !in_match && !in_intro) {
            const bool restart=pause_menu.restart;
            write(s.abandoned,read(s.abandoned)+1u);
            return_home(0);
            if(restart) {
                std::ofstream("/tmp/front/launch.tmp")<<"restart";
                choosing=!std::rename("/tmp/front/launch.tmp","/tmp/front/launch");
            }
        }
        if(continuous() && at_home) {
            choose_run(games,run);
            if(at_home) return false;
            // Publish a complete roster in this tick. An empty view would
            // reveal the underlying game for one frame between pages.
            id=run.id();
            selector.visible=selector.active() && read(s.online[0]) && !in_match;
        }
        auto& menu = view.panel;
        const auto phase = run.phase();
        Screen next = menu.screen;
        if (run.classic() && !run.single() && !assist() && !inputs[1].remote) {
            if (!view.awards) view.awards=room_options().career;
            if (view.awards) {
                if (const auto won=view.awards->update(run,menu.fighter,solo()))
                    std::fprintf(stderr,"trophies: first award %u after fight %u\n",won,run.number());
            }
        }
        view.departures = coop_probe::confirmed_departures();
        view.walking = coop_probe::walking();
        if(assist() && !paired() && std::getenv("COOP_TEST_STRIKE")) view.sky.look=Sky::aurora;
        room_objects::sky.store(unsigned(view.sky.look));
        view.guide=guide;
        tracking_rest.store(view.walking,std::memory_order_relaxed);
        if (view.walking) {
            view.portal=coop_probe::room();
            view.opening=view.portal.preview(run);
        } else {
            view.opening.reset();
        }
        // A report can arrive while VS still draws Game! Keep its final
        // frames for combat only. A portal has no winner or results menu.
        const auto ending=coop_probe::ending();
        view.game_over=in_match && ending==coop_probe::Ending::combat && phase!=Phase::interrupted;
        view.intro=in_intro && phase==Phase::fight;
        if (view.game_over) next = Screen::fight;
        else if (phase==Phase::interrupted) next = Screen::interrupted;
        else if (in_match && ending==coop_probe::Ending::portal) next = Screen::loading;
        else if (view.walking) next = in_match && view.portal.started ? Screen::fight : Screen::loading;
        else if (run.decision()!=Decision::none) next = Screen::decision;
        else if (phase == Phase::rest) next = Screen::rest;
        else if (phase == Phase::victory) next = Screen::victory;
        else if (phase == Phase::defeat) next = Screen::defeat;
        else if (read(s.start)) next = in_match ? Screen::fight : Screen::loading;
        const unsigned ballot = next == Screen::rest || next==Screen::decision ? run.ballot() :
                                next == Screen::defeat && run.classic() ? id.encounter : 0;
        if (menu.screen != next || menu.ballot != ballot)
            std::fprintf(stderr, "play: screen %u ballot %u\n", unsigned(next), ballot);
        if (next == Screen::loading) links.publish({});
        combat_sounds(run,next);
        menu.enter(next, ballot, run.initial_selection());
        const bool game_lobby=selector.active() && next==Screen::lobby;
        view.game_select=game_lobby;
        view.roster_visible=selector.visible;
        if (game_lobby && !selector.visible) controls={};
        auto input = controls;
        if (run.single()) for (auto& buttons : input) buttons.goal = false;
        if (run.classic() && !run.single() && next==Screen::lobby && !view.setup.open && !view.setup.releasing()) {
            // Keep one guide in charge through release. Neither Z nor a
            // trigger is a menu button, so check the other shortcut too.
            const bool gallery=!view.preview.blocking() &&
                view.gallery.browse(input,inspect,shield);
            if (gallery || (run.number()==1 &&
                view.preview.update(input,shield,run.size(),1,1,run.itinerary().data(),false,inspect)))
                input={};
        } else {
            view.gallery={};
            view.preview={};
        }
        if (next==Screen::decision) {
            // Browsing is local. Consume the release too, so a map shortcut
            // cannot lock in a purchase underneath the guide.
            const auto home=run.mode()==Mode::roguelike ? 0u : run.upcoming_number();
            if (view.pack.update(input,inspect,run.size(),run.upcoming_number(),home,run.itinerary().data()))
                input={};
        } else view.pack={};
        if (view.awards && next==Screen::lobby) {
            const auto& path=room_options().sky;
            view.sky.update(path ? path->c_str() : nullptr,*view.awards,
                            view.gallery.open && !view.gallery.wall,controls[view.gallery.owner].goal);
        }
        if (run.classic() && !run.single() && (next==Screen::victory || next==Screen::defeat)) {
            if (view.review.rows.empty()) view.review=run.review();
            const auto pages=view.review.pages();
            const bool browsing=view.recap.open;
            if (view.recap.update(input,inspect,pages,pages)) input={};
            if (view.recap.open && !browsing) view.recap.fight=pages;
            if (view.recap.open && !view.recap.fight) view.recap.fight=1;
        } else {
            view.recap={};
            view.review={};
            view.review.sweep_loss=run.review().sweep_loss;
        }
        if (assist() && next == Screen::lobby) {
            for (auto& buttons : input) buttons.left = buttons.right = false;
        }
        // In separate windows, locking is final. This prevents crossing
        // ready/cancel messages from launching a fight on only one machine.
        if (paired() && (next!=Screen::lobby || menu.locked[seat])) input[seat].back = false;
        if (next == Screen::lobby && !view.setup.releasing() && !(view.setup.open && view.setup.centering))
            for (unsigned i=0; i<2; ++i) scroll(input[i], i);
        Action action = Action::pass;
        view.from_launcher = room_options().from_launcher && !(room_objects::bound && std::getenv("COOP_HOME") && !paired());
        const bool review_rules=next==Screen::lobby && (paired() || view.from_launcher) && !menu.locked[seat];
        if (run.classic() && (!paired() || review_rules) && !assist() && !inputs[1].remote) {
            const bool was_open=view.setup.open;
            const auto edits=view.setup.edits;
            auto editor=input[seat];
            action = view.setup.update(editor, menu, *run.classic(), solo(),
                                       run.single() ? run.number() : 0,review_rules);
            if (view.setup.open && (!was_open || edits!=view.setup.edits))
                view.rules_summary=rules_preview(view.setup);
            if (game_lobby && was_open!=view.setup.open)
                std::fprintf(stderr,"play: rules %s seed %u seat %u\n",
                    view.setup.open ? (review_rules?"review":"open") : action==Action::apply?"apply":"close",
                    view.setup.draft.seed,seat);
            bool relaunch=false;
            if (action == Action::apply) {
                relaunch=room_options().rules &&
                    (run.true_solo()!=view.setup.draft.true_solo() || run.mode()!=view.setup.draft.mode || run.single()!=bool(view.setup.fight));
                run = view.setup.planned_run();
                if (run.single()) view.awards.reset();
                const auto& config = *run.classic();
                const auto level=view.setup.saved_pro ? "Pro" : std::to_string(view.setup.saved_level);
                std::fprintf(stderr,"play: settings %u %s %s %s %s partner %u level %s %s %s %s\n",
                    config.length, config.label(), config.stage_label(), config.ai_label(),
                    config.items_label(), menu.fighter[1], level.c_str(), config.lineup_label(), config.goals_label(), config.finale_label());
            }
            if(continuous() && action==Action::reselect) {
                if(paired()) std::ofstream("/tmp/front/ended");
                else return_home(games);
                return false;
            }
            if(continuous() && relaunch) {
                relaunch=false;
                room_options().game_select=true;
            }
            if (action == Action::reselect || relaunch) {
                // Start a fresh room when switching between full Runs and Practice.
                // Only the former register a career before either seat writes output.
                if (const auto& path=room_options().rules) {
                    if (auto file=std::fopen(path->c_str(),"w")) {
                        const auto& config=*run.classic();
                        const auto tab=view.setup.active_preset(config);
                        const auto mask=view.setup.dormant_mask.value_or(config.twist_mask);
                        std::fprintf(file,"%s %u %u %u %s %s %u\n",config.settings().c_str(),
                            run.single()?run.number():0,menu.fighter[1],view.setup.saved_level,
                            config.true_solo()?"none":view.setup.saved_pro?"pro":"cpu",Setup::preset_ids[unsigned(tab)].data(),unsigned(mask));
                        std::fclose(file);
                    }
                }
                std::fprintf(stderr, "play: return to character select\n");
                std::_Exit(85);
            }
        }
        static MenuReturn back;
        static const bool app_menu=std::getenv("COOP_APP_MENU") && !paired() && !guest() && !assist();
        const bool room_menu=std::getenv("COOP_HOME") && paired() && room_options().native;
        if (app_menu || room_menu) {
            bool idle=run.classic() && (room_menu || !inputs[1].remote) && action==Action::pass &&
                (!game_lobby || team_select() || std::getenv("COOP_HOME")) && !inspect[0] && !inspect[1] && !shield[0] && !shield[1];
            for (unsigned i=0;i<2;++i) {
                const auto& old=view.inputs[i];
                if (inputs[i].port!=old.port || inputs[i].id!=old.id) idle=false;
            }
            if (back.update(view,controls,idle,MenuReturn::Clock::now(),room_menu)) {
                if(continuous()) {
                    back={};
                    if(paired()) {
                        std::ofstream("/tmp/front/ended");
                        return false;
                    }
                    return_home(games);
                    return false;
                }
                if (room_menu) std::_Exit(0);
                std::fprintf(stderr,"play: return to campaign menu\n");
                std::_Exit(87);
            }
        }
        const auto prior_ready=menu.locked;
        const auto prior_selection=menu.selection;
        if (action == Action::pass) {
            if (run.classic() && !assist() && next==Screen::lobby)
                for (auto& b:input) b.select=true;
            const Run* sanctuary = run.classic() && (next==Screen::rest || next==Screen::decision) ? &run : nullptr;
            if (game_lobby && team_select()) team_update(menu,input);
            else if (game_lobby) selector.update(menu,input[0]);
            else if (solo()) menu.update_solo(input[0], run.hearts() > 0, sanctuary,run.true_solo());
            else menu.update(input, run.hearts() > 0, sanctuary);
        }
        if (next==Screen::decision) {
            if (const int cue=decision_sound(prior_ready,menu,prior_selection,paired()?int(seat):-1))
                menu_sound(cue);
        }
        if (const int cue=result_sound(prior_ready,menu,paired()?int(seat):-1))
            menu_sound(cue);
        for (unsigned i=0; i<2; ++i) {
            const auto& old = view.inputs[i];
            if (next == Screen::lobby && old.pad &&
                (inputs[i].port != old.port || inputs[i].id != old.id)) {
                if (!game_lobby || !team_select()) menu.locked[i] = menu.placed[i] = false;
                else if (!paired() || !menu.locked[i]) {
                    // The game still owns the physical coin. Block Start until
                    // its owner lifts it with the replacement pad or keyboard.
                    view.reconnect[i]=menu.placed[i];
                    if (!paired()) menu.locked={};
                }
            }
        }
        // The final Start can enter loading before the next render. Only
        // local lock changes count, before applying incoming peer picks.
        if (next==Screen::lobby && !assist() && prior_ready!=menu.locked) {
            for (unsigned i=0;i<2;++i) {
                if ((paired() && i!=seat) || prior_ready[i]==menu.locked[i]) continue;
                room_audio::play(menu.locked[i] ? room_audio::ready : room_audio::cancel);
                break;
            }
        }
        if (game_lobby) for (unsigned i=0;i<2;++i) held[i]=controls[i].start;
        if (game_lobby) selector.held_start=controls[0].start;
        if (solo() && next == Screen::lobby) {
            static unsigned previous = 5;
            if (previous != inputs[0].port) {
                previous = inputs[0].port;
                if (run.true_solo())
                    std::fprintf(stderr,"solo: P1 GC port %u, no partner\n",previous);
                else if (view.setup.saved_pro)
                    std::fprintf(stderr, "solo: P1 GC port %u, Pro partner %u\n",previous,menu.fighter[1]);
                else
                    std::fprintf(stderr, "solo: P1 GC port %u, CPU level %u\n", previous, view.setup.saved_level);
            }
        }
        view.seat = paired() ? int(seat) : -1;
        view.inputs = inputs;
        view.practice = assist();
        view.single = run.single();
        view.native = room_options().native;
        view.score = score;
        const bool enraged=coop_probe::enraged();
        if (enraged && !view.enraged) room_audio::play(room_audio::enrage);
        view.enraged = enraged;
        view.enrage_banner = coop_probe::enrage_banner();
        view.partner_banner = next==Screen::fight && coop_probe::pro_partner_active() ?
            commands.banner() : std::nullopt;
        view.rivals = next==Screen::fight && !view.walking ? coop_probe::rival_stocks() : std::nullopt;
        view.objective = run.objective();
        view.hearts = run.hearts();
        view.challenge = run.challenge();
        view.meter = next==Screen::fight && !view.walking ? coop_probe::goal_progress() : GoalProgress{};
        view.goals_met = run.goals_met();
        view.prize = phase==Phase::rest ? run.review().rows.back().prize : Prize{};
        view.review_goal_met = run.single() && phase==Phase::victory && run.review().rows.back().bonus;
        view.goals_played = run.goals_played();
        view.goal_result = run.goal_result();
        view.encounter = run.number();
        view.total = run.size();
        view.cleared = run.cleared();
        view.attempts = id.encounter;
        view.revote = run.revote();
        view.can_continue = run.can_continue();
        view.continues = run.continues();
        view.classic = run.classic();
        view.upcoming = run.upcoming();
        if (branching(run.mode())) view.journey=run.journey();
        else view.journey.inventory={};
        if (run.classic() && (next==Screen::rest || next==Screen::decision || view.walking || view.preview.open || view.recap.open)) {
            const auto& plan = run.itinerary();
            std::copy(plan.begin(),plan.end(),view.itinerary.begin());
        }
        for (unsigned i=0; i<2; ++i) {
            view.damage[i] = run.damage(Player(i));
            if ((!paired() || i==seat) && next == Screen::rest && menu.locked[i])
                write(s.votes[i], ballot*vote_stride+unsigned(menu.choice[i]));
            // Published picks are final. On a couch a single Ready is
            // still editable. Private invites send each pick immediately.
            if (next==Screen::decision && menu.locked[i] && (paired() ? i==seat : menu.both()))
                write(s.votes[i],ballot*vote_stride+menu.selection[i]);
        }
        bool waiting=false;
        if (paired() && next != Screen::fight && next != Screen::loading) {
            auto& sent=sent_menu;
            const auto local = describe(menu,seat,id.run,read(s.online[seat]));
            if (sent != local) {
                if (send(local)) sent = local;
                else waiting=true;
            }
            if (!waiting) {
                const bool arrived = peer.apply(menu,seat,id.run);
                if (next == Screen::lobby) {
                    waiting=!arrived || !read(s.online[seat]);
                    if (!waiting) write(s.online[1-seat],1u);
                }
            }
        }
        // Publish even while waiting for the peer's first lobby packet.
        publish_view();
        if (waiting) return false;
        if (menu.both() && next == Screen::lobby) {
            for (unsigned i=0; i<2; ++i) write(s.fighters[i],menu.fighter[i]);
            write(s.team_color,menu.team_color);
            write(s.costume_steps,unsigned(menu.costume_steps));
            if (!paired() && run.classic()) {
                const auto& c = *run.classic();
                write(s.level, view.setup.saved_level);
                write(s.pro_partner, unsigned(view.setup.saved_pro));
                write(s.fight,run.single() ? run.number() : 0u);
                write(s.seed, c.seed);
                write(s.solo,unsigned(solo()));
                write(s.walk,unsigned(walk_stage));
                write(s.epoch,generation);
                write(s.length, c.length);
                write(s.difficulty, unsigned(c.difficulty));
                write(s.stages, unsigned(c.stages));
                write(s.ai, unsigned(c.ai));
                write(s.items, unsigned(c.items));
                write(s.lineup, unsigned(c.lineup));
                write(s.goals, unsigned(c.goals));
                write(s.finale, unsigned(c.finale));
                write(s.mode, unsigned(c.mode));
                write(s.special, unsigned(c.special));
                write(s.twist_mask, unsigned(c.twist_mask));
                write(s.friendly_fire, unsigned(c.friendly_fire));
                write(s.launch, unsigned(c.launch));
                write(s.boss_mode, unsigned(c.boss_mode));
                write(s.pro_speed, unsigned(c.pro_speed));
                write(s.solo_format,unsigned(c.solo_format));
            }
            write(s.challenge, unsigned(menu.challenge()));
            write(s.start, 1u);
        }
        if (menu.both() && (next == Screen::victory || next == Screen::defeat)
            && games == offset + id.encounter && read(s.start) == id.run) {
            write(s.votes[0],0u);
            write(s.votes[1],0u);
            if (run.can_continue()) write(s.continued, games);
            else write(s.start, unsigned(id.run+1));
        }
    }
    unsigned start = read(s.start);
    if (!start || !read(s.online[0]) || !read(s.online[1])) return false;
    // The visible client publishes the settings before the start flag.
    // Only the hidden local seat needs to rebuild the route, exactly once.
    static bool configured = false;
    if(continuous() && !paired() && seat && generation!=read(s.epoch)) {
        generation=read(s.epoch);
        configured=false;
        offset=games;
        local_solo=bool(read(s.solo));
        coop_probe::set_walk(read(s.walk));
        coop_probe::reset_local_rounds();
    }
    if (!configured && seat && !paired() && !assist() && run.classic()) {
        const Classic config{read(s.length), Difficulty(read(s.difficulty)), read(s.seed),
                          StagePool(read(s.stages)), AIStyle(read(s.ai)), Items(read(s.items)),
                          Lineup(read(s.lineup)), Goals(read(s.goals)), Finale(read(s.finale)), Mode(read(s.mode)),
                          SpecialFreq(read(s.special)), uint8_t(read(s.twist_mask)),
                          bool(read(s.friendly_fire)), Launch(read(s.launch)),
                          BossMode(read(s.boss_mode)), ProSpeed(read(s.pro_speed)),SoloFormat(read(s.solo_format))};
        // The lobby can override the launch choice in either direction.
        const auto fight=read(s.fight);
        run = fight ? Run::single_fight(config,fight) : Run(config);
        configured = true;
    }
    if (read(s.challenge) && run.objective() == Objective::off) {
        run.enable_survival();
        std::fprintf(stderr, "play: Clean Sweep enabled on seat %u\n", seat);
    }
    fighter = uint8_t(read(s.fighters[seat]));
    if (run.can_continue() && games == offset + id.encounter && read(s.continued) == games) {
        run.resume();
        std::fprintf(stderr,"play: continue fight %u after game %u\n",run.number(),games);
    }
    if (start > id.run && (run.phase() == Phase::victory || run.phase() == Phase::defeat)
        && games == offset + id.encounter) {
        offset = games;
        run.restart();
        std::fprintf(stderr, "play: retry after game %u\n",games);
    }
    return true;
}
}

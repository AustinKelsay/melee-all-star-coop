// Integration check for the two local input streams, with no physical devices.
#include "play.hpp"
#include "cues.hpp"
#include "room_objects.hpp"
#include "../abi/mu_lobby_wire.h"
#include "scan.hpp"
#include "view.hpp"
#include "sweep_prompt.hpp"
#include "probe.hpp"
#include "stream.hpp"
#include "host.h"
#include <SDL.h>
#include <array>
#include <cassert>
#include <cstdlib>
#include <cstdio>
#include <future>

// This harness plays both processes and several careers in one address space.
static void switch_guest(bool guest) {
    if (guest) setenv("COOP_GUEST","1",1);
    else unsetenv("COOP_GUEST");
    local_play::room_options()=local_play::RoomOptions{};
}

static host::PadState simulated{};
static bool connected=true;
static int coin=-1;
static std::array<unsigned,4> menu_sounds{};
namespace slippi::arena {
bool css_hand(float*,float*) { return false; }
bool css_pick(uint8_t* fighter, uint8_t* color) {
    if (coin<0) return false;
    *fighter=coin;
    *color=0;
    return true;
}
}
static bool effects_muted = false;
static unsigned minor_scene=0;
namespace host {
void current_scene(uint32_t* major,uint32_t* minor,uint32_t* frame) {
    *major=8;
    *minor=minor_scene;
    *frame=0;
}
}
void local_play::menu_sound(int kind) {
    assert(kind==2 || kind==3 || (kind==1 && (std::getenv("COOP_TEST_COUCH_READY") ||
                                             std::getenv("COOP_TEST_SOLO_ROGUELIKE"))));
    ++menu_sounds[unsigned(kind)];
}
namespace host {
void audio_set_volume(int) {}
void audio_set_muted(bool muted) { effects_muted = muted; }
uint32_t gcadapter_poll(PadState* pad) {
    if (std::getenv("COOP_SOLO")) {
        pad[3] = simulated;
        return 8;
    }
    if (!std::getenv("COOP_NATIVE") || !connected) return 0;
    if (std::getenv("COOP_TEAM_SELECT")) {
        pad[3]=simulated;
        return 8;
    }
    pad[3].stick_y = -73;
    pad[3].button = 512;
    return 8;
}
}

// Start is already locked in the Solo window. Drive real purchases and
// attempt IDs, draining the device separately on the edge and held ticks.
static void combat_sounds() {
    using namespace campaign;
    Classic cfg{25,Difficulty::easy,1};
    cfg.mode=Mode::roguelike;
    cfg.special=SpecialFreq::frequent;
    cfg.twist_mask=twist_bit(Twist::blitz)|twist_bit(Twist::hyper);
    Run run(cfg);
    uint8_t fighter=0;
    auto tick=[&](bool playing=false) {
        bool keys[256]{};
        host::PadState pad{};
        local_play::poll(keys,pad,true,playing);
        local_play::tick(0,0,fighter,run,{});
    };
    auto edge=[&](room_audio::Cue cue) {
        tick();
        expect_cues({cue});
        tick();
        expect_cues({});
    };
    auto choose=[&](unsigned index) {
        assert(run.can_choose(index));
        run.choose(run.id(),run.ballot(),Player::a,index);
        edge(room_audio::none); // One vote cannot arm a tonic or unlock a synergy.
        run.choose(run.id(),run.ballot(),Player::b,index);
    };
    room_audio::device.mix<float>(nullptr,0,0,32000);
    for (unsigned n=1;n<=cfg.length;++n) {
        const auto twist=run.upcoming().twist;
        const bool alert=twist==Twist::blitz || twist==Twist::hyper;
        edge(alert?room_audio::twist_alert:room_audio::none);
        assert(local_play::snapshot().panel.screen==Screen::loading);
        if (n==3) {
            assert(alert);
            tick(true);
            edge(room_audio::none); // Re-entering loading is still the same attempt.
            run.finish(run.id(),{Player::a,{}},{Player::b,{}});
            edge(room_audio::none);
            run.resume();
            edge(room_audio::twist_alert);
        }
        run.finish(run.id(),{Player::a,0},{Player::b,0},300);
        if (n==cfg.length) {
            edge(room_audio::victory_mvp);
            assert(local_play::snapshot().panel.screen==Screen::victory);
            break;
        }
        edge(room_audio::none);
        if (run.decision()==Decision::fork) {
            choose(0);
            edge(room_audio::none);
            // Titan, Glass, Fang, Metal, Giant, Wind. Save at other shops.
            choose(n==3 || n==7 || n==9 ? 1 : n==15 || n==19 || n==21 ? 0 : Market::save);
            edge(n==7 || n==21 ? room_audio::synergy :
                 n==15 || n==19 ? room_audio::tonic : room_audio::none);
        }
        for (auto p:{Player::a,Player::b}) run.confirm(run.id(),run.ballot(),p,Choice::save);
    }
    const auto& bag=run.journey().inventory;
    assert(bag.juggernaut() && bag.last_stand());
    for (bool rush:{false,true}) {
        run=Run(Classic{13,Difficulty::easy,rush?127u:14u,StagePool::curated,AIStyle::vanilla,
                        Items::curated,Lineup::captains,Goals::teamwork,Finale::boss,Mode::roguelike});
        const unsigned complete=rush?5:3;
        for (unsigned n=1;n<=complete;++n) {
            run.finish(run.id(),{Player::a,0},{Player::b,0},600);
            edge(room_audio::none);
            if (run.decision()==Decision::fork) {
                choose(0);
                edge(room_audio::none);
                if (n==1) choose(rush?2:0);
                else if (n==complete) choose(rush?1:2);
                else choose(Market::save);
                edge(n==complete?room_audio::synergy:room_audio::none);
            }
            for (auto p:{Player::a,Player::b}) run.confirm(run.id(),run.ballot(),p,Choice::save);
        }
        assert(rush ? run.journey().inventory.blood_rush() : run.journey().inventory.golden_age());
    }
    // Even with every medal and finale already owned, a fresh Solo clear
    // gets one victory cue and credits only the human fighter.
    setenv("COOP_TROPHIES","511",1);
    local_play::room_options()=local_play::RoomOptions{};
    run=Run(Classic{7,Difficulty::easy,42});
    edge(room_audio::none);
    for (unsigned n=1;n<=run.size();++n) {
        run.finish(run.id(),{Player::a,0},{Player::b,0},300);
        if (n<run.size()) for (auto p:{Player::a,Player::b}) run.confirm(run.id(),run.ballot(),p,Choice::save);
    }
    edge(room_audio::victory_mvp);
    const auto victory=local_play::snapshot();
    assert(victory.awards && !victory.awards->fresh());
    assert(victory.awards->new_fighters()==(1u<<victory.panel.fighter[0]));
    std::puts("PASS confirmed tonic, all four synergies, twist, retry and victory cues once per transition");
}

int main() {
    if (std::getenv("COOP_CONTINUOUS")) {
        assert(SDL_Init(SDL_INIT_GAMECONTROLLER)==0);
        auto attach=[] {
            assert(SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER,
                SDL_CONTROLLER_AXIS_MAX,SDL_CONTROLLER_BUTTON_MAX,0)==0);
            SDL_GameControllerUpdate();
        };
        attach();
        minor_scene=2;
        bool keys[256]{};
        host::PadState out{};
        auto sample=[&] {
            SDL_GameControllerUpdate();
            local_play::poll(keys,out,true,true);
        };
        sample();
        assert(SDL_JoystickDetachVirtual(0)==0);
        sample();
        assert(out.button==0x1000);
        CampaignPage page{};
        page.paused=1;
        local_play::game_page(&page);
        assert(page.kind==LH_MAIN && std::string(page.text[15]).find("P1 disconnected")==0);
        sample();
        assert(!out.button);
        attach();
        sample();
        page={};
        page.paused=1;
        local_play::game_page(&page);
        assert(std::string(page.text[15])=="Paused by P1" && !out.button);
        std::puts("PASS local pad loss requests pause once and waits for explicit resume");
        return 0;
    }
    if (std::getenv("COOP_WALK")) {
        if (std::getenv("COOP_TEST_COUCH_GUIDE")) {
            assert(SDL_Init(SDL_INIT_GAMECONTROLLER)==0);
            SDL_Joystick* pads[2]{};
            for (int i=0;i<2;++i) {
                const auto id=SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER,
                    SDL_CONTROLLER_AXIS_MAX,SDL_CONTROLLER_BUTTON_MAX,0);
                assert(id==i && SDL_IsGameController(i));
                pads[i]=SDL_JoystickOpen(id);
                assert(pads[i]);
            }
            uint8_t fighter=0;
            bool keys[256]{};
            host::PadState out{};
            auto sample=[&](unsigned scene=2) {
                minor_scene=scene;
                SDL_GameControllerUpdate();
                local_play::poll(keys,out,true,scene==2);
                coop_probe::menu_tick(0,1,fighter,{});
                return local_play::snapshot();
            };
            auto button=[&](unsigned seat,SDL_GameControllerButton key,bool down) {
                assert(SDL_JoystickSetVirtualButton(pads[seat],key,down)==0);
            };
            auto axis=[&](unsigned seat,SDL_GameControllerAxis key,int value) {
                assert(SDL_JoystickSetVirtualAxis(pads[seat],key,value)==0);
            };

            std::vector<uint8_t> block(0x60+4*0x24);
            for (unsigned i=2;i<4;++i) {
                auto* p=block.data()+0x60+i*0x24;
                p[0]=coop_probe::opponent(i==2);
                p[1]=p[9]=1;
            }
            auto room_block=block;
            assert(coop_probe::setup("arena:ARENA#0:0","ARENA#0","ARENA#1",block));
            auto ready=sample(0);
            assert(ready.inputs[0].pad && ready.inputs[1].pad &&
                   ready.inputs[0].id!=ready.inputs[1].id);
            uint8_t players[36]{};
            players[1]=players[10]=1;
            coop_probe::report(1,300,3,0,players);
            assert(sample(0).walking);
            assert(coop_probe::setup("arena:ARENA#0:1","ARENA#0","ARENA#1",room_block));
            uint8_t stage[64]{};
            coop_probe::post_frame(stage,sizeof stage);
            auto room=sample();
            assert(room.walking && room.guide.open==false);

            auto guide_for=[&](unsigned seat) {
                button(seat,SDL_CONTROLLER_BUTTON_RIGHTSHOULDER,true);
                auto opened=sample();
                assert(opened.walking && opened.guide.open && opened.guide.owner==seat &&
                       opened.guide.fight==0 && !out.button && !out.stick_x && !out.stick_y);
                return opened;
            };
            auto inspect_seat=[&](unsigned seat) {
                guide_for(seat);
                // The opener alone owns navigation; the other pad's controls
                // are swallowed along with the opener's controls.
                button(1-seat,SDL_CONTROLLER_BUTTON_X,true);
                axis(1-seat,SDL_CONTROLLER_AXIS_LEFTX,32767);
                auto competing=sample();
                assert(competing.guide.owner==seat && competing.guide.fight==0 &&
                       !competing.guide.team && !out.button && !out.stick_x);
                button(1-seat,SDL_CONTROLLER_BUTTON_X,false);
                axis(1-seat,SDL_CONTROLLER_AXIS_LEFTX,0);
                sample();

                button(seat,SDL_CONTROLLER_BUTTON_X,true);
                auto stats=sample();
                assert(stats.guide.open && stats.guide.owner==seat && stats.guide.team &&
                       stats.guide.fight==0 && !out.button);
                button(seat,SDL_CONTROLLER_BUTTON_X,false);
                sample();
                button(seat,SDL_CONTROLLER_BUTTON_X,true);
                auto map=sample();
                assert(map.guide.open && !map.guide.team && map.guide.fight==0 && !out.button);
                button(seat,SDL_CONTROLLER_BUTTON_X,false);
                sample();
                axis(seat,SDL_CONTROLLER_AXIS_LEFTX,32767);
                auto route=sample();
                assert(route.guide.open && route.guide.owner==seat && route.guide.fight==2 &&
                       !route.guide.team && !out.stick_x);
                axis(seat,SDL_CONTROLLER_AXIS_LEFTX,0);
                sample();
                button(seat,SDL_CONTROLLER_BUTTON_X,true);
                stats=sample();
                assert(stats.guide.team && stats.guide.fight==2 && !out.button);
                button(seat,SDL_CONTROLLER_BUTTON_X,false);
                sample();
                button(seat,SDL_CONTROLLER_BUTTON_X,true);
                map=sample();
                assert(!map.guide.team && map.guide.fight==2 && !out.button);
                button(seat,SDL_CONTROLLER_BUTTON_X,false);
                sample();
                button(seat,SDL_CONTROLLER_BUTTON_DPAD_UP,true);
                auto roster=sample();
                assert(roster.guide.open && roster.guide.owner==seat && roster.guide.fight==0 &&
                       !roster.guide.team && !out.button);
                button(seat,SDL_CONTROLLER_BUTTON_DPAD_UP,false);
                sample();
                button(seat,SDL_CONTROLLER_BUTTON_RIGHTSHOULDER,false);
                auto closed=sample();
                assert(!closed.guide.open && !out.button && !out.stick_x && !out.stick_y);
                sample();
            };
            inspect_seat(0);
            inspect_seat(1);

            // P2 holds a control with no menu binding while P1 releases Z.
            // A fresh P1 input must stay muted until both pads reach neutral.
            auto held_after_guide=[&](SDL_GameControllerAxis control,int held,int neutral) {
                guide_for(0);
                axis(1,control,held);
                auto active=sample();
                assert(active.inputs[1].active && active.guide.open && !out.button);
                button(0,SDL_CONTROLLER_BUTTON_RIGHTSHOULDER,false);
                assert(!sample().guide.open && !out.button);
                for (int i=0;i<20;++i) sample();
                assert(std::string_view(sample().guide.waiting_for())=="P2");
                button(0,SDL_CONTROLLER_BUTTON_A,true);
                assert(std::string_view(sample().guide.waiting_for())=="P1 + P2" && !out.button);
                button(0,SDL_CONTROLLER_BUTTON_A,false);
                assert(std::string_view(sample().guide.waiting_for())=="P2");
                axis(1,control,neutral);
                auto resumed=sample();
                assert(!resumed.inputs[1].active && !*resumed.guide.waiting_for());
                axis(0,SDL_CONTROLLER_AXIS_LEFTX,32767);
                assert(!sample().guide.open && out.stick_x>35);
                axis(0,SDL_CONTROLLER_AXIS_LEFTX,0);
                sample();
            };
            held_after_guide(SDL_CONTROLLER_AXIS_RIGHTY,-32768,0);
            // SDL virtual triggers use the whole signed range.
            held_after_guide(SDL_CONTROLLER_AXIS_TRIGGERLEFT,32767,-32768);
            std::puts("PASS couch controllers inspect roster, route and team stats");
            std::puts("PASS guide release waits for C-stick and shield inputs to reach neutral");
            return 0;
        }
        uint8_t fighter=0;
        bool keys[256]{};
        host::PadState out{};
        auto splash=[&](unsigned scene) {
            minor_scene=scene;
            local_play::poll(keys,out,true,false);
            coop_probe::menu_tick(0,1,fighter,{});
            return local_play::snapshot();
        };
        auto sample=[&](unsigned buttons=0, int x=0, int y=0) {
            simulated.button=buttons;
            simulated.stick_x=x;
            simulated.stick_y=y;
            local_play::poll(keys,out,true,true);
            coop_probe::menu_tick(0,1,fighter,{});
            return local_play::snapshot();
        };
        std::vector<uint8_t> block(0x60+4*0x24);
        for (unsigned i=2;i<4;++i) {
            auto* p=block.data()+0x60+i*0x24;
            p[0]=coop_probe::opponent(i==2);
            p[1]=p[9]=1;
        }
        auto rest_block=block;
        assert(coop_probe::setup("arena:ARENA#0:0","ARENA#0","ARENA#1",block));
        assert(!splash(0).intro && effects_muted);
        using coop_probe::Music;
        auto song=[](unsigned minor,bool play=true,bool rest=false,bool available=true) {
            return coop_probe::music(8,minor,play ? std::optional<uint32_t>(rest ? 2 : 1) : std::nullopt,
                                     available ? 2 : 0);
        };
        assert(song(0)==Music::normal && song(4)==Music::normal);
        // A renderer backlog can still show the automated CSS or the
        // previous portal's Game! when simulation enters the VS splash.
        local_play::present_scene(8,0);
        assert(!splash(4).intro);
        local_play::present_scene(8,2);
        assert(!local_play::snapshot().intro);
        local_play::present_scene(8,4);
        assert(local_play::snapshot().intro && !effects_muted);
        local_play::present_scene(8,2);
        assert(!sample().intro && !effects_muted);
        uint8_t players[36]{};
        players[1]=players[10]=1;
        coop_probe::report(1,300,3,0,players);
        auto finish=sample(0x100);
        assert(finish.game_over && !finish.panel.both() && !effects_muted);
        assert(finish.panel.screen==campaign::Screen::fight);
        auto transition=splash(0);
        assert(!transition.game_over && effects_muted);
        assert(transition.walking && transition.panel.screen==campaign::Screen::loading);
        assert(coop_probe::setup("arena:ARENA#0:1","ARENA#0","ARENA#1",rest_block));
        local_play::present_scene(8,4);
        assert(!splash(4).intro && effects_muted); // no phantom opponents in Rest
        assert(song(0)==Music::skip);
        assert(song(4,true,false,false)==Music::skip); // missing theme stays quiet
        assert(song(4)==Music::sanctuary);
        assert(song(4,false)==Music::skip && song(2,false)==Music::skip);
        assert(song(2,true,true)==Music::skip); // carry the music across the reveal
        assert(song(2,false)==Music::skip); // no silence under the portal
        assert(sample().panel.screen==campaign::Screen::loading && effects_muted);
        uint8_t stage[64]{};
        coop_probe::post_frame(stage,sizeof stage);
        assert(sample().panel.screen==campaign::Screen::fight && !effects_muted);
        auto browse=sample(0x10);
        assert(browse.inputs[0].port==4 && browse.guide.open && !out.button);
        const auto classic=campaign::Classic::parse(std::getenv("COOP_CLASSIC"));
        assert(bool(browse.itinerary[2].theme)==(classic.lineup!=campaign::Lineup::shuffle));
        if (browse.itinerary[2].theme) {
            assert(sample(0x110).guide.fight==3 && !out.button);
            assert(sample(0x110).guide.fight==3 && !out.button);
            sample(0x10);
            assert(sample(0x110).guide.fight==6 && !out.button);
            sample(0x10,0,80);
            sample(0x10);
        }
        assert(sample(0x110,80).guide.fight==2 && !out.button && !out.stick_x);
        assert(sample(0x10,0,-75).guide.fight==7 && !out.stick_y);
        assert(sample(0x410).guide.team && !out.button);
        auto stats=sample(0x510,80);
        assert(stats.guide.team && stats.guide.fight==7 && !out.button && !out.stick_x);
        assert(!sample(0x500,80).guide.open && !out.button && !out.stick_x);
        for (int i=0;i<20;++i) sample(0x500,80);
        assert(std::string_view(sample(0x500,80).guide.waiting_for())=="P1");
        assert(!*sample().guide.waiting_for());
        sample(0x400,80);
        assert(out.button==0x400 && out.stick_x==80);
        coop_probe::report(2,300,6,-1,players);
        auto exit=sample();
        assert(!exit.walking && !exit.game_over && effects_muted);
        assert(exit.encounter==2 && exit.panel.screen==campaign::Screen::loading);
        assert(song(2,false)==Music::skip && song(0,false)==Music::skip);
        assert(song(0)==Music::skip && song(4,false)==Music::skip);
        assert(song(4)==Music::normal && song(2,false)==Music::normal && song(2)==Music::normal);
        assert(!splash(0).intro && effects_muted);
        local_play::present_scene(8,2);
        assert(!splash(4).intro);
        local_play::present_scene(8,4);
        assert(local_play::snapshot().intro && !effects_muted);
        std::puts("PASS combat intro and Game, quiet Rest entry and portal exit, next intro");
        std::puts("PASS port 4 Z inspects roster, masks guide actions and restores jumping");
        return 0;
    }
    if (std::getenv("TEST_LOCAL_SETUP")) {
        setenv("COOP_FIGHTER_CLEARS","0x2000001",1);
        campaign::Run host({13, campaign::Difficulty::normal, 42}), guest = host;
        uint8_t fighter = 0;
        bool keys[256]{};
        host::PadState out{};
        auto tap = [&](unsigned key) {
            keys[key] = true;
            local_play::poll(keys, out, true, false);
            local_play::tick(0, 0, fighter, host, {});
            keys[key] = false;
            local_play::poll(keys, out, true, false);
            local_play::tick(0, 0, fighter, host, {});
            return local_play::snapshot();
        };
        auto boss=campaign::Classic::parse("7-easy-33811-curated-competitive-off-themed-classic-boss");
        auto play_mode=[&] { tap('2'); tap('S'); tap('S'); };
        if (std::getenv("TEST_RETURN_CLASSIC")) {
            boss.mode=campaign::Mode::adventure;
            host=campaign::Run(boss);
            tap(0); tap('Y');
            assert(tap('A').setup.preset==campaign::Setup::Preset::doubles);
            tap('F'); // Must exit 85 and register a fresh Classic room.
            assert(false);
        }
        if (std::getenv("TEST_CAMPAIGN_SWITCH")) {
            tap(0);
            tap('Y'); tap('D'); tap('D'); // Adventure
            tap('1'); tap('D'); // disable Giant Fighters
            tap('2'); // Run length
            for (int i=0;i<4;++i) tap('S');
            tap('D'); tap('D');
            tap('F');
            assert(host.mode()==campaign::Mode::adventure && host.classic()->special==campaign::SpecialFreq::mixed);
            tap('Y'); tap('2');
            tap('S'); tap('S');
            assert(tap('S').setup.row==campaign::Setup::friendly_fire_row);
            tap('D'); tap('S'); tap('A'); tap('F');
            assert(!host.classic()->friendly_fire && host.classic()->launch==campaign::Launch::party);
            switch_guest(true);
            local_play::poll(keys,out,true,false);
            switch_guest(false);
            tap('F'); tap('F'); tap('J'); tap('J');
            assert(local_play::tick(1,0,fighter,guest,{}));
            assert(guest.classic()->settings()==host.classic()->settings() && guest.classic()->twist_mask==0x6e);
            std::puts("PASS campaign, special frequency and edited encounter mask copied to hidden seat");
            return 0;
        }
        if (std::getenv("TEST_TO_SINGLE")) {
            host=guest=campaign::Run(boss);
            tap(0);
            tap('H');
            assert(tap('L').panel.challenge());
            tap('Y'); play_mode();
            tap('D');
            tap('S');
            assert(tap('A').setup.fight==7);
            const auto applied=tap('F');
            assert(applied.single && !applied.panel.challenge() && !applied.hearts);
            switch_guest(true);
            local_play::poll(keys,out,true,false);
            switch_guest(false);
            tap('F'); tap('F'); tap('J'); tap('J');
            assert(local_play::tick(1,0,fighter,guest,{}));
            assert(guest.single() && guest.number()==7 && guest.upcoming().opponents==host.upcoming().opponents);
            assert(!guest.hearts() && guest.objective()==campaign::Objective::off);
            std::puts("PASS full Run to single finale on both seats, Clean Sweep cleared");
            return 0;
        }
        boss.special=campaign::SpecialFreq::mixed;
        boss.twist_mask=5;
        host=campaign::Run::single_fight(boss,6);
        tap(0);
        const auto sixth=tap('Y').rules_summary.matchup;
        play_mode(); tap('S');
        const auto last=tap('D');
        assert(last.setup.fight==7 && host.number()==6 && last.rules_summary.matchup!=sixth);
        assert(last.rules_summary.matchup=="Peach   x2 + Marth   x2    /    Final Destination    /    LV 6");
        assert(!tap('G').setup.open && host.number()==6);
        assert(tap('Y').rules_summary.matchup==sixth);
        play_mode(); tap('S');
        assert(tap('D').rules_summary.matchup==last.rules_summary.matchup);
        const auto applied=tap('F');
        assert(!applied.setup.open && applied.single && applied.encounter==7 && !applied.cleared);
        assert(std::string(applied.upcoming.name)=="Final Destination" && applied.upcoming.level==6);
        std::puts("PASS practice preview, cancel, reopen and apply without advancing");
        guest=host;
        tap('Y'); play_mode();
        assert(!tap('A').setup.fight);
        tap('1'); tap('D'); // 13 fights
        tap('S'); tap('D'); // Normal
        assert(!tap('F').single && host.number()==1 && host.hearts()==3);
        tap(0);
        keys['O'] = true;
        const auto together = tap('J');
        assert(together.gallery.open && together.gallery.owner==1 && !together.panel.locked[1]);
        using local_play::Sky;
        assert(together.awards && together.awards->cleared(campaign::Finale::encore));
        assert(together.awards->fighter_clears==33554433 && !together.gallery.wall);
        assert(!tap('D').gallery.wall); // only the owner can turn the page
        assert(tap(VK_RIGHT).gallery.wall);
        assert(tap('L').sky.look==Sky::starlight);
        assert(!tap('U').gallery.wall && !tap(0).preview.open);
        assert(tap(VK_LEFT).gallery.wall);
        assert(!tap(VK_LEFT).gallery.wall);
        assert(tap('H').sky.look==Sky::starlight); // P1 cannot steer P2's gallery
        assert(tap('L').sky.look==Sky::aurora);
        assert(tap('L').sky.look==Sky::sunrise);
        keys['O'] = false;
        const auto released=tap(0);
        assert(!released.gallery.open && !released.panel.challenge());
        assert(released.sky.look==Sky::sunrise && !released.panel.both());
        keys['Q']=true;
        assert(!tap(0).gallery.wall);
        assert(tap('D').gallery.wall && !tap('A').gallery.wall);
        assert(tap('R').gallery.wall);
        keys['Q']=false;
        assert(!tap(0).gallery.blocking());
        std::puts("PASS keyboard gallery pages respect ownership and isolate the sky and roster");
        std::puts("PASS P2 changes the sky without changing readiness or Clean Sweep");
        auto ask = tap('H');
        assert(!ask.panel.challenge());
        auto prompt=local_play::sweep_prompt(ask,false);
        assert(prompt.label[0].find("REQUEST SENT")!=std::string::npos);
        assert(prompt.message.find("L to join or J to skip")!=std::string::npos);
        auto declined=ask;
        declined.panel.locked[1]=true;
        auto off=local_play::sweep_prompt(declined,false);
        assert(off.message.find("is off")!=std::string::npos && off.label[1]=="CLEAN SWEEP   OFF");
        ask.inputs[1].pad=true;
        assert(local_play::sweep_prompt(ask,false).message.find("X to join or A to skip")!=std::string::npos);
        const auto joined=tap('L');
        assert(joined.panel.challenge());
        assert(local_play::sweep_prompt(joined,false).message.find("is on")!=std::string::npos);
        assert(local_play::sweep_prompt(tap('H'),false).message.find("H to join or F to skip")!=std::string::npos);
        assert(!tap('L').panel.challenge());
        const auto initial=tap('Y');
        assert(initial.setup.row == campaign::Setup::preset_row && !initial.rules_summary.chips[0].empty());
        tap('S');
        const auto longer=tap('D');
        assert(longer.rules_summary.chips!=initial.rules_summary.chips && host.size()==13);
        tap('S');
        const auto easier=tap('A');
        assert(easier.rules_summary.chips[2]=="5 HEARTS" && easier.rules_summary.chips[3]=="UNLIMITED CONTINUES");
        assert(host.classic()->difficulty==campaign::Difficulty::normal);
        assert(!tap('F').panel.both());
        assert(host.size() == 25 && host.classic()->difficulty == campaign::Difficulty::easy);
        keys['U']=true;
        assert(tap('D').preview.fight==1); // P1 cannot steer P2's view
        const auto end=tap(0x28); // down
        assert(end.preview.fight==25 && end.preview.owner==1 && end.itinerary[24].stage==32);
        assert(!tap('J').panel.locked[1] && !tap('Y').setup.open);
        keys['U']=false;
        assert(!tap(0).preview.open);
        auto placed=tap('J');
        assert(placed.panel.placed[1] && !placed.panel.locked[1]);
        assert(!tap('K').panel.placed[1]);
        tap('J');
        assert(tap('J').panel.locked[1]);
        expect_cues({room_audio::ready});
        assert(!tap('Y').setup.open);
        expect_cues({});
        switch_guest(true);
        local_play::poll(keys, out, true, false);
        switch_guest(false);
        tap('F');
        assert(tap('F').panel.screen == campaign::Screen::loading && fighter == 2);
        assert(local_play::tick(1, 0, fighter, guest, {}) && fighter == 20);
        assert(!guest.single() && guest.size() == host.size() && guest.hearts() == host.hearts());
        assert(guest.upcoming().opponents == host.upcoming().opponents);
        assert(guest.upcoming().level == host.upcoming().level);
        assert(host.classic()->special==campaign::SpecialFreq::mixed);
        assert(guest.classic()->settings()==host.classic()->settings());
        for (unsigned i=0;i<host.size();++i)
            assert(guest.itinerary()[i].twist==host.itinerary()[i].twist);
        std::puts("PASS shared-screen settings locked when P2 readies and copied to second seat");
        return 0;
    }
    if (std::getenv("COOP_SOLO")) {
        const auto settings=std::getenv("COOP_CLASSIC");
        campaign::Run run(campaign::Classic::parse(settings ? settings : "7-easy-33811"));
        uint8_t fighter = 0;
        host::PadState out{};
        auto sample = [&](unsigned buttons=0, int x=0, int y=0) {
            out={};
            simulated.button = buttons;
            simulated.stick_x = x;
            simulated.stick_y = y;
            bool keys[256]{};
            local_play::poll(keys, out, true, false);
            local_play::tick(0, 0, fighter, run, {});
            return local_play::snapshot();
        };
        if (std::getenv("COOP_APP_MENU")) {
            constexpr unsigned A=0x100,B=0x200;
            sample();
            assert(sample().menu_hold==0 && sample(A).panel.placed[0]);
            assert(!sample().menu_hold);
            assert(!sample(B).panel.placed[0]);
            sample(B);
            SDL_Delay(750);
            assert(!sample(B).menu_hold); // A held lift is not a menu shortcut.
            assert(sample().menu_hold==0);
            assert(sample(0x800).setup.open);
            sample();
            assert(!sample(B).setup.open);
            assert(!sample(B).menu_hold);
            sample();
            sample(B);
            SDL_Delay(50);
            assert(sample(B).menu_hold.value_or(0)>0);
            SDL_Delay(700);
            sample(B);
            assert(false && "P1 must return to the launcher");
        }
        if (std::getenv("COOP_TEST_SOLO_ROGUELIKE")) {
            assert(run.mode()==campaign::Mode::roguelike && local_play::solo());
            const auto lobby=sample();
            assert(lobby.inputs[0].pad && lobby.inputs[0].port==4 && !lobby.inputs[1].pad);
            assert(!lobby.menu_hold); // terminal launch

            // Simulate a confirmed first win, then choose the Roguelike shop
            // through the real Solo panel and its published vote.
            run.finish(run.id(),{campaign::Player::a,47},{campaign::Player::b,82},300);
            const auto fork=sample();
            assert(fork.panel.screen==campaign::Screen::decision);
            assert(run.decision()==campaign::Decision::fork && fork.journey.pending==campaign::Decision::fork);
            const auto fork_ballot=run.ballot();
            assert(fork.journey.inventory.coins==campaign::opener_coins);
            sample();
            auto select_shop=sample(0x100);
            assert(select_shop.panel.locked[0] && local_play::vote(0,fork_ballot)==0 &&
                   local_play::vote(1,fork_ballot)==0);
            run.choose(run.id(),fork_ballot,campaign::Player::a,0);
            run.choose(run.id(),fork_ballot,campaign::Player::b,0);
            assert(run.decision()==campaign::Decision::shop && run.options()==5);

            const auto shop=sample();
            const auto ballot=run.ballot();
            assert(shop.panel.screen==campaign::Screen::decision && shop.journey.pending==campaign::Decision::shop);
            assert(shop.journey.inventory.coins==campaign::opener_coins && shop.journey.markets[1].receipt==0);
            assert(shop.journey.markets[1].shop[0].price==campaign::opener_coins && run.can_choose(0));

            // A stick tap wraps from the first item to Reroll and back.
            assert(sample(0,-75).panel.selection[0]==campaign::Market::reroll);
            sample();
            assert(sample(0,75).panel.selection[0]==0);
            sample();
            assert(sample(0,75).panel.selection[0]==1 && !run.can_choose(1));
            sample();
            const auto before_guide=menu_sounds;
            const auto gear=sample(0x10);
            assert(gear.pack.open && gear.pack.fight==0 && !gear.panel.locked[0]);
            assert(local_play::vote(0,ballot)==-1);
            const auto map=sample(0x10,75);
            assert(map.pack.open && map.pack.fight==2 && !map.panel.locked[0]);
            const auto browsed=sample(0x110);
            assert(browsed.pack.open && browsed.pack.fight>=1 && browsed.pack.fight<=run.size());
            assert(!browsed.panel.locked[0] && local_play::vote(0,ballot)==-1);

            // Releasing Z while A remains held closes the guide and consumes
            // the held A. Only a release followed by a fresh press may vote.
            const auto release_z=sample(0x100);
            assert(!release_z.pack.open && !release_z.panel.locked[0]);
            for (int frame=0; frame<15; ++frame) {
                auto held=sample(0x100);
                assert(!held.panel.locked[0]);
                if (frame>=11) assert(local_play::release_prompt(held.pack)=="P1    Release controls");
                assert(local_play::vote(0,ballot)==-1 && local_play::vote(1,ballot)==-1);
            }
            assert(local_play::release_prompt(sample().pack).empty());
            assert(menu_sounds==before_guide);
            assert(local_play::vote(0,ballot)==-1);
            const auto denied=sample(0x100);
            assert(denied.panel.rejected[0] && !denied.panel.rejected[1]);
            assert(!denied.panel.locked[0] && local_play::vote(0,ballot)==-1 && local_play::vote(1,ballot)==-1);
            assert(menu_sounds[3]==before_guide[3]+1);
            sample();
            const auto cheaper=sample(0,-75);
            assert(!cheaper.panel.rejected[0] && cheaper.panel.selection[0]==0);
            sample();
            const auto confirm=sample(0x100);
            assert(confirm.panel.locked[0] && local_play::vote(0,ballot)==0 &&
                   local_play::vote(1,ballot)==0);
            run.choose(run.id(),ballot,campaign::Player::a,0);
            run.choose(run.id(),ballot,campaign::Player::b,0);
            assert(run.decision()==campaign::Decision::none);
            assert(run.journey().markets[1].receipt==1 && run.journey().inventory.coins==0);
            assert(run.journey().inventory.earned==campaign::opener_coins);
            assert(run.journey().inventory.owned==
                   (1u<<unsigned(run.journey().markets[1].shop[0].item)));
            const auto rest=sample();
            assert(rest.panel.screen==campaign::Screen::rest && rest.journey.markets[1].receipt==1);
            assert(rest.journey.inventory.coins==0 && rest.journey.inventory.owned!=0);
            std::puts("PASS Solo port 4 Roguelike gear/map release guard and shop purchase");
            return 0;
        }
        const bool themed=run.classic()->lineup!=campaign::Lineup::shuffle;
        const bool boss=run.classic()->finale==campaign::Finale::boss;
        const auto lobby = sample();
        if (std::getenv("COOP_GAME_SELECT")) {
            assert(effects_muted); // scene entry must not replay the automated menu sound
            local_play::roster_hand(1,10,249); // P2 cannot open P1's rules bar
            assert(!sample().rules_hover);
            local_play::roster_hand(0,0,195); // top row still belongs to the roster
            assert(!sample().rules_hover);
            local_play::roster_hand(0,10,249);
            assert(sample().rules_hover);
            auto rules=sample(0x100);
            assert(rules.setup.open && !out.button && !rules.panel.placed[0]);
            assert(!rules.rules_summary.chips[0].empty());
            assert(sample(0x100).setup.open && !out.button);
            sample();
            const bool pro=std::getenv("COOP_PRO_PARTNER") && std::getenv("COOP_PRO_AI");
            assert(sample(0x20).setup.page==1);
            assert(sample(0x20).setup.page==1);
            assert(sample().setup.row==campaign::Setup::partner_row);
            assert(sample(0,75).setup.partner==(pro?2u:21u));
            sample();
            assert(!sample(0x220).setup.open && !out.button);
            assert(!sample(0x20).preview.open && !out.button);
            assert(!sample(0x200).setup.open && !out.button);
            assert(sample().panel.fighter[1]==20);
            local_play::roster_hand(0,0,170);
            // The Direct prototype uses its own cursor callback. A held pick
            // must not be sent to it when leaving the roster preview.
            assert(sample(0x40).preview.open);
            sample(0x140,75);
            for (int i=0;i<16;++i) {
                const auto after=sample(0x100,75);
                assert(!after.preview.open && !out.button && !out.stick_x);
            }
            assert(!sample().preview.blocking());
            sample(0x100,75);
            assert(out.stick_x==75 && out.button==0x100 && !effects_muted);
            assert(!sample(0x1000).panel.both() && !out.button);
            coin=9;
            assert(!sample(0x1000).panel.both()); // holding Start before the pick
            const auto placed=sample();
            assert(placed.panel.placed[0] && placed.panel.fighter[0]==9);
            sample(0x200);
            assert(out.button==0x200);
            coin=-1;
            assert(!sample(0x200).panel.placed[0] && !out.button);
            sample();
            assert(sample(0x800).setup.open);
            sample();
            assert(!sample(0x100).setup.open && !out.button);
            assert(!sample(0x100).panel.both() && !out.button);
            sample();
            coin=12;
            assert(sample().panel.fighter[0]==12);
            auto ready=sample(0x1000);
            assert(ready.panel.both() && ready.panel.fighter[0]==12 && !out.button);
            assert(ready.panel.fighter[1]==20 && local_play::teammate_level()==7);
            assert(ready.setup.saved_pro==pro && local_play::trained_partner()==pro);
            if (pro && run.classic()->stages==campaign::StagePool::chaos) {
                assert(!coop_probe::pro_partner_active());
                std::vector<uint8_t> block(0x60+4*0x24);
                block[0x84]=ready.panel.fighter[1];
                for (unsigned port:{2,3}) {
                    auto* slot=block.data()+0x60+0x24*port;
                    slot[0]=coop_probe::opponent(port==2);
                    assert(coop_probe::rival_pilot(slot[0])<0);
                    slot[1]=slot[9]=1;
                }
                switch_guest(true);
                assert(coop_probe::setup("arena:ARENA#0:0","ARENA#0","ARENA#1",block));
                assert(block[0x85]==1 && block[0x93]==7 && local_play::trained_partner());
                std::puts("PASS Solo Pro partner uses CPU on Chaos without requesting a policy");
            }
            if (!settings) {
                // P1 on physical adapter port 4. Only an actual Pro seat
                // should react, and the original game buttons must survive.
                std::vector<uint8_t> block(0x60+4*0x24);
                block[0x84]=20;
                for (unsigned port:{2,3}) block[0x60+0x24*port+1]=block[0x60+0x24*port+9]=1;
                assert(coop_probe::setup("arena:ARENA#0:0","ARENA#0","ARENA#1",block));
                auto press=[&](int time,unsigned buttons) {
                    uint8_t post[76]{};
                    for (int i=0;i<4;++i) post[i]=uint32_t(time)>>(24-i*8);
                    post[32]=1;
                    for (unsigned i:{0,1}) {
                        post[4]=i;
                        coop_probe::post_frame(post,sizeof post);
                    }
                    simulated.button=buttons;
                    bool keys[256]{};
                    local_play::poll(keys,out,true,true);
                    assert(out.button==buttons);
                    local_play::tick(0,0,fighter,run,{});
                    return local_play::snapshot().partner_banner;
                };
                assert(!press(-1,2) && !press(0,2) && !press(1,0));
                const auto banner=press(2,0x102);
                if (pro) assert(banner==coop_probe::PartnerTactic::Focus);
                else assert(!banner);
                assert(!press(152,2));
                std::puts("PASS Solo tactics on physical port 4, countdown and input preservation");
            }
            std::puts("PASS native Solo coin, partner, undo, settings, release and private Start");
            return 0;
        }
        assert(effects_muted);
        assert(lobby.inputs[0].port == 4 && !lobby.inputs[1].pad);
        for (unsigned trigger : {0x20u,0x40u}) {
            auto scout=sample(trigger);
            assert(scout.preview.open && scout.preview.fight==1 && !scout.cleared);
            assert(scout.itinerary[0].opponents==run.upcoming().opponents);
            const auto jump=sample(trigger|0x100);
            assert(jump.preview.fight==(themed ? 3u : 1u) && !jump.panel.both());
            assert(sample(trigger|0x100).preview.fight==jump.preview.fight);
            auto last=sample(trigger,0,-80);
            assert(last.preview.fight==7);
            if (boss) {
                const auto& final=last.itinerary[6];
                assert(final.finale==campaign::Finale::boss);
                for (auto rival:final.enemies()) assert(final.stocks(rival)==2);
            }
            assert(sample(trigger,0,80).preview.fight==1);
            assert(sample(trigger|0xd10,80).preview.fight==2);
            auto back=sample(0xd00,80);
            assert(!back.preview.open && !back.gallery.open && !back.setup.open);
            assert(back.panel.fighter==lobby.panel.fighter && !back.panel.challenge() && !back.panel.both());
            sample();
        }
        const auto gallery=sample(0x10);
        assert(gallery.gallery.open && !gallery.gallery.owner);
        assert(sample(0x10,75).gallery.wall && sample(0x10,75).gallery.wall);
        assert(!sample(0x10,-75).gallery.wall);
        assert(sample(0x12).gallery.wall && !sample(0x11).gallery.wall);
        for (auto trigger:{0x20,0x40}) {
            sample(0x10);
            assert(sample(0x10|trigger).gallery.wall);
            assert(sample(0x10|trigger).gallery.wall);
            sample(0x10);
            assert(!sample(0x10|trigger).gallery.wall);
        }
        assert(!sample(0x10).preview.open);
        std::puts("PASS stick, D-pad and both triggers flip the wall once per press");
        if (boss) {
            using local_play::Sky;
            assert(gallery.awards && gallery.awards->cleared(campaign::Finale::boss));
            assert(gallery.sky.look==Sky::starlight && gallery.awards->earned()==2);
            for (int frame=0;frame<12;++frame) {
                const auto held=sample(0x410);
                assert(held.sky.look==Sky::sunrise && !held.sky.error);
                assert(held.gallery.open && !held.panel.challenge());
            }
            std::puts("PASS Solo port 4 opens Boss Duo and skips locked Aurora on Z + X");
        } else assert(!gallery.awards);
        assert(sample(0xd10,75).gallery.open);
        const auto done=sample(0xd00,75);
        assert(!done.gallery.open && !done.setup.open && !done.panel.both() && !done.panel.challenge());
        assert(done.panel.fighter==lobby.panel.fighter);
        sample();
        const auto opted=sample(0x400);
        assert(opted.panel.challenge() && local_play::sweep_prompt(opted,true).label[0].find("ON")!=std::string::npos);
        sample();
        assert(!sample(0x400).panel.challenge());
        sample();
        assert(sample(0,0,-75).panel.fighter[0]==9);
        assert(sample(0,0,-75).panel.fighter[0]==9);
        sample();
        assert(sample(0,0,75).panel.fighter[0]==2);
        sample();
        simulated.sub_x=80;
        assert(sample().panel.team_color==1 && sample().panel.team_color==1);
        simulated.sub_x=0;
        sample();
        assert(sample(0, 75).panel.fighter[0] == 3);
        assert(sample().panel.team_color==1);
        sample();
        assert(sample(0x800).setup.open);
        sample();
        for (auto row : {campaign::Setup::length_row, campaign::Setup::difficulty_row,
                         campaign::Setup::partner_mode_row}) {
            assert(sample(0,0,-75).setup.row==row);
            sample();
        }
        simulated.sub_x=75;
        assert(sample().setup.page==1);
        simulated.sub_x=0;
        assert(sample().setup.row==campaign::Setup::partner_row);
        assert(sample(0, -75).setup.partner == 19);
        sample();
        assert(sample(0, 0, -75).setup.row == campaign::Setup::level_row);
        sample();
        assert(sample(0, 75).setup.level == 8);
        sample();
        auto saved = sample(0x100);
        assert(!saved.setup.open && saved.panel.fighter[1] == 19);
        assert(!sample(0x100).panel.both());
        sample();
        assert(sample(0x100).panel.placed[0]);
        assert(!sample(0x100).panel.both());
        assert(sample(0,75).panel.fighter[0]==3);
        assert(!sample(0x200).panel.placed[0]);
        sample();
        assert(sample(0x1000).panel.both());
        assert(local_play::teammate_level() == 8);
        std::puts("PASS solo port 4 picks partner, adjusts level and confirms separately");
        run.finish(run.id(),{campaign::Player::a,12},{campaign::Player::b,39});
        assert(sample().panel.screen==campaign::Screen::rest);
        assert(sample(0x400).panel.map_fight==2);
        auto preview=sample(0x500,75);
        assert(preview.panel.map_fight==3 && !preview.panel.both());
        assert(preview.itinerary[2].opponents==run.itinerary()[2].opponents);
        sample(0x400);
        const auto jumped=sample(0x500);
        assert(jumped.panel.map_fight==(themed ? 6u : 3u) && !jumped.panel.both());
        assert(sample(0x400,0,-75).panel.map_fight==7);
        auto closed=sample(0x100,75);
        assert(!closed.panel.map_fight && !closed.panel.both() && closed.panel.choice[0]==campaign::Choice::save);
        sample();
        assert(sample(0x100).panel.both());
        std::puts("PASS Solo gamepad browses a route without leaking a vote");
        if (!settings) combat_sounds();
        return 0;
    }
    if (std::getenv("COOP_NATIVE") && std::getenv("COOP_TEAM_SELECT")) {
        host::PadState out{};
        bool keys[256]{};
        uint8_t fighter=0;
        campaign::Run run(campaign::Classic::parse("7-easy-33811"));
        auto sample=[&](unsigned button=0) {
            simulated.button=button;
            local_play::poll(keys,out,true,false);
            local_play::tick(1,0,fighter,run,{},[](const auto&){return true;});
            return local_play::snapshot();
        };
        auto send=[](std::initializer_list<uint8_t> bytes) {
            std::vector<uint8_t> reply;
            assert(local_play::lobby_command(bytes.begin(),bytes.size(),reply));
            return reply.size()==1 && reply[0];
        };
        assert(sample().inputs[1].port==4);
        local_play::roster_hand(0,0,249);
        assert(!sample().rules_hover);
        local_play::roster_hand(1,0,249);
        const auto invite=sample(0x100);
        assert(invite.setup.open && !out.button && !invite.rules_summary.chips[0].empty());
        sample();
        assert(sample(0x40).setup.page==2);
        sample();
        const auto review=sample(2);
        assert(review.setup.draft.length==7 && review.rules_summary.chips==invite.rules_summary.chips);
        assert(review.setup.draft.twist_mask==campaign::legacy_twists && review.setup.edits==0);
        sample();
        assert(sample(0x40).setup.page==1);
        sample();
        assert(!sample(0x100).setup.open && !out.button);
        assert(!sample(0x100).setup.open && !out.button);
        assert(run.classic()->seed==33811 && run.size()==7);
        local_play::roster_hand(1,0,100);
        sample();
        assert(send({MU_LOBBY_OP_PICK,2,0,0})); // native default before any press
        assert(!sample().panel.placed[1]);
        for (int i=0;i<5;++i) send({MU_LOBBY_OP_READ});
        sample(0x100);
        assert(out.button==0x100 && send({MU_LOBBY_OP_PICK,7,0,0}));
        sample();
        connected=false;
        assert(sample().reconnect[1]);
        connected=true;
        assert(!sample(0x1000).panel.locked[1]);
        sample();
        sample(0x200);
        assert(out.button==0x200 && send({MU_LOBBY_OP_UNPICK}));
        assert(!sample().reconnect[1]);
        sample(0x100);
        assert(send({MU_LOBBY_OP_PICK,9,0,0}));
        sample();
        assert(sample(0x1000).panel.locked[1]);
        assert(!sample(0x800).setup.open);
        connected=false;
        assert(sample().panel.locked[1] && !send({MU_LOBBY_OP_UNPICK}));
        std::puts("PASS guest port 4, default coin rejection, reconnect before Ready and final lock");
        return 0;
    }
    if (std::getenv("COOP_NATIVE")) {
        host::PadState out{};
        bool keys[256]{};
        local_play::poll(keys, out, true, true);
        assert(!effects_muted);
        assert(out.stick_y == -73 && out.button == 512);
        campaign::Run run(campaign::Classic::parse("7-easy-33811"));
        uint8_t fighter = 0;
        local_play::tick(1, 0, fighter, run, {}, [](const auto&){return true;});
        const auto held = local_play::render_frame().view;
        assert(held && held==local_play::render_frame().view && !held->gallery.open);
        const auto v = local_play::snapshot();
        assert(v.inputs[1].port == 4 && !v.inputs[0].pad);
        assert(v.awards && v.awards->earned()==63 && v.sky.look==local_play::Sky::sunrise);
        keys['Q']=true;
        local_play::poll(keys, out, true, false);
        local_play::tick(1, 0, fighter, run, {}, [](const auto&){return true;});
        assert(effects_muted);
        const auto guest=local_play::snapshot();
        assert(guest.gallery.open && guest.gallery.owner==1);
        assert(guest.awards && guest.sky.look==local_play::Sky::sunrise);
        keys[VK_RIGHT]=true;
        local_play::poll(keys, out, true, false);
        local_play::tick(1, 0, fighter, run, {}, [](const auto&){return true;});
        assert(local_play::snapshot().gallery.wall && local_play::snapshot().awards);
        assert(!held->gallery.open && held!=local_play::render_frame().view);
        std::puts("PASS guest gallery loads local medals and sky preferences");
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
    if (std::getenv("COOP_TEST_COUCH_READY")) {
        auto button=[&](unsigned seat,SDL_GameControllerButton key,bool down) {
            assert(SDL_JoystickSetVirtualButton(pads[seat],key,down)==0);
        };
        auto axis=[&](unsigned seat,SDL_GameControllerAxis key,int value) {
            assert(SDL_JoystickSetVirtualAxis(pads[seat],key,value)==0);
        };
        campaign::Run run(campaign::Classic::parse(
            "7-easy-33811-curated-competitive-off-shuffle-off-elite-roguelike"));
        uint8_t fighter=0;
        auto sample=[&] {
            SDL_GameControllerUpdate();
            local_play::poll(keys,out,true,false);
            local_play::tick(0,0,fighter,run,{});
            return local_play::snapshot();
        };
        auto pending=[&](unsigned ballot) {
            return local_play::vote(0,ballot)==-1 && local_play::vote(1,ballot)==-1;
        };
        auto settle=[&](unsigned ballot) {
            for (unsigned seat:{0u,1u}) {
                const int pick=local_play::vote(seat,ballot);
                assert(pick==0);
                run.choose(run.id(),ballot,campaign::Player(seat),unsigned(pick));
            }
        };
        const auto lobby=sample();
        assert(local_play::enabled() && !local_play::solo());
        assert(lobby.inputs[0].pad && lobby.inputs[1].pad);
        run.finish(run.id(),{campaign::Player::a,47},{campaign::Player::b,82},300);
        const auto fork=sample();
        assert(fork.panel.screen==campaign::Screen::decision);
        assert(fork.panel.selection[0]==0 && fork.panel.selection[1]==0);
        const auto fork_ballot=run.ballot();
        assert(fork.journey.pending==campaign::Decision::fork && fork.journey.inventory.coins==3);

        const auto lock_sound=menu_sounds[2];
        button(0,SDL_CONTROLLER_BUTTON_A,true);
        auto p1_ready=sample();
        assert(p1_ready.panel.locked[0] && !p1_ready.panel.locked[1]);
        assert(pending(fork_ballot));
        assert(run.decision()==campaign::Decision::fork && run.ballot()==fork_ballot);
        assert(run.journey().choice[1]==0 && run.journey().inventory.coins==3);
        assert(menu_sounds[2]==lock_sound+1);
        button(0,SDL_CONTROLLER_BUTTON_A,false);
        sample();

        // Stick movement cannot change a locked pick. B withdraws it while
        // the teammate is choosing. Both must be Ready to post their votes.
        axis(0,SDL_CONTROLLER_AXIS_LEFTX,32767);
        auto held_pick=sample();
        assert(held_pick.panel.locked[0] && held_pick.panel.selection[0]==0);
        assert(pending(fork_ballot));
        axis(0,SDL_CONTROLLER_AXIS_LEFTX,0);
        const auto withdraw_sound=menu_sounds[3];
        button(0,SDL_CONTROLLER_BUTTON_B,true);
        auto p1_withdrawn=sample();
        assert(!p1_withdrawn.panel.locked[0] && !p1_withdrawn.panel.locked[1]);
        assert(menu_sounds[3]==withdraw_sound+1);
        assert(pending(fork_ballot));
        button(0,SDL_CONTROLLER_BUTTON_B,false);
        sample();

        const auto move_sound=menu_sounds[1];
        axis(1,SDL_CONTROLLER_AXIS_LEFTX,32767);
        auto moved=sample();
        assert(moved.panel.selection[1]==1 && !moved.panel.locked[1]);
        assert(menu_sounds[1]==move_sound+1);
        axis(1,SDL_CONTROLLER_AXIS_LEFTX,0);
        sample();
        button(1,SDL_CONTROLLER_BUTTON_A,true);
        auto p2_ready=sample();
        assert(!p2_ready.panel.locked[0] && p2_ready.panel.locked[1] && p2_ready.panel.selection[1]==1);
        assert(pending(fork_ballot));
        button(1,SDL_CONTROLLER_BUTTON_A,false);
        sample();
        const auto p2_withdraw_sound=menu_sounds[3];
        button(1,SDL_CONTROLLER_BUTTON_B,true);
        auto p2_withdrawn=sample();
        assert(!p2_withdrawn.panel.locked[0] && !p2_withdrawn.panel.locked[1]);
        assert(menu_sounds[3]==p2_withdraw_sound+1);
        assert(pending(fork_ballot));
        button(1,SDL_CONTROLLER_BUTTON_B,false);
        axis(1,SDL_CONTROLLER_AXIS_LEFTX,-32768);
        auto rematched=sample();
        assert(rematched.panel.selection[1]==0 && !rematched.panel.locked[1]);
        axis(1,SDL_CONTROLLER_AXIS_LEFTX,0);
        sample();
        button(1,SDL_CONTROLLER_BUTTON_A,true);
        auto p2_final=sample();
        assert(!p2_final.panel.locked[0] && p2_final.panel.locked[1]);
        assert(pending(fork_ballot));
        button(1,SDL_CONTROLLER_BUTTON_A,false);
        sample();
        button(0,SDL_CONTROLLER_BUTTON_A,true);
        const auto agreed_fork=sample();
        assert(agreed_fork.panel.both() && agreed_fork.panel.selection[0]==agreed_fork.panel.selection[1]);
        settle(fork_ballot);
        const auto shop_ballot=run.ballot();
        assert(run.decision()==campaign::Decision::shop && shop_ballot==fork_ballot+1);
        assert(run.journey().choice[1]==1 && run.journey().inventory.coins==3);
        button(0,SDL_CONTROLLER_BUTTON_A,false);
        button(1,SDL_CONTROLLER_BUTTON_A,false);
        auto shop=sample();
        assert(shop.panel.screen==campaign::Screen::decision && shop.journey.pending==campaign::Decision::shop);

        // Three coins cannot pay for the second item. A fresh invalid press
        // should acknowledge the player once, without submitting a vote.
        for (unsigned seat:{0u,1u}) {
            axis(seat,SDL_CONTROLLER_AXIS_LEFTX,32767);
            auto expensive=sample();
            assert(expensive.panel.selection[seat]==1 && !run.can_choose(1));
            axis(seat,SDL_CONTROLLER_AXIS_LEFTX,0);
            sample();
            const auto prior=menu_sounds;
            button(seat,SDL_CONTROLLER_BUTTON_A,true);
            auto denied=sample();
            assert(menu_sounds[3]==prior[3]+1);
            assert(denied.panel.rejected[seat] && !denied.panel.rejected[1-seat]);
            assert(!denied.panel.locked[seat] && pending(shop_ballot));
            for (unsigned i=0;i<60;++i) assert(!sample().panel.locked[seat]);
            assert(!sample().panel.rejected[seat]);
            assert(menu_sounds[3]==prior[3]+1 && menu_sounds[2]==prior[2] && menu_sounds[1]==prior[1]);
            button(seat,SDL_CONTROLLER_BUTTON_A,false);
            sample();
            button(seat,SDL_CONTROLLER_BUTTON_A,true);
            sample();
            assert(menu_sounds[3]==prior[3]+2 && pending(shop_ballot));
            button(seat,SDL_CONTROLLER_BUTTON_A,false);
            axis(seat,SDL_CONTROLLER_AXIS_LEFTX,-32768);
            assert(sample().panel.selection[seat]==0);
            axis(seat,SDL_CONTROLLER_AXIS_LEFTX,0);
            sample();
            assert(run.journey().inventory.coins==3 && !run.journey().markets[1].receipt);
        }

        std::puts("PASS each couch pad gets one shop rejection per press without a vote");
        // Hold Z to open Gear, use the stick and A to browse the route, then
        // release Z with A still held. The guide must consume that A edge.
        button(0,SDL_CONTROLLER_BUTTON_RIGHTSHOULDER,true);
        auto gear=sample();
        assert(gear.pack.open && gear.pack.fight==0 && !gear.panel.locked[0]);
        axis(0,SDL_CONTROLLER_AXIS_LEFTX,32767);
        auto route=sample();
        assert(route.pack.open && route.pack.fight==2 && !route.panel.locked[0]);
        axis(0,SDL_CONTROLLER_AXIS_LEFTX,0);
        sample();
        button(0,SDL_CONTROLLER_BUTTON_A,true);
        auto browsed=sample();
        assert(browsed.pack.open && browsed.pack.fight>=1 && browsed.pack.fight<=run.size());
        assert(!browsed.panel.locked[0] && pending(shop_ballot));
        button(0,SDL_CONTROLLER_BUTTON_RIGHTSHOULDER,false);
        auto released_guide=sample();
        assert(!released_guide.pack.open && !released_guide.panel.locked[0]);
        const auto before_release=menu_sounds;
        axis(1,SDL_CONTROLLER_AXIS_LEFTX,32767);
        for (int frame=0;frame<15;++frame) {
            auto held=sample();
            assert(!held.panel.locked[0] && !held.panel.locked[1] && !held.panel.selection[1]);
            assert(pending(shop_ballot) && run.journey().inventory.coins==3);
            if (frame>=11) assert(local_play::release_prompt(held.pack)=="P1 + P2    Release controls");
        }
        button(0,SDL_CONTROLLER_BUTTON_A,false);
        assert(local_play::release_prompt(sample().pack)=="P2    Release controls");
        axis(1,SDL_CONTROLLER_AXIS_LEFTX,0);
        assert(local_play::release_prompt(sample().pack).empty());
        assert(pending(shop_ballot) && menu_sounds==before_release);

        const auto purchase_sound=menu_sounds[2];
        button(0,SDL_CONTROLLER_BUTTON_A,true);
        auto p1_purchase=sample();
        assert(p1_purchase.panel.locked[0] && !p1_purchase.panel.locked[1]);
        assert(pending(shop_ballot));
        assert(run.decision()==campaign::Decision::shop && run.journey().inventory.coins==3);
        assert(menu_sounds[2]==purchase_sound+1);
        button(0,SDL_CONTROLLER_BUTTON_A,false);
        sample();
        button(1,SDL_CONTROLLER_BUTTON_A,true);
        const auto both_purchase=sample();
        assert(both_purchase.panel.both() && both_purchase.panel.selection[0]==0 &&
               both_purchase.panel.selection[1]==0);
        assert(menu_sounds[2]==purchase_sound+2);
        settle(shop_ballot);
        assert(run.decision()==campaign::Decision::none && run.ballot()==shop_ballot+1);
        assert(run.journey().markets[1].receipt==1 && run.journey().inventory.coins==0);
        const auto owned=run.journey().inventory.owned;
        assert(owned==(1u<<unsigned(campaign::Good::tea)));
        settle(shop_ballot);  // redelivery cannot debit twice
        assert(run.ballot()==shop_ballot+1 && run.journey().markets[1].receipt==1);
        assert(run.journey().inventory.coins==0 && run.journey().inventory.owned==owned);
        std::puts("PASS couch Ready, B withdrawal, guide release and one shared purchase");
        return 0;
    }
    if (std::getenv("COOP_TEAM_SELECT")) {
        campaign::Run run(campaign::Classic{7,campaign::Difficulty::easy,33811});
        uint8_t fighter=0;
        auto sample=[&] {
            local_play::poll(keys,out,true,false);
            local_play::tick(0,0,fighter,run,{});
            return local_play::snapshot();
        };
        auto command=[&](std::initializer_list<uint8_t> bytes) {
            std::vector<uint8_t> q;
            assert(local_play::lobby_command(bytes.begin(),bytes.size(),q));
            assert(q.size()==1 && q[0]==1);
        };
        sample();
        auto axis=[&](int seat,SDL_GameControllerAxis key,int v) {
            assert(SDL_JoystickSetVirtualAxis(pads[seat],key,v)==0);
            SDL_GameControllerUpdate();
        };
        auto button=[&](int seat,SDL_GameControllerButton key,bool down) {
            assert(SDL_JoystickSetVirtualButton(pads[seat],key,down)==0);
            SDL_GameControllerUpdate();
        };
        auto second=[&] {
            host::PadState p{};
            local_play::partner_pad(p);
            return p;
        };
        // Hold P1's stick past the map release. P2 must not place a coin
        // through the release guard, even after P2 was briefly neutral.
        axis(0,SDL_CONTROLLER_AXIS_TRIGGERLEFT,32767);
        button(1,SDL_CONTROLLER_BUTTON_A,true);
        assert(sample().preview.open && !second().button);
        button(1,SDL_CONTROLLER_BUTTON_A,false);
        axis(0,SDL_CONTROLLER_AXIS_LEFTX,32767);
        axis(0,SDL_CONTROLLER_AXIS_TRIGGERLEFT,-32768);
        for (int i=0;i<16;++i) assert(!sample().preview.open && !out.stick_x);
        assert(std::string_view(sample().preview.waiting_for())=="P1");
        button(1,SDL_CONTROLLER_BUTTON_A,true);
        sample();
        assert(!second().button);
        button(1,SDL_CONTROLLER_BUTTON_A,false);
        axis(0,SDL_CONTROLLER_AXIS_LEFTX,0);
        sample();
        button(1,SDL_CONTROLLER_BUTTON_A,true);
        sample();
        assert(second().button==0x100);
        button(1,SDL_CONTROLLER_BUTTON_A,false);
        sample();
        // A second guide shortcut already down when the first guide closes
        // should not replace it. Require the same release in either order.
        for (bool map_first:{true,false}) {
            const char owner=map_first?'R':'Q', other=map_first?'O':'U';
            keys[owner]=true;
            const auto open=sample();
            assert(map_first?open.preview.open:open.gallery.open);
            keys[other]=true;
            sample();
            keys[owner]=false;
            for (int i=0;i<16;++i) {
                const auto closing=sample();
                assert(!closing.preview.open && !closing.gallery.open);
            }
            assert(std::string_view(sample().roster_guide().waiting_for())=="P2");
            keys[other]=false;
            assert(!sample().roster_guide().blocking());
        }

        command({MU_LOBBY_OP_PICK,8,0,0});
        sample();
        button(1,SDL_CONTROLLER_BUTTON_RIGHTSHOULDER,true);
        assert(sample().gallery.open);
        axis(1,SDL_CONTROLLER_AXIS_LEFTY,-32768);
        button(1,SDL_CONTROLLER_BUTTON_RIGHTSHOULDER,false);
        for (int i=0;i<16;++i) assert(!sample().gallery.open && !second().stick_y);
        button(0,SDL_CONTROLLER_BUTTON_B,true);
        sample();
        assert(!out.button);
        button(0,SDL_CONTROLLER_BUTTON_B,false);
        axis(1,SDL_CONTROLLER_AXIS_LEFTY,0);
        sample();
        button(0,SDL_CONTROLLER_BUTTON_B,true);
        sample();
        assert(out.button==0x200);
        button(0,SDL_CONTROLLER_BUTTON_B,false);
        sample();
        std::puts("PASS both roster hands wait for map and trophy release, then accept a fresh pick or lift");
        keys['P']=true;
        assert(!sample().panel.both());
        keys['J']=true;
        sample();
        keys['J']=false;
        command({MU_LOBBY_OP_LOCAL_PICK,9,0,0});
        assert(!sample().panel.both());
        keys['P']=false;
        sample();
        keys['Y']=true;
        assert(sample().setup.open);
        keys['Y']=false;
        keys['K']=keys['P']=true;
        assert(sample().setup.open);
        host::PadState blocked{};
        local_play::partner_pad(blocked);
        assert(!blocked.button);
        keys['F']=true;
        assert(!sample().setup.open);
        keys['F']=false;
        assert(!sample().panel.both() && !out.button);
        keys['P']=keys['K']=false;
        const auto after_rules=sample();
        assert(after_rules.panel.placed[0] && after_rules.panel.placed[1]);
        assert(after_rules.panel.fighter[0]==8 && after_rules.panel.fighter[1]==9);
        assert(SDL_JoystickDetachVirtual(1)==0);
        SDL_GameControllerUpdate();
        auto disconnected=sample();
        assert(!disconnected.inputs[1].pad && disconnected.panel.placed[0]);
        keys['P']=true;
        assert(!sample().panel.both());
        keys['P']=false;
        keys['K']=true;
        sample();
        host::PadState partner{};
        local_play::partner_pad(partner);
        assert(partner.button==0x200 && !out.button);
        command({MU_LOBBY_OP_LOCAL_UNPICK});
        keys['K']=false;
        sample();
        command({MU_LOBBY_OP_LOCAL_PICK,7,0,0});
        sample();
        keys['P']=true;
        auto ready=sample();
        assert(ready.panel.both() && ready.panel.fighter[0]==8 && ready.panel.fighter[1]==7);
        std::puts("PASS Doubles held Start, P2 disconnect, keyboard undo and fresh pick");
        return 0;
    }
    auto read = [&](bool guest) {
        switch_guest(guest);
        local_play::poll(keys, out, true, true);
    };
    // Hold the host's scan on another thread. Keys still work and opening
    // a virtual pad must wait until the next poll after discovery finishes.
    std::promise<void> scanning, release;
    auto worker=std::async(std::launch::async,[&]{
        std::lock_guard<std::mutex> lock(local_play::scan_mutex());
        scanning.set_value();
        assert(release.get_future().wait_for(std::chrono::seconds(5))==std::future_status::ready);
    });
    scanning.get_future().wait();
    keys['E']=true;
    read(false);
    assert(out.button & 32);
    campaign::Run pending;
    uint8_t pick=0;
    local_play::tick(0,0,pick,pending,{});
    const auto busy=local_play::snapshot();
    assert(!busy.inputs[0].pad && !busy.inputs[1].pad);
    release.set_value();
    worker.get();
    keys['E']=false;
    read(false);
    local_play::tick(0,0,pick,pending,{});
    std::puts("PASS keyboard remains usable during a concurrent controller scan");
    keys['E'] = keys['P'] = keys['F'] = keys['R'] = true;
    read(false);
    assert(out.button == 0x1160 && out.trig_l == 255 && out.trig_r == 255);
    keys['E'] = keys['P'] = keys['F'] = keys['R'] = false;
    for (bool keypad:{false,true}) {
        if (keypad) {
            keys[VK_NUMPAD0]=true;
            read(false);
            keys[VK_NUMPAD0]=false;
            read(false);
        }
        for (int n=0;n<3;++n) {
            const int p1=keypad ? 'J'+n : 'F'+n;
            const int p2=keypad ? VK_NUMPAD0+1+n : 'J'+n;
            keys['W']=keys[VK_LEFT]=keys[p1]=keys[p2]=true;
            read(false);
            assert(out.stick_y==90 && !out.stick_x && out.button==(256<<n));
            keys[p1]=false;
            read(false);
            assert(!out.button);
            read(true);
            assert(out.stick_x==-90 && !out.stick_y && out.button==(256<<n));
            keys['W']=keys[VK_LEFT]=keys[p2]=false;
        }
    }
    std::puts("PASS independent couch keyboard controls with both layouts");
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
    const auto partner=v.inputs[1].id;
    const auto fresh=SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER,
        SDL_CONTROLLER_AXIS_MAX,SDL_CONTROLLER_BUTTON_MAX,0);
    assert(fresh==1);
    SDL_GameControllerUpdate();
    v=menu();
    assert(v.inputs[0].pad && v.inputs[0].id!=partner && v.inputs[1].id==partner);
    assert(!out.button && !out.stick_x);
    read(true);
    assert(out.stick_x>45 && out.button==512);
    std::puts("PASS independent virtual pads and P1 disconnect and reconnect");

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

// Drive the real menu, vote, setup and result gates of two isolated seats.
// Only the controller hardware, Arena transport and combat reports are simulated.
#include "probe.hpp"
#include "pro_plan.hpp"
#include "rules.hpp"
#include "replay_tail.hpp"
#include "../hle/yougame_lobby_setup.h"
#include "../hle/slippi_stage_pool.h"
#include "field_preview.hpp"
#include "../abi/mu_ghost_ai.h"
#include "pair.hpp"
#include "play.hpp"
#include "cues.hpp"
#include "view.hpp"
#include "sweep_prompt.hpp"
#include "host.h"
#include <cassert>
#include <cstdlib>
#include <cstring>
#include <sys/socket.h>
#include <sys/wait.h>
#include <unistd.h>

namespace slippi::arena {
bool css_hand(float*,float*) { return false; }
bool css_pick(uint8_t*,uint8_t*) { return false; }
}
namespace host {
void current_scene(uint32_t* major,uint32_t* minor,uint32_t* frame) {
    *major=8;
    *minor=*frame=0;
}
unsigned result_chimes=0, refused_purchases=0;
bool trying_blocked_item=false;
}
void local_play::menu_sound(int kind) {
    using namespace host;
    if (kind==3) {
        assert(trying_blocked_item);
        ++refused_purchases;
        return;
    }
    assert(kind==2 || (kind==1 && campaign::Classic::parse(std::getenv("COOP_CLASSIC")).mode!=campaign::Mode::classic));
    if (kind==2) ++result_chimes; // Linked confirmations are final.
}
namespace host {
void audio_set_volume(int) {}
void audio_set_muted(bool muted) { assert(muted); } // Only menus are polled in this test.
uint32_t gcadapter_poll(PadState*) {
    return 0;
}
} // namespace host

using namespace campaign;
namespace room = coop_probe;

static void stage_validator() {
    // The explicit four-port Arena pick filters Fountain after stage_ok.
    namespace lobby=yougame::lobby;
    lobby::Setup setup;
    setup.mode="ffa"; // slippi_arena.cpp uses general VS rules with teams
    setup.rules=lobby::doubles_rules();
    for (int port=0;port<4;++port) {
        lobby::SetupSeat x;
        x.seat=x.port=port;
        x.kind=port<2 ? lobby::Kind::Human : lobby::Kind::Cpu;
        x.id=(port<2 ? "ARENA#" : "cpu:")+std::to_string(port);
        x.pick.team=port/2;
        x.pick.ch=port;
        x.level=5;
        setup.seats.push_back(x);
    }
    // The test policy loader aborts on any model request. Even a trained
    // opener must leave both CPU ports intact on a hazard stage.
    if (Classic::parse(std::getenv("COOP_CLASSIC")).stages==StagePool::chaos) {
        setup.stage=room::stage("");
        for (unsigned port:{2,3}) setup.seats[port].pick.ch=room::opponent(port==2);
        auto plan=lobby::plan(setup,"ARENA#0");
        assert(room::train_rivals(plan) && plan.campaign && plan.humans==2);
        assert(plan.port[2].kind==lobby::Kind::Cpu && plan.port[3].kind==lobby::Kind::Cpu);
        assert(plan.second_local_port==-1);
        assert(plan.frozen.count("rlBosses")==unsigned(room::bosses_enabled()));
        const auto digest=lobby::setup_digest(plan);
        if (room::bosses_enabled()) {
            assert(plan.frozen.at("heavyAI")==room::heavy_enabled());
            assert(plan.frozen.at("bossTier")==1);
            auto other=plan;
            other.frozen["bossTier"]=2;
            assert(lobby::setup_digest(other)!=digest);
            other=plan;
            other.frozen["heavyAI"]=!room::heavy_enabled();
            assert(lobby::setup_digest(other)!=digest);
        }
        assert(plan.frozen.value("aiRules",0u)==Classic::parse(std::getenv("COOP_CLASSIC")).ai_rules());
    }
    for (auto pool:{StagePool::variety,StagePool::chaos})
    for (auto mode:{Mode::classic,Mode::adventure,Mode::roguelike}) {
        Classic cfg{25,Difficulty::normal,42,pool};
        cfg.mode=mode;
        Run run(cfg);
        auto check=[&](unsigned id) {
            assert(lobby::stage_ok(id) && id!=slippi::stage_pool::kFountain);
            assert(lobby::valid_outgoing(lobby::start_frame(id,1,2)));
            setup.stage=id;
            const auto plan=lobby::plan(setup,"ARENA#0");
            assert(plan.ok && plan.ports==4 && plan.machines==2 && plan.rules.teams);
            uint8_t block[0x138]{};
            assert(lobby::apply(plan,block,sizeof block));
            assert(block[8] && !block[14] && block[15]==id);
        };
        for (const auto& f:run.itinerary()) check(f.stage);
        for (const auto& f:run.journey().alternative) if (f.stage) check(f.stage);
    }
}

static void enrage_attempt(const Encounter& f, const std::vector<uint8_t>& block,
                           const std::function<void()>& refresh) {
    assert(room::enrage_fight() && f.pilot_count() && room::rival_delay()==f.extra_delay());
    assert(local_play::art::FieldPreview(f,false).feature.find("ENRAGE")!=std::string::npos);
    room::ReplayTail replay;
    replay.begin(true);
    const auto save=[](uint8_t command,const uint8_t* p,uint32_t size) {
        if (command==0x38) room::post_frame(p,size);
    };
    // Physical ports are reversed on the other test client. A Captain
    // drops from two to one. Otherwise eliminate the Pro's teammate.
    const auto target=f.captain || !f.pilot(f.opponents[0]) ? f.opponents[0] : f.opponents[1];
    auto frame=[&](int n,bool lost) {
        uint8_t p[33]{};
        p[3]=uint8_t(n);
        replay.event(0x3a,p,4,save);
        for (unsigned port:{2,3}) {
            const auto id=block[0x60+port*0x24];
            p[4]=port;
            p[5]=1;
            p[32]=0;
            replay.event(0x38,p,sizeof p,save);
            p[5]=0;
            p[32]=f.stocks(id)-(lost && id==target);
            replay.event(0x38,p,sizeof p,save);
        }
    };
    frame(1,true);
    frame(2,true);
    assert(!room::enraged());
    for (int i=1;i<12+room::ReplayTail::delay;++i) {
        frame(i,i>=12);
        assert(!room::enraged() && !room::enrage_banner() && room::rival_delay()==f.extra_delay());
    }
    // Discard earlier lobby or portal feedback before the confirmed loss.
    room_audio::device.mix<float>(nullptr,0,0,32000);
    frame(12+room::ReplayTail::delay,true);
    assert(room::enraged() && room::enrage_banner() && room::rival_delay()==f.extra_delay(true));
    refresh();
    assert(local_play::snapshot().enraged && local_play::snapshot().enrage_banner);
    expect_cues({room_audio::enrage});
    refresh();
    expect_cues({});
    for (int i=13+room::ReplayTail::delay;i<=162+room::ReplayTail::delay;++i) {
        frame(i,true);
        assert(room::enrage_banner()==(i<162+room::ReplayTail::delay));
        assert(room::enraged() && room::rival_delay()==f.extra_delay(true));
    }
    refresh();
    assert(local_play::snapshot().enraged && !local_play::snapshot().enrage_banner);
    for (auto id:f.enemies())
        assert(room::rival_pilot(id)==(f.pilot(id) ? f.pilot(id)->controller : -1));
}

static void target_round(unsigned seat) {
    const auto& rush=*room::room().rush;
    assert(!rush.broken && rush.start_frame==-1);
    room::ReplayTail replay;
    replay.begin(true);
    const auto save=[](uint8_t command,const uint8_t* p,uint32_t size) {
        if (command==0x38) room::post_frame(p,size);
    };
    auto sample=[&](unsigned frame,unsigned index,bool follower=false) {
        uint8_t p[33]{};
        p[3]=frame;
        replay.event(0x3a,p,4,save);
        p[4]=index%2;
        p[5]=follower;
        auto write_float=[&](unsigned offset,float value) {
            uint32_t bits;
            std::memcpy(&bits,&value,sizeof bits);
            for (unsigned i=0;i<4;++i) p[offset+i]=bits>>(24-8*i);
        };
        write_float(9,rush.targets[index].x);
        write_float(13,rush.targets[index].y-8);
        replay.event(0x38,p,sizeof p,save);
    };
    // Only the guest predicts an early fifth hit. Both receive the same
    // correction, a follower, followed by the two leaders alternating.
    if (seat) sample(39,4);
    sample(39,4,true);
    for (unsigned i=0;i<5;++i) sample(40+i,i);
    assert(!rush.broken);
    replay.report(save);
    assert(rush.cleared && rush.start_frame==40 && rush.broken==5);
    for (unsigned i=0;i<5;++i) assert(rush.broken_frame[i]==40+int(i));
}

static void exercise(unsigned seat, int socket) {
    // Each peer restores its own local wall, independent of the shared Run.
    setenv("COOP_TROPHIES","0",1);
    setenv("COOP_FIGHTER_CLEARS",seat?"0x2":"0x1",1);
    if (seat)
        setenv("COOP_GUEST", "1", 1);
    else
        unsetenv("COOP_GUEST");
    const auto config = Classic::parse(std::getenv("COOP_CLASSIC"));
    const bool adventure_test=config.mode==Mode::adventure;
    const bool roguelike_test=config.mode==Mode::roguelike;
    const bool campaign_test=adventure_test || roguelike_test;
    const bool disagree = std::getenv("COOP_TEST_REWARD_MISMATCH") != nullptr;
    const bool walking=std::getenv("COOP_WALK");
    const bool shrine=adventure_test && !walking; // Exercise both sides of the last fork.
    const bool disputed=std::getenv("COOP_TEST_ROOM_MISMATCH");
    const bool dropped=std::getenv("COOP_TEST_ROOM_DROP");
    const bool tamper_decision=std::getenv("COOP_TEST_DECISION_TAMPER");
    bool tampered_decision=false;
    const bool tamper_offer=std::getenv("COOP_TEST_SHOP_TAMPER");
    bool tampered_offer=false;
    unsigned games = 0, visits=0;
    bool check_blitz_report=false;
    auto deliver = [&](const std::vector<uint8_t>& msg) {
        if (msg[0]==decision_kind) {
            const auto base=roguelike_test?115u:95u;
            const auto extra=(config.special!=SpecialFreq::off?2u:0u)+unsigned(config.modifiers() || config.ai_rules());
            assert(msg.size()==base+extra && msg.size()<128);
        }
        if (check_blitz_report && msg[0]==result_kind && msg[1]==2) {
            assert(msg.at(14)==12 && !msg.at(15) && !msg.at(16) && !msg.at(17));
            check_blitz_report=false;
        }
        return send(socket, msg.data(), msg.size(), 0) == ssize_t(msg.size());
    };
    auto tick = [&](char key = 0, bool browse = false, bool preview = false) {
        bool keys[256]{};
        keys[unsigned(key)] = true;
        if (browse) keys['Q']=true;
        if (preview) keys['R']=true;
        host::PadState pad{};
        local_play::poll(keys, pad, true, false);
        uint8_t fighter = 0;
        room::menu_tick(seat, games, fighter, deliver);
        room::vote_tick(seat, deliver);
        assert(deliver({0}));
        for (;;) {
            uint8_t packet[128];
            const auto n = recv(socket, packet, sizeof packet, 0);
            assert(n > 0);
            if (!packet[0])
                break;
            // Dispute one frame of the Doubles gap, or just the reward on an older packet.
            if (packet[0]==result_kind && (disagree || (disputed && n>1 && packet[1]==3)))
                packet[n-(packet[1]==4 ? 4 : 1)] ^= 1;
            if (tamper_decision && !tampered_decision && packet[0]==decision_kind) {
                assert(n>21);
                packet[21]=std::uint8_t(Mode::classic);
                tampered_decision=true;
            }
            if (tamper_offer && !tampered_offer && packet[0]==decision_kind &&
                n>80 && packet[20]==unsigned(Decision::shop)) {
                // Header, route, 25 past choices and wallet precede the
                // first item/price pair. Check the field before altering it.
                assert(packet[79]==unsigned(Good::tea) && packet[80]==3);
                ++packet[80];
                tampered_offer=true;
            }
            assert(room::receive_vote({packet, packet + n}));
        }
    };
    auto settle = [&]() {
        for (int i = 0; i < 5; ++i)
            tick();
    };
    auto confirm = [&]() {
        tick('F');
        settle();
    };
    auto held_confirm = [&](Screen screen) {
        tick('Q');
        tick('F',true);
        for (int i=0;i<16;++i) tick('F');
        auto held=local_play::snapshot();
        assert(held.panel.screen==screen && !held.panel.locked[0] && !held.panel.locked[1]);
        auto cue=local_play::release_prompt(screen==Screen::decision ? held.pack : held.recap);
        assert(cue==(seat ? "P2    Release controls" : "P1    Release controls"));
        settle();
        auto ready=local_play::snapshot();
        assert(!ready.recap.blocking() && !ready.pack.blocking());
        assert(!ready.panel.locked[0] && !ready.panel.locked[1]);
        assert(ready.hearts==held.hearts && ready.journey.inventory.coins==held.journey.inventory.coins);
    };
    settle();
    tick(0,false,seat);
    tick('S',false,seat);
    const auto scout=local_play::snapshot();
    assert(scout.preview.open==bool(seat));
    if (seat) {
        assert(scout.preview.owner==1 && scout.preview.fight==scout.total);
        assert(scout.itinerary[scout.total-1].stage==32 && !scout.cleared);
        assert(scout.itinerary[0].opponents==scout.upcoming.opponents);
    }
    tick(seat?'F':0,false,seat);
    tick(seat?'F':0);
    settle();
    assert(!local_play::snapshot().panel.locked[1] && !local_play::snapshot().preview.open);
    {
        tick(seat ? 'Q' : 0);
        const auto gallery=local_play::snapshot();
        assert(gallery.gallery.open==bool(seat));
        assert(!gallery.panel.locked[0] && !gallery.panel.locked[1]);
        tick(seat?'D':0,seat);
        const auto wall=local_play::snapshot();
        assert(wall.gallery.wall==bool(seat) && wall.awards && wall.awards->fighter_clears==(1u<<seat));
        assert(wall.panel.fighter==gallery.panel.fighter);
        settle();
        assert(!local_play::snapshot().gallery.open);
    }
    assert(local_play::snapshot().sweep_status().empty());
    if (walking) {
        tick(seat ? 0 : 'H');
        settle();
        const auto waiting=local_play::snapshot();
        assert(waiting.panel.opted[0] && !waiting.panel.challenge());
        auto prompt=local_play::sweep_prompt(waiting,false);
        assert(prompt.message.find(seat ? "H to join or F to skip" : "P2 can join")!=std::string::npos);
        assert(prompt.label[1-seat].find(" / ")==std::string::npos);
        tick(seat ? 'H' : 0);
        settle();
        assert(local_play::snapshot().panel.challenge());
    }
    tick(seat?'1':'2');
    settle();
    confirm();
    auto chosen=local_play::snapshot().panel;
    assert(chosen.placed[0] && chosen.placed[1] && !chosen.both());
    assert(chosen.team_color==1);
    tick(seat?'G':0);
    settle();
    assert(!local_play::snapshot().panel.placed[1]);
    tick(seat?'F':0);
    settle();
    confirm();
    const unsigned initial = config.length == 7 ? 2 : config.length == 13 ? 3 : 5;
    const bool easy = config.difficulty == Difficulty::easy;
    // Keep playing long enough to exercise IDs beyond a one-byte counter.
    const unsigned losses = easy ? 260 : 1;
    unsigned hearts = initial, earned = 0, settled = 0, a = 0, b = 0;
    std::array<std::uint8_t,3> selected_adventure_pair{};
    Good purchased_good=Good::pass;
    bool captain_lost=false;
    for (unsigned n = 1; n <= config.length;) {
        const auto v = local_play::snapshot();
        assert(v.encounter == n && v.total == config.length && v.hearts == hearts);
        if (roguelike_test && n==2) {
            const auto& market=v.journey.markets[1];
            assert(v.journey.choice[1]==1 && market.rerolled==!walking);
            assert(market.receipt==(walking?1u:Market::save+1));
            assert(v.journey.inventory.coins==(walking?0u:2u));
            assert(v.journey.inventory.owned==(walking?1u<<unsigned(purchased_good):0u));
        }
        assert(v.goals_met == earned && !v.prize.any() && v.challenge == v.upcoming.challenge);
        assert(v.damage[0] == a && v.damage[1] == b);
        assert(room::ready(games) && room::next_game() == games + 1);
        assert(room::stage("") == v.upcoming.stage);
        if (n == config.length)
            assert(v.upcoming.stage == 32 && v.upcoming.level == (easy ? 6 : 9));
        std::vector<uint8_t> block(0x60 + 4 * 0x24);
        for (unsigned i = 2; i < 4; ++i) {
            auto s = block.data() + 0x60 + i * 0x24;
            s[0] = room::opponent((i == 2) != (seat==1));
            s[9] = 1;
            const auto* policy=v.upcoming.pilot(s[0]);
            assert(room::rival_pilot(s[0])==(policy ? policy->controller : -1));
            if (policy) {
                assert(room::rival_level()==v.upcoming.pilot_level());
                assert(policy_delay(s[0])+room::rival_delay()==v.upcoming.reaction(s[0]));
            }
            s[1] = !policy;
        }
        room::plan_ready(games + 1);
        assert(room::setup("arena:ARENA#0:" + std::to_string(games), "ARENA#0", "ARENA#1", block));
        assert(!room::enraged() && !room::enrage_banner());
        const auto check_bosses=[&](bool enraged) {
            for (unsigned slot:{2,3}) {
                const auto id=block[0x60+slot*0x24];
                const bool eligible=config.boss_mode!=BossMode::off &&
                    (config.boss_mode==BossMode::all || n==config.length || enraged ||
                     (v.upcoming.captain && id==v.upcoming.opponents[0]));
                assert(room::boss_rival(slot)==(room::bosses_enabled() && eligible && v.upcoming.pilot(id)));
            }
        };
        check_bosses(false);
        if (dynamic(config.ai)) assert(room::competitive()==(v.upcoming.ai!=AIStyle::vanilla));
        if (config.seed==25 && dynamic(config.ai) && n==3)
            assert(v.upcoming.twist==Twist::enrage && v.upcoming.captain);
        if (config.seed==2 && config.ai==AIStyle::pro && n==5)
            assert(v.upcoming.twist==Twist::enrage && !v.upcoming.captain);
        reset_rules(block);
        room::rules(block);
        assert(bool(block[1]&1)==config.friendly_fire);
        assert(block[0x30]==0x3f && !block[0x32] && !block[0x33]);
        assert(block[0x31]==(config.launch==Launch::standard?0x80:config.launch==Launch::spicy?0xa0:0xc0));
        if (config.items==Items::scrambles)
            assert(block[11]==(v.upcoming.twist==Twist::item_scramble ? 3 : 0xff));
        assert(block[0x69]==1 && block[0x8d]==1 && block[0xb1]==0 && block[0xd5]==0);
        const auto extra=v.upcoming.twist==Twist::blitz ? 60u : 0u;
        assert(block[0x71]==a+extra && block[0x95]==b+extra);
        assert(block[0xb9]==extra && block[0xdd]==extra);
        const bool light_blitz=extra && v.challenge==Challenge::light;
        if (config.seed==8 && n==5 && config.special==SpecialFreq::frequent) {
            if (config.stages==StagePool::chaos) assert(light_blitz && !v.upcoming.pilot_count());
            else assert(v.upcoming.twist==Twist::hyper && v.upcoming.pilot_count()==1);
        }
        assert(room::goal_progress().detail.empty());
        uint8_t post[33]{};
        post[3]=107; // Four seconds on the match clock, including countdown.
        post[32]=1;
        if (light_blitz) { post[21]=0x42; post[22]=0x90; } // 72% on P1
        room::post_frame(post,sizeof post);
        assert(room::goal_progress().detail.empty());
        post[4]=1;
        if (light_blitz) post[22]=0x20; // P2 healed to 40%
        room::post_frame(post,sizeof post);
        const auto progress=room::goal_progress();
        assert(progress.detail.empty()==(v.challenge==Challenge::none));
        if (v.challenge==Challenge::sprint) assert(progress.detail=="56s left");
        if (v.challenge==Challenge::quick) assert(progress.detail=="41s left");
        if (light_blitz && !a) assert(progress.on_target && progress.detail=="Team +12% / +60%");
        post[32]=0;
        room::post_frame(post,sizeof post);
        if (v.challenge==Challenge::sprint) assert(room::goal_progress().detail=="P2 KO");
        // Seed all ports with their actual countdown stocks so the real
        // scoreboard, including the finale, is exercised behind the gate.
        for (unsigned port=0; port<4; ++port) {
            uint8_t start[33]{0xff,0xff,0xff,0x85};
            start[4]=port;
            start[32]=block[0x60+port*0x24+2];
            room::post_frame(start,sizeof start);
        }
        if (v.upcoming.extra_stocks() || v.upcoming.twist==Twist::enrage) {
            const auto live=room::rival_stocks();
            assert(live && live->left[0]==v.upcoming.stocks(v.upcoming.opponents[0]));
            assert(live->left[1]==(v.upcoming.finale==Finale::boss || v.upcoming.twist==Twist::tiny_swarm ? 2u : 1u));
            // A follower's zero stocks belong to the model's view only.
            uint8_t nana[76]{};
            nana[4]=2; nana[5]=1; nana[6]=11;
            room::post_frame(nana,sizeof nana);
            auto after=room::rival_stocks();
            assert(after && after->left==live->left);
        } else assert(!room::rival_stocks());
        const bool rage=v.upcoming.twist==Twist::enrage;
        if (rage) enrage_attempt(v.upcoming,block,[&]{tick();});
        check_bosses(rage);
        {
            for (unsigned port=2; port<4; ++port) {
                MuGhostObs fighter{};
                fighter.slot=port;
                fighter.self.motion=11; // Sleep, offstage
                fighter.match_frame=200;
                const bool eliminated=rage && !v.upcoming.captain && !v.upcoming.pilot(block[0x60+port*0x24]);
                assert(room::sleeping_rival(fighter)==eliminated);
                uint8_t cpu[64]{};
                cpu[4]=port;
                if (block[0x60+port*0x24+2]==2) {
                    cpu[3]=1;
                    cpu[31]=0xff; // Uncredited early stock. Full Credit needs the final KOs.
                    cpu[32]=1;
                    room::post_frame(cpu,sizeof cpu);
                    assert(!room::sleeping_rival(fighter)); // Respawning rival.
                }
                cpu[3]=rage ? 180 : 107;
                cpu[21]=0x41; cpu[22]=0x20; // 10% from one teammate each
                cpu[31]=port-2;
                cpu[32]=0;
                room::post_frame(cpu,sizeof cpu);
                fighter.match_frame=cpu[3]+room::ReplayTail::delay;
                assert(!room::sleeping_rival(fighter)); // Still inside the rollback window.
                ++fighter.match_frame;
                assert(room::sleeping_rival(fighter));
                fighter.self.motion=0; // Still showing the KO.
                assert(!room::sleeping_rival(fighter));
                fighter.self.motion=11;
                fighter.self.num[5]=1;
                assert(!room::sleeping_rival(fighter));
            }
            if (config.goals==Goals::doubles && v.challenge!=Challenge::none) assert(room::goal_progress().on_target);
        }
        assert(local_play::snapshot().hearts==hearts);
        for (unsigned i = 2; i < 4; ++i)
            assert(block[0x60 + i * 0x24 + 15] == v.upcoming.level);
        const bool rush=config.mode==Mode::bossrush;
        const bool duo=rush && (milestone(n) || n==config.length);
        const bool captain=rush ? !duo : (config.lineup==Lineup::captains && milestone(n)) ||
                           (adventure_test && (n==4 || n==6) && v.journey.choice[n-1]==2);
        if (adventure_test && n==4) assert(v.upcoming.path==Path::captain);
        if (adventure_test && n==6) {
            assert(v.upcoming.path==(shrine ? Path::shrine : Path::gauntlet));
            if (shrine) assert(!a && !b);
        }
        assert(v.upcoming.captain==captain);
        const auto finale=duo ? Finale::boss : n==config.length ? config.finale : Finale::elite;
        assert(v.upcoming.finale==finale);
        for (unsigned i=0;i<4;++i) {
            const auto slot=block.data()+0x60+i*0x24;
            assert(slot[2]==(i>=2 && (v.upcoming.twist==Twist::tiny_swarm || finale==Finale::boss || ((captain || finale==Finale::encore) && slot[0]==v.upcoming.opponents[0])) ? 2 : 1));
        }
        const unsigned lose_after = config.finale!=Finale::elite ? config.length-1 :
                                    config.lineup!=Lineup::shuffle ? 2 : 4;
        assert(bool(v.upcoming.theme) == (rush ? duo : config.lineup != Lineup::shuffle && n%3 == 0));
        const bool wipe = adventure_test ? (n==4 && !captain_lost) :
            games-visits >= lose_after && games-visits < lose_after + losses;
        if (adventure_test && wipe) captain_lost=true;
        uint8_t players[36]{};
        // Report nonzero enemy stocks after a speculative HUD elimination.
        // The attempt count must use the peer-confirmed report.
        if (wipe && finale!=Finale::elite) players[19]=players[28]=1;
        players[1] = !wipe;
        players[10] = !wipe && n != 2 && !(adventure_test && n==6);
        // Leave starting damage unchanged on a bonus fight. Always lose P2
        // on stop 2. The simulated hits still meet Doubles goals after a KO.
        const bool bonus = !wipe && (n != 2 || config.goals==Goals::doubles) && v.challenge != Challenge::none;
        const unsigned next_a=light_blitz ? 12 : bonus ? a : n==2 ? a+40 : 47;
        const unsigned next_b=light_blitz ? 0 : bonus ? b : 82;
        players[8]=next_a+extra;
        players[17]=light_blitz ? 40 : next_b+extra;
        check_blitz_report=light_blitz && !wipe;
        const auto previous_tries=local_play::snapshot().score.finale.tries;
        room::report(++games, n == 2 ? 3100 : 300, 3, wipe ? 1 : 0, players);
        assert(!room::enraged() && !room::enrage_banner());
        if (!wipe) {
            // One more poll can arrive after ReportGame on the same frame.
            MuGhostObs after{};
            after.slot=3;
            after.match_frame=200;
            after.self.motion=11;
            assert(room::sleeping_rival(after));
        }
        assert(room::goal_progress().detail.empty());
        assert(!room::rival_stocks());
        assert(local_play::snapshot().score.finale.tries==previous_tries);
        if (walking && n==2) assert(local_play::snapshot().objective==Objective::active);
        assert(!room::ready(games) && local_play::snapshot().hearts == hearts);
        assert(local_play::snapshot().goals_played == settled && local_play::snapshot().goal_result.empty());
        settle();
        if (campaign_test) settle();
        const auto result = local_play::snapshot();
        assert(!check_blitz_report);
        if (light_blitz && !wipe && !a) assert(result.goal_result=="Team +12% / +60%");
        if (n==config.length && finale!=Finale::elite) {
            const auto& finish=result.score.finale;
            assert(finish.tries==previous_tries+1);
            assert(finish.last.total==(finale==Finale::boss?4u:3u));
            assert(finish.last.taken()==finish.last.total-(wipe?2u:0u));
            assert(finish.best==finish.last.taken());
        } else assert(!result.score.finale.tries);
        if (disagree) {
            assert(bonus && result.panel.screen == Screen::interrupted);
            assert(result.hearts == initial && !result.prize.any() && result.goals_met == 0);
            assert(!room::ready(games));
            assert(!result.goals_played && result.goal_result.empty());
            return;
        }
        if (walking) {
            if (n==1) assert(result.sweep_status()=="1 / "+std::to_string(config.length)+" together");
            else assert(result.sweep_status()=="P2 KO in fight 2");
        } else assert(result.sweep_status().empty());
        const bool resolved = !wipe && v.challenge != Challenge::none;
        if (resolved) ++settled;
        assert(result.goals_played == settled && result.goal_result.empty() == !resolved);
        const bool trial = !wipe && adventure_test &&
            (v.upcoming.path==Path::trial || v.upcoming.path==Path::captain) &&
            v.challenge==Challenge::none;
        if (bonus) {
            ++earned;
        }
        const bool captain_reward=!wipe && adventure_test && n==4;
        const bool gauntlet_reward=!wipe && adventure_test && n==6 && !shrine;
        if (bonus || trial) ++hearts;
        if (captain_reward) ++hearts; // Captain pays two Hearts with goals off.
        if (gauntlet_reward) hearts+=3;
        assert(result.prize.any() == (bonus || trial || gauntlet_reward) && result.goals_met == earned && result.hearts == hearts);
        const auto badge=config.goals==Goals::doubles ?
            "Double Act  "+std::to_string(std::min(earned,2u))+"/2" : std::string();
        assert(result.double_act()==badge && result.awards);
        if (result.awards) {
            const unsigned picks=(1u<<chosen.fighter[0]) | (1u<<chosen.fighter[1]);
            const bool victory=n==config.length && !wipe;
            assert(result.awards->fighter_clears==((1u<<seat) | (victory ? picks : 0u)));
            using local_play::Sky;
            assert(Sky::unlocked(Sky::sunrise,*result.awards)==victory);
            assert(Sky::unlocked(Sky::eclipse,*result.awards)==(victory && config.finale==Finale::boss));
            assert(Sky::unlocked(Sky::golden_zenith,*result.awards)==(result.objective==Objective::earned));
        }
        assert(result.cleared == n - unsigned(wipe));
        if (adventure_test && n==2) {
            assert(!wipe && trial && result.prize.any() && result.hearts==hearts);
            assert(result.goals_met==earned && result.goal_result.empty());
        }
        if (adventure_test && n==6) {
            assert(result.prize.hearts==(shrine ? 0u : 3u) && !result.prize.recovery);
            assert(result.damage[0]==next_a && result.damage[1]==100);
            assert(result.goals_met==earned && result.goal_result.empty());
            return;
        }
        if (roguelike_test && n==2) {
            const auto& bag=result.journey.inventory;
            const unsigned income=win_coins+unsigned(purchased_good==Good::purse);
            assert(!wipe && !bonus && result.hearts==hearts && result.goal_result.empty());
            assert(bag.owned==(walking?1u<<unsigned(purchased_good):0u) && bag.last_income==income);
            assert(bag.earned==opener_coins+income && bag.coins==income+(walking?0u:2u));
            if (purchased_good==Good::tea) assert(result.damage[0]==30 && result.damage[1]==100);
            if (purchased_good==Good::wind) assert(result.damage[1]==revival);
            return;
        }
        if (wipe) {
            assert(result.panel.screen == Screen::defeat && !result.panel.both());
            assert(result.review.rows.size()==n && !result.review.rows.back().won);
            if (config.difficulty == Difficulty::very_hard) {
                assert(!result.can_continue);
                confirm();
                auto fresh = local_play::snapshot();
                assert(fresh.encounter == 1 && fresh.hearts == initial &&
                       fresh.classic->seed == config.seed + 1);
                assert(room::ready(games));
                // Keep playing through the finale after the failed Run.
                hearts = initial;
                earned = settled = 0;
                a = b = 0;
                n = 1;
                continue;
            }
            assert(result.can_continue);
            assert(result.encounter==n && result.upcoming.opponents==v.upcoming.opponents);
            assert(result.upcoming.challenge==v.challenge && result.upcoming.stage==v.upcoming.stage);
            if (config.seed==1 && config.lineup==Lineup::themed) {
                assert(n==3 && std::string_view(result.upcoming.theme)=="Across Time");
                assert(result.upcoming.challenge==Challenge::quick && !result.prize.any());
            }
            confirm();
            a = b = 0;
            auto left = local_play::snapshot().continues;
            if (easy)
                assert(!left);
            else
                assert(left == (config.difficulty == Difficulty::normal ? 1u : 0u));
            const auto retry = local_play::snapshot().upcoming;
            assert(retry.opponents == v.upcoming.opponents && retry.level == v.upcoming.level);
            assert(retry.captain==captain);
            assert(retry.twist==v.upcoming.twist && retry.item_theme==v.upcoming.item_theme);
            assert(retry.theme == result.upcoming.theme && retry.finale==result.upcoming.finale);
            assert(retry.challenge==result.upcoming.challenge && retry.stage==result.upcoming.stage);
            continue;
        }
        if (n == config.length) {
            assert(result.panel.screen == Screen::victory);
            const auto before=host::result_chimes;
            held_confirm(Screen::victory);
            assert(result.review.rows.size()==n && result.review.rows.back().won);
            tick(seat?'Q':0);
            const auto open=local_play::snapshot();
            assert(open.recap.open==bool(seat) && !open.panel.both());
            if (seat) assert(open.recap.fight==(n+6)/7);
            tick(seat?'A':0,seat);
            if (seat) assert(local_play::snapshot().recap.fight==(n>7?(n+6)/7-1:1));
            tick(seat?'F':0,seat);
            assert(!local_play::snapshot().panel.locked[seat]);
            settle();
            assert(!local_play::snapshot().recap.open);
            // One teammate can request a new Run while the other reviews
            // the clear. Neither client may reset on that first vote.
            tick(seat ? 'Q' : 'F');
            for (int i=0; i<5; ++i) tick(seat ? 'Q' : 0);
            const auto waiting=local_play::snapshot();
            assert(waiting.panel.screen==Screen::victory && waiting.recap.open==bool(seat));
            assert(waiting.panel.locked[0] && !waiting.panel.locked[1]);
            assert(host::result_chimes==before+(seat==0)); // No remote or recap sound.
            tick(seat ? 'Q' : 'G'); // A linked ready cannot be withdrawn.
            assert(local_play::snapshot().panel.locked[0]);
            assert(waiting.classic->seed==v.classic->seed && waiting.encounter==n);
            assert(waiting.score.finale.tries==result.score.finale.tries && !room::ready(games));
            settle();
            tick(seat ? 'F' : 0);
            settle();
            auto fresh = local_play::snapshot();
            assert(host::result_chimes==before+1);
            assert(!fresh.score.rounds && !fresh.score.finale.tries && !fresh.score.finale.best);
            assert(!fresh.cleared && fresh.review.rows.empty() && !fresh.recap.open);
            assert(fresh.awards->fighter_clears==result.awards->fighter_clears);
            assert(!fresh.damage[0] && !fresh.damage[1]);
            assert(fresh.encounter == 1 && fresh.hearts == initial &&
                   fresh.classic->seed == v.classic->seed + 1);
            assert(room::ready(games));
            break;
        }
        a = next_a;
        b = n == 2 ? 100 : next_b;
        if (adventure_test && (n==3 || n==5)) {
            assert(result.panel.screen==Screen::decision && result.journey.pending==Decision::fork);
            assert(result.journey.choice[n]==0);
            const bool heal=n==5 && shrine;
            const auto expected=heal ? result.upcoming : result.journey.alternative[n];
            assert(expected.path==(n==3 ? Path::captain : heal ? Path::shrine : Path::gauntlet));
            if (!heal) tick('D');
            confirm();
            const auto branch=local_play::snapshot();
            assert(branch.journey.choice[n]==(heal?1:2) && branch.journey.pending==Decision::none);
            if (heal) {
                assert(a && b);
                a=b=0;
            }
            assert(branch.upcoming.path==expected.path && branch.upcoming.opponents==expected.opponents);
            assert(branch.hearts==hearts && branch.damage[0]==a && branch.damage[1]==b);
        }
        if (adventure_test && n==1) {
            assert(result.panel.screen==Screen::decision);
            assert(result.journey.pending==Decision::fork && !result.revote);
            assert(result.journey.choice[1]==0);
            assert(result.damage[0]==a && result.damage[1]==b);
            assert(result.hearts==hearts && !result.prize.any());
            if (tamper_decision) {
                tick('F');
                settle();
                const auto rejected=local_play::snapshot();
                assert(tampered_decision && rejected.panel.screen==Screen::interrupted);
                assert(rejected.journey.choice[1]==0 && rejected.hearts==hearts);
                assert(rejected.damage[0]==a && rejected.damage[1]==b);
                assert(!room::ready(games));
                return;
            }

            held_confirm(Screen::decision);
            // Let P2 lock the other route while P1 keeps the default. A split
            // ballot must advance without choosing or applying either route.
            tick(seat ? 'D' : 0);
            settle();
            auto picks=local_play::snapshot();
            assert(picks.panel.screen==Screen::decision);
            assert(picks.panel.selection[0]==0 && picks.panel.selection[1]==1);
            tick('F');
            settle();
            auto split=local_play::snapshot();
            assert(split.revote && split.journey.pending==Decision::fork);
            assert(split.journey.choice[1]==0 && split.hearts==hearts);
            assert(split.damage[0]==a && split.damage[1]==b);
            assert(!room::ready(games));

            // Both players now select and confirm the Trial branch.
            tick('D');
            settle();
            tick('F');
            settle();
            auto branch=local_play::snapshot();
            const auto& trial_fight=result.journey.alternative[1];
            assert(branch.journey.pending==Decision::none && branch.journey.choice[1]==2);
            assert(branch.upcoming.stage==trial_fight.stage &&
                   branch.upcoming.opponents==trial_fight.opponents &&
                   branch.upcoming.level==trial_fight.level &&
                   branch.upcoming.challenge==trial_fight.challenge);
            assert(branch.hearts==hearts && branch.damage[0]==a && branch.damage[1]==b);
            selected_adventure_pair=branch.upcoming.opponents;
            assert(room::stage("")==branch.upcoming.stage);
            if (walking) assert(room::walking());
            else assert(branch.panel.screen==Screen::rest);
        }
        if (roguelike_test && n==1) {
            assert(result.panel.screen==Screen::decision);
            assert(result.journey.pending==Decision::fork && result.journey.choice[1]==0);
            assert(result.journey.inventory.last_income==opener_coins &&
                   result.journey.inventory.earned==opener_coins && result.journey.inventory.coins==opener_coins);
            assert(result.journey.markets[1].shop[0].price==opener_coins);
            confirm();
            const auto shop=local_play::snapshot();
            assert(shop.journey.pending==Decision::shop && shop.journey.inventory.coins==opener_coins);
            assert(shop.journey.markets[1].receipt==0 && shop.journey.markets[1].shop[0].price==opener_coins);
            if (tamper_offer) {
                confirm();
                const auto rejected=local_play::snapshot();
                assert(tampered_offer && rejected.panel.screen==Screen::interrupted);
                assert(rejected.journey.markets[1].receipt==0 && rejected.journey.inventory.coins==opener_coins);
                assert(rejected.journey.inventory.owned==0 && rejected.hearts==hearts);
                return;
            }

            // The expensive upgrade is not affordable. Both seats try
            // to lock it, then split between the first item and Reroll.
            purchased_good=shop.journey.markets[1].shop[0].item;
            assert(purchased_good==Good::tea);
            tick('D');
            settle();
            for (unsigned buyer:{0u,1u}) {
                const auto before=host::refused_purchases;
                host::trying_blocked_item=buyer==seat;
                tick(buyer==seat?'F':0);
                host::trying_blocked_item=false;
                tick(buyer==seat?'F':0); // Still held.
                settle();
                assert(host::refused_purchases==before+(buyer==seat));
            }
            const auto denied=local_play::snapshot();
            assert(denied.panel.selection[0]==1 && denied.panel.selection[1]==1);
            assert(!denied.panel.locked[0] && !denied.panel.locked[1]);
            assert(denied.panel.ballot==shop.panel.ballot && denied.journey.inventory.coins==opener_coins);
            tick('A');
            settle();
            tick(seat?'A':0);
            settle();
            assert(local_play::snapshot().panel.selection[1]==Market::reroll);
            confirm();
            auto split=local_play::snapshot();
            assert(split.revote && split.journey.pending==Decision::shop);
            assert(split.journey.choice[1]==1 && split.journey.markets[1].receipt==0);
            assert(split.journey.inventory.coins==opener_coins && split.journey.inventory.owned==0);

            assert(!split.journey.markets[1].rerolled);
            if (!walking) {
                tick('A');
                confirm();
                const auto rolled=local_play::snapshot();
                assert(rolled.panel.ballot==split.panel.ballot+1 && !rolled.revote);
                assert(rolled.journey.pending==Decision::shop && rolled.journey.markets[1].rerolled);
                assert(!rolled.journey.markets[1].receipt && rolled.journey.inventory.coins==2);
                assert(rolled.panel.selection[seat]==Market::save);
                tick('D');
                host::trying_blocked_item=true;
                confirm();
                host::trying_blocked_item=false;
                const auto blocked=local_play::snapshot();
                assert(blocked.panel.selection[seat]==Market::reroll && !blocked.panel.locked[seat]);
                assert(blocked.panel.ballot==rolled.panel.ballot && blocked.journey.inventory.coins==2);
                tick('A');
                purchased_good=Good::pass;
            }
            confirm();
            auto bought=local_play::snapshot();
            assert(bought.journey.pending==Decision::none && bought.journey.choice[1]==1);
            assert(bought.journey.markets[1].receipt==(walking?1u:Market::save+1));
            assert(bought.journey.inventory.coins==(walking?0u:2u) && bought.journey.inventory.earned==opener_coins);
            assert(bought.journey.inventory.owned==(walking?1u<<unsigned(purchased_good):0u));
        }
        if (walking) {
            auto visit=[&](bool split) {
                assert(room::walking() && room::ready(games));
                auto settings=block;
                // Arena supplies a fresh plan with logical teams on each visit.
                for (unsigned port=0; port<4; ++port) {
                    settings[0x69+36*port]=port/2;
                    settings[0x61+36*port]=port/2;
                    assert(room::rival_pilot(settings[0x60+36*port])<0);
                }
                room::plan_ready(games+1);
                assert(room::setup("arena:ARENA#0:"+std::to_string(games),"ARENA#0","ARENA#1",settings));
                reset_rules(settings);
                room::rules(settings);
                assert(settings[11]==0xff && !(settings[1]&1));
                assert(settings[0x30]==0x3f && settings[0x31]==0x80 && !settings[0x32] && !settings[0x33]);
                assert(settings[0x71]==a && settings[0x95]==b);
                for (unsigned port=0;port<4;++port) {
                    const auto base=0x60+36*port;
                    assert(!settings[base+11] && !(settings[base+12]&0x20));
                }
                assert(settings[15]==85 && settings[0x61+72]==3 && settings[0x61+108]==3);
                auto input=[&](unsigned f,unsigned port,bool trophies,unsigned button) {
                    uint8_t pre[66]{}, post[64]{};
                    pre[3]=post[3]=f;
                    pre[4]=post[4]=port;
                    post[8]=14;
                    // -18.0 at the trophies or -66.0 at the tree.
                    post[9]=trophies?0xc1:0xc2;
                    post[10]=trophies?0x90:0x84;
                    pre[48]=button>>8;
                    room::pre_frame(pre,sizeof pre);
                    room::post_frame(post,sizeof post);
                };
                assert(!room::hud_damage(37,1));
                // Agree to heal P2, undo and then choose P1 in the same visit.
                for (unsigned f=0; f<=38; ++f) {
                    for (unsigned port=0;port<2;++port)
                        input(f,port,f<2 || port==0,f==1?Portal::take:f==38?Portal::cancel:0);
                    // During the P2 heal, one fighter moves back to the tree.
                    // The effect must follow the fighter, not the trophy spot.
                    if (f==12 && hearts) {
                        const auto& portal=room::room();
                        assert(portal.treatment()==Choice::heal_b);
                        assert(portal.fighters[1].frame==12);
                        assert(portal.fighters[1].x==(portal.leader==1?-18.f:-66.f));
                    }
                    assert(room::hud_damage(f,0)==int(a) && !room::hud_damage(f,2));
                    if (!hearts) assert(room::hud_damage(f,1)==int(b));
                }
                if (hearts) {
                    assert(room::hud_damage(37,1)==0);
                    if (b) assert(room::hud_damage(38,1)==int(b));
                }
                if (config.goals==Goals::off) assert(!room::room().rush);
                else if (config.length==7) assert(bool(room::room().rush)==(n==3));
                if (room::room().rush) {
                    target_round(seat);
                    tick();
                    const auto won=local_play::snapshot();
                    ++hearts;
                    assert(won.portal.rush->cleared && won.hearts==hearts);
                    assert(won.opening->hearts==hearts && won.goals_met==earned);
                }
                for (unsigned port=0;port<2;++port) input(45,port,false,0);
                for (unsigned port=0;port<2;++port) input(46,port,false,(!port || !split)?Portal::take:0);
                assert(room::hud_damage(46,1)==int(b));
                assert(room::hud_damage(46,0)==int(a));
                tick();
                const auto pending=local_play::snapshot();
                assert(pending.walking && pending.hearts==hearts && pending.damage[0]==a && pending.damage[1]==b);
                assert(pending.opening.has_value()==!split);
                if (pending.opening) {
                    assert(pending.opening->hearts==hearts-unsigned(hearts>0));
                    assert(pending.opening->damage[0]==(hearts?0:a) && pending.opening->damage[1]==b);
                }
                assert(pending.score.rounds==games-visits);
                for (unsigned i=0;i<2;++i) {
                    // The fixture credits one 10% hit to each teammate per
                    // attempt. Extra visits and split ballots add nothing.
                    assert(pending.score.last[i].dealt==10);
                    assert(pending.score.players[i].dealt==10*(games-visits));
                }
                room::report(++games,330,6,-1,players);
                room::report(games,330,6,-1,players);
                assert(!room::hud_damage(37,1));
                assert(!room::ready(games) && local_play::snapshot().hearts==hearts);
                if (dropped) room::link_lost();
                settle();
                ++visits;
                const auto after=local_play::snapshot();
                assert(after.departures==pending.departures+unsigned(!split && !disputed && !dropped));
                assert(after.cleared==n && after.goals_played==settled && after.attempts==games-visits+unsigned(!split && !disputed && !dropped));
                if (disputed || dropped) {
                    assert(after.panel.screen==Screen::interrupted && after.hearts==hearts);
                    assert(after.damage[0]==a && after.damage[1]==b && !room::ready(games));
                } else if (split) {
                    assert(after.revote && after.walking && after.hearts==hearts);
                    assert(after.damage[0]==a && after.damage[1]==b);
                } else {
                    assert(!after.walking && !after.opening && after.hearts==pending.opening->hearts);
                    assert(after.damage[0]==pending.opening->damage[0] && after.damage[1]==pending.opening->damage[1]);
                    if (hearts) { --hearts; a=0; }
                }
            };
            if (n==1) {
                visit(true);
                if (disputed || dropped) return;
            }
            visit(false);
            if (adventure_test && n==1) {
                const auto healed=local_play::snapshot();
                assert(!room::walking() && room::ready(games));
                assert(healed.encounter==2 && healed.upcoming.opponents==selected_adventure_pair);
                assert(healed.damage[0]==a && healed.damage[1]==b && healed.hearts==hearts);
            }
            ++n;
            continue;
        }
        const auto rest = local_play::snapshot();
        assert(rest.panel.screen == Screen::rest);
        assert(rest.damage[0] == a && rest.damage[1] == b);
        if (n == 1) {
            // P2 opens the local map while P1 is free to vote. No map packet.
            tick(seat ? 'H' : 'F');
            auto browsing = local_play::snapshot().panel;
            assert(browsing.map_fight == (seat ? 2u : 0u));
            assert(!browsing.locked[1]);
            settle();
            assert(local_play::snapshot().panel.locked[0]);
            tick(seat ? 'D' : 0);
            confirm();
            assert(local_play::snapshot().revote && local_play::snapshot().goals_played == settled);
            tick(seat ? 0 : 'D');
        } else
            tick('D');
        confirm();
        if (adventure_test && n==1) {
            const auto healed=local_play::snapshot();
            assert(!room::walking() && room::ready(games));
            assert(healed.encounter==2 && healed.upcoming.opponents==selected_adventure_pair);
            assert(healed.damage[0]==0 && healed.damage[1]==b && healed.hearts+1==hearts);
        }
        if (hearts) {
            --hearts;
            a = 0;
        }
        ++n;
    }
}

int main() {
    if (local_play::solo()) {
        const auto n=room::enemy_count();
        std::vector<uint8_t> block(0x138);
        for (unsigned i=0;i<4;++i) {
            auto* port=block.data()+0x60+0x24*i;
            port[0]=i<2 ? i : room::opponent(i==2);
            port[1]=port[9]=i/2;
        }
        assert(room::setup("arena:ARENA#0:0","ARENA#0","ARENA#1",block));
        room::rules(block);
        for (unsigned i=0;i<4;++i) {
            auto* port=block.data()+0x60+0x24*i;
            bool enemy=i==2 || (i==1 && n==3) || (i==3 && n>1);
            assert(port[1]==(!i?0:enemy?1:3));
            if (enemy) assert(port[9]==1 && port[2]==1);
        }
        return 0;
    }
    stage_validator();
    alarm(10);
    int fd[2];
    assert(!socketpair(AF_UNIX, SOCK_SEQPACKET, 0, fd));
    auto child = fork();
    assert(child >= 0);
    if (!child) {
        close(fd[0]);
        exercise(1, fd[1]);
        _exit(0);
    }
    close(fd[1]);
    exercise(0, fd[0]);
    int status;
    assert(waitpid(child, &status, 0) == child && status == 0);
}

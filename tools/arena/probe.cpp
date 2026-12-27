#include "probe.hpp"
#include "room_objects.hpp"
#include "replay_tail.hpp"
#include "rest_hud.hpp"
#include "room_audio.hpp"
#include "play.hpp"
#include "partner.hpp"
#include "../hle/phillip_ai.h"
#include <map>
#include <cstring>
#include "run.hpp"
#include "rules.hpp"
#include "score.hpp"
#include "pair.hpp"
#include <chrono>
#include <cstdlib>
#include <cstdio>
#include <optional>
#include <string>

namespace coop_probe {
using namespace campaign;
namespace {
Run run = [] {
    const char* settings = std::getenv("COOP_CLASSIC");
    if (!settings) return Run{};
    const auto config = Classic::parse(settings);
    if (config.true_solo() && !local_play::solo()) throw std::invalid_argument("True Solo requires local Solo");
    if (const auto fight = std::getenv("COOP_FIGHT");
        fight && config.mode==Mode::classic && local_play::enabled() && !local_play::paired() && !local_play::assist())
        return Run::single_fight(config, unsigned(std::strtoul(fight,nullptr,10)));
    if (std::getenv("COOP_FINALE_REHEARSAL") && local_play::assist() && !local_play::paired())
        return Run::finale_rehearsal(config);
    return Run(config);
}();
Round round_stats;
// Only the replay sink calls post_frame. On Enrage fights ReplayTail has
// already replaced predictions and withheld the entire rollback window.
// Compare both leaders on the same confirmed frame, in itinerary order.
struct Enrage {
    int frame=-1, triggered=-1;
    std::array<int,3> stocks{-1,-1,-1};

    void observe(const Encounter& fight, bool swapped, int number, unsigned port, unsigned left) {
        if (number<0 || number<frame || !fight.enemy_port(port)) return;
        if (number!=frame) {
            frame=number;
            stocks={-1,-1,-1};
        }
        if (triggered>=0) return;
        const auto index=port==1 ? 2 : (port-2)^unsigned(swapped);
        if (left>fight.stocks(fight.opponents[index])) return;
        stocks[index]=int(left);

        bool lost=false, survivor=false;
        for (unsigned i=0;i<fight.enemy_count;++i) {
            if (stocks[i]<0) return;
            const auto id=fight.opponents[i];
            lost |= unsigned(stocks[i])<fight.stocks(id);
            survivor |= stocks[i]>0 && fight.pilot(id);
        }
        if (lost && survivor) {
            triggered=frame;
            std::fprintf(stderr,"enrage: confirmed frame %d reaction %s\n",frame,fight.reaction_text(true).c_str());
        }
    }
} enrage;
Partner partner;
Rivals rivals;
bool rivals_swapped=false;
std::optional<RivalStocks> reported_rivals;
Score score;
Player seats[2];
unsigned active = 0;
Ending reported = Ending::none;
unsigned planned = 0;
// Arena numbers every scene. The campaign and career number combat attempts.
unsigned visits = 0;
// Presentation serial. Visits also count split ballots and cannot drive the flash.
unsigned departures = 0;
Portal portal;
RestHud hud;
room_objects::Strikes strikes;
static_assert(room_objects::Strikes::capacity>ReplayTail::delay+1);
std::array<int,2> shown{-1,-1};
struct Press { int frame=-1; unsigned buttons=0; };
std::array<Press,2> held{};
ResultGate gate;
Finish first_finish{}, second_finish{};
unsigned reported_frames = 0;
std::chrono::steady_clock::time_point deadline;
void commit(Finish a, Finish b, unsigned frames);
void depart();

bool option(const char* name) {
    static const std::string value=[] {
        const auto* probe=std::getenv("COOP_PROBE");
        return std::string(probe ? probe : "");
    }();
    return value==name;
}

void stop() {
    run.disconnect(run.id());
    std::fprintf(stderr, "coop: interrupted\n");
}
}

Ending ending() { return reported; }
unsigned confirmed_departures() { return departures; }

bool pro_partner_active() {
    return local_play::trained_partner() && run.phase()==Phase::fight && run.upcoming().supports_pro();
}

static bool team_attack() {
    return active && run.phase()==Phase::fight && run.classic() && run.classic()->friendly_fire;
}

void guard_rival(const MuGhostObs& obs,MuGhostAct& act) {
    rivals.guard(obs,team_attack(),act);
}

int partner_combat_frame() {
    if (!active || !pro_partner_active()) return -1;
    const auto team=round_stats.latest_team();
    return team ? team->frame : -1;
}

void partner_input(host::PadState& out,uint64_t command) {
    out = active && run.phase()==Phase::fight ?
        partner.pad(phillip_ai::act,team_attack(),PartnerCommands::for_game(command,active)) :
        host::PadState{};
}

bool sleeping_rival(const MuGhostObs& fighter) {
    // A final KO leaves the entity in Sleep even after its post-frames
    // stop. Require both a stockless sleeper and a final zero-stock post
    // older than the whole prediction window. The game still polls after
    // ReportGame clears active. Setup clears the history for the next scene.
    constexpr unsigned sleep_action=11;
    return fighter.self.motion==sleep_action && fighter.self.num[5]==0 &&
        fighter.match_frame>ReplayTail::delay &&
        round_stats.rival_out(fighter.slot,fighter.match_frame-ReplayTail::delay-1);
}

static bool walk=std::getenv("COOP_WALK")!=nullptr;
void set_walk(bool enabled) { walk=enabled; }
bool walking() {
    return walk && run.phase()==Phase::rest && run.decision()==Decision::none && run.classic();
}

void bind_room(void (*bind)(const RestHooks*)) {
    if (!std::getenv("COOP_WALK")) return;
    static const RestHooks hooks{
        [](RestScene* out) -> int {
            if (!walking()) return 0;
            *out=room_objects::scene(run);
            out->targets=portal.rush.has_value();
            return 1;
        },
        [](unsigned i, RestPose* out) {
            if(i==3 || i==4) {
                const unsigned who=i-3;
                const int age=portal.vote_frame-portal.pickup_frame;
                const auto& f=portal.fighters[who];
                const bool heal=portal.treatment()==(who?Choice::heal_b:Choice::heal_a);
                *out={heal && f.frame>=0 && age>=0 && age<48,f.x,f.y,age/48.f,0};
            } else if(i==2) *out=portal.rush?room_objects::reward(*portal.rush):RestPose{};
            else *out=run.hearts()?room_objects::pose(portal,i):RestPose{};
        },
        local_play::game_page,
        [](RestPose* out) {
            *out={int(portal.agreed()),Portal::exit_x,2,portal.approach(),float(std::max(0,portal.vote_frame)%90)};
        },
        [](unsigned i,RestPose* out) {
            *out={};
            if(!portal.rush || i>=5) return;
            const auto& rush=*portal.rush;
            auto [x,y]=rush.targets[i];
            if(rush.broken_frame[i]>=0) {
                int age=rush.frame-rush.broken_frame[i];
                if(age<24) *out={2,float(x),float(y),1-age/24.f,float(age)};
                return;
            }
            if(rush.expired) return;
            *out={1,float(x),float(y),1,0};
        },
        [](unsigned mask,int trophies) {
            room_objects::items.store(mask);
            room_objects::stands.store(true);
            std::fprintf(stderr,"Sanctuary engine: Heart mask %u, %d trophies\n",mask,trophies);
        },
        [](int live) { room_objects::course=live; },
        [](int frame,unsigned slot,const float* boxes,unsigned count) {
            if(!portal.rush || !walking()) return;
            unsigned mask=0;
            for(unsigned i=0;i<count;++i,boxes+=5)
                mask|=portal.rush->strike(boxes[0],boxes[1],boxes[2],boxes[3],boxes[4]);
            strikes.record(frame,slot,mask);
        },
        []()->unsigned { return walking()?1+room_objects::sky.load():0; },
        [](int* steps) -> int {
            if (!run.true_solo()) return 0;
            *steps=local_play::solo_costume_steps();
            return 1;
        }
    };
    bind(&hooks);
    room_objects::bound=true;
}

Music music(unsigned major, unsigned minor, std::optional<uint32_t> request, uint32_t room_track) {
    // Slippi goes through character select and a VS scene even for Rest.
    // Start the disc's room theme under the title, then keep its position
    // when the stage asks for that same song. Never change the master gain.
    static bool carrying=false;
    if (major!=8 || !run.classic() || !local_play::enabled()) {
        carrying=false;
        return Music::normal;
    }
    const bool rest=walking();
    const bool leaving=visits && run.phase()==Phase::fight;
    // Game! stops the music before the portal's covered exit. Let the
    // jukebox crossfade to the real VS request instead of leaving a gap.
    if (!request) {
        if (carrying && (rest || leaving)) return Music::skip;
        carrying=false;
        return Music::normal;
    }
    // Choosing a route holds on the hidden roster. Never start its song.
    if (minor==0 && (rest || leaving || run.decision()!=Decision::none)) return Music::skip;
    if (rest && minor==4) {
        if (!room_track || carrying) return Music::skip;
        carrying=true;
        return Music::sanctuary;
    }
    if (rest && minor==2 && carrying && *request==room_track) return Music::skip;
    carrying=false;
    return Music::normal;
}

const Portal& room() { return portal; }

std::optional<int> hud_damage(int frame, unsigned slot) {
    if (slot>=2 || !walking() || !portal.started) return {};
    return hud.damage(frame,seats[slot]);
}

void observe_hud(int slot, int damage) {
    if (slot<0 || slot>=2 || !walking() || !portal.started || shown[slot]==damage) return;
    shown[slot]=damage;
    std::fprintf(stderr,"sanctuary: HUD P%u %d\n",unsigned(seats[slot])+1,damage);
}

void rules(std::vector<uint8_t>& block) {
    if (!walking()) {
        campaign::apply_rules(run, block);
        // Arena overwrites Direct's pause bit with the shared lobby default.
        // Only the two local consoles may use the real VS pause routine.
        if(std::getenv("COOP_CONTINUOUS") && !local_play::paired())
            block.at(2)&=~0x08;
        return;
    }
    // Use the installed game's Rest area and its own portal collision.
    // No opposing team, timer, friendly fire or random item spawns.
    block.at(0x0e)=0;
    block.at(0x0f)=85;
    block.at(0)=0x10;
    block.at(3)=0xcc;
    block.at(1)&=~1;
    for (unsigned i=0x10;i<0x14;++i) block.at(i)=0;
    for (unsigned i=0;i<4;++i) block.at(0x61+0x24*i)=i<(run.true_solo()?1u:2u) ? 0 : 3;
}
bool competitive() { return campaign::competitive(run); }

bool duo() { return option("duo"); }
bool true_solo() { return run.true_solo(); }

unsigned enemy_count() { return walking() ? 0 : run.upcoming().enemy_count; }

int rival_pilot(unsigned fighter) {
    if (!duo() || run.phase()!=Phase::fight) return -1;
    const auto* p=run.upcoming().pilot(fighter);
    return p ? p->controller : -1;
}
unsigned rival_level() { return run.upcoming().pilot_level(); }
bool enrage_fight() {
    return run.phase()==Phase::fight && run.upcoming().twist==Twist::enrage;
}
bool enraged() { return active && enrage.triggered>=0 && enrage_fight(); }
unsigned ai_rules() { return run.classic() ? run.classic()->ai_rules() : 0; }
bool bosses_enabled() {
    static const bool enabled=[] {
        const auto value=std::getenv("MELEE_PRO_AI_BOSS");
        return value && std::strcmp(value,"1")==0;
    }();
    return enabled && room_tier!=0;
}
bool boss_rival(unsigned slot) {
    return bosses_enabled() && active && run.phase()==Phase::fight &&
        boss_seat(run.upcoming(),slot,rivals_swapped,run.number()==run.size(),enraged());
}
unsigned rival_target(MuGhostObs& fighter) {
    return active && run.phase()==Phase::fight ? rivals.apply(fighter) : 4;
}
bool enrage_banner() { return enraged() && enrage.frame-enrage.triggered<150; }
unsigned rival_delay() { return run.upcoming().extra_delay(enraged()); }

namespace {
// A private two-seat, one-Run fixture. Arena's reliable room link can deliver
// a vote before this machine receives its own final ReportGame.
constexpr uint8_t vote_kind = 0xe1;
std::map<unsigned, Choice> received;
DecisionExchange decisions;
unsigned sent = 0, ticks = 0;
void show_next() {
    std::fprintf(stderr, "coop: next A %u B %u hearts %u\n",
                 run.damage(Player::a), run.damage(Player::b), run.hearts());
}
}

// Arena keeps its scene counter and room connection. All per-Run evidence
// belongs to the previous selection and cannot confirm a new encounter.
void reset_local_rounds() {
    score={}; round_stats={}; reported_rivals.reset(); gate={}; decisions={};
    active=planned=sent=ticks=reported_frames=0;
    received.clear(); portal={}; hud={}; strikes={}; enrage={}; held={};
    reported=Ending::none;
}

int session_change() {
    const int change=local_play::session_change(run);
    if(change>=0) visits=departures=0;
    return change;
}

bool menu_tick(unsigned seat, unsigned games, uint8_t& fighter, const local_play::Send& send) {
    if (!local_play::enabled()) return true;
    if ((run.phase() == Phase::fight || walking()) && !gate.pending().empty()) {
        if (gate.needs_send() && send(gate.pending())) gate.sent();
        if (gate.ready() || std::chrono::steady_clock::now() >= deadline) {
            if (gate.matches()) {
                if (walking()) {
                    std::fprintf(stderr,"sanctuary: confirmed scene %u with peer\n",next_game());
                    depart();
                } else {
                    std::fprintf(stderr, "coop: confirmed game %u with peer\n", next_game());
                    commit(first_finish, second_finish, reported_frames);
                }
            } else {
                std::fprintf(stderr, "coop: %s game %u\n", gate.ready() ? "result mismatch" : "result timeout", next_game());
                stop();
            }
            gate = {};
        }
    }
    const auto prior = run.id().run;
    const bool started = local_play::tick(seat, games >= visits ? games-visits : 0, fighter, run, score, send);
    if (duo() && (run.phase()==Phase::fight || run.phase()==Phase::rest)) {
        auto warm=[](const Pilot* p,unsigned opponents=0) {
            if (p) phillip_ai::prewarm(p->controller,p->character,opponents);
        };
        auto warm_fight=[&](const Encounter& fight) {
            for (unsigned i=0;i<2 && i<fight.enemy_count;++i) {
                const bool rl=bosses_enabled() && boss_seat(fight,i+2,false,
                    run.upcoming_number()==run.size(),fight.twist==Twist::enrage);
                warm(fight.pilot(fight.opponents[i]),rl ? local_play::policy_opponents() : 0);
            }
            if (fight.supports_pro()) warm(local_play::partner_to_warm());
        };
        warm_fight(run.upcoming());
        if (run.decision()==Decision::fork && run.journey().fork(run.upcoming_number()))
            warm_fight(run.journey().alternative[run.upcoming_number()-1]);
    }
    if (prior != run.id().run) {
        received.clear();
        decisions={};
        score = {};
        ticks = sent = 0;
    }
    // Both seats must see the same choice before the room edits either bot.
    if (run.decision()!=Decision::none) {
        const auto ballot=run.ballot();
        const auto step=run.decision();
        const auto pick=local_play::vote(seat,ballot);
        if (!decisions.tick(run,seat,pick,send)) {
            std::fprintf(stderr,"journey: choice evidence mismatch on ballot %u\n",ballot);
            stop();
        } else if (run.ballot()!=ballot) {
            const auto& f=run.upcoming();
            const bool chosen=run.mode()==Mode::adventure && !run.revote();
            std::fprintf(stderr,"journey: step %u ballot %u %s pick %d fight %u stage %u CPUs %u %u level %u goal %u damage %u %u hearts %u%s%s\n",
                unsigned(step),ballot,run.revote()?"split":"agreed",pick,run.upcoming_number(),f.stage,
                f.opponents[0],f.opponents[1],f.level,unsigned(f.challenge),
                run.damage(Player::a),run.damage(Player::b),run.hearts(),
                chosen?" path ":"",chosen?path_title(f.path):"");
            if (run.mode()==Mode::roguelike) {
                const auto& bag=run.journey().inventory;
                std::fprintf(stderr,"journey: balance ballot %u coins %u earned %u upgrades %u seed wins %u\n",
                             ballot,bag.coins,bag.earned,bag.owned,bag.seed_wins);
            }
        }
        return false;
    }
    return started;
}
uint8_t opponent(bool host) { return run.upcoming().opponents[host ? 0 : 1]; }
unsigned next_game() {
    // Arena indexes attempts, including continues. During Rest the room
    // prepares the next pair while the players decide on healing.
    return visits + local_play::base() + run.id().encounter + (run.phase() == Phase::rest);
}

void link_lost() {
    if (local_play::enabled() && run.phase() == Phase::fight) return stop();
    if (run.phase() != Phase::rest) return;
    run.disconnect(run.id());
    if (run.phase() == Phase::interrupted)
        std::fprintf(stderr, "coop: peer left at Rest, interrupted, hearts %u\n", run.hearts());
}

bool receive_vote(const std::vector<uint8_t>& m) {
    if (local_play::receive_menu(m) || decisions.receive(m,run)) return true;
    if (!m.empty() && m[0] == result_kind) {
        if (local_play::paired() && (run.phase()==Phase::fight || walking()) && (active || !gate.pending().empty()))
            gate.receive(m, next_game());
        return true;
    }
    if (m.empty() || m[0] != vote_kind) return false;
    if (m.size() != 18 || m[1] > unsigned(Choice::heal_b)) return true;
    uint64_t attempt;
    uint32_t encounter, ballot;
    std::memcpy(&attempt, m.data()+2, 8);
    std::memcpy(&encounter, m.data()+10, 4);
    std::memcpy(&ballot, m.data()+14, 4);
    if (attempt == run.id().run && encounter == run.id().encounter &&
        ballot >= run.ballot() && ballot <= run.ballot()+1)
        received.emplace(ballot, static_cast<Choice>(m[1]));
    return true;
}

void vote_tick(unsigned index, const std::function<bool(const std::vector<uint8_t>&)>& send) {
    if (walking() || run.decision()!=Decision::none || run.phase() != Phase::rest || index > 1) return;
    const auto id = run.id();
    const auto ballot = run.ballot();
    static const auto script=[]() -> std::optional<std::string> {
        if (const auto* votes=std::getenv("COOP_VOTES")) return std::string(votes);
        return {};
    }();
    if (!script && !local_play::enabled()) return stop();
    const auto me = seats[index];
    const auto other = seats[1-index];
    ++ticks;
    if (ticks == 180)
        std::fprintf(stderr, "coop: still waiting ballot %u hearts %u\n", ballot, run.hearts());
    int pick = -1;
    if (local_play::enabled()) pick = local_play::vote(unsigned(me), ballot);
    else if (ballot <= script->size() && (me == Player::a || ticks >= 60))
        pick = (*script)[ballot - 1] - '0';
    if (sent != ballot && pick >= 0) {
        const auto choice = static_cast<uint8_t>(pick);
        if (choice > unsigned(Choice::heal_b)) return stop();
        std::vector<uint8_t> message(18);
        message[0] = vote_kind;
        message[1] = choice;
        std::memcpy(message.data()+2, &id.run, 8);
        std::memcpy(message.data()+10, &id.encounter, 4);
        std::memcpy(message.data()+14, &ballot, 4);
        if (!send(message)) return;
        std::fprintf(stderr, "coop: sent ballot %u player %u choice %u tick %u\n",
                     ballot, unsigned(me), choice, ticks);
        run.confirm(id, ballot, me, static_cast<Choice>(choice));
        sent = ballot;
    }
    auto remote = received.find(ballot);
    if (remote != received.end()) {
        std::fprintf(stderr, "coop: received ballot %u player %u choice %u\n",
                     ballot, unsigned(other), unsigned(remote->second));
        run.confirm(id, ballot, other, remote->second);
        received.erase(remote);
    }
    if (run.revote() && run.ballot() != ballot) {
        std::fprintf(stderr, "coop: split vote hearts %u\n", run.hearts());
        ticks = 0;
    }
    if (run.phase() == Phase::fight) {
        ticks = 0;
        show_next();
    }
}

bool enabled() {
    return duo() || option("fixture") || option("save") || option("heal-a") || option("heal-b") || option("victory");
}

unsigned stage(const std::string&) {
    return option("victory") ? route.front().stage : run.upcoming().stage;
}

// During a retry the old selection is still polled while bot edits travel
// over the room link. Only accept a lock after Arena has rebuilt its plan.
void plan_ready(unsigned game) { planned = game; }
bool ended() {
    return !gate.pending().empty() || (run.phase() != Phase::fight && !walking()) || planned != next_game();
}

void cancel_setup() {
    if (ended()) return;
    active = 0;
    run.disconnect(run.id());
    std::fprintf(stderr, "coop: setup cancelled before play\n");
}

bool ready(unsigned games) {
    return gate.pending().empty() && (run.phase() == Phase::fight || walking()) && games + 1 == next_game();
}

bool setup(const std::string& match, const std::string& first, const std::string& second,
           std::vector<uint8_t>& block) {
    const auto encounter = run.number();
    if ((run.phase() != Phase::fight && !walking()) || match != "arena:ARENA#0:" + std::to_string(next_game() - 1)
        || block.size() < 0x60 + 4 * 0x24
        || !((first == "ARENA#0" && second == "ARENA#1") ||
             (first == "ARENA#1" && second == "ARENA#0"))) {
        stop();
        return false;
    }
    const bool reversed = std::getenv("COOP_REVERSE") != nullptr;
    seats[0] = (first == "ARENA#0") != reversed ? Player::a : Player::b;
    seats[1] = seats[0] == Player::a ? Player::b : Player::a;
    rivals = {};
    rivals.trained=0;
    const bool solo=run.true_solo();
    if (solo && seats[0]!=Player::a) { stop(); return false; }
    rivals.solo=solo;
    rivals.enemies=enemy_count();
    if (!walking()) rivals.stage=run.upcoming().stage;
    for (unsigned i = 0; i < 4; ++i) {
        auto* slot = block.data() + 0x60 + i * 0x24;
        const bool player=i<(solo ? 1u : 2u);
        if (solo && !player && (walking() || !run.upcoming().enemy_port(i))) {
            slot[1]=3;
            slot[2]=0;
            continue;
        }
        if (solo && i==1) {
            slot[0]=run.upcoming().opponents[2];
            slot[1]=1;
            slot[9]=1;
        }
        const bool pro=i>=2 && rival_pilot(slot[0])>=0;
        if (pro) rivals.trained|=1u<<(i-2);
        const auto pack=local_play::model_pack();
        if ((pro && pack<(expanded(run.upcoming().ai) ? 2u : 1u)) ||
            slot[1] != (player || pro ? 0 : 1) || slot[9] != (player ? 0 : 1)) {
            stop();
            return false;
        }
        // The hidden local client always owns P2. Ordinary Solo gives the
        // game that seat. Only the opted-in model may send it real fight pads.
        if (!solo && local_play::solo() && i < 2 && seats[i] == Player::b) {
            if (pro_partner_active()) {
                const auto* pilot=pilot_for(slot[0],pack==2);
                if (!pilot || !pack) { stop(); return false; }
                if (active!=next_game() && local_play::guest()) {
                    if (!phillip_ai::available(pilot->controller)) { stop(); return false; }
                    partner.begin(i,*pilot,run.upcoming().stage);
                    std::fprintf(stderr,"partner: game %u P%u fighter %u reaction %uf\n",
                                 next_game(),i+1,slot[0],policy_delay(slot[0]));
                }
            } else {
                slot[1] = 1;
                slot[0xF] = local_play::teammate_level();
            }
        }
        // The Teams loader replaces individual outfits with its own team
        // costumes. Keep Arena's logical sides intact, changing only the
        // game block before the two machines hash it.
        if (run.classic() && local_play::enabled()) {
            const auto color=solo ? 0u : local_play::team_color();
            slot[9]=uint8_t(player ? color : color==1 ? 0 : 1);
        }
        slot[2] = player ? 1 : run.upcoming().stocks(slot[0]);
        // Same field populated by yougame::lobby::apply, before setup hashing.
        if (!player && run.classic()) slot[0xF] = i==1 ? std::min(5u,unsigned(run.upcoming().level)) : run.upcoming().level;
        unsigned damage = player ? run.damage(seats[i]) : 0;
        if (run.phase()==Phase::fight) damage=player ?
            team_opening(run.journey().inventory,run.upcoming().twist,damage) :
            opening_damage(run.upcoming().twist,damage);
        // A high-damage CPU fixture makes a scripted first win practical.
        const bool full_test = local_play::assist() && !local_play::paired() &&
                               run.classic() && std::getenv("COOP_FULL_REHEARSAL");
        if (i >= 2 && (!local_play::enabled() || local_play::assist()) && !option("fixture") &&
            (encounter == 1 || option("victory") || full_test)) damage = 300;
        if (i == 0 && encounter == 2 && std::getenv("COOP_MISMATCH")) ++damage;
        slot[0x10] = damage >> 8;
        slot[0x11] = damage & 255;
    }
    if (solo && active!=next_game()) for (unsigned i=0;i<4;++i) {
        const auto* slot=block.data()+0x60+i*0x24;
        std::fprintf(stderr,"solo: game %u port %u type %u team %u fighter %u stocks %u level %u\n",
                     next_game(),i,slot[1],slot[9],slot[0],slot[2],slot[15]);
    }
    if (walking()) {
        if (active!=next_game()) {
            portal={};
            hud={};
            strikes={};
            shown={-1,-1};
            portal.solo=local_play::solo();
            portal.true_solo=solo;
            portal.leader=unsigned(seats[0]);
            portal.rush=TargetRush::begin(run);
            // Virtual practice can rehearse a real course on the first visit.
            if(local_play::assist() && !local_play::paired() && std::getenv("COOP_TEST_STRIKE"))
                portal.rush=TargetRush{run.id(),TargetRush::courses[0]};
            held={};
            std::fprintf(stderr,"sanctuary: visit %u before fight %u hearts %u\n", visits+1,run.upcoming_number(),run.hearts());
        }
    } else if (run.classic()) {
        const auto& fight = run.upcoming();
        const auto a = block[0x60 + 2*0x24], b = block[0x60 + 3*0x24];
        if (fight.enemy_count==1 ? a!=fight.opponents[0] : !((a==fight.opponents[0] && b==fight.opponents[1]) ||
              (b==fight.opponents[0] && a==fight.opponents[1]))) {
            stop();
            return false;
        }
        rivals_swapped=a!=fight.opponents[0];
        if (active != next_game() && next_game()==1 && run.mode()!=Mode::classic)
            std::fprintf(stderr, "journey: %s seed %u\n",run.classic()->mode_label(),run.classic()->seed);
        if (active != next_game() && next_game()==1)
            std::fprintf(stderr, "lineup: %s goals %s finale %s\n", run.classic()->lineup_label(),
                         run.classic()->goals_label(), run.classic()->finale_label());
        if (active != next_game() && fight.pilot_count())
            std::fprintf(stderr,"pilots: game %u P3 %d P4 %d reaction %s\n",next_game(),
                         rival_pilot(a),rival_pilot(b),fight.reaction_text().c_str());
        if (active != next_game() && fight.captain)
            std::fprintf(stderr,"captain: game %u leader %u stocks %u %u\n",next_game(),
                         fight.opponents[0],fight.stocks(a),fight.stocks(b));
        if (active != next_game() && fight.theme)
            std::fprintf(stderr, "themed: game %u %s level %u\n", next_game(), fight.theme, fight.level);
        if (active != next_game())
            std::fprintf(stderr, "classic: seed %u game %u fight %u/%u stage %u pair %u %u level %u hearts %u\n",
                         run.classic()->seed, next_game(), encounter, run.size(), fight.stage, a, b, fight.level, run.hearts());
    }
    enrage = {};
    round_stats = {};
    round_stats.configure(run.upcoming(),solo);
    reported_rivals.reset();
    reported = Ending::none;
    active = next_game();
    return true;
}

// Pre- and post-frame payloads exclude the event byte. Use the engine's
// applied buttons for this frame and slot, never the host's raw polling time.
void pre_frame(const uint8_t* p, uint32_t size) {
    if (!active || size<50 || p[5] || p[4]>=2 || !walking()) return;
    held[p[4]]={int32_t(u32(p)),unsigned(p[48])*256+p[49]};
}

static bool doubles_goal() {
    return run.classic() && (run.true_solo() || run.classic()->goals==Goals::doubles) && run.challenge()!=Challenge::none;
}

static std::optional<Credit> fight_credit() {
    if (!doubles_goal()) return {};
    const auto& f=run.upcoming();
    std::array<unsigned,2> opening{f.stocks(f.opponents[0]),f.stocks(f.opponents[1])};
    if (rivals_swapped) std::swap(opening[0],opening[1]);
    return round_stats.credit(seats[0]==Player::b,opening,f.stocks(f.opponents[2]));
}

void partner_frame(uint8_t command, const uint8_t* p, uint32_t size) {
    if (!active || run.phase()!=Phase::fight) return;
    if (rivals.trained && command==0x3a && size>=4) rivals.begin_frame(int32_t(u32(p)));
    if (rivals.trained && command==0x38) rivals.observe(p,size);
    if (!local_play::solo()) return;
    if (command==0x38) partner.observe(p,size);
    if (command==0x3b) partner.observe_item(p,size);
}

void post_frame(const uint8_t* p, uint32_t size) {
    if (!active || size < 33 || (!local_play::enabled() && !doubles_goal() && !enrage_fight())) return;
    static const bool opener=std::getenv("COOP_TEST_OPENER")!=nullptr;
    const bool room=walking();
    if (p[5]) return; // Followers never move the portal or count towards round stats.
    if (room) {
        if (p[4]>=2) return;
        const auto frame=int32_t(u32(p));
        const auto pad=held[p[4]];
        const auto player=unsigned(seats[p[4]]);
        const float x=real32(p+9), y=real32(p+13);
        portal.track(frame,player,x,y);
        const auto before=portal.votes;
        if (run.hearts() && pad.frame==frame)
            portal.observe(frame,player,p[7]*256+p[8],x,y,pad.buttons);
        if (frame>=0 && (!run.hearts() || portal.vote_frame==frame)) hud.record(portal,run,frame);
        if (portal.rush) {
            auto& rush=*portal.rush;
            unsigned mask=strikes.read(frame,p[4]),broken=rush.broken;
            const bool running=!rush.cleared && !rush.expired;
            rush.observe(run,frame,player,x,y,portal.solo,mask);
            if (opener && !local_play::paired() && portal.true_solo && !p[4] && frame>=0) {
                const char* status=rush.cleared?"cleared":rush.expired?"expired":"playing";
                if (running && (rush.cleared || rush.expired))
                    std::fprintf(stderr,"rush result visit %u %s hearts %u\n",visits+1,status,run.hearts());
                // Sweep from the far left toward the portal. Report the next
                // live target from this course and keep reporting the way home.
                if (!local_play::guest() && frame%3==0) {
                    TargetRush::Point next{};
                    for (unsigned i=0;i<rush.targets.size();++i)
                        if (rush.broken_frame[i]<0 && rush.targets[i].x<next.x) next=rush.targets[i];
                    std::fprintf(stderr,"rush: %d %.2f %.2f %d %d %.2f %u %s %u\n",
                                 frame,x,y,next.x,next.y,Portal::spot[0],rush.broken,status,run.hearts());
                }
            }
            if(rush.broken!=broken)
                std::fprintf(stderr,"Sanctuary target %u frame %d attack mask %u\n",rush.broken,frame,mask);
        }
        if (portal.votes!=before)
            std::fprintf(stderr,"sanctuary: votes %u %u frame %d\n",unsigned(portal.votes[0]),unsigned(portal.votes[1]),frame);
        if (!p[4] && frame>=0 && !portal.started) {
            portal.started=true;
            std::fprintf(stderr,"sanctuary: movement ready\n");
        }
        return;
    }
    const auto frame=int32_t(u32(p));
    // The private opener driver steers between screenshot decisions. Report
    // both leaders from one replay frame, never a predicted opponent input.
    if (opener && !local_play::guest() && !local_play::paired() && run.true_solo() &&
        frame==-30 && p[4]==0)
        std::fprintf(stderr,"private fight countdown\n");
    if (opener && !local_play::guest() && !local_play::paired() && run.true_solo() &&
        frame>=0 && frame%3==0 && (p[4]==0 || p[4]==2)) {
        static FighterFrame sample;
        if (sample.frame!=frame) {
            sample.frame=frame;
            sample.seen=0;
            sample.stage=rivals.stage;
        }
        sample.observe(p,size);
        if (sample.seen==5) {
            const auto& me=sample.posts[0];
            const auto& cpu=sample.posts[2];
            std::fprintf(stderr,"opener: %d %.2f %.2f %.2f %.2f %.2f %d %d %u\n",
                         frame,sample.edge(),me.num[0],me.num[1],cpu.num[0],cpu.num[1],
                         int(me.num[8]),int(me.num[9]),unsigned(me.motion));
        }
    }
    round_stats.observe(frame, p[4], real32(p+21), p[32], p[31]);
    if (enrage_fight()) enrage.observe(run.upcoming(),rivals_swapped,frame,p[4],p[32]);
}

std::optional<RivalStocks> rival_stocks() {
    if (!active || run.phase()!=Phase::fight) return {};
    return round_stats.rivals(run.upcoming(),rivals_swapped);
}

GoalProgress goal_progress() {
    if (!active || run.phase()!=Phase::fight || run.challenge()==Challenge::none) return {};
    const auto team=round_stats.latest_team();
    if (!team || team->frame < -123) return {};
    // Arena's elapsed ReportGame count includes the countdown. In replays,
    // frame -123 corresponds to elapsed frame 10. Only estimate for display.
    const auto frames=static_cast<unsigned>(int64_t(team->frame)+133);
    const auto twist=run.upcoming().twist;
    const auto& bag=run.journey().inventory;
    return run.goal_progress(campaign_finish(twist,seats[0],team->damage[0],bag),
                             campaign_finish(twist,seats[1],team->damage[1],bag),frames,fight_credit());
}

void report(unsigned game, unsigned frames, int end, int winner, const uint8_t* players) {
    if (!active || active != game || active != next_game()) return;
    partner = {};
    active = 0;
    if (walking()) {
        portal.started=false;
        if (end!=6) return stop();
        reported = Ending::portal;
        if (local_play::paired()) {
            gate.record(portal_outcome(game,frames,run.id(),run.ballot(),run.hearts(),
                                        {run.damage(Player::a),run.damage(Player::b)},portal.votes));
            deadline=std::chrono::steady_clock::now()+std::chrono::seconds(15);
        } else depart();
        return;
    }
    if (end != 3 || winner < -1) return stop();
    if (run.classic()) reported = Ending::combat;
    // ReportGame has four nine-byte player records. Use stock outcome and
    // the synchronized percent, never the damage dealt statistic.
    auto finish = [&](unsigned port) {
        const auto* p = players + port * 9;
        Finish f{seats[port], std::nullopt};
        if (p[1]) f.damage = (unsigned(p[7]) << 8) | p[8];
        std::fprintf(stderr, "coop: game %u port %u stocks %u sync %u percent %u\n",
                     game, port, p[1], p[6], f.damage.value_or(0));
        return campaign_finish(run.upcoming().twist,f.player,f.damage,run.journey().inventory);
    };
    auto a = finish(0);
    auto b = run.true_solo() ? Finish{Player::b,{}} : finish(1);
    // These are the same final stock fields the peer must match. Do not
    // use the live HUD estimate, or commit until the result gate opens.
    // Captain fights use the live stock display without recording a finale attempt.
    if (run.number()==run.size() && run.upcoming().finale!=Finale::elite)
        reported_rivals=RivalStocks::read(run.upcoming(),rivals_swapped,players[19],players[28],players[10]);
    if (game == 1 && option("fixture")) {
        std::fprintf(stderr, "coop: synthetic first win\n");
        a = {Player::a, 37};
        b = {Player::b, 81};
    }
    if (local_play::paired()) {
        first_finish = a;
        second_finish = b;
        reported_frames = frames;
        const auto credit=fight_credit();
        gate.record(outcome(game, frames, {players[1],players[10],players[19],players[28]},
                            {a.damage.value_or(0),b.damage.value_or(0)},
                            {run.challenge(),run.hearts(),run.meets_goal(a,b,frames,credit),credit}));
        deadline = std::chrono::steady_clock::now() + std::chrono::seconds(15);
        return;
    }
    commit(a,b,frames);
}

namespace {
void depart() {
    ++visits;
    if (!portal.leave(run,run.id(),6)) {
        if (!run.revote()) return stop();
        std::fprintf(stderr,"sanctuary: split ballot %u hearts %u\n",run.ballot(),run.hearts());
        return;
    }
    ++departures;
    room_audio::play(room_audio::depart);
    std::fprintf(stderr,"sanctuary: portal visit %u, next fight %u\n", visits,run.number());
    show_next();
    return;
}

void commit(Finish a, Finish b, unsigned frames) {
    const auto game = next_game();
    auto id = run.id();
    // ReportGame froze round_stats by clearing active. There is no new
    // setup until the gate has matched the peer's evidence.
    const bool blitz=run.upcoming().twist==Twist::blitz;
    run.finish(id, a, b, frames, fight_credit());
    // The port log must still match the raw replay. Give the playtest report
    // the confirmed baseline for Heart healing, as the journey logs do below.
    if (blitz && run.mode()==Mode::classic && run.phase()==Phase::rest)
        std::fprintf(stderr,"classic: carryover game %u damage %u %u\n",
                     game,run.damage(Player::a),run.damage(Player::b));
    if (run.mode()==Mode::adventure && run.phase()==Phase::rest) {
        const auto& row=run.review().rows.back();
        std::fprintf(stderr,"journey: win %u prize %u recovery %u damage %u %u hearts %u\n",
                     game,row.prize.hearts,unsigned(row.prize.recovery),
                     run.damage(Player::a),run.damage(Player::b),run.hearts());
    }
    if (run.mode()==Mode::roguelike && run.phase()==Phase::rest) {
        const auto& bag=run.journey().inventory;
        std::fprintf(stderr,"journey: effects %u bounty %u charm %u bell %u\n",
                     game,bag.last_bounty,bag.last_charm,bag.last_bell);
        std::fprintf(stderr,"journey: win %u income %u coins %u seed heart %u damage %u %u hearts %u\n",
                     game,bag.last_income,bag.coins,bag.grew_heart,
                     run.damage(Player::a),run.damage(Player::b),run.hearts());
    }
    std::array<bool, 2> confirmed_fell{};
    for (const auto& f : {a, b}) confirmed_fell[static_cast<unsigned>(f.player)] = !f.damage.has_value();
    const bool stats_ok=local_play::enabled() &&
        score.accept(id.encounter,round_stats,reported_rivals,seats[0]==Player::b,confirmed_fell);
    // The visible career window receives a lobby snapshot. Virtual Solo
    // supplies an empty snapshot to test emission without registration.
    const bool guest=local_play::guest();
    if (run.classic() && !run.single() && local_play::enabled() && !local_play::assist() &&
        duo() && std::getenv("COOP_TROPHIES") && (!guest || local_play::paired()) &&
        (run.phase()==Phase::rest || run.phase()==Phase::victory || run.phase()==Phase::defeat)) {
        const auto& c=*run.classic();
        const bool cleared=run.phase()==Phase::victory && run.cleared()==run.size();
        const auto [p1,p2]=local_play::locked_fighters();
        const unsigned gear=run.mode()==Mode::roguelike ? run.journey().inventory.owned : 0;
        // Never reuse the previous attempt's stats when post-frame data is incomplete.
        const auto [one,two]=stats_ok ? score.last : std::array<Totals,2>{};
        const auto pick=[](unsigned id){ return id<26 ? int(id) : -1; };
        auto* career=std::getenv("COOP_CONTINUOUS") ? std::fopen("/tmp/front/score","a") : nullptr;
        std::fprintf(career ? career : stderr, "record: v13 %u %llu %u %u %u %u %u %u %u %u "
                     "%u %u %u %u %u %u %u %u %u %u %d %d %u %u %u %u %u %u "
                     "%u %u %lld %lld %u %u %lld %lld %u %d %d %u\n",
            game-visits, static_cast<unsigned long long>(id.run), c.seed, run.number(), run.size(),
            unsigned(a.damage.has_value()) + unsigned(b.damage.has_value()), unsigned(run.goal_earned()),
            run.hearts(), unsigned(cleared), unsigned(run.objective()==Objective::earned),
            unsigned(c.difficulty), unsigned(c.stages), unsigned(c.ai), unsigned(c.items), unsigned(c.lineup),
            unsigned(c.goals), unsigned(c.finale), unsigned(local_play::trained_partner()), unsigned(c.special),
            unsigned(c.special==SpecialFreq::off ? legacy_twists : c.twist_mask),
            cleared ? int(p1) : -1, cleared && !c.true_solo() ? int(p2) : -1, c.modifiers(), unsigned(run.mode()), unsigned(guest), gear,
            unsigned(c.boss_mode), unsigned(c.pro_speed), unsigned(stats_ok),
            one.kos, std::llround(one.dealt), std::llround(one.taken), c.true_solo() ? unsigned(!a.damage) : one.deaths,
            two.kos, std::llround(two.dealt), std::llround(two.taken), two.deaths, pick(p1), c.true_solo() ? -1 : pick(p2), unsigned(c.solo_format));
        if(career) std::fclose(career);
    }
    if (run.challenge() != Challenge::none) {
        std::fprintf(stderr, "goal: game %u frames %u progress %u/%u %s\n",
                     game, frames, run.goals_met(), run.goals_played(), run.goal_result().c_str());
        std::fprintf(stderr, "challenge: game %u %s %s hearts %u total %u\n", game,
                     describe(run.challenge(),false,run.true_solo()).title, run.review().rows.back().status(run.can_continue()).report,
                     run.hearts(), run.goals_met());
    }
    if (stats_ok) {
        if (reported_rivals) {
            const auto& f=score.finale;
            std::fprintf(stderr,"finale: scene %u try %u left %u %u taken %u/%u best %u\n",
                         game,f.tries,f.last.left[0],f.last.left[1],f.last.taken(),f.last.total,f.best);
        }
        // Other threads also report the match ending. Keep the complete
        // confirmed score under one stdio lock so each line stays parseable.
        const auto& [p1,p2]=score.players;
        std::fprintf(stderr,"score: game %u cpu outs %u | %u KO %.2f dealt %.2f taken"
                            " | %u KO %.2f dealt %.2f taken\n",
                     game,score.team_kos,p1.kos,p1.dealt,p1.taken,p2.kos,p2.dealt,p2.taken);
    }
    if (run.phase() == Phase::rest) {
        if (duo()) return;  // Each peer supplies only its own choice over the Arena link.
        const Choice choice = option("heal-a") ? Choice::heal_a :
                              option("heal-b") ? Choice::heal_b : Choice::save;
        run.confirm(id, run.ballot(), Player::a, choice);
        run.confirm(id, run.ballot(), Player::b, choice);
        show_next();
    } else {
        std::fprintf(stderr, "coop: %s\n", run.phase() == Phase::victory ? "victory" : "defeat");
    }
}
}
}

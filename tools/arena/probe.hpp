#pragma once

#include <atomic>
#include <cstdint>
#include <cstdlib>
#include <functional>
#include <optional>
#include <string>
#include <vector>

// Only invoked by the private test-room patch. Runs on the game thread.
namespace campaign { struct Portal; struct GoalProgress; struct RivalStocks; }
namespace host { struct PadState; }
struct RestHooks;
struct MuGhostObs;
struct MuGhostAct;
namespace coop_probe {
int session_change();
void bind_room(void (*bind)(const RestHooks*));
bool pro_partner_active();
int partner_combat_frame();
void partner_input(host::PadState& out,uint64_t command);
void rules(std::vector<uint8_t>& block);
bool competitive();
// The shim indexes a local partner from the CURRENT frame when replaying
// earlier predictions. Its fixed reply has only capacity-1 earlier pads.
constexpr bool partner_history_fits(int32_t frame, int32_t latest, int capacity) {
    return int64_t(frame)-latest < capacity;
}
// Time sync can poll frame+1 before replaying a corrected input at
// finalized+1. That older input must still fit in the second reply.
// The newest packet can itself be the reason for replaying the old one.
constexpr bool allow_advance(int partner, int32_t frame, int32_t finalized, int capacity) {
    return partner<0 || partner_history_fits(frame,finalized,capacity);
}

bool bosses_enabled();
unsigned ai_rules();
// A resident client can negotiate a smaller policy set for each peer.
inline std::atomic<int> room_tier{-1}, room_heavy{-1};
inline const char* plus_directory() {
    const int tier=room_tier;
    return tier<0 || tier==2 ? std::getenv("MELEE_PRO_AI_BOSS_PLUS_DIR") : nullptr;
}
inline bool heavy_enabled() {
    if(room_heavy>=0) return room_heavy!=0;
    const auto flag=std::getenv("MELEE_PRO_AI_HEAVY");
    return !flag || (flag[0]=='1' && !flag[1]);
}
bool boss_rival(unsigned slot);
void guard_rival(const MuGhostObs&,MuGhostAct&);
unsigned rival_target(MuGhostObs& fighter);
bool sleeping_rival(const MuGhostObs& fighter);
bool walking();
void reset_local_rounds();
void set_walk(bool enabled);
// What the engine is still presenting after ReportGame. No Run decisions.
enum class Ending { none, combat, portal };
Ending ending();
unsigned confirmed_departures();
// Music commands run on the game thread. A missing request means stop.
enum class Music { normal, skip, sanctuary };
Music music(unsigned major, unsigned minor, std::optional<uint32_t> request, uint32_t room_track);
const campaign::Portal& room();
std::optional<int> hud_damage(int frame, unsigned slot);
void observe_hud(int slot, int damage);
campaign::GoalProgress goal_progress();
std::optional<campaign::RivalStocks> rival_stocks();
void pre_frame(const uint8_t* payload, uint32_t size);
bool enabled();
bool duo();
bool true_solo();
bool menu_tick(unsigned seat, unsigned games, uint8_t& fighter, const std::function<bool(const std::vector<uint8_t>&)>& send);
uint8_t opponent(bool host);
unsigned enemy_count();
int rival_pilot(unsigned fighter);
unsigned rival_level();
unsigned rival_delay();
bool enrage_fight();
bool enraged();
bool enrage_banner();
unsigned next_game();
void plan_ready(unsigned game);
void link_lost();
bool receive_vote(const std::vector<uint8_t>& message);
void vote_tick(unsigned index, const std::function<bool(const std::vector<uint8_t>&)>& send);
unsigned stage(const std::string& match);
bool ended();
void cancel_setup();
bool ready(unsigned games);
bool setup(const std::string& match, const std::string& first, const std::string& second,
           std::vector<uint8_t>& block);
void post_frame(const uint8_t* payload, uint32_t size);
void partner_frame(uint8_t command, const uint8_t* payload, uint32_t size);
void report(unsigned game, unsigned frames, int end, int winner, const uint8_t* players);
}

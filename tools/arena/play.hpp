#pragma once
#include "run.hpp"
#include <cstdint>
#include <functional>
#include <vector>
struct ImFont;
struct CampaignPage;
namespace campaign { struct Score; }
namespace host { struct PadState; }
namespace local_play {
using Send = std::function<bool(const std::vector<uint8_t>&)>;
bool enabled();
void game_page(CampaignPage*);
void live_models(CampaignPage*);
void* result_pose(unsigned fighter,bool win);
bool paired();
bool guest();
int session_change(campaign::Run&);
bool team_select();
void roster_hand(unsigned port,int16_t x10,int16_t y10);
bool lobby_command(const uint8_t* p, uint32_t n, std::vector<uint8_t>& reply);
void partner_pad(host::PadState& out);
bool solo();
unsigned teammate_level();
bool trained_partner();
std::array<unsigned,2> locked_fighters();
unsigned policy_opponents();
const campaign::Pilot* partner_to_warm();
unsigned model_pack();
unsigned team_color();
int solo_costume_steps();
void network(unsigned ping, uint64_t rollbacks, unsigned depth, uint64_t stalls, unsigned waiting, bool desync);
bool receive_menu(const std::vector<uint8_t>& packet);
void poll(const bool* keys, host::PadState& out, bool online, bool fight);
void present_scene(unsigned major, unsigned minor);
void menu_sound(int kind);
void draw(ImFont* heading, ImFont* body);
bool tick(unsigned seat, unsigned games, uint8_t& fighter, campaign::Run& run, const campaign::Score& score, const Send& send = {});
int vote(unsigned player, unsigned ballot);
unsigned base();
bool assist();
}

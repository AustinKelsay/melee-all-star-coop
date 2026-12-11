#pragma once
#include "run.hpp"
#include <cstdint>
struct ImFont;
namespace host { struct PadState; }
namespace local_play {
bool enabled();
void poll(const bool* keys, host::PadState& out, bool online, bool fight);
void draw(ImFont* heading, ImFont* body);
bool tick(unsigned seat, unsigned games, uint8_t& fighter, campaign::Run& run);
int vote(unsigned player, unsigned ballot);
unsigned base();
bool assist();
}

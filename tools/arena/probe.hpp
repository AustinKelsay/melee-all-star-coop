#pragma once

#include <cstdint>
#include <string>
#include <vector>

// Only invoked by the Linux test-room patch. Runs on the game thread.
namespace coop_probe {
bool enabled();
unsigned stage(const std::string& match);
bool ended();
void cancel_setup();
bool ready(unsigned games);
bool setup(const std::string& match, const std::string& first, const std::string& second,
           std::vector<uint8_t>& block);
void report(unsigned game, int end, int winner, const uint8_t* players);
}

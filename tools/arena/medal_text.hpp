#pragma once
#include "awards.hpp"

namespace local_play::art {
// Bit order belongs to the local records report. No career data is sent to a peer.
inline constexpr struct { const char* title; const char* first; const char* second; } medals[]={
        {"Teamwork", "Meet a fight goal", "in any campaign."},
        {"First clear", "Win the last fight", "of a Run."},
        {"Comeback", "Win a Run after", "a continue."},
        {"Last Heart", "Win the finale", "with zero Hearts."},
        {"Clean Sweep", "Opt in. Both survive", "every fight."},
        {"Double Act", "Meet two Doubles", "goals in one Run."},
        {"Trailblazer", "Win a Run in", "Adventure."},
        {"Buildcraft", "Win a Run in", "Roguelike."},
        {"Boss Slayer", "Win a Run in", "Boss Rush."}
    };
inline constexpr unsigned medal_bits[]={1,2,4,8,16,campaign::Awards::double_act,
                                        campaign::Awards::trailblazer,campaign::Awards::buildcraft,
                                        campaign::Awards::boss_slayer};
static_assert(std::size(medal_bits)==std::size(medals));

inline std::string new_medals(unsigned mask) {
    std::string text;
    for (unsigned i=0;i<std::size(medals);++i) if (mask & medal_bits[i]) {
        if (!text.empty()) text+=" + ";
        text+=medals[i].title;
    }
    return text;
}
}

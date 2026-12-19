#pragma once
#include "awards.hpp"

namespace local_play::art {
// Bit order belongs to the local records report. No career data is sent to a peer.
inline constexpr struct { const char* title; const char* first; const char* second; } medals[]={
        {"Teamwork", "Earn a bonus Heart", "from a fight goal."},
        {"First clear", "Win the last fight", "of a Run."},
        {"Comeback", "Use a continue", "and win the Run."},
        {"Last Heart", "Win the finale", "with zero Hearts."},
        {"Clean Sweep", "Opt in. Both survive", "every fight."},
        {"Double Act", "Earn two Doubles", "Hearts in one Run."},
        {"Trailblazer", "Clear an", "Adventure Run."},
        {"Buildcraft", "Clear a", "Roguelike Run."}
    };
inline constexpr unsigned medal_bits[]={1,2,4,8,16,campaign::Awards::double_act,
                                        campaign::Awards::trailblazer,campaign::Awards::buildcraft};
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

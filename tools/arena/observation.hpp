#pragma once
#include "../abi/mu_ghost_ai.h"
#include <deque>

namespace coop_probe {

// The policy learned to control its own jumps, attacks and recovery at its
// published delay. Adaptive gives it an older view of the other fighter
// without changing the timing of its own pad or feedback. Each seat has its
// own history. The host calls once per sampled frame and flags discontinuities.
class OpponentHistory {
    std::deque<MuGhostFighter> recent;
public:
    void apply(MuGhostObs& sample, unsigned frames, bool restart) {
        if (restart) recent.clear();
        recent.push_back(sample.opp);
        while (recent.size()>frames+1) recent.pop_front();
        sample.opp=recent.front();
    }
};

}

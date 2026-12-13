#pragma once
#include "../abi/mu_ghost_ai.h"
#include "../../src/run.hpp"
#include <deque>

namespace coop_probe {

// Sheik has a general policy, Zelda does not. While transformed, tap down-B
// with a release between attempts. The game decides when the move is legal.
// Never synthesize an input on a human port or on a different policy.
inline bool return_to_sheik(const MuGhostObs& sample, MuGhostAct& action) {
    if (sample.slot<1 || sample.slot>3 ||
        !campaign::transformed_sheik(sample.pro,sample.self.kind)) return false;
    action={};
    action.buttons=MU_GHOST_ACT_OWN_RECOVERY;
    if (sample.frame%12==0) {
        action.ly=-1;
        action.buttons|=0x0200;
    }
    return true;
}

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

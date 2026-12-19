#pragma once
#include "../abi/mu_ghost_ai.h"
#include "../../src/run.hpp"
#include <algorithm>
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

// Slippi can advance the simulation an extra frame for time sync. The
// local pad is polled twice on the old frame and not at all on the extra
// one. Only bridge a single missing poll when this seat got that notice.
class PolicyClock {
    bool advancing=false;
    std::deque<uint32_t> skipped;
public:
    enum Step { restart, consecutive, catch_up };
    void advance() { advancing=true; }

    // Repeated reads have already returned the cached pad. A notice is
    // good for one new observation only. The next fight starts fresh.
    Step step(uint32_t last, uint32_t frame, bool reset) {
        const bool marked=advancing;
        advancing=false;
        if (!reset && frame>last) {
            if (frame-last==1) return consecutive;
            if (marked && frame-last==2) {
                skipped.push_back(last+1);
                return catch_up;
            }
        }
        skipped.clear();
        return restart;
    }

    // No inference ran on a skipped frame. At that deadline hold the
    // previous answer for one frame, keeping all future deadlines intact.
    uint32_t requested(uint32_t due) {
        while (!skipped.empty() && skipped.front()<due) skipped.pop_front();
        return !skipped.empty() && skipped.front()==due ? due-1 : due;
    }
};

// The policy learned to control its own jumps, attacks and recovery at its
// published delay. Adaptive gives it an older view of the other fighter
// without changing the timing of its own pad or feedback. Each seat has its
// own history. The host calls once per sampled frame and flags discontinuities.
class OpponentHistory {
    // Delay the whole opposing port. Never mix an older Popo with a live Nana.
    struct View {
        MuGhostFighter leader, nana;
        unsigned char has_nana;
    };
    std::deque<View> recent;
public:
    static constexpr unsigned max_extra=8;
    void apply(MuGhostObs& sample, unsigned frames, bool restart, bool skipped=false) {
        frames=std::min(frames,max_extra);
        if (restart) recent.clear();
        // Count simulation frames, holding the last view for a missed poll.
        if (skipped && !recent.empty()) recent.push_back(recent.back());
        recent.push_back({sample.opp, sample.opp_nana ? sample.opp_nana_f : MuGhostFighter{},
                          sample.opp_nana});
        // Enrage changes only the read offset. Keep the full Chill
        // history and the policy's queued actions across the transition.
        while (recent.size()>max_extra+1) recent.pop_front();
        const auto& view=recent[recent.size()>frames ? recent.size()-1-frames : 0];
        sample.opp=view.leader;
        sample.opp_nana=view.has_nana;
        sample.opp_nana_f=view.nana;
    }
};

}

#pragma once
#include "run.hpp"
#include <cmath>

namespace campaign {
// Input comes from the same replay stream as the fighters. The room only
// previews a treatment until the installed stage confirms a portal exit.
struct Portal {
    static constexpr float spot[2] = {-66, -18};
    static constexpr float reach = 20;
    static constexpr unsigned crouch_frames = 24;
    static constexpr unsigned take = 0x100, cancel = 0x200;
    struct Hold {
        int last = -1;
        unsigned count = 0, buttons = take | cancel;
        Choice nearby = Choice::save;
    };
    std::array<Hold,2> holds{};
    std::array<Choice,2> votes{};
    // Two simultaneous picks must resolve from the same visible proposals.
    std::array<Choice,2> prior{};
    int vote_frame=-1;
    unsigned leader = 0; // The stage uses port zero for its exit.
    bool solo = false, started = false;
    bool agreed() const { return votes[0]==votes[1]; }
    Choice treatment() const { return agreed() ? votes[0] : Choice::save; }

    static Choice target(float x, float y) {
        if (std::abs(y)>5) return Choice::save;
        for (unsigned i=0; i<2; ++i)
            if (std::abs(x-spot[i])<=reach) return i ? Choice::heal_b : Choice::heal_a;
        return Choice::save;
    }

    void observe(int frame, unsigned port, unsigned action, float x, float y, unsigned buttons) {
        if (port>=2 || (solo && port) || frame<0) return;
        auto& h=holds[port];
        if (frame<=h.last || frame<vote_frame) return;
        if (frame!=vote_frame) {
            prior=votes;
            vote_frame=frame;
        }
        const auto next=target(x,y);
        if (h.last+1!=frame || h.nearby!=next) h.count=0;
        const auto pressed=buttons & ~h.buttons;
        h.buttons=buttons;
        h.nearby=next;
        h.last=frame;
        // Squat and SquatWait. Ignore brief taps and attacks.
        if ((action!=39 && action!=40) || next==Choice::save) h.count=0;
        else ++h.count;
        auto& mine=votes[port];
        const auto other=prior[1-port];
        if (pressed & cancel) mine=Choice::save;
        else if (pressed & take) {
            if (mine!=other && other!=Choice::save) mine=other;
            else if (next!=Choice::save) mine=next;
        } else if (h.count==crouch_frames) mine=mine==next ? Choice::save : next;
        if (solo) votes[1]=votes[0];
    }

    std::optional<Carryover> preview(const Run& run) const {
        if (!run.hearts()) return run.carryover(Choice::save);
        if (!agreed()) return {};
        return run.carryover(treatment());
    }

    bool leave(Run& run, EncounterId visit, int method) const {
        if (method!=6 || run.phase()!=Phase::rest) return false;
        const auto ballot=run.ballot();
        for (unsigned i=0;i<2;++i)
            run.confirm(visit,ballot,Player(i),run.hearts()?votes[i]:Choice::save);
        return run.phase()==Phase::fight;
    }
};
}

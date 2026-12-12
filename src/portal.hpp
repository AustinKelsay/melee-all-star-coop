#pragma once
#include "run.hpp"

namespace campaign {
// Read only local lockstep post-frames. A crouch previews a single shared
// Heart. No change is committed until the stage reports the portal exit.
struct Portal {
    Choice choice = Choice::save;
    struct Hold { int last = -1; unsigned count = 0; Choice target = Choice::save; };
    std::array<Hold,2> holds{};

    void observe(int frame, unsigned port, unsigned action, float x) {
        if (port>=2 || frame<0) return;
        auto& h=holds[port];
        if (frame<=h.last) return;
        const auto target = x < -42 ? Choice::heal_a : Choice::heal_b;
        if (h.last+1!=frame || h.target!=target) h.count=0;
        h.target=target;
        h.last=frame;
        // Squat and SquatWait. Ignore brief taps and attacks.
        if ((action!=39 && action!=40) || x>8) h.count=0;
        else if (++h.count==24) choice=choice==target ? Choice::save : target;
    }

    bool leave(Run& run, EncounterId visit, int method) const {
        if (method!=6 || run.phase()!=Phase::rest) return false;
        const auto ballot=run.ballot();
        const auto treatment=run.hearts() ? choice : Choice::save;
        run.confirm(visit,ballot,Player::a,treatment);
        run.confirm(visit,ballot,Player::b,treatment);
        return run.phase()==Phase::fight;
    }
};
}

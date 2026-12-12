#pragma once
#include "portal.hpp"
#include "replay_tail.hpp"

namespace coop_probe {
// A rollback replays the game thread, not the already confirmed votes. Keep
// their HUD values through the prediction window, including an undo.
class RestHud {
    using Player = campaign::Player;
    struct Tick {
        int frame=-1;
        std::array<std::optional<int>,2> values{};
    };
    std::array<Tick,ReplayTail::delay+1> ticks{};
public:
    void record(const campaign::Portal& room, const campaign::Run& run) {
        const int frame=room.vote_frame;
        if (frame<0) return;
        auto& tick=ticks[frame%ticks.size()];
        tick={frame,{}};
        for (unsigned i=0;i<2;++i) {
            const auto original=run.damage(Player(i));
            if (room.treatment()==(i ? campaign::Choice::heal_b : campaign::Choice::heal_a))
                tick.values[i]=room.display_damage(original);
            else if (damage(frame-1,Player(i)).value_or(original)!=int(original))
                tick.values[i]=original;
        }
    }
    std::optional<int> damage(int frame, Player player) const {
        if (frame<0) return {};
        const auto& tick=ticks[frame%ticks.size()];
        if (tick.frame!=frame) return {};
        return tick.values[unsigned(player)];
    }
};
}

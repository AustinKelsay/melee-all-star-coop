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
    void record(const campaign::Portal& room, const campaign::Run& run, int frame) {
        if (frame<0) return;
        auto& tick=ticks[frame%ticks.size()];
        tick={frame,{}};
        const auto opening=room.preview(run);
        for (unsigned i=0;i<(run.true_solo()?1u:2u);++i) {
            const auto original=run.damage(Player(i));
            const auto target=opening ? opening->damage[i] : original;
            tick.values[i]=target+room.display_damage(original-target);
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

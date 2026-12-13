#pragma once
#include "run.hpp"

namespace campaign {
// Local presentation of the confirmed career record. The launcher restores
// the earned mask from the same deduplicated fights used by the gallery.
class Awards {
    unsigned owned, current=0;
    EncounterId shown{};
public:
    static constexpr unsigned double_act=1u<<5;
    static constexpr unsigned doubles_target=2;
    static constexpr unsigned all=double_act*2-1;
    // The six low bits are permanent medal IDs. Each ending also has a
    // separate clear flag, reconstructed from completed Runs on launch.
    static constexpr unsigned clear_bit(Finale finale) { return (all+1)<<unsigned(finale); }
    explicit Awards(unsigned mask): owned(mask & ((clear_bit(Finale::boss)<<1)-1)) {}
    unsigned earned() const { return owned & all; }
    bool cleared(Finale finale) const { return owned & clear_bit(finale); }
    bool new_finale() const { return current & ~all; }
    unsigned fresh() const { return current; }
    unsigned update(const Run& run) {
        if (!run.classic() || run.mode()!=Mode::classic || run.single() || run.revote() ||
            (run.phase()!=Phase::rest && run.phase()!=Phase::victory)) {
            current=0;
            return 0;
        }
        const auto id=run.id();
        if (id.run==shown.run && id.encounter==shown.encounter) return 0;
        shown=id;
        unsigned eligible=run.rewarded() ? 1 : 0;
        if (run.classic()->goals==Goals::doubles && run.goals_met()>=doubles_target)
            eligible|=double_act;
        if (run.phase()==Phase::victory && run.cleared()==run.size()) {
            eligible|=2 | clear_bit(run.classic()->finale);
            if (id.encounter>run.size()) eligible|=4;
            if (!run.hearts()) eligible|=8;
            if (run.objective()==Objective::earned) eligible|=16;
        }
        current=eligible & ~owned;
        owned|=current;
        return current;
    }
};
}

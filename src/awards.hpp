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
    explicit Awards(unsigned mask): owned(mask & all) {}
    unsigned earned() const { return owned; }
    unsigned fresh() const { return current; }
    unsigned update(const Run& run) {
        if (!run.classic() || run.revote() ||
            (run.phase()!=Phase::rest && run.phase()!=Phase::victory)) {
            current=0;
            return 0;
        }
        const auto id=run.id();
        if (id.run==shown.run && id.encounter==shown.encounter) return 0;
        shown=id;
        unsigned eligible=run.rewarded() ? 1 : 0;
        if (run.classic()->goals==Goals::doubles && run.earned_hearts()>=doubles_target)
            eligible|=double_act;
        if (run.phase()==Phase::victory && run.cleared()==run.size()) {
            eligible|=2;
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

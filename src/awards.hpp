#pragma once
#include "run.hpp"

namespace campaign {
// Local presentation of the confirmed career record. The launcher restores
// the earned mask from the same deduplicated fights used by the gallery.
class Awards {
    unsigned owned, current=0;
    EncounterId shown{};
public:
    explicit Awards(unsigned mask): owned(mask & 31u) {}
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

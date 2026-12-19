#pragma once
#include <cstdint>
#include <optional>

namespace coop_probe {
enum class PartnerTactic { Split, Focus, Protect, Safe };

// Only P1 writes this local command. Tag the shared word with the Arena
// game number so a faster hidden seat can never inherit a previous order.
struct PartnerCommands {
    PartnerTactic tactic=PartnerTactic::Split;
    unsigned game=0, held=0;
    int frame=-1, changed=-1;

    void update(unsigned attempt,int now,unsigned buttons) {
        const unsigned down=buttons&15;
        const unsigned pressed=down&~held;
        held=down;
        if (attempt!=game) {
            game=attempt;
            tactic=PartnerTactic::Split;
            changed=-1;
        }
        frame=now;
        if (frame<0) return;
        PartnerTactic next;
        switch (pressed) {
        case 1: next=PartnerTactic::Split; break;
        case 2: next=PartnerTactic::Focus; break;
        case 8: next=PartnerTactic::Protect; break;
        case 4: next=PartnerTactic::Safe; break;
        default: return; // No edge, or two simultaneous directions.
        }
        if (next==tactic) return;
        tactic=next;
        changed=frame;
    }

    std::optional<PartnerTactic> banner() const {
        if (changed<0 || frame<changed || frame-changed>=150) return {};
        return tactic;
    }
    uint64_t packed() const { return (uint64_t(game)<<32) | unsigned(tactic); }
    static PartnerTactic for_game(uint64_t word,unsigned attempt) {
        return (word>>32)==attempt ? PartnerTactic(word&3) : PartnerTactic::Split;
    }
};
}

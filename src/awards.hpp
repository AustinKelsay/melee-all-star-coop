#pragma once
#include "run.hpp"
#include <charconv>

namespace campaign {
// Local presentation of the confirmed career record. The launcher restores
// the earned mask from the same deduplicated fights used by the gallery.
class Awards {
    unsigned owned, current=0;
    unsigned this_run=0;
    std::uint32_t new_clears=0;
    EncounterId shown{};
public:
    static constexpr unsigned teamwork=1u;
    static constexpr unsigned double_act=1u<<5;
    static constexpr unsigned doubles_target=2;
    // The original six medals and three finales are permanent lobby IDs.
    static constexpr unsigned clear_bit(Finale finale) { return 1u<<(6+unsigned(finale)); }
    static constexpr unsigned finales=7u<<6;
    static constexpr unsigned trailblazer=1u<<9, buildcraft=1u<<10;
    static constexpr unsigned boss_slayer=1u<<11;
    static constexpr unsigned all=(double_act*2-1) | trailblazer | buildcraft | boss_slayer;
    static constexpr unsigned fighter_count=26;
    static constexpr std::uint32_t all_fighters=(1u<<fighter_count)-1;
    std::uint32_t fighter_clears;
    static std::uint32_t parse_clears(const char* text) {
        if (!text) return 0;
        std::string_view value(text);
        const bool hex=value.substr(0,2)=="0x" || value.substr(0,2)=="0X";
        if (hex) value.remove_prefix(2);
        std::uint32_t bits=0;
        const auto end=value.data()+value.size();
        const auto parsed=std::from_chars(value.data(),end,bits,hex?16:10);
        return parsed.ec==std::errc{} && parsed.ptr==end ? bits & all_fighters : 0;
    }
    explicit Awards(unsigned mask, std::uint32_t fighters=0):
        owned(mask & (all|finales)), fighter_clears(fighters & all_fighters) {}
    Awards before_update() const { return Awards(owned & ~current,fighter_clears & ~new_clears); }
    unsigned earned() const { return owned & all; }
    bool cleared(Finale finale) const { return owned & clear_bit(finale); }
    bool new_finale() const { return current & finales; }
    unsigned fresh() const { return current; }
    // Rest celebrates only the latest fight. Victory also remembers medals
    // from earlier fights in this Run, including those before a continue.
    unsigned run_medals() const { return this_run; }
    std::uint32_t new_fighters() const { return new_clears; }
    unsigned update(const Run& run, std::array<unsigned,2> picks={fighter_count,fighter_count}, bool solo=false) {
        const auto id=run.id();
        if (id.run!=shown.run) this_run=0;
        if (!run.classic() || run.single() || run.revote() ||
            (run.phase()!=Phase::rest && run.phase()!=Phase::victory)) {
            current=0;
            new_clears=0;
            return 0;
        }
        if (id.run==shown.run && id.encounter==shown.encounter) return 0;
        shown=id;
        new_clears=0;
        unsigned eligible=run.goal_earned() ? teamwork : 0;
        if (!run.true_solo() && run.classic()->goals==Goals::doubles && run.goals_met()>=doubles_target)
            eligible|=double_act;
        if (run.phase()==Phase::victory && run.cleared()==run.size()) {
            for (unsigned i=0;i<(solo || run.true_solo()?1u:2u);++i)
                if (picks[i]<fighter_count) new_clears|=1u<<picks[i];
            new_clears&=~fighter_clears;
            fighter_clears|=new_clears;
            eligible|=2 | clear_bit(run.classic()->finale);
            if (run.mode()==Mode::adventure) eligible|=trailblazer;
            if (run.mode()==Mode::roguelike) eligible|=buildcraft;
            if (run.mode()==Mode::bossrush) eligible|=boss_slayer;
            if (id.encounter>run.size()) eligible|=4;
            if (!run.hearts()) eligible|=8;
            if (run.objective()==Objective::earned) eligible|=16;
        }
        current=eligible & ~owned;
        this_run|=current & all;
        owned|=current;
        return current;
    }
};
}

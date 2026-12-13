#pragma once
#include "run.hpp"

namespace local_play::art {
// Forecast the next victory with the existing wallet and any guaranteed
// income. The preview must work before either Forge item is equipped.
inline std::string forge_preview(campaign::Good item,const campaign::Inventory& bag,
                                 const campaign::Encounter& fight,unsigned number) {
    using namespace campaign;
    if (item==Good::charm) {
        auto heal=[&](bool met) { return reserve_heal(bag.coins+bag.win_income(number,met,fight.bounty)); };
        const auto win=heal(false);
        if (fight.challenge!=Challenge::none && heal(true)!=win)
            return "WIN   "+std::to_string(win)+"%    /    WITH GOAL   "+std::to_string(heal(true))+"%";
        return "NEXT WIN   "+std::to_string(win)+"%";
    }
    const auto base=bag.revive_at();
    return std::string(bag.has(Good::wind) ? "SECOND WIND   " : "REVIVE   ")+
           std::to_string(base)+"% TO "+std::to_string(after_heal(base,bell_heal))+"%";
}

inline std::string upgrade_label(campaign::Good item,const campaign::Inventory& bag) {
    using namespace campaign;
    if (!bag.has(item)) return item==Good::charm || item==Good::bell ? "STAR FORGE" : "NOT OWNED";
    if (item==Good::seed) return "ACTIVE    "+std::to_string(bag.seed_wins)+" / "+std::to_string(seed_interval);
    if (item==Good::charm) return std::to_string(reserve_heal(bag.coins))+"% AT THIS BALANCE";
    if (item==Good::purse && bag.has(Good::charm)) return "FUELS COIN CHARM";
    if (item==Good::tea && bag.has(Good::charm))
        return "UP TO "+std::to_string(tea_heal+reserve_heal(charm_limit))+"% WITH CHARM";
    if (item==Good::bell) return "REVIVE AT "+std::to_string(after_heal(bag.revive_at(),bell_heal))+"%";
    if (item==Good::wind && bag.has(Good::bell))
        return "WITH BELL   "+std::to_string(after_heal(revival,bell_heal))+"%";
    return "ACTIVE";
}

// The wallet may already have changed since the win. Use the amounts
// applied when the report was accepted, even on a later purchase screen.
inline std::string win_effects(const campaign::Inventory& bag) {
    std::string line;
    if (bag.last_bounty) line="CAPTAIN +"+std::to_string(bag.last_bounty)+" COINS";
    if (!line.empty() && (bag.last_charm || bag.last_bell)) line+="    /    ";
    if (bag.last_charm) line+="CHARM UP TO "+std::to_string(bag.last_charm)+"%";
    if (bag.last_bell) line+="BELL -"+std::to_string(bag.last_bell)+"%";
    return line;
}
}

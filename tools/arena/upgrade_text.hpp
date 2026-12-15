#pragma once
#include "goal_text.hpp"
#include <vector>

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

enum class BonusTone { gold, aqua, pink };

struct ActiveBonus {
    std::string name;
    std::string detail;
    BonusTone tone;
};

// Collect every active team bonus, relic, challenge streak, or stop reward so
// combat HUD, Sanctuary, and VS cards surface them consistently at a glance.
inline std::vector<ActiveBonus> active_bonuses(const View& v, bool include_fight_stop=true) {
    using namespace campaign;
    std::vector<ActiveBonus> out;
    if (v.objective==Objective::active)
        out.push_back({"Clean Sweep", std::to_string(v.cleared)+"/"+std::to_string(v.total)+" · 0 KOs", BonusTone::aqua});
    else if (v.objective==Objective::earned)
        out.push_back({"Clean Sweep", "EARNED", BonusTone::gold});

    if (roguelike(v)) {
        const auto& bag=v.journey.inventory;
        if (bag.has(Good::charm))
            out.push_back({"Coin Charm", "Win -"+std::to_string(reserve_heal(bag.coins))+"%", BonusTone::gold});
        if (bag.has(Good::bell))
            out.push_back({"Rescue Bell", "KO heal -"+std::to_string(bell_heal)+"%", BonusTone::aqua});
        if (bag.has(Good::bond))
            out.push_back({"Team Bond", "Heart +"+std::to_string(bond_heal)+"% ally", BonusTone::aqua});
        if (bag.has(Good::seed))
            out.push_back({"Heart Seed", std::to_string(bag.seed_wins)+"/"+std::to_string(seed_interval)+" -> +1 Heart", BonusTone::gold});
        if (bag.has(Good::purse))
            out.push_back({"Lucky Purse", "+1 coin / win", BonusTone::gold});
        if (bag.has(Good::tea))
            out.push_back({"Herb Tea", "Win -"+std::to_string(tea_heal)+"% each", BonusTone::aqua});
        if (bag.has(Good::wind))
            out.push_back({"Second Wind", "Revive "+std::to_string(bag.has(Good::bell)?after_heal(revival,bell_heal):revival)+"%", BonusTone::pink});
    }

    if (include_fight_stop && v.classic && v.classic->mode==Mode::adventure) {
        switch (v.upcoming.path) {
        case Path::spring:
            out.push_back({"Spring", "Win -"+std::to_string(Journey::spring)+"% each", BonusTone::aqua});
            break;
        case Path::cache:
            out.push_back({"Cache", "+1 Heart taken", BonusTone::gold});
            break;
        case Path::trial:
            out.push_back({"Trial", "Goal +1 Heart", BonusTone::gold});
            break;
        case Path::captain:
            out.push_back({"Captain", "Win +1 / Goal +1", BonusTone::gold});
            break;
        case Path::summit:
            out.push_back({"Summit", "Goal both 0%", BonusTone::aqua});
            break;
        case Path::plain:
            break;
        }
    }
    return out;
}

inline std::string active_bonuses_summary(const View& v, bool include_fight_stop=false) {
    const auto list=active_bonuses(v,include_fight_stop);
    std::string line;
    for (const auto& item : list) {
        if (!line.empty()) line+="   /   ";
        line+=item.name+" ("+item.detail+")";
    }
    return line;
}
}

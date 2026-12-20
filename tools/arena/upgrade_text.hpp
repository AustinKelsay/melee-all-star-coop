#pragma once
#include "goal_text.hpp"
#include "rules.hpp"
#include <vector>

namespace local_play::art {
// Forecast the next victory with the existing wallet and any guaranteed
// income. The preview must work before either Forge item is equipped.
inline std::string forge_preview(campaign::Good item,const campaign::Inventory& bag,
                                 const campaign::Encounter& fight,unsigned number) {
    using namespace campaign;
    if (item==Good::charm) {
        auto heal=[&](bool met) { return bag.passive(reserve_heal(bag.coins+bag.win_income(number,met,fight.bounty,fight.captain))); };
        const auto win=heal(false);
        if (fight.challenge!=Challenge::none && heal(true)!=win)
            return "WIN   "+std::to_string(win)+"%    /    WITH GOAL   "+std::to_string(heal(true))+"%";
        return "NEXT WIN   "+std::to_string(win)+"%";
    }
    if (item!=Good::bell) return "FREE UPGRADE";
    const auto base=bag.revive_at();
    return std::string(bag.has(Good::phoenix) ? "PHOENIX   " : bag.has(Good::wind) ? "SECOND WIND   " : "REVIVE   ")+
           std::to_string(base)+"% TO "+std::to_string(after_heal(base,bell_heal))+"%";
}

inline std::string upgrade_label(campaign::Good item,const campaign::Inventory& bag,bool solo=false) {
    using namespace campaign;
    if (cursed(item)) return bag.has(item) ? "CURSED   /   ACTIVE" : "CURSED ALTAR";
    if (!bag.has(item)) return item==Good::charm || item==Good::bell ? "STAR FORGE" : "NOT OWNED";
    if (item==Good::momentum) return bag.overdrive() ? "OVERDRIVE" : "PAIR WITH POWER BADGE";
    if (item==Good::anchor) return bag.unbreakable() ? "UNBREAKABLE" : "PAIR WITH TITAN ARMOR";
    if (item==Good::leech) return bag.blood_rush() ? "BLOOD RUSH" : "PAIR WITH CLUTCH FANG";
    if (item==Good::bounty) return bag.golden_age() ? "GOLDEN AGE" : "PAIR WITH COIN POUCH";
    if (item==Good::spark) return "+15% ATTACK POWER";
    if (item==Good::glass) return bag.juggernaut() ? "JUGGERNAUT   NO PENALTY" : "PAIR WITH TITAN ARMOR";
    if (item==Good::titan) return bag.juggernaut() ? "JUGGERNAUT   +10% ATK" : "PAIR WITH GLASS CANNON";
    if (item==Good::berserk) return bag.last_stand() ? "LAST STAND   +15% DEF" : solo?"ADD SECOND WIND":"ADD SECOND WIND OR BELL";
    if (item==Good::seed) return "ACTIVE    "+std::to_string(bag.seed_wins)+" / "+std::to_string(seed_interval);
    if (item==Good::charm) return std::to_string(bag.passive(reserve_heal(bag.coins)))+"% AT THIS BALANCE";
    if (item==Good::purse && bag.has(Good::charm)) return "FUELS COIN CHARM";
    if (item==Good::tea && bag.has(Good::charm))
        return "UP TO "+std::to_string(bag.passive(tea_heal+reserve_heal(charm_limit)))+"% WITH CHARM";
    if (item==Good::bell) return "REVIVE AT "+std::to_string(after_heal(bag.revive_at(),bell_heal))+"%";
    if (item==Good::wind && bag.has(Good::bell))
        return "WITH BELL   "+std::to_string(after_heal(bag.revive_at(),bell_heal))+"%";
    return "ACTIVE";
}

inline std::string synergy_preview(campaign::Good item,const campaign::Inventory& bag) {
    if (!campaign::upgrade(item) || bag.has(item)) return {};
    auto next=bag;
    next.owned|=1u<<unsigned(item);
    const auto line=next.new_synergies(bag);
    return line.empty() ? line : "Unlocks "+line;
}

// The wallet may already have changed since the win. Use the amounts
// applied when the report was accepted, even on a later purchase screen.
inline std::string win_effects(const campaign::Inventory& bag) {
    std::string line;
    if (bag.last_bounty) line="CAPTAIN +"+std::to_string(bag.last_bounty)+" COINS";
    const auto charm=bag.passive(bag.last_charm);
    if (!line.empty() && (charm || bag.last_bell)) line+="    /    ";
    if (charm) line+="CHARM UP TO "+std::to_string(charm)+"%";
    if (bag.last_bell) line+="BELL -"+std::to_string(bag.last_bell)+"%";
    return line;
}

enum class BonusTone { gold, aqua, pink };

struct ActiveBonus {
    std::string name;
    std::string detail;
    BonusTone tone;
    // A short state survives even when a narrow HUD omits the detail line.
    const char* state="";
    std::string caption() const { return name+state; }
};

inline campaign::TeamCombat preview_combat(const View& v) {
    const auto& bag=v.journey.inventory;
    if (v.opening) return campaign::team_combat(bag,v.opening->hearts,v.opening->damage,v.upcoming.twist,v.true_solo());
    return campaign::team_combat(bag,v.hearts,{v.damage[0],v.damage[1]},v.upcoming.twist,v.true_solo());
}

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
        const auto tc=preview_combat(v);
        if (tc.size) out.push_back({"Giant Brew","Giant / +20% ATK",BonusTone::gold});
        if (tc.metal) out.push_back({"Metal Tonic","Metal this fight",BonusTone::gold});
        if (bag.has(Good::spark)) out.push_back({"Power Badge","+15% ATK",BonusTone::aqua});
        if (bag.has(Good::glass))
            out.push_back({"Glass Cannon",bag.juggernaut()?"+30% ATK":"+30% ATK -13% DEF",BonusTone::pink});
        if (bag.has(Good::titan)) out.push_back({"Titan Armor","+25% DEF",BonusTone::aqua});
        const auto state=tc.clutch ? " ON" : " OFF";
        if (bag.has(Good::berserk))
            out.push_back({"Clutch Fang",tc.clutch?"+25% ATK":"0-1 Hearts or 80%+",BonusTone::pink,state});
        if (bag.juggernaut()) out.push_back({"Juggernaut","+10% ATK, no loss",BonusTone::gold});
        if (bag.last_stand())
            out.push_back({"Last Stand",tc.clutch?"+15% DEF":"Needs Clutch Fang",BonusTone::gold,state});
        if (bag.blood_rush())
            out.push_back({"Blood Rush","+15% ATK / heal 10%",BonusTone::gold,state});
        if (bag.golden_age())
            out.push_back({"Golden Age",bag.golden_attack()?"+1 coin / +10% ATK":"+1 coin / ATK at 4+",BonusTone::gold});
        if (bag.has(Good::leech))
            out.push_back({"Vampire Fang","Win -"+std::to_string(bag.passive(fang_heal))+"%, bosses -"+
                           std::to_string(bag.passive(fang_heal+boss_heal))+"%",BonusTone::pink});
        if (bag.has(Good::bounty))
            out.push_back({"Bounty Hunter","+2 coins / goal",BonusTone::gold});
        if (bag.has(Good::aegis))
            out.push_back({"Twin Shield",tc.shield?"+18% DEF":v.true_solo()?"Start below 80%":"Both below 80%",BonusTone::aqua,tc.shield?" ON":" OFF"});
        if (bag.has(Good::crest))
            out.push_back({"Merchant's Crest",bag.reroll_cost()?"-1 price / reroll 1":"-1 price / free reroll",BonusTone::gold});
        if (bag.has(Good::spirit))
            out.push_back({bag.second_serving()?"Second Serving":v.true_solo()?"Fighting Spirit":"Team Spirit",
                           (v.true_solo()?"Below 100% -":"Both live -")+std::to_string(bag.passive(bag.team_heal()))+"%",BonusTone::aqua});
        if (bag.has(Good::charm))
            out.push_back({"Coin Charm", "Win -"+std::to_string(bag.passive(reserve_heal(bag.coins)))+"%", BonusTone::gold});
        if (bag.has(Good::bell))
            out.push_back({"Rescue Bell", "KO heal -"+std::to_string(bell_heal)+"%", BonusTone::aqua});
        if (bag.has(Good::bond))
            out.push_back({"Shared Heart", "Ally heals "+std::to_string(bond_heal)+"%", BonusTone::aqua});
        if (bag.has(Good::seed))
            out.push_back({"Heart Seed", std::to_string(bag.seed_wins)+"/"+std::to_string(seed_interval)+" -> +1 Heart", BonusTone::gold});
        if (bag.has(Good::purse))
            out.push_back({"Coin Pouch", "+1 coin / win", BonusTone::gold});
        if (bag.has(Good::tea))
            out.push_back({"Herbal Tea", "Win -"+std::to_string(bag.passive(tea_heal))+(v.true_solo()?"%":"% each"), BonusTone::aqua});
        for (auto item:new_relics) if (bag.has(item)) {
            const auto text=describe(item,v.true_solo());
            const auto status=item==Good::anchor ? (tc.anchor?" ON":" OFF") :
                              item==Good::momentum ? (tc.momentum?" ON":" OFF") : "";
            out.push_back({text.name,text.first+" "+text.second,BonusTone::aqua,status});
        }
        for (auto item:curses) if (bag.has(item)) {
            const auto text=describe(item,v.true_solo());
            const auto cost=item==Good::blood_oath ? "Start +"+std::to_string(bag.opening_penalty())+"%" :
                            item==Good::fragile_crown && bag.high_roller() ? (v.true_solo()?"-10% defense":"-10% team defense") : text.second;
            out.push_back({text.name,"CURSED / "+cost,BonusTone::pink});
        }
        if (bag.unbreakable()) out.push_back({"Unbreakable","+15% DEF / +10% ATK",BonusTone::gold,tc.anchor?" ON":" OFF"});
        if (bag.crimson_pact()) out.push_back({"Crimson Pact","+10% start / heal 10%",BonusTone::gold});
        if (bag.high_roller()) out.push_back({"High Roller","-10% DEF / ATK at 4+",BonusTone::gold});
        if (bag.overdrive()) out.push_back({"Overdrive","+15% ATK",BonusTone::gold,tc.momentum?" ON":" OFF"});
        if (bag.has(Good::wind))
            out.push_back({"Second Wind", v.true_solo()?"80%+ win -"+std::to_string(bag.passive(25))+"%":"Revive "+std::to_string(bag.has(Good::bell)?after_heal(bag.revive_at(),bell_heal):bag.revive_at())+"%", BonusTone::pink});
    }

    if (include_fight_stop && v.classic && v.classic->mode==Mode::adventure) {
        switch (v.upcoming.path) {
        case Path::refuge:
            out.push_back({"Refuge", "One fighter healed to 0%", BonusTone::aqua});
            break;
        case Path::spring:
            out.push_back({"Spring", "At fork -"+std::to_string(Journey::spring)+(v.true_solo()?"%":"% each"), BonusTone::aqua});
            break;
        case Path::shrine:
            out.push_back({"Shrine", v.true_solo()?"Heal to 0%":"Both healed to 0%", BonusTone::aqua});
            break;
        case Path::cache:
            out.push_back({"Cache", v.true_solo()?"+1 Heart":"+1 shared Heart", BonusTone::gold});
            break;
        case Path::trial:
            out.push_back({"Trial", v.upcoming.challenge==Challenge::none ? "Win +1 Heart" : "Goal +1 Heart", BonusTone::gold});
            break;
        case Path::captain:
        case Path::gauntlet:
            out.push_back({v.upcoming.path==Path::gauntlet ? "Gauntlet" : "Captain",
                           stock_reward(v.upcoming)+(v.upcoming.challenge==Challenge::none ? "" : " / GOAL +1"),
                           BonusTone::gold});
            break;
        case Path::summit:
            out.push_back({"Summit", v.true_solo()?(v.upcoming.challenge==Challenge::none?"Win heals P1":"Goal heals P1"):v.upcoming.challenge==Challenge::none ? "Win heals both" : "Goal heals both", BonusTone::aqua});
            break;
        case Path::plain:
            break;
        }
    }
    return out;
}
}

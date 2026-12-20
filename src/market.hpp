#pragma once

#include <algorithm>
#include <array>
#include <cstdint>
#include <string>

namespace campaign {
// Permanent upgrades are bit positions. Keep the original sixteen in order.
enum class Good : std::uint8_t {
    tea, purse, wind, bond, spirit, seed, charm, bell,
    spark, glass, titan, berserk, leech, bounty, aegis, crest,
    momentum, anchor, scavenger, phoenix, blood_oath, fragile_crown, greed_pact, soul_tax,
    meal, heart, coins, giant_brew, metal_brew, pass
};
enum class Tonic : std::uint8_t { none, giant, metal };
constexpr Tonic tonic(Good item) {
    return item==Good::giant_brew ? Tonic::giant : item==Good::metal_brew ? Tonic::metal : Tonic::none;
}
constexpr bool upgrade(Good item) { return item<Good::meal; }
constexpr bool cursed(Good item) { return item>=Good::blood_oath && upgrade(item); }
constexpr std::array new_relics{Good::momentum,Good::anchor,Good::scavenger,Good::phoenix};
constexpr std::array curses{Good::blood_oath,Good::fragile_crown,Good::greed_pact,Good::soul_tax};
constexpr std::array common_upgrades{Good::tea,Good::purse,Good::wind,Good::bond,Good::spirit,Good::seed};
constexpr std::array combat_relics{Good::spark,Good::glass,Good::titan,Good::berserk};
constexpr std::array featured_relics{Good::leech,Good::bounty,Good::aegis,Good::crest};
constexpr std::array upgrades{Good::tea,Good::purse,Good::wind,Good::bond,Good::spirit,Good::seed,
                              Good::charm,Good::bell,Good::spark,Good::glass,Good::titan,Good::berserk,
                              Good::leech,Good::bounty,Good::aegis,Good::crest,
                              Good::momentum,Good::anchor,Good::scavenger,Good::phoenix,
                              Good::blood_oath,Good::fragile_crown,Good::greed_pact,Good::soul_tax};
static_assert(upgrades.size()==24 && unsigned(Good::meal)==24);
constexpr unsigned charm_rate=5, charm_limit=4, bell_heal=25, bounty_coins=2;
constexpr unsigned reserve_heal(unsigned coins) { return std::min(coins,charm_limit)*charm_rate; }
constexpr unsigned tea_heal=10, revival=60, bond_heal=35, spirit_heal=15, meal_heal=30;
constexpr unsigned fang_heal=15, boss_heal=10, rush_heal=10, golden_threshold=4;
constexpr unsigned opener_coins=3, win_coins=1, goal_coins=2, event_coins=4, seed_interval=3;
// Both the offered recovery and the confirmed carryover stop at zero.
constexpr unsigned after_heal(unsigned damage,unsigned amount) {
    return damage>amount ? damage-amount : 0u;
}
struct GoodText {
    const char* name;
    std::string first,second;
};
inline GoodText standard_description(Good item) {
    switch (item) {
    case Good::tea:    return {"Herbal Tea","Survivors heal "+std::to_string(tea_heal)+"%", "after each win"};
    case Good::purse:  return {"Coin Pouch","Earn 1 extra coin","on every trip to Rest"};
    case Good::wind:   return {"Second Wind","A KO'd teammate returns","at "+std::to_string(revival)+"% after a win"};
    case Good::bond:   return {"Shared Heart","Using a Heart also heals","the partner by "+std::to_string(bond_heal)+"%"};
    case Good::spirit: return {"Team Spirit","Heal "+std::to_string(spirit_heal)+"% each on a win","if both survive"};
    case Good::seed:   return {"Heart Seed","+1 Heart every third","trip to Rest"};
    case Good::charm:  return {"Coin Charm","Survivors heal "+std::to_string(charm_rate)+"% per saved coin","after payout, up to "+std::to_string(reserve_heal(charm_limit))+"%"};
    case Good::bell:   return {"Rescue Bell","Win with one player KO'd","to heal both by "+std::to_string(bell_heal)+"%"};
    case Good::spark:  return {"Power Badge","+15% team attack","in every fight"};
    case Good::glass:  return {"Glass Cannon","+30% team attack","-13% defense unless Titan"};
    case Good::titan:  return {"Titan Armor","+25% team defense","against knockback"};
    case Good::berserk: return {"Clutch Fang","+25% attack at 0-1 Hearts","or either starts at 80%+"};
    case Good::leech:  return {"Vampire Fang","Survivors heal 15% on win","+10% vs Captain or Finale"};
    case Good::bounty: return {"Bounty Hunter","+2 more coins for each","Bonus Heart goal met"};
    case Good::aegis:  return {"Twin Shield","+18% defense if both","start below 80%"};
    case Good::crest:  return {"Merchant's Crest","Shop prices -1 (min 1)","Free shop reroll"};
    case Good::momentum: return {"Momentum Band","+10% team attack if both","start below 50%"};
    case Good::anchor: return {"Iron Anchor","+20% team defense","at 0-1 Hearts"};
    case Good::scavenger: return {"Scavenger Pack","+2 coins on Captain,","Boss or Finale wins"};
    case Good::phoenix: return {"Phoenix Feather","Partner KO heals you 20%","and revives them at 50%"};
    case Good::blood_oath: return {"Blood Oath","+35% team attack","Start at +25% damage"};
    case Good::fragile_crown: return {"Fragile Crown","+2 coins per win, +20% ATK","-20% team defense"};
    case Good::greed_pact: return {"Greed Pact","+6 coins now, prices -1","Half passive win healing"};
    case Good::soul_tax: return {"Soul Tax","+2 Hearts now, +25% DEF","-1 coin/win, reroll +1"};
    case Good::giant_brew: return {"Giant Brew","Both fight Giant next fight","+20% team attack"};
    case Good::metal_brew: return {"Metal Tonic","Both fight Metal","for the next fight"};
    case Good::meal:   return {"Team Meal","Heal up to "+std::to_string(meal_heal)+"%","for both players now"};
    case Good::heart:  return {"Spare Heart","Add 1 Heart to","the shared supply now"};
    case Good::coins:  return {"Take coins","Add "+std::to_string(event_coins)+" coins","for a later shop"};
    default:           return {"Save coins","Leave the shop","without spending"};
    }
}
inline GoodText describe(Good item,bool solo=false) {
    if (solo) switch (item) {
    case Good::tea: return {"Herbal Tea","Heal 10%","after each win"};
    case Good::wind: return {"Second Wind","Heal 25% on a win","at 80%+ (after bonus %)"};
    case Good::spirit: return {"Fighting Spirit","Heal 15% on a win","below 100% (after bonus %)"};
    case Good::charm: return {"Coin Charm","Heal 5% per saved coin","after payout, up to 20%"};
    case Good::spark: return {"Power Badge","+15% attack","in every fight"};
    case Good::glass: return {"Glass Cannon","+30% attack","-13% defense unless Titan"};
    case Good::titan: return {"Titan Armor","+25% defense","against knockback"};
    case Good::anchor: return {"Iron Anchor","+20% defense","at 0-1 Hearts"};
    case Good::blood_oath: return {"Blood Oath","+35% attack","Start at +25% damage"};
    case Good::fragile_crown: return {"Fragile Crown","+2 coins per win, +20% ATK","-20% defense"};
    case Good::berserk: return {"Clutch Fang","+25% attack at 0-1 Hearts","or starting at 80%+"};
    case Good::leech: return {"Vampire Fang","Heal 15% on win","+10% vs Captain or Finale"};
    case Good::aegis: return {"Twin Shield","+18% defense starting","below 80%"};
    case Good::momentum: return {"Momentum Band","+10% attack starting","below 50%"};
    case Good::giant_brew: return {"Giant Brew","Fight Giant next fight","+20% attack"};
    case Good::metal_brew: return {"Metal Tonic","Fight Metal","for the next fight"};
    case Good::meal: return {"Meal","Heal up to 30%","right now"};
    case Good::heart: return {"Spare Heart","Gain 1 Heart","right now"};
    default: break;
    }
    return standard_description(item);
}

struct Offer {
    Good item=Good::pass;
    unsigned price=0;
};
struct Market {
    static constexpr unsigned offers=3, save=offers, reroll=save+1;
    std::array<Offer,offers> shop{};
    bool rerolled=false;
    std::array<Offer,2> event{};
    unsigned receipt=0; // One-based index of the accepted offer, zero before agreement.
    // A final event needs two things the players can still use.
    void final_event() {
        event[1].item=event[0].item==Good::meal ? Good::heart : Good::meal;
    }
    bool altar() const { return cursed(event[0].item); }
    bool relic_forge() const { return !forge() && upgrade(event[0].item) && upgrade(event[1].item); }
    bool forge() const { return event[0].item==Good::charm; }
    bool armory() const { return event[0].item==Good::giant_brew; }
    const char* event_name() const {
        if (relic_forge()) return "Relic Forge";
        if (altar()) return "Cursed Altar";
        if (armory()) return "Armory";
        if (forge()) return "Star Forge";
        switch (event[0].item) {
        case Good::meal: return "Campfire";
        case Good::heart: return "Treasure chest";
        default: return "Traveling trader";
        }
    }
    Offer offer(bool shopping,unsigned index) const {
        if (shopping && index==save) return {};
        return shopping ? shop.at(index) : event.at(index);
    }
};
struct Inventory {
    unsigned coins=0, earned=0;
    std::uint32_t owned=0;
    Tonic next_tonic=Tonic::none;
    unsigned seed_wins=0;
    // Snapshot the last win before shopping changes the balance or gear.
    unsigned last_income=0, last_bounty=0, last_charm=0, last_bell=0, last_goal=0;
    bool grew_heart=false;

    bool has(Good item) const {
        return upgrade(item) && (owned & (1u<<unsigned(item)));
    }
    bool juggernaut() const { return has(Good::glass) && has(Good::titan); }
    bool last_stand() const { return has(Good::berserk) && (has(Good::wind) || has(Good::bell)); }
    bool blood_rush() const { return has(Good::leech) && has(Good::berserk); }
    bool second_serving() const { return has(Good::tea) && has(Good::spirit); }
    unsigned team_heal() const { return has(Good::spirit) ? spirit_heal+(second_serving()?tea_heal:0) : 0; }
    unsigned solo_heal(unsigned finish) const {
        return (finish>=80 && has(Good::wind) ? 25u : 0u)+(finish<100 ? team_heal() : 0u);
    }
    bool golden_age() const { return has(Good::purse) && has(Good::bounty); }
    bool golden_attack() const { return golden_age() && coins>=golden_threshold; }
    unsigned goal_income() const { return goal_coins*(has(Good::bounty)?2:1); }
    bool unbreakable() const { return has(Good::anchor) && has(Good::titan); }
    bool crimson_pact() const { return has(Good::blood_oath) && has(Good::leech); }
    bool high_roller() const { return has(Good::fragile_crown) && (has(Good::charm) || has(Good::crest)); }
    bool overdrive() const { return has(Good::momentum) && has(Good::spark); }
    struct Synergy { const char* name; bool unlocked; };
    std::array<Synergy,9> synergies() const {
        return {{{"Juggernaut",juggernaut()}, {"Last Stand",last_stand()},
                 {"Blood Rush",blood_rush()}, {"Second Serving",second_serving()},
                 {"Golden Age",golden_age()}, {"Unbreakable",unbreakable()},
                 {"Crimson Pact",crimson_pact()}, {"High Roller",high_roller()},
                 {"Overdrive",overdrive()}}};
    }
    std::string new_synergies(const Inventory& prior) const {
        const auto before=prior.synergies(), after=synergies();
        std::string line;
        for (unsigned i=0;i<after.size();++i) if (after[i].unlocked && !before[i].unlocked) {
            if (!line.empty()) line+=" + ";
            line+=after[i].name;
        }
        return line;
    }
    unsigned opening_penalty() const { return !has(Good::blood_oath) ? 0 : crimson_pact() ? 10 : 25; }
    unsigned passive(unsigned amount) const { return has(Good::greed_pact) ? amount/2 : amount; }
    unsigned shop_price(unsigned price) const {
        const unsigned discount=has(Good::crest)+has(Good::greed_pact);
        return price>discount ? price-discount : unsigned(price!=0);
    }
    unsigned reroll_cost() const { return unsigned(!has(Good::crest))+has(Good::soul_tax); }
    unsigned revive_at() const { return has(Good::phoenix) ? 50u : has(Good::wind) ? revival : 100u; }
    unsigned win_income(unsigned number,bool goal,unsigned bounty,bool boss=false,bool final=false) const {
        const auto rest=final ? 0u : (number==1 ? opener_coins : win_coins)+unsigned(has(Good::purse));
        const auto gross=rest+(goal ? goal_income() : 0u)+unsigned(golden_age())+bounty+
                         2*has(Good::fragile_crown)+2*(boss && has(Good::scavenger));
        return gross && has(Good::soul_tax) ? gross-1 : gross;
    }
    void collect(unsigned number,bool goal,unsigned bounty,bool together,bool boss=false) {
        last_bounty=bounty;
        last_goal=goal ? goal_income() : 0;
        last_income=win_income(number,goal,bounty,boss);
        deposit(last_income);
        last_charm=has(Good::charm) ? reserve_heal(coins) : 0u;
        last_bell=has(Good::bell) && !together ? bell_heal : 0u;
        grew_heart=blooms_next_rest();
        if (grew_heart) seed_wins=0;
        else if (has(Good::seed)) ++seed_wins;
    }
    bool blooms_next_rest() const {
        return has(Good::seed) && seed_wins+1==seed_interval;
    }
    bool affordable(Offer offer) const {
        return coins>=offer.price && !has(offer.item) &&
               (next_tonic==Tonic::none || next_tonic!=tonic(offer.item));
    }
    bool can_choose(const Market& m,unsigned option) const {
        if (option==Market::reroll) return !m.rerolled && coins>=reroll_cost();
        return option==Market::save ||
               (option<m.shop.size() && m.shop[option].item!=Good::pass && affordable(m.shop[option]));
    }
    unsigned first_purchase(const Market& m) const {
        for (unsigned i=0;i<m.shop.size();++i)
            if (can_choose(m,i)) return i;
        return Market::save;
    }
    bool can_buy(const Market& m) const {
        return first_purchase(m)!=Market::save;
    }
    void deposit(unsigned amount) {
        earned+=amount;
        coins+=amount;
    }
};
}

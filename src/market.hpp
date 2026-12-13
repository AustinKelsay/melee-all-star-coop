#pragma once

#include <algorithm>
#include <array>
#include <cstdint>
#include <string>

namespace campaign {
// Preserve the original six ownership bits. A Forge offers the two high
// bits exclusively. Supplies are never added to the inventory mask.
enum class Good : std::uint8_t { tea, purse, wind, bond, spirit, seed, charm, bell, meal, heart, coins, pass };
constexpr bool upgrade(Good item) { return item<Good::meal; }
constexpr std::array<Good,6> common_upgrades{Good::tea,Good::purse,Good::wind,Good::bond,Good::spirit,Good::seed};
constexpr std::array<Good,8> upgrades{Good::tea,Good::purse,Good::wind,Good::bond,Good::spirit,Good::seed,Good::charm,Good::bell};
static_assert(unsigned(Good::meal)==upgrades.size() && upgrades.size()<=8,"Decision evidence has one ownership byte");
constexpr unsigned charm_rate=5, charm_limit=4, bell_heal=25, bounty_coins=2;
constexpr unsigned reserve_heal(unsigned coins) { return std::min(coins,charm_limit)*charm_rate; }
constexpr unsigned tea_heal=10, revival=60, bond_heal=35, spirit_heal=15, meal_heal=30;
constexpr unsigned opener_coins=3, win_coins=1, goal_coins=2, event_coins=4, seed_interval=3;
// Both the offered recovery and the confirmed carryover stop at zero.
constexpr unsigned after_heal(unsigned damage,unsigned amount) {
    return damage>amount ? damage-amount : 0u;
}
struct GoodText {
    const char* name;
    std::string first,second;
};
inline GoodText describe(Good item) {
    switch (item) {
    case Good::tea:    return {"Herbal Tea","Survivors heal "+std::to_string(tea_heal)+"%", "after each win"};
    case Good::purse:  return {"Coin Pouch","Earn 1 extra coin","on every trip to Rest"};
    case Good::wind:   return {"Second Wind","A KO'd teammate returns","at "+std::to_string(revival)+"% after a win"};
    case Good::bond:   return {"Shared Heart","Using a Heart also heals","the partner by "+std::to_string(bond_heal)+"%"};
    case Good::spirit: return {"Team Spirit","Heal "+std::to_string(spirit_heal)+"% each on a win","if both survive"};
    case Good::seed:   return {"Heart Seed","+1 Heart every third","trip to Rest"};
    case Good::charm:  return {"Coin Charm","Survivors heal "+std::to_string(charm_rate)+"% per saved coin","after payout, up to "+std::to_string(reserve_heal(charm_limit))+"%"};
    case Good::bell:   return {"Rescue Bell","Win with one player KO'd","to heal both by "+std::to_string(bell_heal)+"%"};
    case Good::meal:   return {"Team Meal","Heal up to "+std::to_string(meal_heal)+"%","for both players now"};
    case Good::heart:  return {"Spare Heart","Add 1 Heart to","the shared supply now"};
    case Good::coins:  return {"Take coins","Add "+std::to_string(event_coins)+" coins","for a later shop"};
    default:           return {"Save coins","Leave the shop","without spending"};
    }
}

struct Offer {
    Good item=Good::pass;
    unsigned price=0;
};
struct Market {
    std::array<Offer,3> shop{};
    std::array<Offer,2> event{};
    unsigned receipt=0; // One-based index of the accepted offer, zero before agreement.
    // A final event needs two things the players can still use.
    void final_event() {
        event[1].item=event[0].item==Good::meal ? Good::heart : Good::meal;
    }
    bool forge() const { return event[0].item==Good::charm; }
    const char* event_name() const {
        if (forge()) return "Star Forge";
        switch (event[0].item) {
        case Good::meal: return "Campfire";
        case Good::heart: return "Treasure chest";
        default: return "Traveling trader";
        }
    }
    const Offer& offer(bool shopping,unsigned index) const {
        return shopping ? shop.at(index) : event.at(index);
    }
};
struct Inventory {
    unsigned coins=0, earned=0, owned=0, seed_wins=0;
    // Snapshot the last win before shopping changes the balance or gear.
    unsigned last_income=0, last_bounty=0, last_charm=0, last_bell=0;
    bool grew_heart=false;

    bool has(Good item) const {
        return upgrade(item) && (owned & (1u<<unsigned(item)));
    }
    unsigned revive_at() const { return has(Good::wind) ? revival : 100u; }
    unsigned win_income(unsigned number,bool goal,unsigned bounty) const {
        return (number==1 ? opener_coins : win_coins)+(goal ? goal_coins : 0u)+
               unsigned(has(Good::purse))+bounty;
    }
    void collect(unsigned number,bool goal,unsigned bounty,bool together) {
        last_bounty=bounty;
        last_income=win_income(number,goal,bounty);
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
        return coins>=offer.price && !has(offer.item);
    }
    bool can_buy(const Market& m) const {
        return affordable(m.shop[0]) || affordable(m.shop[1]);
    }
    void deposit(unsigned amount) {
        earned+=amount;
        coins+=amount;
    }
};
}

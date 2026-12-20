#pragma once
#include "view.hpp"

namespace local_play::art {
inline bool roguelike(const View& v) {
    return v.classic && v.classic->mode==campaign::Mode::roguelike;
}
inline std::string goal_coins_text(const View& v,bool paid=false) {
    const auto& bag=v.journey.inventory;
    const auto amount=paid ? bag.last_goal : bag.goal_income();
    return roguelike(v) && amount ? "   +"+std::to_string(amount)+" COINS" : "";
}

inline std::string prize_text(campaign::Prize prize,bool solo=false) {
    if (prize.recovery) return solo ? "P1 AT 0%" : "BOTH AT 0%";
    if (!prize.hearts) return {};
    return "+"+std::to_string(prize.hearts)+(prize.hearts==1 ? " HEART" : " HEARTS");
}

// The two cards are independent. A missed goal still leaves the win reward.
inline std::string stock_reward(const campaign::Encounter& f) {
    if (f.bounty) return "WIN +"+std::to_string(f.bounty)+" COINS";
    return captain_hearts(f.path) ? "WIN "+prize_text(f.prize_on_win(false),f.solo_stocks) : "";
}
inline std::string goal_reward(const campaign::Encounter& f) {
    if (captain_hearts(f.path)) return "GOAL +1 HEART";
    if (f.path==campaign::Path::summit) return f.solo_stocks?"HEAL P1":"HEAL BOTH";
    return prize_text(f.prize_on_win(true));
}
inline std::string offer_text(const campaign::Encounter& f) {
    if (f.challenge==campaign::Challenge::none && f.bounty) return stock_reward(f);
    if (f.challenge==campaign::Challenge::none)
        return f.prize_on_win(false).any() ? "WIN    /    "+prize_text(f.prize_on_win(false),f.solo_stocks) : "";
    if (captain_hearts(f.path)) return stock_reward(f)+"    /    GOAL +1 MORE";
    if (f.path==campaign::Path::summit) return f.solo_stocks?"GOAL REWARD    /    P1 AT 0%":"GOAL REWARD    /    BOTH AT 0%";
    return prize_text(f.prize_on_win(true));
}
inline std::string bonus_line(const View& v,const campaign::Encounter& f) {
    if (f.challenge==campaign::Challenge::none) return offer_text(f);
    const auto text = describe(f.challenge,f.extra_stocks(),v.true_solo());
    return (f.bounty ? stock_reward(f)+"    /    " : "")+std::string(text.title)+"    /    "+text.first+" "+text.second+
           (v.single ? "" : "     "+offer_text(f)+goal_coins_text(v));
}

// A missed goal and a paid Heart can appear side by side. Tie that
// Heart to the win using the same wording as the fork.
inline bool captain_win_only(campaign::Path path, campaign::Prize prize) {
    return prize.hearts && prize.hearts==captain_hearts(path);
}
inline std::string paid_prize(campaign::Path path,campaign::Prize prize) {
    return (captain_win_only(path,prize) ? "WIN " : "")+prize_text(prize);
}

// Keep the route reward beside the team, leaving both lines of the
// goal column for the verdict and the result that decided it.
struct RecapGoal {
    std::string team, label, detail;

    RecapGoal(const campaign::Review::Fight& row,const campaign::Encounter& fight,bool can_continue)
        : team(row.theme ? row.theme : ""), detail(row.detail) {
        using namespace campaign;
        const auto status=row.status(can_continue);
        if (row.goal!=Challenge::none)
            label=std::string(describe(row.goal,false,fight.solo_stocks).title)+"    /    "+status.label;
        else label=status.label;

        std::string reward;
        if (fight.path==Path::spring) reward=fight.solo_stocks?"P1 HEALED AT FORK":"BOTH HEALED AT FORK";
        else if (fight.path==Path::refuge) reward="ONE AT 0% AT FORK";
        else if (fight.path==Path::cache) reward="+1 HEART AT FORK";
        else if (fight.path==Path::shrine) reward=fight.solo_stocks?"P1 AT 0% AT FORK":"BOTH AT 0% AT FORK";
        else if (row.won && fight.bounty) reward="CAPTAIN +"+std::to_string(fight.bounty)+" COINS";
        else if (fight.path!=Path::plain) reward=fight.solo_stocks && row.prize.recovery ? "P1 AT 0%" : paid_prize(fight.path,row.prize);
        if (!team.empty() && !reward.empty()) team+="    /    ";
        team+=reward;
    }
};

// The upcoming card can have no challenge even if the just-finished
// fight paid a bonus. Always keep that result tied to its own number.
struct RestResult {
    std::string source, title, detail, outcome;

    explicit RestResult(const View& v,bool show_number=true) : detail(v.goal_result) {
        if (!v.prize.any() && v.goal_result.empty()) return;
        const auto path=v.itinerary.at(v.encounter-1).path;
        if (show_number) source="FIGHT "+std::to_string(v.encounter)+" RESULT";
        if (v.challenge==campaign::Challenge::none) {
            title=path==campaign::Path::summit ? "Summit cleared" :
                  path==campaign::Path::gauntlet ? "Gauntlet cleared" :
                  path==campaign::Path::captain ? "Captain cleared" : "Trial cleared";
        } else {
            title=campaign::describe(v.challenge,false,v.true_solo()).title;
            if (captain_win_only(path,v.prize)) title+=" missed";
        }
        // The room title names the fight and gives total income separately.
        if (!v.prize.any()) outcome="BONUS MISSED";
        else if (!show_number && v.prize.hearts && !captain_win_only(path,v.prize))
            outcome=prize_text(v.prize)+" EARNED";
        else if (v.true_solo() && v.prize.recovery) outcome="P1 AT 0%";
        else outcome=paid_prize(path,v.prize)+goal_coins_text(v,true);
    }

    std::string line() const {
        if (title.empty()) return {};
        const std::string gap="    /    ";
        return (source.empty()?"" : source+gap)+title+(detail.empty()?"" : gap+detail)+gap+outcome;
    }
};

inline std::string result_line(const View& v,bool show_number=true) {
    return RestResult(v,show_number).line();
}
}

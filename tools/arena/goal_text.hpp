#pragma once
#include "view.hpp"

namespace local_play::art {
inline std::string bonus_line(campaign::Challenge goal, bool single=false, bool captain=false) {
    const auto text = describe(goal,captain);
    return std::string(text.title)+"    /    "+text.first+" "+text.second+(single ? "" : "     +1 HEART");
}

inline bool roguelike(const View& v) {
    return v.classic && v.classic->mode==campaign::Mode::roguelike;
}
inline std::string goal_coins_text(const View& v) {
    return roguelike(v) ? "   +"+std::to_string(campaign::goal_coins)+" COINS" : "";
}
inline std::string bonus_line(const View& v,campaign::Challenge goal) {
    return bonus_line(goal,v.single,v.upcoming.captain)+goal_coins_text(v);
}

// The upcoming card can have no challenge even if the just-finished
// fight paid a bonus. Always keep that result tied to its own number.
struct RestResult {
    std::string source, title, outcome;
    bool trial;

    explicit RestResult(const View& v) : trial(v.rewarded && v.trial_prize(v.encounter)) {
        if (!trial && v.goal_result.empty()) return;
        source="FIGHT "+std::to_string(v.encounter)+" RESULT";
        title=trial ? "Trial cleared" : campaign::describe(v.challenge).title;
        outcome=v.rewarded ? "+1 HEART"+goal_coins_text(v) : "BONUS MISSED";
    }

    std::string line(const std::string& detail={}) const {
        if (source.empty()) return {};
        const std::string gap="    /    ";
        return source+gap+title+(detail.empty()?"" : gap+detail)+gap+outcome;
    }
};

// The room title already names the completed fight and shows total income
// separately. Avoid counting the same goal coins twice on that screen.
inline std::string result_line(const View& v,bool show_number=true) {
    const RestResult result(v);
    if (result.source.empty()) return {};
    if (show_number) return result.line(v.goal_result);
    const std::string gap="    /    ";
    return result.title+(v.goal_result.empty() ? "" : gap+v.goal_result)+gap+
           (v.rewarded ? "+1 HEART EARNED" : result.outcome);
}
}

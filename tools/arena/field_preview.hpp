#pragma once
#include "roster.hpp"
#include "run.hpp"
#include <cmath>

namespace local_play::art {
// Fight damage accumulates fractions. The carryover itself is always
// the whole percentage from the confirmed report.
inline std::string stat_percent(double value) {
    const auto tenths=std::lround(value*10);
    auto text=std::to_string(tenths/10);
    if (tenths%10) text+="."+std::to_string(tenths%10);
    return text+"%";
}

// A hidden card depends only on public settings, never on the seeded team.
inline std::string hidden_route_title(const campaign::Classic& config,unsigned fight,unsigned next) {
    if (config.fight_visible(fight,next)) return {};
    if (fight!=config.length) return "???";
    return config.finale==campaign::Finale::boss ? (config.true_solo()?"FINALE    /    BOSS":"FINALE    /    BOSS DUO") :
           config.finale==campaign::Finale::encore ? "FINALE    /    ENCORE" : "FINALE    /    ELITE";
}

inline std::string rival_name(const campaign::Encounter& fight,unsigned index) {
    const auto fighter=fight.opponents[index];
    return std::string(fight.pilot(fighter)?"Pro ":"")+campaign::names[fighter];
}

inline std::string rival_pair(const campaign::Encounter& fight) {
    auto text=rival_name(fight,0);
    for (unsigned i=1;i<fight.enemy_count;++i) text+="  +  "+rival_name(fight,i);
    return text;
}

inline std::string history_rivals(const campaign::Encounter& fight) {
    if (fight.solo_stocks) {
        auto text=rival_name(fight,0);
        if (fight.extra_stocks()) text+="  x"+std::to_string(fight.solo_stocks);
        for (unsigned i=1;i<fight.enemy_count;++i) text+="  +  "+rival_name(fight,i);
        return text;
    }
    if (fight.twist==campaign::Twist::tiny_swarm)
        return rival_name(fight,0)+"  x2  +  "+rival_name(fight,1)+"  x2";
    if (fight.captain) return rival_name(fight,0)+"  x2  +  "+rival_name(fight,1);
    return rival_pair(fight);
}

inline std::string cpu_level(const campaign::Encounter& fight, bool prefix=false) {
    const auto n=fight.pilot_count();
    auto label=std::string(prefix && !n?"CPU LV ":"LV ")+std::to_string(fight.level);
    if (fight.enemy_count==3 && fight.level>5)
        label=n==2 ? "LV 5" : "LV 5/"+std::to_string(fight.level);
    if (n) {
        const auto pro="PRO "+fight.reaction_text();
        return n==fight.enemy_count ? pro : label+" + "+pro;
    }
    if (fight.boosted) label+=" (was "+std::to_string(fight.level-1)+")";
    return label;
}

inline std::string stock_rule(const campaign::Encounter& fight) {
    using namespace campaign;
    if (fight.solo_stocks) return fight.extra_stocks() ?
        std::string(names[fight.opponents[0]])+" has "+std::to_string(fight.solo_stocks)+" stocks" : "One stock each";
    if (fight.twist==Twist::tiny_swarm) return fight.twist_detail();
    if (fight.finale==Finale::boss) return "Both rivals have 2 stocks    /    Each teammate has 1";
    if (fight.captain || fight.finale==Finale::encore)
        return std::string(names[fight.opponents[0]])+" has 2 stocks    /    Everyone else has 1";
    return {};
}

// Stock and goal cards share the wide rail. In 4:3 keep them on
// opposite sides of the timer, even on unnamed captain encounters.
struct RivalLayout { float x,y,width; };
inline RivalLayout rival_layout(const campaign::Encounter& fight,bool wide,float compact_top) {
    if (wide) return {1093,fight.challenge!=campaign::Challenge::none ? 232.f : 22.f,173};
    return {(fight.solo_stocks && fight.challenge!=campaign::Challenge::none) || fight.captain || (fight.finale==campaign::Finale::boss && fight.challenge!=campaign::Challenge::none) ||
            fight.twist==campaign::Twist::tiny_swarm ||
            fight.twist==campaign::Twist::enrage ? 20.f : 1028.f,compact_top,238};
}

struct FieldPreview {
    std::array<std::string,3> opponent;
    std::string names() const {
        auto line=opponent[0];
        for (unsigned i=1;i<opponent.size();++i) if (!opponent[i].empty()) line+=" + "+opponent[i];
        return line;
    }
    std::string feature;
    campaign::ChallengeText bonus;

    FieldPreview(const campaign::Encounter& fight, bool finale)
        : feature(fight.finale==campaign::Finale::boss ? (fight.solo_stocks?"BOSS":"BOSS DUO") :
                  fight.finale==campaign::Finale::encore ? "ENCORE" :
                  finale ? "ELITE FINALE" : fight.theme ? fight.theme : ""),
          bonus(campaign::describe(fight.challenge,fight.extra_stocks(),fight.solo_stocks)) {
        if (fight.captain) feature=fight.theme ? std::string("CAPTAIN   /   ")+fight.theme : "CAPTAIN";
        if (fight.twist!=campaign::Twist::none)
            feature=std::string(fight.twist_label())+(feature.empty()?"":"   /   "+feature);
        if (fight.path!=campaign::Path::plain && fight.path!=campaign::Path::captain)
            feature=std::string(campaign::path_title(fight.path))+(feature.empty()?"":"   /   "+feature);
        for (unsigned i=0;i<fight.enemy_count;++i) {
            const auto fighter=fight.opponents[i];
            opponent[i]=rival_name(fight,i);
            if (fight.stocks(fighter)>1) opponent[i]+="   x"+std::to_string(fight.stocks(fighter));
        }
    }
};

inline std::string rematch_line(const campaign::Encounter& fight, unsigned number, unsigned total) {
    const FieldPreview card(fight,number==total);
    const std::string gap="    /    ";
    return "Fight "+std::to_string(number)+gap+(card.feature.empty() ? "" : card.feature+gap)+
           card.names()+gap+fight.name+gap+cpu_level(fight);
}
}

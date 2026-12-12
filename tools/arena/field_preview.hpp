#pragma once
#include "roster.hpp"
#include "run.hpp"

namespace local_play::art {
inline std::string cpu_level(const campaign::Encounter& fight) {
    const auto level=std::to_string(fight.level);
    return "LV "+(fight.boosted ? std::to_string(fight.level-1)+" to "+level : level);
}

struct FieldPreview {
    std::array<std::string,2> opponent;
    std::string feature;
    campaign::ChallengeText bonus;

    FieldPreview(const campaign::Encounter& fight, bool finale)
        : feature(fight.encore ? "ENCORE" : finale ? "ELITE FINALE" : fight.theme ? fight.theme : ""),
          bonus(campaign::describe(fight.challenge)) {
        for (unsigned i=0;i<opponent.size();++i) {
            const auto fighter=fight.opponents[i];
            opponent[i]=campaign::names[fighter];
            if (fight.stocks(fighter)>1) opponent[i]+="   x2";
        }
    }
};

inline std::string rematch_line(const campaign::Encounter& fight, unsigned number, unsigned total) {
    const FieldPreview card(fight,number==total);
    const std::string gap="    /    ";
    return "Fight "+std::to_string(number)+gap+(card.feature.empty() ? "" : card.feature+gap)+
           card.opponent[0]+" + "+card.opponent[1]+gap+fight.name+gap+"LV "+std::to_string(fight.level);
}
}

#pragma once
#include "roster.hpp"
#include "run.hpp"

namespace local_play::art {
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
}

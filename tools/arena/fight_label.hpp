#pragma once
#include "goal_text.hpp"
#include "rules.hpp"

namespace local_play::art {
inline std::string fight_callout(const View& v) {
    using namespace campaign;
    const auto& fight=v.upcoming;
    if (fight.path==Path::gauntlet) {
        const auto twist=fight.twist==Twist::none ? "" : std::string(fight.twist_label())+"  ·  ";
        return twist+"DOUBLE STAKES  ·  WIN FOR "+prize_text(fight.prize_on_win(false),v.true_solo());
    }
    const unsigned lead=fight.stocks(fight.opponents[0]);
    const bool single=fight.enemy_count==1;
    if (fight.twist!=Twist::none) {
        const auto title=std::string(fight.twist_label())+"  ·  ";
        switch (fight.twist) {
        case Twist::blitz: return title+"START AT +"+std::to_string(blitz_damage)+"%";
        case Twist::hyper: return title+team_combat_summary({hyper_attack,hyper_defense});
        case Twist::giant: return title+(single ? "GIANT RIVAL POWERED UP" : "FIRST RIVAL POWERED UP");
        case Twist::metal: return title+(single ? "HEAVY METAL RIVAL" : "HEAVY METAL RIVALS");
        case Twist::tiny_swarm:
            return title+(single ? std::to_string(lead)+" STOCKS" :
                          lead>1 ? std::to_string(lead)+" STOCKS EACH" : "TINY RIVALS");
        case Twist::enrage: return title+(fight.captain?"CAPTAIN  ·  ":"")+"PRO SPEEDS UP ON STOCK LOSS";
        default: return title+fight.twist_detail();
        }
    }
    if (v.encounter==v.total) {
        if (fight.finale==Finale::boss)
            return single ? "BOSS FINALE  ·  "+std::to_string(lead)+" STOCKS" :
                   fight.stocks(fight.opponents[1])==lead ? "BOSS DUO FINALE  ·  "+std::to_string(lead)+" STOCKS EACH" :
                   "BOSS WAVE FINALE";
        if (fight.finale==Finale::encore || fight.captain)
            return single ? "ENCORE FINALE  ·  "+std::to_string(lead)+" STOCKS" :
                   lead>1 ? "ENCORE FINALE  ·  FIRST RIVAL HAS "+std::to_string(lead)+" STOCKS" : "ENCORE FINALE";
    }
    if (fight.finale==Finale::boss)
        return single ? "BOSS  ·  "+std::to_string(lead)+" STOCKS" :
               fight.stocks(fight.opponents[1])==lead ? "BOSS DUO  ·  "+std::to_string(lead)+" STOCKS EACH" :
               "BOSS WAVE";
    if (fight.captain)
        return single ? "CAPTAIN  ·  "+std::to_string(lead)+" STOCKS" :
               lead>1 ? "CAPTAIN  ·  FIRST RIVAL HAS "+std::to_string(lead)+" STOCKS" : "CAPTAIN WAVE";
    return "";
}
}

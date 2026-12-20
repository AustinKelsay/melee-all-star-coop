#pragma once
#include "market.hpp"

namespace local_play::art {
inline std::string recovery_line(const char* player,unsigned damage,unsigned amount) {
    const auto change=damage ? std::to_string(damage)+"% to "+std::to_string(campaign::after_heal(damage,amount))+"%" :
                               "FULL   0%";
    return std::string(player)+"   "+change;
}

inline std::string recovery_summary(unsigned p1,unsigned p2,unsigned amount,bool solo=false) {
    if (solo) return recovery_line("P1",p1,amount);
    if (!p1 && !p2) return "Both players at 0%. No healing.";
    return recovery_line("P1",p1,amount)+"       "+recovery_line("P2",p2,amount);
}

inline std::string meal_hint(bool gift,unsigned p1,unsigned p2,bool solo=false) {
    return (gift ? "Free meal     " : "Meal     ")+recovery_summary(p1,p2,campaign::meal_heal,solo);
}

inline campaign::GoodText stop_detail(campaign::Good item,unsigned p1,unsigned p2,bool solo=false) {
    auto info=campaign::describe(item,solo);
    if (solo && item==campaign::Good::meal) return {info.name,recovery_line("P1",p1,campaign::meal_heal),"Heal now"};
    if (item!=campaign::Good::meal) return info;
    if (!p1 && !p2) return {info.name,"Both players at 0%","No healing"};
    return {info.name,recovery_line("P1",p1,campaign::meal_heal),recovery_line("P2",p2,campaign::meal_heal)};
}
}

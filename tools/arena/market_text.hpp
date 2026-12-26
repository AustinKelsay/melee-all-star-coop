#pragma once
#include "market.hpp"

namespace local_play::art {
using campaign::Inventory;
using campaign::Offer;
using campaign::Market;
inline std::string coins(unsigned n) {
    return std::to_string(n)+(n==1?" COIN":" COINS");
}
inline std::string offer_name(Offer o,bool solo=false) {
    using namespace campaign;
    if (o.item==Good::coins) return coins(event_coins);
    if (o.item==Good::pass) return "Saved coins";
    return std::string(describe(o.item,solo).name)+(o.price?"  "+coins(o.price):"");
}
inline std::string market_options(const Market& stop,bool shopping,bool solo=false) {
    if (!shopping) return offer_name(stop.event[0],solo)+"   or   "+offer_name(stop.event[1],solo);
    std::string text;
    for (auto offer:stop.shop) {
        if (!text.empty()) text+="  /  ";
        text+=std::string(describe(offer.item,solo).name)+" "+std::to_string(offer.price);
    }
    return text;
}
inline std::string equipped(const Inventory& bag,bool solo=false) {
    std::string list;
    for (auto item:campaign::upgrades) if (bag.has(item)) {
        if (!list.empty()) list+="    /    ";
        list+=describe(item,solo).name;
    }
    return list.empty()?"No upgrades yet":list;
}
}

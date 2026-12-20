#pragma once
#include "view.hpp"
#include "roster.hpp"

namespace local_play {
inline bool blocked_purchase(const View& v,unsigned seat) {
    return v.journey.pending==campaign::Decision::shop &&
        !v.journey.inventory.can_choose(v.journey.markets[v.encounter],v.panel.selection[seat]);
}
inline const char* decision_keys(const View& v,unsigned seat) {
    const bool pad=v.inputs[seat].pad;
    const bool p2keys=seat && v.seat<0;
    if (v.panel.both() || *v.pack.waiting_for()) return "";
    if (v.panel.locked[seat]) {
        if (v.seat>=0) return "PICK LOCKED";
        return pad?"B    CHANGE PICK":p2keys?"K    CHANGE PICK":"G    CHANGE PICK";
    }
    if (blocked_purchase(v,seat))
        return pad?"STICK    MOVE":p2keys?"LEFT / RIGHT    MOVE":"A / D    MOVE";
    return pad?"STICK    MOVE      A    CONFIRM" :
           p2keys?"LEFT / RIGHT    MOVE      J    CONFIRM":"A / D    MOVE      F    CONFIRM";
}
inline int decision_sound(const std::array<bool,2>& before,const campaign::Panel& panel,
                          const std::array<unsigned,2>& selection,int local=-1) {
    int cue=0;
    for (unsigned i=0;i<2;++i) {
        if (local>=0 && unsigned(local)!=i) continue;
        if (panel.rejected[i]==campaign::Panel::rejection_polls || (before[i] && !panel.locked[i])) return 3;
        if (panel.locked[i]!=before[i]) cue=2;
        else if (!cue && panel.selection[i]!=selection[i]) cue=1;
    }
    return cue;
}
inline bool rejected_offer(const View& v,unsigned offer) {
    for (unsigned i=0;i<2;++i)
        if ((v.seat<0 || unsigned(v.seat)==i) && v.panel.rejected[i] && v.panel.selection[i]==offer)
            return true;
    return false;
}

struct DecisionNotice {
    bool split,blocked,releasing;
    std::string text;

    DecisionNotice(const View& v,bool cpu) : text(release_prompt(v.pack)) {
        const auto& p=v.panel;
        split=p.selection[0]!=p.selection[1];
        blocked=blocked_purchase(v,0) || blocked_purchase(v,1);
        releasing=!text.empty();
        if (releasing) return;
        if (p.both()) text=v.true_solo() ? "Choice confirmed" : "Checking team choice...";
        else if (split && v.seat>=0 && p.locked[v.seat])
            text=v.seat ? "Different picks. Waiting for P1." : "Different picks. Waiting for P2.";
        else if (blocked) {
            const auto& market=v.journey.markets[v.encounter];
            const auto& bag=v.journey.inventory;
            if ((p.selection[0]==campaign::Market::reroll || p.selection[1]==campaign::Market::reroll) &&
                !bag.can_choose(market,campaign::Market::reroll))
                text=market.rerolled ? "Reroll already used at this shop." :
                     bag.reroll_cost()==2 ? "You need 2 coins to reroll." : "You need 1 coin to reroll.";
            else text=bag.can_buy(market) ? "Not enough coins. Pick another item or save." :
                "Choose Save coins to continue.";
        }
        else if (v.true_solo()) text="Choose an option and confirm.";
        else if (cpu && v.setup.saved_pro)
            text=std::string("Pro ")+campaign::names[p.fighter[1]]+" follows your choice.";
        else if (cpu) text="Your CPU partner follows your choice.";
        else if (split) text="Different picks. Agree before confirming.";
        else if (p.locked[0]) text="P1 ready. Waiting for P2.";
        else if (p.locked[1]) text="P2 ready. Waiting for P1.";
        else if (v.revote) text="Picks now match. Confirm together.";
        else text="Picks match. Both players confirm.";
    }
};
}

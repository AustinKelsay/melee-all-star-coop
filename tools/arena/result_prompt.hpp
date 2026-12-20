#pragma once
#include "goal_text.hpp"
#include "medal_text.hpp"
#include "roster.hpp"

namespace local_play {
inline bool is_result(campaign::Screen screen) {
    return screen==campaign::Screen::victory || screen==campaign::Screen::defeat;
}

// Trigger on accepted local changes, even when the last confirmation moves
// straight to loading before the next redraw. The CPU mirrors P1 silently.
inline int result_sound(const std::array<bool,2>& before, const campaign::Panel& panel, int seat) {
    if (!is_result(panel.screen)) return 0;
    for (int i=0;i<2;++i)
        if ((seat<0 || seat==i) && before[i]!=panel.locked[i])
            return panel.locked[i] ? 2 : 3;
    return 0;
}

struct ResultPrompt {
    bool releasing, recorded;
    std::string title, action, budget, reselect, summary, build;
    std::array<std::string,2> key, status;
    std::vector<std::string> badges, unlocks;
    std::vector<std::string> skies;

    ResultPrompt(const View& v,bool solo) {
        const bool won=v.panel.screen==campaign::Screen::victory;
        title=v.single ? (won?"Fight won":"Team down") :
              won?"Team victory":v.can_continue?"Continue?":"Run over";
        if (v.true_solo()) title=won ? (v.single?"Fight won":"Victory") : v.single?"Fight lost":title;
        if (v.can_continue)
            budget=v.continues ? std::to_string(*v.continues)+
                (*v.continues==1?" CONTINUE LEFT":" CONTINUES LEFT") : "UNLIMITED CONTINUES";
        recorded=v.score.rounds==v.attempts;
        if (art::roguelike(v)) {
            const auto& bag=v.journey.inventory;
            unsigned count=0, curses=0;
            for (auto item:campaign::upgrades) if (bag.has(item)) {
                ++count;
                curses+=campaign::cursed(item);
            }
            build=std::to_string(count)+(count==1?" UPGRADE":" UPGRADES")+"   /   "+std::to_string(curses)+" CURSED";
            const auto combos=bag.new_synergies({});
            if (!combos.empty()) build+="   /   "+combos;
        }
        if (recorded && v.score.rounds && v.classic && !v.single && (won || v.encounter>1)) {
            const auto& [a,b]=v.score.players;
            auto player=[&](bool first,const char* title) {
                badges.emplace_back(std::string(first?"P1  ":"P2  ")+title);
            };
            if (v.true_solo()) {
                if (a.kos>=v.cleared && a.kos) badges.emplace_back("Finisher");
                if (a.dealt>=100) badges.emplace_back("Damage Engine");
                if (v.objective==campaign::Objective::earned) badges.emplace_back("Clean Sweep");
            } else {
                if (a.kos!=b.kos) player(a.kos>b.kos,"KO Leader");
                else if (a.kos) badges.emplace_back("Co-MVPs");
                if (a.dealt!=b.dealt && std::max(a.dealt,b.dealt)>=100)
                    player(a.dealt>b.dealt,"Damage Engine");
                if (v.objective==campaign::Objective::earned) badges.emplace_back("Untouchable");
                else if (std::abs(a.taken-b.taken)>=50) player(a.taken<b.taken,"Untouchable");
            }
            if (won && (v.hearts<=1 || v.review.continues)) badges.emplace_back("Clutch Survivor");
            if (won && v.hearts>=3) badges.emplace_back("Heart Saver");
        }
        if (won && v.awards && v.classic && !v.single && !v.practice && !v.inputs[1].remote) {
            auto clears=v.awards->new_fighters();
            std::string fighters;
            for (auto pick:v.panel.fighter) {
                if (pick>=campaign::Awards::fighter_count || !(clears & (1u<<pick))) continue;
                if (!fighters.empty()) fighters+=" & ";
                fighters+=campaign::names[pick];
                clears&=~(1u<<pick);
            }
            if (!fighters.empty()) unlocks.push_back("NEW CLEAR  ·  "+fighters);
            const auto medals=v.awards->run_medals();
            if (medals) {
                const bool multiple=medals & (medals-1);
                unlocks.push_back((multiple?"NEW MEDALS  ·  ":"NEW MEDAL  ·  ")+art::new_medals(medals));
            }
            // One clear can unlock three skies. Compare both routes to Golden
            // Zenith together so later medals or wall entries never reannounce it.
            const auto before=v.awards->before_update();
            for (auto look:{Sky::sunrise,Sky::eclipse,Sky::golden_zenith,Sky::meteor})
                if (Sky::unlocked(look,*v.awards) && !Sky::unlocked(look,before))
                    skies.emplace_back(std::string("NEW SKY  ·  ")+Sky::names[look]);
            if (v.awards->new_finale())
                unlocks.push_back(std::string("NEW FINALE  ·  ")+v.classic->finale_label());
        }
        const std::string hearts=std::to_string(v.hearts)+(v.hearts==1?" Heart":" Hearts");
        if (v.single) summary="Practice only    /    No career credit    /    Seed "+std::to_string(v.classic->seed);
        else if (v.can_continue) {
            const bool gear=art::roguelike(v);
            summary=budget+"     /     Retry at "+std::to_string(team_opening(v.journey.inventory,v.upcoming.twist,0))+(v.true_solo()?"%. ":"% each. ");
            if (v.hearts) summary+="Keep "+hearts+(gear?", coins and upgrades.":".");
            else summary+=gear ? "No Hearts left. Keep coins and upgrades." : "No Hearts left.";
        } else if (v.classic) {
            summary=std::to_string(v.cleared)+" / "+std::to_string(v.total)+" won     /     "+hearts+" left";
            if (recorded) {
                // A rival can fall without crediting either teammate.
                const auto stocks=v.score.team_kos;
                summary+="     /     "+std::to_string(stocks)+(stocks==1?" rival stock lost":" rival stocks lost");
            }
            if (v.objective==campaign::Objective::earned && v.score.finale.tries) summary+="     /     Clean Sweep!";
        } else summary=v.hearts?"Heart saved":"Heart used";

        // Keep the scoreboard marker while the recap hides the buttons.
        if (solo && !v.true_solo()) status[1]=v.upcoming.supports_pro() ? partner_marker(v.setup) : "CPU";
        action=release_prompt(v.recap);
        releasing=!action.empty();
        if (releasing) return;
        action=v.single || v.can_continue ? "RETRY FIGHT" : v.classic ? "NEW RUN" : "RETRY";
        const bool local=v.seat<0;
        if (local && v.classic && !v.practice && !v.inputs[1].remote && !v.panel.locked[0])
            reselect=v.inputs[0].pad?"B":"G";
        for (int i=0;i<2;++i) {
            const bool pad=v.inputs[i].pad;
            if (solo && i) continue;
            if (v.panel.locked[i]) {
                if (local && !v.panel.both()) {
                    key[i]=pad?"B":i?"K":"G";
                    status[i]="Undo";
                } else status[i]="Ready";
            } else if ((!local && i!=v.seat) || (v.inputs[i].remote && !pad)) status[i]="Waiting";
            else {
                key[i]=pad?"A":i && local?"J":"F";
                status[i]="Confirm";
            }
        }
    }
};
}

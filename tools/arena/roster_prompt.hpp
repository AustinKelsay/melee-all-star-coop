#pragma once
#include "field_preview.hpp"
#include "view.hpp"
#include <chrono>
#include <cctype>

namespace local_play {
// The roster reflects the applied partner, even while Rules previews a change.
struct PartnerLabel {
    std::string marker, source, status;
    explicit PartnerLabel(const campaign::Setup& setup,unsigned fighter)
        : marker(partner_marker(setup)),
          source(setup.saved_pro ? "PRO PARTNER" : "CPU LV "+std::to_string(setup.saved_level)),
          status(setup.saved_pro ? std::to_string(campaign::policy_delay(fighter))+"f REACTION" : "CPU PARTNER") {}
};

inline std::string matchup_preview(const campaign::Encounter& fight) {
    const art::FieldPreview card(fight,false);
    const auto modifier=fight.twist==campaign::Twist::none ? "" : std::string(fight.twist_label())+"    /    ";
    return modifier+card.names()+"    /    "+fight.name+
           "    /    "+art::cpu_level(fight);
}

// Derive the preview from the same seeded plan as Apply. Never change the
// live Run, either coin, or a peer's settings while browsing.
inline RulesSummary rules_preview(const campaign::Setup& setup) {
    const auto plan=setup.planned_run();
    RulesSummary result;
    if (setup.fight) {
        result.matchup=matchup_preview(plan.upcoming());
        return result;
    }
    const auto count=plan.continues();
    auto& chips=result.chips;
    chips[0]=std::to_string(plan.size())+" FIGHTS";
    chips[1]=setup.draft.label();
    for (auto& ch:chips[1]) ch=char(std::toupper(static_cast<unsigned char>(ch)));
    chips[2]=std::to_string(plan.hearts())+" HEARTS";
    chips[3]=!count ? "UNLIMITED CONTINUES" :
        std::to_string(*count)+(*count==1?" CONTINUE":" CONTINUES");
    unsigned fewer=0, more=0, special=0;
    for (unsigned i=0;i<plan.itinerary().size();++i) {
        const auto& fight=plan.itinerary()[i];
        special+=fight.twist!=campaign::Twist::none;
        const unsigned left=fight.pilot_count();
        const unsigned right=plan.journey().fork(i+1) ? plan.journey().alternative[i].pilot_count() : left;
        fewer+=std::min(left,right);
        more+=std::max(left,right);
    }
    chips[4]=std::to_string(special)+(special==1?" SPECIAL":" SPECIALS");
    chips[5]=(fewer==more?"":std::to_string(fewer)+"-")+std::to_string(more)+" TRAINED";
    return result;
}

// Local play requires an empty roster. In a private online room each
// player owns their own Back hold, independent of the other player's coin.
// Lifting a coin, closing Rules or reconnecting consumes the whole press.
struct MenuReturn {
    using Clock=std::chrono::steady_clock;
    static constexpr int hold_ms=700;
    bool armed=false;
    std::optional<Clock::time_point> since;

    bool update(View& v,const campaign::Pads& pads,bool enabled,Clock::time_point now,bool room=false) {
        const unsigned me=room && v.seat==1?1:0;
        const auto& p=v.panel;
        if (!enabled || p.screen!=campaign::Screen::lobby || (room ? v.seat<0 : v.seat>=0 || v.inputs[1].remote) ||
            v.practice || (v.game_select && !v.roster_visible) ||
            v.setup.open || v.roster_guide().blocking() || v.reconnect[me] || p.locked[me] || p.placed[me] ||
            (!room && (v.reconnect[1] || p.locked[1] || p.placed[1]))) {
            *this={};
            v.menu_hold.reset();
            return false;
        }
        auto other=pads[me];
        other.back=false;
        v.menu_hold=0;
        if (!pads[me].back || other.busy() || (!room && pads[1].busy())) {
            armed=!pads[me].busy() && (room || !pads[1].busy());
            since.reset();
        } else if (armed) {
            if (!since) since=now;
            const auto elapsed=std::chrono::duration_cast<std::chrono::milliseconds>(now-*since).count();
            if (elapsed>=hold_ms) return true;
            v.menu_hold=unsigned(elapsed*100/hold_ms);
        }
        // Do not offer a shortcut while a lift is still being held.
        if (!armed && pads[me].back) v.menu_hold.reset();
        return false;
    }
};

inline std::string menu_shortcut(const View& v) {
    if (!v.menu_hold) return {};
    if (v.seat>=0) return v.inputs[v.seat].pad?"Hold B   Lobby":"Hold G   Lobby";
    return v.inputs[0].pad?"P1   Hold B   Menu":"P1   Hold G   Menu";
}

struct RosterPrompt {
    std::array<std::string,2> key,action;
    std::string start,sweep,release,sweep_key;
    bool sweep_button=false, sweep_pad=false;

    RosterPrompt(const View& v,bool cpu) {
        const auto& p=v.panel;
        release=release_prompt(v.roster_guide());
        if (!release.empty()) {
            for (int i=0;i<2;++i)
                action[i]=cpu && i?"Partner":p.locked[i]?"Ready":p.placed[i]?"Picked":"";
            return;
        }
        const bool pair=v.seat>=0;
        const int me=pair?v.seat:0;
        const auto goal=[&](int i) {return v.inputs[i].pad?"X":i && !pair?"L":"H";};
        for (int i=0;i<2;++i) {
            const bool pad=v.inputs[i].pad;
            if (cpu && i) {
                if (v.from_launcher) {
                    action[i]="Ready";
                } else {
                    key[i]="Y";
                    action[i]="Partner";
                }
            } else if (p.locked[i]) action[i]="Ready";
            else if (pair && me!=i) action[i]=p.placed[i]?"Picked":"Choosing";
            else if (p.placed[i]) {
                key[i]=pad?"B":i && !pair?"K":"G";
                action[i]=v.reconnect[i]?"Rejoin":"Change";
            } else {
                key[i]=pad?"A":i && !pair?"J":"F";
                action[i]="Pick";
            }
        }
        if (!p.locked[me] && !v.reconnect[0] && !v.reconnect[1] &&
            p.placed[me] && (pair || cpu || p.placed[1]))
            start=v.inputs[me].pad || (!pair && !cpu && v.inputs[1].pad)?"START":"P";
        if (v.single) return;
        if (p.challenge()) sweep="Clean Sweep ON    /    Both survive every fight";
        else if (p.opted[0]!=p.opted[1]) {
            const int other=p.opted[0]?1:0;
            if (p.locked[other]) sweep="Clean Sweep off";
            else if (pair && other!=me) sweep="Join Clean Sweep?";
            else sweep=std::string(other?"P2   ":"P1   ")+goal(other)+"   Join Clean Sweep";
        } else if (!p.locked[me]) {
            std::string keys=goal(me);
            if (!cpu && !pair && keys!=goal(1)) keys+=std::string(" / ")+goal(1);
            sweep_button=cpu || pair || keys==goal(me);
            sweep_key=keys;
            sweep_pad=v.inputs[me].pad;
            sweep=keys+"   Clean Sweep";
        }
    }
};
}

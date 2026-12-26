#pragma once
#include "panel.hpp"

namespace campaign {
// A shared display has one guide. Whoever opened it owns navigation until
// release. Eat held directions and actions before handing control back.
struct RoomGuide {
    bool open=false, team=false;
    unsigned fight=0, owner=0;
    int bonus_step=0; // Local inspection only. The renderer knows the active list.

    bool blocking() const { return open || release_polls; }

    // Give the sticks a moment to spring back before showing a reminder.
    const char* waiting_for() const {
        if (release_polls<reminder) return "";
        return held[0] ? (held[1] ? "P1 + P2" : "P1") : "P2";
    }

    // The Sanctuary starts at the roster (0). Fighter select starts on fight 1.
    bool update(const Pads& pads, std::array<bool,2> inspect, unsigned count, unsigned next,
                unsigned home=0, const Encounter* itinerary=nullptr, bool team_page=false,
                std::array<bool,2> extra_held={}) {
        if (release_polls || (open && !inspect[owner])) {
            open=team=false;
            bonus_step=0;
            fight=0;
            // Include controls outside Buttons, such as another guide
            // shortcut or a trigger and C-stick in the playable room.
            for (unsigned i=0;i<2;++i)
                held[i]=extra_held[i] || inspect[i] || pads[i].busy();
            if (!held[0] && !held[1]) release_polls=0;
            else if (release_polls<reminder) ++release_polls;
            return release_polls!=0;
        }
        if (!open) {
            if (!inspect[0] && !inspect[1]) return false;
            open=true;
            fight=home;
            owner=inspect[0]?0:1;
            team=team_page && pads[owner].goal;
        } else if (count) { // A zero-length guide has one static page.
            const auto& p=pads[owner];
            if(!fight && !team && p.next_color && !previous.next_color) ++bonus_step;
            if(!fight && !team && p.previous_color && !previous.previous_color) --bonus_step;
            if (team_page && p.goal && !previous.goal) {
                team=!team;
                bonus_step=0;
            } else if (team) {
                if (p.right && !previous.right) ++bonus_step;
                else if (p.left && !previous.left) --bonus_step;
            } else {
                if (p.up && !previous.up) fight=home;
                else if (p.down && !previous.down) fight=count;
                else if (p.right && !previous.right) fight=fight ? fight%count+1 : next;
                else if (p.left && !previous.left) fight=fight ? (fight==1?count:fight-1) : next-1;
                else if (itinerary && p.confirm && !previous.confirm)
                    fight=next_duo(itinerary,count,fight,next);
            }
        }
        previous=pads[owner];
        return true;
    }
private:
    static constexpr unsigned reminder=12;
    unsigned release_polls=0;
    std::array<bool,2> held{};
    Buttons previous{};
};
}

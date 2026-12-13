#pragma once
#include "panel.hpp"

namespace campaign {
// A shared display has one guide. Whoever opened it owns navigation until
// release. Eat held directions and actions before handing control back.
struct RoomGuide {
    bool open=false, team=false;
    unsigned fight=0, owner=0;

    // The Sanctuary starts at the roster (0). Fighter select starts on fight 1.
    bool update(const Pads& pads, std::array<bool,2> inspect, unsigned count, unsigned next,
                unsigned home=0, const Encounter* itinerary=nullptr, bool team_page=false,
                bool gameplay_held=false) {
        if (open && !inspect[owner]) {
            open=team=false;
            fight=0;
            releasing=true;
        }
        if (releasing) {
            // The playable room also receives triggers and vertical C-stick,
            // which do not correspond to menu buttons.
            releasing=gameplay_held || inspect[0] || inspect[1] || pads[0].busy() || pads[1].busy();
            return releasing;
        }
        if (!open) {
            if (!inspect[0] && !inspect[1]) return false;
            open=true;
            fight=home;
            owner=inspect[0]?0:1;
            team=team_page && pads[owner].goal;
        } else if (count) { // A zero-length guide has one static page.
            const auto& p=pads[owner];
            if (team_page && p.goal && !previous.goal) team=!team;
            else if (!team) {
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
    bool releasing=false;
    Buttons previous{};
};
}

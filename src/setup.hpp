#pragma once
#include "panel.hpp"

namespace campaign {

// Only the local host can change a route before the first lock-in. Native
// players have already agreed on the settings when exchanging invitations.
enum class Action { pass, editing, cancel, apply, consumed, reselect };

struct Setup {
    static constexpr unsigned rows = 10;
    Classic draft{};
    unsigned row = 0, fight = 0, partner = 20, level = 7, saved_level = 7;
    bool open = false;

    Action update(Buttons b, Panel& panel, Classic current, bool solo, unsigned selected = 0) {
        const auto last = previous;
        previous = b;
        // Releasing the quit chord must never confirm a new room.
        const bool entered = panel.screen != last_screen;
        last_screen = panel.screen;
        const bool accept = b.confirm && !last.confirm;
        const bool cancel = b.back && !last.back;
        const bool settings = b.settings && !last.settings;
        if (panel.screen != Screen::lobby) {
            open = false;
            if (entered) return Action::pass;
            if ((panel.screen == Screen::interrupted && (accept || cancel)) ||
                ((panel.screen == Screen::victory || panel.screen == Screen::defeat) && cancel))
                return Action::reselect;
            return Action::pass;
        }
        if (release) {
            release = b.confirm || b.settings || b.back || b.left || b.right || b.goal;
            if (release) return Action::consumed;
        }
        const unsigned first = solo ? 0 : 2;
        if (!open) {
            if (!settings || panel.locked[0] || panel.locked[1]) return Action::pass;
            open = true;
            draft = current;
            fight = selected;
            row = first;
            level = saved_level;
            partner = panel.fighter[1];
            return Action::editing;
        }
        if (cancel || accept || settings) {
            open = false;
            release = true;
            if (cancel) return Action::cancel;
            if (solo) {
                panel.fighter[1] = partner;
                saved_level = level;
            }
            return Action::apply;
        }
        const int vertical = int(b.down && !last.down) - int(b.up && !last.up);
        const int step = int(b.right && !last.right) - int(b.left && !last.left);
        if (vertical)
            row = first + (row-first + (rows-first) + vertical) % (rows-first);
        else if (step) {
            auto advance = [step](unsigned index, unsigned count) { return (index+count+step)%count; };
            constexpr unsigned lengths[] = {7,13,25};
            switch (row) {
            case 0: partner = advance(partner,26); break;
            case 1: level = 1 + advance(level-1,9); break;
            case 2:
                if (fight) fight = 1 + advance(fight-1,draft.length);
                else draft.length = lengths[advance(draft.length==7 ? 0 : draft.length==13 ? 1 : 2,3)];
                break;
            case 3: draft.difficulty = Difficulty(advance(unsigned(draft.difficulty),4)); break;
            case 4: draft.stages = StagePool(advance(unsigned(draft.stages),3)); break;
            case 5: draft.ai = AIStyle(advance(unsigned(draft.ai),3)); break;
            case 6: draft.items = Items(advance(unsigned(draft.items),3)); break;
            case 9: draft.finale = Finale(advance(unsigned(draft.finale),3)); break;
            case 8: draft.goals = Goals(advance(unsigned(draft.goals),4)); break;
            case 7: draft.lineup = Lineup(advance(unsigned(draft.lineup),2)); break;
            }
        }
        return Action::editing;
    }
private:
    Screen last_screen = Screen::lobby;
    Buttons previous{};
    bool release = false;
};
}

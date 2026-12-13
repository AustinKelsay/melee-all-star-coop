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
    bool open = false, centering = false;
    unsigned models = 0; // 0 unavailable, 1 bundled, 2 Plus
    bool plus() const { return models==2; }
    bool can_train(unsigned fighter) const { return models && pilot_for(fighter,plus()); }
    bool pro_partner = false, saved_pro = false;
    unsigned edits = 0;

    Run planned_run() const {
        return fight && draft.mode==Mode::classic ? Run::single_fight(draft,fight) : Run(draft);
    }

    Action update(Buttons b, Panel& panel, Classic current, bool solo, unsigned selected = 0, bool read_only = false) {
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
                ((panel.screen == Screen::victory || panel.screen == Screen::defeat) && !panel.locked[0] && cancel))
                return Action::reselect;
            return Action::pass;
        }
        if (release) {
            release = b.busy();
            if (release) return Action::consumed;
        }
        const bool moving=b.left || b.right || b.up || b.down || b.next_color || b.previous_color;
        const unsigned first = solo ? 0 : 2;
        if (!open) {
            if (!settings || (!read_only && (panel.locked[0] || panel.locked[1]))) return Action::pass;
            open = true;
            centering = moving;
            draft = current;
            fight = current.mode==Mode::classic ? selected : 0;
            row = first;
            level = saved_level;
            partner = panel.fighter[1];
            pro_partner = saved_pro && can_train(partner);
            return Action::editing;
        }
        if (cancel || accept || settings) {
            open = false;
            release = true;
            if (cancel || read_only) return Action::cancel;
            if (solo) {
                panel.fighter[1] = partner;
                saved_level = level;
                saved_pro = pro_partner;
            }
            return Action::apply;
        }
        if (centering) {
            centering=moving;
            return Action::editing;
        }
        // The two halves of the roster panel are contiguous in navigation order.
        const auto half=(rows-first)/2;
        if (b.next_color && !last.next_color && row<first+half) row+=half;
        else if (b.previous_color && !last.previous_color && row>=first+half) row-=half;
        const int vertical = int(b.down && !last.down) - int(b.up && !last.up);
        const int step = int(b.right && !last.right) - int(b.left && !last.left);
        if (vertical)
            row = first + (row-first + (rows-first) + vertical) % (rows-first);
        else if (step && !read_only) {
            ++edits;
            auto advance = [step](unsigned index, unsigned count) { return (index+count+step)%count; };
            constexpr unsigned lengths[] = {7,13,25};
            switch (row) {
            case 0:
                do { partner = advance(partner,26); } while (pro_partner && !can_train(partner));
                break;
            case 1: {
                const auto choice=advance(pro_partner ? 9 : level-1, can_train(partner) ? 10 : 9);
                pro_partner = choice==9;
                if (!pro_partner) level=1+choice;
                break;
            }
            case 2:
                if (fight) fight = 1 + advance(fight-1,draft.length);
                else draft.length = lengths[advance(draft.length==7 ? 0 : draft.length==13 ? 1 : 2,3)];
                break;
            case 3: draft.difficulty = Difficulty(advance(unsigned(draft.difficulty),4)); break;
            case 4: draft.stages = StagePool(advance(unsigned(draft.stages),3)); break;
            case 5: {
                const auto styles=plus() ? unsigned(AIStyle::adaptive_plus)+1 :
                                   models ? unsigned(AIStyle::adaptive)+1 : unsigned(AIStyle::pro);
                draft.ai = AIStyle(advance(unsigned(draft.ai),styles));
                break;
            }
            case 6: draft.items = Items(advance(unsigned(draft.items),3)); break;
            case 9: draft.finale = Finale(advance(unsigned(draft.finale),3)); break;
            case 8: draft.goals = Goals(advance(unsigned(draft.goals),4)); break;
            case 7: draft.lineup = Lineup(advance(unsigned(draft.lineup),3)); break;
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

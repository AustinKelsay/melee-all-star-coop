#pragma once
#include "panel.hpp"
#include <algorithm>

namespace campaign {

// Only the local host can change a route before the first lock-in. Native
// players have already agreed on the settings when exchanging invitations.
enum class Action { pass, editing, cancel, apply, consumed, reselect };

struct Setup {
    enum Field : unsigned {
        partner_row, level_row, length_row, difficulty_row, stages_row, cpu_row,
        items_row, lineup_row, goals_row, finale_row, mode_row, fight_row
    };
    static constexpr unsigned rows=mode_row; // Rules shared by both play modes.
    Classic draft{};
    unsigned row = 0, fight = 0, partner = 20, level = 7, saved_level = 7;
    bool open = false, centering = false;
    unsigned models = 0; // 0 unavailable, 1 bundled, 2 Plus
    bool plus() const { return models==2; }
    bool can_train(unsigned fighter) const { return models && pilot_for(fighter,plus()); }
    bool pro_partner = false, saved_pro = false;
    unsigned edits = 0;

    // The same ordered fields drive both rosters and the controller. Classic
    // puts its scope first. Invite reviews keep the agreed campaign intact.
    struct Layout {
        std::array<unsigned,rows+2> fields{};
        unsigned count=0, headers=0;
        unsigned column_size() const { return (count-headers)/2; }
        void add(unsigned field) { fields[count++]=field; }
    };

    Layout layout(bool solo,bool review=false) const {
        Layout list;
        const bool local=draft.mode==Mode::classic && !review;
        if (local) {
            list.add(mode_row);
            if (fight) list.add(fight_row);
            list.headers=list.count;
            list.add(length_row); // The same route is available for practice.
        }
        if (solo) { list.add(partner_row); list.add(level_row); }
        if (!local) list.add(length_row);
        for (unsigned i=difficulty_row;i<rows;++i) list.add(i);
        return list;
    }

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
        if (!open) {
            if (!settings || (!read_only && (panel.locked[0] || panel.locked[1]))) return Action::pass;
            open = true;
            centering = moving;
            draft = current;
            fight = current.mode==Mode::classic && !read_only ? selected : 0;
            last_fight = fight ? fight : 1;
            row = layout(solo,read_only).fields[0];
            level = saved_level;
            partner = panel.fighter[1];
            pro_partner = saved_pro && can_train(partner);
            return Action::editing;
        }
        if (cancel || accept || settings) {
            open = false;
            release = true;
            if (cancel || read_only) return Action::cancel;
            if (fight) panel.opted={}; // Clean Sweep only belongs to a full Run.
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
        const auto list=layout(solo,read_only);
        const auto first=list.headers, half=list.column_size();
        unsigned index=std::find(list.fields.begin(),list.fields.begin()+list.count,row)-list.fields.begin();
        if (b.next_color && !last.next_color && index<first+half) index=std::max(index,first)+half;
        else if (b.previous_color && !last.previous_color && index>=first+half) index-=half;
        const int vertical = int(b.down && !last.down) - int(b.up && !last.up);
        const int step = int(b.right && !last.right) - int(b.left && !last.left);
        row=list.fields[(index+list.count+vertical)%list.count];
        if (!vertical && step && !read_only) {
            // Match the position of the two tabs even when the stick repeats.
            if (row==mode_row && (step>0)==bool(fight)) return Action::editing;
            ++edits;
            auto advance = [step](unsigned index, unsigned count) { return (index+count+step)%count; };
            constexpr unsigned lengths[] = {7,13,25};
            switch (row) {
            case mode_row:
                if (fight) { last_fight=fight; fight=0; }
                else fight=std::min(last_fight,draft.length);
                break;
            case fight_row:
                fight=1+advance(fight-1,draft.length);
                break;
            case partner_row:
                do { partner = advance(partner,26); } while (pro_partner && !can_train(partner));
                break;
            case level_row: {
                const auto choice=advance(pro_partner ? 9 : level-1, can_train(partner) ? 10 : 9);
                pro_partner = choice==9;
                if (!pro_partner) level=1+choice;
                break;
            }
            case length_row:
                draft.length = lengths[advance(draft.length==7 ? 0 : draft.length==13 ? 1 : 2,3)];
                fight=std::min(fight,draft.length);
                break;
            case difficulty_row: draft.difficulty = Difficulty(advance(unsigned(draft.difficulty),4)); break;
            case stages_row: {
                constexpr StagePool pools[]={StagePool::curated,StagePool::competitive,StagePool::variety,StagePool::home};
                const auto index=std::find(std::begin(pools),std::end(pools),draft.stages)-pools;
                draft.stages=pools[advance(index,std::size(pools))];
                break;
            }
            case cpu_row: {
                constexpr AIStyle styles[]={AIStyle::competitive,AIStyle::vanilla,AIStyle::progressive,
                    AIStyle::dynamic,AIStyle::dynamic_plus,AIStyle::pro,AIStyle::adaptive,AIStyle::pro_plus,AIStyle::adaptive_plus};
                auto index=std::find(std::begin(styles),std::end(styles),draft.ai)-styles;
                do {
                    index=advance(index,std::size(styles));
                    draft.ai=styles[index];
                } while ((!models && trained(draft.ai)) || (!plus() && expanded(draft.ai)));
                break;
            }
            case items_row: draft.items = Items(advance(unsigned(draft.items),draft.special==SpecialFreq::off ? 3 : 4)); break;
            case lineup_row: draft.lineup = Lineup(advance(unsigned(draft.lineup),3)); break;
            case goals_row: draft.goals = Goals(advance(unsigned(draft.goals),4)); break;
            case finale_row: draft.finale = Finale(advance(unsigned(draft.finale),3)); break;
            }
        }
        return Action::editing;
    }
private:
    unsigned last_fight=1;
    Screen last_screen = Screen::lobby;
    Buttons previous{};
    bool release = false;
};
}

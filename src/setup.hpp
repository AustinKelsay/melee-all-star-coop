#pragma once
#include "panel.hpp"
#include <algorithm>

namespace campaign {

// Only the local host can change a route before the first lock-in. Native
// players have already agreed on the settings when exchanging invitations.
enum class Action { pass, editing, cancel, apply, consumed, reselect };

struct Setup {
    enum class Preset { allstar, doubles, adventure, roguelike, bossrush };
    static constexpr std::string_view preset_ids[]={"allstar","doubles","adventure","roguelike","bossrush"};
    enum Field : unsigned {
        partner_row, level_row, length_row, difficulty_row, stages_row, cpu_row,
        items_row, lineup_row, goals_row, finale_row, mode_row, fight_row,
        preset_row, special_row, encounters_row, giant_row, metal_row, tiny_row, scramble_row, enrage_row,
        blitz_row, hyper_row, friendly_fire_row, launch_row, boss_mode_row, pro_speed_row, partner_mode_row
    };
    Preset preset=Preset::allstar;
    std::optional<Preset> applied;
    std::optional<std::uint8_t> dormant_mask;
    unsigned page=0;
    Classic draft{};
    unsigned row = 0, fight = 0, partner = 20, level = 7, saved_level = 7;
    bool open = false, centering = false, reviewing = false;
    unsigned models = 0; // 0 unavailable, 1 bundled, 2 Plus
    bool bosses = false;
    bool plus() const { return models==2; }
    bool can_train(unsigned fighter) const { return models && pilot_for(fighter,plus()); }
    bool pro_partner = false, saved_pro = false;
    unsigned edits = 0;

    // Preset identity is UI state. Never reconstruct a custom invitation
    // from a preset. Only a deliberate tab change loads these defaults.
    static Preset identify(const Classic& c) {
        if (c.mode==Mode::bossrush) return Preset::bossrush;
        if (c.mode==Mode::adventure) return Preset::adventure;
        if (c.mode==Mode::roguelike) return Preset::roguelike;
        return c.stages==StagePool::competitive && c.goals==Goals::doubles ?
            Preset::doubles : Preset::allstar;
    }
    Preset active_preset(const Classic& c) const {
        if (c.mode==Mode::classic && (applied==Preset::allstar || applied==Preset::doubles)) return *applied;
        return identify(c);
    }
    Classic defaults() const {
        Classic c{draft.length,draft.difficulty,draft.seed};
        c.solo_format=draft.solo_format;
        c.ai=!models ? AIStyle::competitive : plus() ? AIStyle::dynamic_plus : AIStyle::dynamic;
        c.lineup=Lineup::captains;
        c.finale=Finale::boss;
        c.twist_mask=all_twists;
        if (!models) c.twist_mask &= ~twist_bit(Twist::enrage);
        switch (preset) {
        case Preset::allstar:
            c.stages=StagePool::variety;
            c.special=SpecialFreq::mixed;
            c.items=Items::scrambles;
            break;
        case Preset::doubles:
            c.stages=StagePool::competitive;
            c.lineup=Lineup::shuffle;
            c.goals=Goals::doubles;
            c.finale=Finale::elite;
            c.twist_mask &= ~twist_bit(Twist::item_scramble);
            break;
        case Preset::adventure:
            c.mode=Mode::adventure;
            c.items=Items::curated;
            c.goals=Goals::teamwork;
            c.finale=Finale::encore;
            break;
        case Preset::bossrush:
            c.mode=Mode::bossrush;
            c.stages=StagePool::competitive;
            c.boss_mode=BossMode::all;
            break;
        case Preset::roguelike:
            c.mode=Mode::roguelike;
            c.items=Items::curated;
            break;
        }
        return c;
    }
    bool customized() const {
        const auto c=defaults();
        return draft.stages!=c.stages || draft.ai!=c.ai || draft.items!=c.items ||
            draft.lineup!=c.lineup || draft.goals!=c.goals || draft.finale!=c.finale ||
            draft.boss_mode!=c.boss_mode || draft.pro_speed!=c.pro_speed ||
            draft.friendly_fire!=c.friendly_fire || draft.launch!=c.launch ||
            draft.special!=c.special || (draft.special!=SpecialFreq::off && draft.twist_mask!=c.twist_mask);
    }
    bool eligible(unsigned field) const {
        if (draft.mode==Mode::bossrush) {
            if (field==lineup_row || field==finale_row) return false;
            if (field>=giant_row && field<=hyper_row && field!=enrage_row) return false;
        }
        if (field==scramble_row) return draft.items!=Items::off;
        if (field==enrage_row) return trained(draft.ai) && draft.stages!=StagePool::chaos;
        return true;
    }
    static constexpr unsigned bit(unsigned field) { return twist_bit(Twist(1+field-giant_row)); }
    unsigned enabled() const {
        unsigned count=0;
        for (unsigned i=giant_row;i<=hyper_row;++i)
            if (eligible(i) && (draft.twist_mask & bit(i))) ++count;
        return count;
    }
    struct Layout {
        std::array<unsigned,11> fields{};
        unsigned count=0;
        void add(unsigned field) { fields[count++]=field; }
    };
    Layout layout(bool solo) const {
        Layout list;
        if (!page) {
            list.add(length_row);
            list.add(difficulty_row);
            if (solo) list.add(partner_mode_row);
            for (auto field:{cpu_row,stages_row,special_row,encounters_row,items_row,finale_row})
                list.add(field);
        } else if (page==1) {
            if (solo) {
                if (!draft.true_solo()) list.add(partner_row);
                list.add(level_row);
            }
            list.add(lineup_row);
            list.add(goals_row);
            list.add(mode_row);
            if (fight) list.add(fight_row);
            list.add(friendly_fire_row);
            list.add(launch_row);
            list.add(boss_mode_row);
            list.add(pro_speed_row);
        } else for (unsigned i=giant_row;i<=hyper_row;++i) list.add(i);
        return list;
    }
    bool editable(unsigned field) const {
        return eligible(field) && !(field==mode_row && draft.mode!=Mode::classic);
    }
    bool releasing() const { return release; }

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
            reviewing=read_only;
            centering = moving;
            draft = current;
            if (dormant_mask && current.special==SpecialFreq::off) draft.twist_mask=*dormant_mask;
            fight = current.mode==Mode::classic && selected<=current.length ? selected : 0;
            last_fight = fight ? fight : 1;
            preset=active_preset(current);
            page=0;
            row=preset_row;
            level = saved_level;
            partner = panel.fighter[1];
            pro_partner = !current.true_solo() && saved_pro && can_train(partner);
            return Action::editing;
        }
        if (cancel || accept || settings) {
            open = false;
            release = true;
            if (cancel || reviewing) return Action::cancel;
            applied=preset;
            dormant_mask.reset();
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
        const int turn=int(b.next_color && !last.next_color)-int(b.previous_color && !last.previous_color);
        if (turn) {
            page=(page+3+turn)%3;
            row=layout(solo).fields[0];
            return Action::editing;
        }
        const auto list=layout(solo);
        const int vertical = int(b.down && !last.down) - int(b.up && !last.up);
        const int step = int(b.right && !last.right) - int(b.left && !last.left);
        if (vertical) {
            // The tab strip is reachable above the first row on every page.
            unsigned index=std::find(list.fields.begin(),list.fields.begin()+list.count,row)-list.fields.begin();
            index=(index+list.count+1+vertical)%(list.count+1);
            row=index==list.count ? preset_row : list.fields[index];
        } else if (step && row==encounters_row) {
            page=2;
            row=giant_row;
        } else if (step && !reviewing && editable(row)) {
            // Holding a direction must not bounce between Full Run and Single Fight.
            if (row==mode_row && (step>0)==bool(fight)) return Action::editing;
            ++edits;
            auto advance = [step](unsigned index, unsigned count) { return (index+count+step)%count; };
            constexpr unsigned lengths[] = {7,13,25};
            switch (row) {
            case preset_row:
                preset=Preset(advance(unsigned(preset),std::size(preset_ids)));
                draft=defaults();
                if (draft.mode!=Mode::classic) fight=0;
                break;
            case friendly_fire_row: draft.friendly_fire=!draft.friendly_fire; break;
            case boss_mode_row: draft.boss_mode=BossMode(advance(unsigned(draft.boss_mode),3)); break;
            case pro_speed_row: draft.pro_speed=ProSpeed(advance(unsigned(draft.pro_speed),3)); break;
            case launch_row: draft.launch=Launch(advance(unsigned(draft.launch),3)); break;
            case special_row:
                draft.special=SpecialFreq(advance(unsigned(draft.special),4));
                if (!enabled()) draft.special=SpecialFreq::off;
                break;
            case giant_row: case metal_row: case tiny_row: case scramble_row: case enrage_row:
            case blitz_row: case hyper_row:
                draft.twist_mask ^= bit(row);
                // :0 is not a valid invitation or reselect token.
                if (!draft.twist_mask) draft.special=SpecialFreq::off;
                break;
            case mode_row:
                if (fight) { last_fight=fight; fight=0; }
                else fight=std::min(last_fight,draft.length);
                break;
            case fight_row:
                fight=1+advance(fight-1,draft.length);
                break;
            case partner_mode_row: {
                auto type=advance(draft.true_solo()?0:pro_partner?2:1,models?3:2);
                draft.solo_format=type ? SoloFormat::doubles : SoloFormat::one_v_one;
                pro_partner=type==2;
                if (pro_partner && !can_train(partner)) partner=pilots.front().fighter;
                break;
            }
            case partner_row:
                do { partner = advance(partner,26); } while (pro_partner && !can_train(partner));
                break;
            case level_row: {
                if (draft.true_solo()) {
                    draft.solo_format=draft.solo_format==SoloFormat::one_v_one ?
                        SoloFormat::outnumbered : SoloFormat::one_v_one;
                    break;
                }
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
                constexpr StagePool pools[]={StagePool::competitive,StagePool::variety,StagePool::chaos,StagePool::home};
                constexpr unsigned count=std::size(pools);
                const auto i=std::find(std::begin(pools),std::end(pools),draft.stages)-pools;
                draft.stages=pools[i==count ? (step>0 ? 0 : count-1) : advance(i,count)];
                break;
            }
            case cpu_row: {
                const AIStyle styles[]={AIStyle::vanilla,AIStyle::competitive,
                    plus()?AIStyle::adaptive_plus:AIStyle::adaptive,
                    plus()?AIStyle::dynamic_plus:AIStyle::dynamic,
                    plus()?AIStyle::pro_plus:AIStyle::pro};
                unsigned i=draft.ai==AIStyle::vanilla ? 0 : !trained(draft.ai) ? 1 :
                           dynamic(draft.ai) ? 3 : adaptive(draft.ai) ? 2 : 4;
                draft.ai=styles[advance(i,models ? 5 : 2)];
                break;
            }
            case items_row: {
                constexpr Items items[]={Items::off,Items::scrambles,Items::curated,Items::classic};
                draft.items=items[advance(std::find(std::begin(items),std::end(items),draft.items)-items,4)];
                break;
            }
            case lineup_row: draft.lineup = Lineup(advance(unsigned(draft.lineup),3)); break;
            case goals_row: {
                if (draft.true_solo()) {
                    draft.goals=draft.goals==Goals::off ? Goals::classic : Goals::off;
                    break;
                }
                constexpr Goals goals[]={Goals::off,Goals::classic,Goals::teamwork,Goals::doubles};
                draft.goals=goals[advance(std::find(std::begin(goals),std::end(goals),draft.goals)-goals,4)];
                break;
            }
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

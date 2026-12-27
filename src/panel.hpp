#pragma once
#include "run.hpp"

namespace campaign {
enum class Screen { lobby, loading, fight, rest, victory, defeat, interrupted, decision };

struct Buttons { bool left = false, right = false, confirm = false, back = false, goal = false, up = false, down = false, settings = false;
    bool start=false, previous_color=false, next_color=false, select=false;
    bool busy() const {
        return left || right || confirm || back || goal || up || down || settings || start || previous_color || next_color;
    }
};
using Pads = std::array<Buttons, 2>;

// Fight numbers are one-based. Zero is the Sanctuary roster.
inline unsigned next_duo(const Encounter* route, unsigned count, unsigned current, unsigned next) {
    const auto start=current ? current : next-1;
    for (unsigned i=0; i<count; ++i) {
        const auto index=(start+i)%count;
        if (route[index].theme) return index+1;
    }
    return current;
}

// Four rows, with the last five centered. Keep left/right in roster
// order and wrap vertically within the current column.
constexpr unsigned column(unsigned pick) { return pick%7+(pick>=21); }
constexpr unsigned vertical_pick(unsigned pick, bool down) {
    const unsigned x=column(pick), rows=x==0 || x==6 ? 3 : 4;
    const unsigned row=(pick/7+(down ? 1 : rows-1))%rows;
    return row*7+x-(row==3);
}

struct Panel {
    Screen screen = Screen::lobby;
    unsigned ballot = 0;
    bool history = false;
    // One-based, zero when closed. Neither field travels to the other seat.
    unsigned map_fight = 0, map_owner = 0;
    std::array<unsigned, 2> fighter{2, 20};
    std::array<bool, 2> locked{}, placed{};
    int costume_steps=0; // Solo wraps this against the current fighter's own costume count.
    unsigned team_color=0; // Teams assigns both costumes from P1’s color.
    std::array<Choice, 2> choice{Choice::save, Choice::save};

    std::array<unsigned,2> selection{};
    // Local feedback for a rejected shop press. Never submitted as a vote.
    static constexpr unsigned rejection_polls=45;
    std::array<unsigned,2> rejected{};
    std::array<bool, 2> opted{};
    bool challenge() const { return opted[0] && opted[1]; }
    bool both() const { return locked[0] && locked[1]; }

    int selection_sound(const Panel& prior) const {
        if (prior.screen!=Screen::lobby || screen!=Screen::lobby) return 0;
        for (unsigned i=0;i<2;++i)
            if (placed[i]!=prior.placed[i] || locked[i]!=prior.locked[i])
                return placed[i] ? 2 : 3;
        for (unsigned i=0;i<2;++i)
            if (opted[i]!=prior.opted[i]) return opted[i] ? 2 : 3;
        return fighter!=prior.fighter || team_color!=prior.team_color || costume_steps!=prior.costume_steps ? 1 : 0;
    }

    void enter(Screen next, unsigned round = 0, unsigned first = 0) {
        if (next == screen && ballot == round) return;
        if (next == Screen::rest && screen != Screen::rest) choice = {};
        if (next == Screen::decision) selection.fill(first);
        screen = next;
        ballot = round;
        history = false;
        map_fight = 0;
        locked = placed = {};
        rejected = {};
        // Require a release before accepting the next screen's first press.
        previous = {{held, held}};
    }

    void update_solo(Buttons human, bool can_heal, const Run* sanctuary = nullptr, bool individual=false) {
        update({human, Buttons{}}, can_heal, sanctuary, individual);
        // The CPU follows P1's menu decisions, never P1's combat inputs.
        locked[1] = locked[0];
        placed[1] = placed[0];
        choice[1] = choice[0];
        selection[1] = selection[0];
        opted[1] = opted[0];
    }

    void update(const Pads& pads, bool can_heal = true, const Run* sanctuary = nullptr, bool individual=false) {
        // Only the local display browses. Swallow controls through the release
        // frame to avoid moving a vote with the last map navigation press.
        if (sanctuary && screen == Screen::rest) {
            const bool closing = history || map_fight;
            if (map_fight) {
                const auto& p = pads[map_owner];
                const auto& last = previous[map_owner];
                const auto count = sanctuary->size();
                if (!p.goal) map_fight = 0;
                else if (p.up && !last.up) map_fight = sanctuary->upcoming_number();
                else if (p.down && !last.down) map_fight = count;
                else if (p.left && !last.left) map_fight = map_fight==1 ? count : map_fight-1;
                else if (p.right && !last.right) map_fight = map_fight%count+1;
                else if (p.confirm && !last.confirm)
                    map_fight = next_duo(sanctuary->itinerary().data(),count,map_fight,sanctuary->upcoming_number());
                previous = pads;
                return;
            }
            if (!history) {
                for (unsigned i=0; i<2; ++i) {
                    if (!pads[i].goal || previous[i].goal) continue;
                    map_owner = i;
                    map_fight = sanctuary->upcoming_number();
                    previous = pads;
                    return;
                }
            }
            history = (history && (pads[0].up || pads[1].up)) ||
                      (pads[0].up && !previous[0].up) || (pads[1].up && !previous[1].up);
            if (history || closing) {
                previous = pads;
                return;
            }
        }
        // Resolve both inputs against the same lock state. One player's B
        // can cross the other player's A on a shared display.
        const bool committed=both();
        for (unsigned i = 0; i < 2; ++i) {
            auto p = pads[i], last = previous[i];
            previous[i] = p;
            if (screen == Screen::loading || screen == Screen::fight || screen == Screen::interrupted) continue;
            if (screen==Screen::decision) {
                if (rejected[i]) --rejected[i];
                if (committed || !sanctuary || !sanctuary->options()) continue;
                if (locked[i]) {
                    if (p.back && !last.back) locked[i]=false;
                    continue;
                }
                const auto count=sanctuary->options();
                const auto step=int(p.right && !last.right)-int(p.left && !last.left);
                selection[i]=(int(selection[i]+count)+step)%count;
                if (step) rejected[i]=0;
                if (p.confirm && !last.confirm) {
                    if (sanctuary->can_choose(selection[i])) locked[i]=true;
                    else if (sanctuary->decision()==Decision::shop) rejected[i]=rejection_polls;
                }
                continue;
            }
            if (screen==Screen::lobby && p.select) {
                if (p.back && !last.back) {
                    locked[i]=placed[i]=false;
                    continue;
                }
                if (locked[i]) continue;
                if (p.goal && !last.goal) opted[i]=!opted[i];
                if (!placed[i]) {
                    const auto before=fighter[i];
                    const int dy=int(p.down && !last.down)-int(p.up && !last.up);
                    const int dx=int(p.right && !last.right)-int(p.left && !last.left);
                    if (dy) fighter[i]=vertical_pick(before,dy>0);
                    else if (dx) fighter[i]=(int(before)+26+dx)%26;
                }
                const int color=int(p.next_color && !last.next_color)-int(p.previous_color && !last.previous_color);
                if (!i) {
                    if (individual) costume_steps+=color;
                    else team_color=(int(team_color)+3+color)%3;
                }
                if (p.start && !last.start) locked[i]=placed[i]=true;
                else if (p.confirm && !last.confirm) {
                    locked[i]=placed[i];
                    placed[i]=true;
                }
                continue;
            }
            if (locked[i]) {
                if (screen != Screen::rest && p.back && !last.back) locked[i] = false;
                continue;
            }
            if (screen == Screen::lobby && p.goal && !last.goal) opted[i] = !opted[i];
            int step = int(p.right && !last.right) - int(p.left && !last.left);
            if (screen == Screen::lobby)
                fighter[i] = (int(fighter[i]) + 26 + step) % 26;
            if (screen == Screen::rest && can_heal && step)
                choice[i] = sanctuary && sanctuary->true_solo() ?
                    (choice[i]==Choice::save ? Choice::heal_a : Choice::save) :
                    static_cast<Choice>((int(choice[i]) + 3 + step) % 3);
            if (p.confirm && !last.confirm) locked[i] = true;
        }
    }
private:
    static constexpr Buttons held{true, true, true, true, true, true, true, true, true, true, true};
    Pads previous{{held, held}};
};
}

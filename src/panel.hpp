#pragma once
#include "run.hpp"

namespace campaign {
enum class Screen { lobby, loading, fight, rest, victory, defeat, interrupted };

struct Buttons { bool left = false, right = false, confirm = false, back = false, goal = false, up = false, down = false, settings = false; };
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

struct Panel {
    Screen screen = Screen::lobby;
    unsigned ballot = 0;
    bool history = false;
    // One-based, zero when closed. Neither field travels to the other seat.
    unsigned map_fight = 0, map_owner = 0;
    std::array<unsigned, 2> fighter{2, 20};
    std::array<bool, 2> locked{};
    std::array<Choice, 2> choice{Choice::save, Choice::save};

    std::array<bool, 2> opted{};
    bool challenge() const { return opted[0] && opted[1]; }
    bool both() const { return locked[0] && locked[1]; }

    void enter(Screen next, unsigned round = 0) {
        if (next == screen && ballot == round) return;
        if (next == Screen::rest && screen != Screen::rest) choice = {};
        screen = next;
        ballot = round;
        history = false;
        map_fight = 0;
        locked = {};
        // Require a release before accepting the next screen's first press.
        previous = {{held, held}};
    }

    void update_solo(Buttons human, bool can_heal, const Run* sanctuary = nullptr) {
        update({human, Buttons{}}, can_heal, sanctuary);
        // The CPU follows P1's menu decisions, never P1's combat inputs.
        locked[1] = locked[0];
        choice[1] = choice[0];
        opted[1] = opted[0];
    }

    void update(const Pads& pads, bool can_heal = true, const Run* sanctuary = nullptr) {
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
        for (unsigned i = 0; i < 2; ++i) {
            auto p = pads[i], last = previous[i];
            previous[i] = p;
            if (screen == Screen::loading || screen == Screen::fight || screen == Screen::interrupted) continue;
            if (locked[i]) {
                if (screen != Screen::rest && p.back && !last.back) locked[i] = false;
                continue;
            }
            if (screen == Screen::lobby && p.goal && !last.goal) opted[i] = !opted[i];
            int step = int(p.right && !last.right) - int(p.left && !last.left);
            if (screen == Screen::lobby)
                fighter[i] = (int(fighter[i]) + 26 + step) % 26;
            if (screen == Screen::rest && can_heal)
                choice[i] = static_cast<Choice>((int(choice[i]) + 3 + step) % 3);
            if (p.confirm && !last.confirm) locked[i] = true;
        }
    }
private:
    static constexpr Buttons held{true, true, true, true, true, true, true, true};
    Pads previous{{held, held}};
};
}

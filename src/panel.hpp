#pragma once
#include "run.hpp"

namespace campaign {
enum class Screen { lobby, loading, fight, rest, victory, defeat, interrupted };

struct Buttons { bool left = false, right = false, confirm = false, back = false, goal = false, up = false, down = false, settings = false; };
using Pads = std::array<Buttons, 2>;

struct Panel {
    Screen screen = Screen::lobby;
    unsigned ballot = 0;
    bool history = false;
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
        locked = {};
        // Require a release before accepting the next screen's first press.
        previous = {{held, held}};
    }

    void update_solo(Buttons human, bool can_heal, bool sanctuary = false) {
        update({human, Buttons{}}, can_heal, sanctuary);
        // The CPU follows P1's menu decisions, never P1's combat inputs.
        locked[1] = locked[0];
        choice[1] = choice[0];
        opted[1] = opted[0];
    }

    void update(const Pads& pads, bool can_heal = true, bool sanctuary = false) {
        // Browsing is local to this display. An input pressed behind the
        // roster has to be released before it can move or confirm a vote.
        if (sanctuary && screen == Screen::rest) {
            history = (history && (pads[0].up || pads[1].up)) ||
                      (pads[0].up && !previous[0].up) || (pads[1].up && !previous[1].up);
            if (history) {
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

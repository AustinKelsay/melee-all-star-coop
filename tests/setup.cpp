#include "setup.hpp"
#include <cassert>
using namespace campaign;

int main() {
    Panel p;
    Classic config{7, Difficulty::easy, 33811};
    Setup menu;
    auto input = [&](Buttons b) { return menu.update(b, p, config, true); };
    auto tap = [&](bool Buttons::*key) {
        input({});
        Buttons b{};
        b.*key = true;
        return input(b);
    };
    assert(tap(&Buttons::settings) == Action::editing);
    assert(menu.open && menu.partner == 20 && menu.level == 7);
    tap(&Buttons::right);
    tap(&Buttons::down);
    tap(&Buttons::right);
    assert(menu.level == 8 && menu.partner == 21);
    assert(tap(&Buttons::back) == Action::cancel);
    assert(!menu.open && p.fighter[1] == 20 && menu.saved_level == 7);
    tap(&Buttons::settings);
    tap(&Buttons::left);
    tap(&Buttons::down);
    tap(&Buttons::right);
    tap(&Buttons::down);
    tap(&Buttons::right);
    tap(&Buttons::down);
    tap(&Buttons::right);
    tap(&Buttons::down);
    tap(&Buttons::left);
    tap(&Buttons::down);
    tap(&Buttons::right);
    tap(&Buttons::down);
    tap(&Buttons::right);
    tap(&Buttons::down);
    tap(&Buttons::right);
    assert(menu.draft.lineup == Lineup::themed);
    assert(tap(&Buttons::confirm) == Action::apply);
    assert(p.fighter[1] == 19 && menu.saved_level == 8);
    assert(menu.draft.length == 13 && menu.draft.difficulty == Difficulty::normal);
    assert(menu.draft.stages == StagePool::home && menu.draft.ai == AIStyle::vanilla && menu.draft.items == Items::classic);
    assert(menu.draft.seed == config.seed);
    Buttons held{};
    held.confirm = true;
    assert(input(held) == Action::consumed);
    assert(input({}) == Action::pass);
    held = {};
    held.settings = true;
    menu.update(held, p, config, false);
    assert(menu.row == 2);
    menu.update({}, p, config, false);
    held = {};
    held.up = true;
    menu.update(held, p, config, false);
    assert(menu.row == 7);
    p.enter(Screen::interrupted);
    held.confirm = true;
    assert(input(held) == Action::pass && input(held) == Action::pass);
    input({});
    assert(!menu.open && tap(&Buttons::confirm) == Action::reselect);
    p.enter(Screen::defeat);
    assert(tap(&Buttons::confirm) == Action::pass);
    assert(tap(&Buttons::back) == Action::reselect);
}

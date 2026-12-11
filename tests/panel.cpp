#include "panel.hpp"
#include <cassert>
using namespace campaign;
int main() {
    Panel panel;
    Pads keys{};
    auto tick = [&] { panel.update(keys); };
    tick();
    keys[0].confirm = true;
    tick();
    tick();
    assert(panel.locked[0] && !panel.both());
    keys[0] = {true, false, false, false};
    tick();
    assert(panel.fighter[0] == 2);
    keys[0] = {false, false, false, true};
    tick();
    assert(!panel.locked[0]);
    keys[0] = {};
    for (unsigned i = 0; i < 3; ++i) {
        keys[0].left = true;
        tick();
        keys[0].left = false;
        tick();
    }
    assert(panel.fighter[0] == 25);
    keys[0].right = true;
    keys[0].confirm = true;
    tick();
    assert(panel.fighter[0] == 0 && panel.locked[0]);
    keys[1].right = true;
    tick();
    tick();
    assert(panel.fighter[1] == 21);
    keys[1].confirm = true;
    tick();
    assert(panel.both());
    panel.enter(Screen::rest, 1);
    tick();
    assert(!panel.locked[0] && !panel.locked[1]);
    keys = {};
    tick();
    keys[0].left = true;
    keys[1].right = true;
    tick();
    assert(panel.choice[0] == Choice::heal_b && panel.choice[1] == Choice::heal_a);
    keys[0].confirm = keys[1].confirm = true;
    tick();
    assert(panel.both());
    keys[0].back = true;
    tick();
    assert(panel.both());  // A submitted vote stays final for this ballot.
    panel.enter(Screen::rest, 2);
    tick();
    assert(!panel.locked[0] && !panel.locked[1]);
    assert(panel.choice[0] == Choice::heal_b && panel.choice[1] == Choice::heal_a);
    keys = {};
    tick();
    keys[1].right = true;
    tick();
    keys[0].confirm = keys[1].confirm = true;
    tick();
    assert(panel.both() && panel.choice[1] == Choice::heal_b);
    panel.enter(Screen::victory);
    tick();
    assert(!panel.both());
    keys = {};
    tick();
    keys[0].confirm = keys[1].confirm = true;
    tick();
    assert(panel.both());
    panel.enter(Screen::interrupted);
    keys = {};
    tick();
    keys[0].confirm = keys[1].confirm = true;
    tick();
    assert(!panel.locked[0] && !panel.locked[1]);
}

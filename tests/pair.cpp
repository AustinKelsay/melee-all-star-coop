#include "pair.hpp"
#include <cassert>
using namespace campaign;

int main() {
    PeerMenu peer;
    Panel host, join;
    join.fighter[1] = 14;
    join.opted[1] = join.locked[1] = true;
    auto selection = describe(join,1,1,true);
    assert(!peer.receive(selection,1)); // Cannot impersonate this seat.
    assert(peer.receive(selection,0));
    assert(peer.apply(host,0,1) && host.locked[1] && !host.locked[0] && host.opted[1]);
    assert(host.fighter[1] == 14);
    join.enter(Screen::rest,1);
    join.choice[1] = Choice::heal_a;
    join.locked[1] = true;
    assert(peer.receive(describe(join,1,1,true),0));
    host.enter(Screen::rest,1);
    assert(peer.apply(host,0,1) && host.locked[1] && host.choice[1]==Choice::heal_a);
    host.enter(Screen::rest,2);
    assert(!peer.apply(host,0,1) && !host.locked[1]);
    join.enter(Screen::defeat);
    join.locked[1] = true;
    host.enter(Screen::defeat);
    assert(peer.receive(describe(join,1,1,true),0));
    assert(!peer.apply(host,0,2) && !host.locked[1]);
    selection.back() = 255;
    assert(!peer.receive(selection,0));
    selection.resize(2);
    assert(!peer.receive(selection,0));
}

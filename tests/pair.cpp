#include "pair.hpp"
#include <cassert>
using namespace campaign;

int main() {
    PeerMenu peer;
    Panel host, join;
    join.fighter[1] = 14;
    join.placed[1]=true;
    host.team_color=2;
    join.opted[1] = join.locked[1] = true;
    auto selection = describe(join,1,1,true);
    assert(!peer.receive(selection,1)); // Cannot impersonate this seat.
    assert(peer.receive(selection,0));
    assert(peer.apply(host,0,1) && host.locked[1] && !host.locked[0] && host.opted[1]);
    assert(host.fighter[1] == 14 && host.placed[1] && host.team_color==2);
    auto invalid=selection;
    invalid.back()=1;
    assert(!peer.receive(invalid,0)); // P2 cannot override team color
    assert(peer.receive(describe(host,0,1,true),1));
    assert(peer.apply(join,1,1) && join.team_color==2);
    invalid=describe(host,0,1,true);
    invalid.back()=3;
    assert(!peer.receive(invalid,1));
    invalid=selection;
    invalid.back()=5;
    assert(!peer.receive(invalid,0));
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
    ResultGate gate;
    auto result = outcome(1,364,{{1,1,0,0}},{{5,8}});
    assert(gate.receive(result,1));
    assert(!gate.ready());
    gate.record(result);
    assert(!gate.ready()); // The other player still needs our confirmation.
    assert(gate.pending() == result);
    gate.sent();
    assert(gate.ready() && gate.matches());
    assert(gate.receive(result,1) && gate.matches());
    gate = {};
    assert(!gate.receive(result,2));
    auto other = outcome(2,364,{{1,1,0,0}},{{5,8}});
    gate.record(other);
    gate.sent();
    assert(gate.receive(outcome(2,364,{{1,1,0,0}},{{5,9}}),2));
    assert(gate.ready() && !gate.matches());
    gate = {};
    assert(!gate.receive({result_kind,1},1));
    gate.record(result);
    gate.sent();
    assert(gate.receive(outcome(1,365,{{1,1,0,0}},{{5,8}}),1));
    assert(!gate.matches());
    for (auto wrong : {ChallengeCheck{Challenge::guard_b,3,true},
                       ChallengeCheck{Challenge::guard_a,2,true},
                       ChallengeCheck{Challenge::guard_a,3,false}}) {
        gate = {};
        gate.record(outcome(1,364,{{1,1,0,0}},{{5,8}},{Challenge::guard_a,3,true}));
        gate.sent();
        assert(gate.receive(outcome(1,364,{{1,1,0,0}},{{5,8}},wrong),1));
        assert(gate.ready() && !gate.matches());
    }

    // Even when both clients say yes, do not pay out against different combat evidence.
    ChallengeCheck proof{Challenge::one_two,3,true,Credit{3,{1,1},2,420}};
    const auto earned=outcome(1,900,{{1,1,0,0}},{{5,8}},proof);
    gate={};
    gate.record(earned);
    gate.sent();
    assert(gate.receive(earned,1) && gate.matches());
    for (unsigned i=21;i<earned.size();++i) {
        auto wrong=earned;
        wrong[i]^=1;
        gate={};
        gate.record(earned);
        gate.sent();
        assert(gate.receive(wrong,1) && gate.ready() && !gate.matches());
    }
    auto cut=earned;
    cut.pop_back();
    assert(!gate.receive(cut,1));

    auto portal=portal_outcome(3,401,{8,2},4,3,{42,18},{Choice::heal_b,Choice::heal_b});
    gate={};
    assert(!gate.receive(portal,2));
    assert(gate.receive(portal,3));
    gate.record(portal);
    assert(!gate.ready());
    gate.sent();
    assert(gate.receive(portal,3) && gate.matches());
    for (unsigned i=6;i<portal.size();++i) {
        auto wrong=portal;
        wrong[i]^=1;
        gate={};
        gate.record(portal);
        gate.sent();
        assert(gate.receive(wrong,3) && gate.ready() && !gate.matches());
    }
}

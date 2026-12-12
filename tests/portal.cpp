#include "portal.hpp"
#include <cassert>
using namespace campaign;
int main() {
    Run run({7,Difficulty::easy,33811});
    run.finish(run.id(), {Player::a,27}, {Player::b,45});
    const auto hearts=run.hearts();
    Portal room;
    room.solo=true;
    const auto id=run.id();
    for (int i=0;i<18;++i) {
        room.observe(i,0,40,-66,0,0);
        room.observe(i,0,40,-66,0,0);
    }
    assert(room.treatment()==Choice::save);
    for (int i=18;i<65;++i) room.observe(i,0,40,-66,0,0);
    assert(room.treatment()==Choice::heal_a && run.hearts()==hearts);
    room.observe(65,0,14,-66,0,0);
    for (int i=66;i<92;++i) room.observe(i,0,40,-66,0,0);
    assert(room.treatment()==Choice::save);
    for (int i=92;i<130;++i) room.observe(i,0,40,-17,0,0);
    assert(room.treatment()==Choice::heal_b);
    const auto plan=room.preview(run);
    assert(plan && plan->damage[0]==27 && plan->damage[1]==0 && plan->hearts==hearts-1);
    assert(!room.leave(run,id,7) && run.phase()==Phase::rest && run.hearts()==hearts);
    assert(room.leave(run,id,6) && !room.leave(run,id,6));
    assert(run.hearts()+1==hearts && run.number()==2 && run.cleared()==1);
    assert(run.damage(Player::a)==27 && run.damage(Player::b)==0);
    run.finish(run.id(),{Player::a,8},{Player::b,25});
    assert(!room.leave(run,id,6));
    Portal fresh;
    fresh.solo=true;
    for (int i=0;i<25;++i) fresh.observe(i,0,40,-10,0,0);
    assert(fresh.treatment()==Choice::heal_b);
    assert(fresh.leave(run,run.id(),6));
    assert(run.damage(Player::b)==0);

    Classic config{7,Difficulty::easy,17};
    config.goals=Goals::off;
    Run empty(config);
    for (unsigned i=0;i<3;++i) {
        empty.finish(empty.id(),{Player::a,48},{Player::b,90});
        Portal visit;
        visit.solo=true;
        for (int f=0;f<30;++f) visit.observe(f,0,39,-65,0,0);
        const auto preview=visit.preview(empty);
        assert(preview && preview->damage[0]==(i<2 ? 0u : 48u));
        assert(visit.leave(empty,empty.id(),6));
        assert(empty.hearts()==preview->hearts);
        assert(empty.damage(Player::a)==(i<2 ? 0u : 48u));
        assert(empty.damage(Player::b)==90);
    }
    assert(empty.hearts()==0 && empty.number()==4);
    empty.finish(empty.id(),{Player::a,42},{Player::b,61});
    assert(!empty.carryover(Choice::heal_a));
    empty.disconnect(empty.id());
    assert(!fresh.preview(empty));
    assert(!fresh.leave(empty,empty.id(),6) && empty.phase()==Phase::interrupted);
}

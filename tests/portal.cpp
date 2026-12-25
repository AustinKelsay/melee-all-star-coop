#include "../tools/arena/room_objects.hpp"
#include "portal.hpp"
#include <cassert>
using namespace campaign;
int main() {
    for (bool heal:{false,true}) {
        Classic c{7,Difficulty::easy,1};
        c.solo_format=SoloFormat::one_v_one;
        Run r(c);
        r.finish(r.id(),{Player::a,70},{Player::b,100});
        assert(room_objects::scene(r).hearts==1);
        assert(!r.carryover(Choice::heal_b) && !r.damage(Player::b));
        Portal solo;
        solo.solo=solo.true_solo=true;
        solo.observe(0,0,14,-18,0,0);
        solo.observe(1,0,14,-18,0,Portal::take);
        assert(solo.treatment()==Choice::save);
        solo.observe(2,0,14,-66,0,0);
        if (heal) solo.observe(3,0,14,-66,0,Portal::take);
        assert(solo.leave(r,r.id(),6) && r.damage(Player::a)==(heal?0u:70u));
    }
    Run run({7,Difficulty::easy,33811});
    run.finish(run.id(), {Player::a,27}, {Player::b,45});
    const auto hearts=run.hearts();
    const auto stage=room_objects::scene(run);
    assert(stage.next_count==run.itinerary()[1].enemy_count);
    for(int i=0;i<stage.next_count;++i) assert(stage.next[i]==run.itinerary()[1].opponents[i]);
    assert(stage.hearts==2 && stage.x[1]==Portal::spot[1]);
    assert(stage.count==2 && stage.ids[0]==run.itinerary()[0].opponents[0]);
    // A physical Heart returns from the healed fighter on undo. Replaying
    // a stale frame must not restart the flight or change a later vote.
    Portal item;
    item.solo=true;
    item.track(0,0,-55,8);
    item.observe(0,0,14,-55,8,0);
    item.observe(1,0,14,-55,8,Portal::take);
    assert(item.treatment()==Choice::heal_a);
    assert(!room_objects::pose(item,1).visible);
    assert(room_objects::pose(item,0).visible);
    item.observe(15,0,14,-55,8,0);
    assert(!room_objects::pose(item,0).visible);
    item.observe(16,0,14,-55,8,Portal::cancel);
    assert(item.treatment()==Choice::save && item.return_frame[0]==16);
    assert(item.return_frame[1]<0 && item.return_origin[0].x==-55);
    assert(room_objects::pose(item,0).visible && room_objects::pose(item,0).x==-55);
    item.observe(16,0,14,-55,8,Portal::take);
    assert(item.return_frame[0]==16);
    item.observe(17,0,14,-55,8,0);
    item.observe(18,0,14,-55,8,Portal::take);
    assert(item.return_frame[0]<0 && item.treatment()==Choice::heal_a);
    // Only a button captured while the pickup was visible gets input grace.
    auto edge=[](int delay, bool tagged, bool gap=false) {
        Portal room;
        room.solo=true;
        room.observe(0,0,14,-47,0,0);
        unsigned mask=0;
        const auto button=tagged ? room.room_buttons(0,Portal::take,mask) : Portal::take;
        if (!gap) for (int i=1;i<delay;++i) room.observe(i,0,14,-44,0,0);
        room.observe(delay,0,14,-40,0,button);
        return room.treatment();
    };
    assert(edge(4,true)==Choice::heal_a);
    assert(edge(5,true)==Choice::save);
    assert(edge(2,false)==Choice::save);
    assert(edge(3,true,true)==Choice::save);
    // A pending proposal also captures A away from a pickup. It must
    // never redirect the proposal to a Heart we just passed.
    Portal pending;
    pending.votes[0]=Choice::heal_b;
    pending.observe(0,0,14,-47,0,0);
    pending.observe(1,0,14,-44,0,0);
    pending.observe(2,0,14,-40,0,Portal::pickup_bit);
    assert(pending.votes[0]==Choice::heal_b);
    // A jumping pickup in the trophy lane, as in the controller playtest.
    Portal air;
    air.solo=true;
    air.observe(0,0,25,-16,23,0);
    air.observe(1,0,65,-16,23,Portal::take);
    assert(air.treatment()==Choice::heal_b);
    air.observe(2,0,14,-61,0,0);
    air.observe(3,0,44,-61,0,Portal::take);
    assert(air.treatment()==Choice::heal_b); // crossing the other Heart cannot redirect it
    unsigned captured=0;
    const auto undo=air.room_buttons(0,Portal::cancel,captured);
    assert(undo==Portal::undo_bit);
    air.observe(4,0,14,-61,0,undo);
    assert(air.room_buttons(0,Portal::cancel,captured)==undo);
    assert(!air.room_buttons(0,0,captured));
    assert(air.room_buttons(0,Portal::cancel,captured)==Portal::cancel);
    assert(air.treatment()==Choice::save && run.hearts()==hearts);
    air.observe(5,0,25,-61,50,Portal::take);
    assert(air.treatment()==Choice::save);
    air.observe(6,0,14,-61,0,0);
    const auto grab=air.room_buttons(0,Portal::take|0x400,captured);
    assert(grab==(Portal::pickup_bit|0x400));
    air.observe(7,0,14,-61,0,grab);
    assert(air.pickup_frame==7);
    assert(air.treatment()==Choice::heal_a);
    for(int i=8;i<40;++i) air.observe(i,0,40,-16,0,0);
    assert(air.treatment()==Choice::heal_a);
    assert(air.pickup_frame==7);
    assert(air.room_buttons(0,0,captured)==0);
    air.observe(40,0,14,0,0,Portal::cancel);
    assert(air.pickup_frame==-1);
    air.observe(41,0,14,30,0,0);
    assert(air.room_buttons(0,Portal::take,captured)==Portal::take);
    // A crouching A pickup is one gesture. Continuing to hold down must
    // not undo it, and B while crouching must not cause another pickup.
    Portal low;
    low.solo=true;
    for (int i=0;i<36;++i) low.observe(i,0,40,-66,0,i==8 ? Portal::pickup_bit : 0);
    assert(low.treatment()==Choice::heal_a && low.pickup_frame==8);
    low.observe(36,0,14,-66,0,0);
    for (int i=37;i<70;++i) low.observe(i,0,40,-66,0,i==41 ? Portal::undo_bit : 0);
    assert(low.treatment()==Choice::save);
    low.observe(70,0,14,-66,0,0);
    for (int i=71;i<=94;++i) low.observe(i,0,40,-66,0,0);
    assert(low.treatment()==Choice::heal_a);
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

#include "portal.hpp"
#include <cassert>
using namespace campaign;

int main() {
    Classic config{7,Difficulty::easy,17};
    config.goals=Goals::off;
    Run run(config);
    run.finish(run.id(),{Player::a,55},{Player::b,34});
    const auto id=run.id();
    const auto hearts=run.hearts();
    const auto ballot=run.ballot();
    Portal room;
    const auto saved=room.preview(run);
    assert(saved && saved->hearts==hearts && saved->damage[0]==55 && saved->damage[1]==34);
    auto press=[&](unsigned port, int f, float x, unsigned button) {
        room.observe(f,port,14,x,0,0);
        room.observe(f+1,port,14,x,0,button);
    };
    // Neither player has seen a proposal if they press on the same frame.
    for (unsigned first : {0u,1u}) {
        room={};
        room.observe(0,0,14,-66,0,0);
        room.observe(0,1,14,-18,0,0);
        room.observe(1,first,14,first ? -18 : -66,0,Portal::take);
        room.observe(1,1-first,14,first ? -66 : -18,0,Portal::take);
        assert(room.votes[0]==Choice::heal_a && room.votes[1]==Choice::heal_b);
    }
    room={};
    press(0,0,-66,256);
    assert(room.votes[0]==Choice::heal_a && room.votes[1]==Choice::save);
    assert(!room.preview(run));
    press(1,2,-12,256); // The other player can agree from anywhere.
    assert(room.agreed() && room.votes[1]==Choice::heal_a);
    const auto heal_a=room.preview(run);
    assert(heal_a && heal_a->damage[0]==0 && heal_a->damage[1]==34 && heal_a->hearts==hearts-1);
    assert(run.damage(Player::a)==55 && run.review().spent==0 && run.ballot()==ballot);
    press(1,4,-12,512);
    assert(!room.preview(run));
    assert(!room.agreed() && room.votes[1]==Choice::save);
    for(int f=6;f<40;++f) room.observe(f,1,40,-18,0,0);
    assert(room.votes[1]==Choice::heal_b && !room.agreed());
    assert(run.damage(Player::a)==55 && run.hearts()==hearts);
    assert(!room.leave(run,id,6));
    assert(run.revote() && run.phase()==Phase::rest && run.ballot()==ballot+1);
    assert(run.hearts()==hearts && run.damage(Player::a)==55 && run.damage(Player::b)==34);
    room={};
    press(0,42,-17,256);
    press(1,43,-17,256);
    assert(room.agreed() && room.votes[0]==Choice::heal_b);
    const auto heal_b=room.preview(run);
    assert(heal_b && heal_b->damage[0]==55 && heal_b->damage[1]==0 && heal_b->hearts==hearts-1);
    assert(room.leave(run,id,6));
    assert(!room.preview(run) && run.hearts()==heal_b->hearts && run.review().spent==1);
    assert(run.hearts()+1==hearts && run.damage(Player::b)==0 && run.damage(Player::a)==55);
    assert(!room.leave(run,id,6));
    run.finish(run.id(),{Player::a,0},{Player::b,32});
    room.votes.fill(Choice::heal_a);
    const auto already_full=room.preview(run);
    assert(already_full && already_full->damage[0]==0 && already_full->damage[1]==32);
    assert(already_full->hearts+1==run.hearts() && run.review().spent==1);
}

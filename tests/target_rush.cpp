#include "../tools/arena/room_objects.hpp"
#include "portal.hpp"
#include <cassert>

using namespace campaign;

static void win(Run& run) {
    run.finish(run.id(),{Player::a,130},{Player::b,std::nullopt},6000);
    while (run.decision()!=Decision::none) {
        const auto pick=run.decision()==Decision::shop ? Market::save : 0;
        for (auto p:{Player::a,Player::b}) run.choose(run.id(),run.ballot(),p,pick);
    }
}

static Run short_rest(unsigned seed=42) {
    Classic cfg{7,Difficulty::normal,seed};
    cfg.goals=Goals::teamwork;
    Run run(cfg);
    for (int i=0;i<2;++i) {
        win(run);
        Portal room;
        room.votes.fill(Choice::heal_a);
        assert(room.leave(run,run.id(),6));
    }
    win(run);
    assert(!run.hearts());
    return run;
}

static void geometry() {
    auto visit=short_rest();
    auto targets=*TargetRush::begin(visit);
    const auto point=targets.targets[0];
    room_objects::Strikes strikes;
    strikes.record(5,0,1);
    strikes.record(5,0,0); // A resimulation removed the attack.
    assert(!strikes.read(5,0) && !strikes.read(6,0));
    auto mask=targets.strike(point.x-20,point.y+8,point.x+20,point.y+8,2);
    assert(mask==1 && !targets.strike(point.x,point.y+12,point.x,point.y+12,2));
    strikes.record(6,0,mask);
    targets.observe(visit,6,0,-66,11,false,strikes.read(6,0));
    assert(targets.broken==1 && targets.start_frame==6);
    targets.observe(visit,7,1,-66,11,false,mask);
    assert(targets.broken==1 && !visit.hearts());
    for (unsigned i=0;i<std::size(TargetRush::courses);++i) {
        auto run=short_rest(i);
        auto rush=TargetRush::begin(run);
        assert(rush);
        const auto& course=TargetRush::courses[i];
        rush->observe(run,0,0,-66,11,true);
        for (int x=-66;x<=22;++x) rush->observe(run,100+x,0,x,1,true);
        assert(!rush->broken);
        int frame=200;
        for (const auto& p:course) {
            // Stage 85 camera and blast markers surround this strip of walkable floor.
            assert(p.x-TargetRush::radius>=-132 && p.x+TargetRush::radius<Portal::exit_x-10);
            assert(p.y>=10 && p.y-TargetRush::body-TargetRush::radius<=15);
            assert(std::hypot(p.x+66,p.y-19)>TargetRush::radius+3);
            if (p.y<=21) assert(p.x<Portal::spot[0]-Portal::reach);
            for (const auto& q:course)
                if (&p!=&q) assert(std::hypot(p.x-q.x,p.y-q.y)>2*TargetRush::radius);
            rush->observe(run,frame++,0,p.x,p.y<=21 ? 1 : 16,true);
        }
        assert(rush->cleared && run.hearts()==1);
        assert(Portal{}.leave(run,run.id(),6) && run.hearts()==1);
    }
}

static void play(bool solo, int deadline) {
    auto run=short_rest();
    assert(room_objects::scene(run).targets && room_objects::scene(run).hearts==2);
    const auto visit=run.id();
    Portal room;
    room.solo=solo;
    room.rush=TargetRush::begin(run);
    assert(room.rush);
    auto& rush=*room.rush;
    auto hit=[&](int frame,unsigned player,unsigned index) {
        const auto p=rush.targets[index];
        rush.observe(run,frame,player,p.x,p.y-8,room.solo);
    };
    hit(-1,0,0);
    hit(0,2,0);
    rush.observe(run,0,0,-66,11,solo);
    if (solo) hit(1100,1,0);
    assert(rush.start_frame==-1 && !rush.expired && !rush.broken);
    constexpr int start=1200;
    const auto first=rush.targets[0];
    rush.observe(run,start-1,0,first.x-13.01f,first.y-8,solo);
    assert(!rush.broken);
    rush.observe(run,start,0,first.x-13,first.y-8,solo);
    hit(start,0,1); // Repeated port, then the other fighter on the same frame.
    hit(start,1,1);
    assert(rush.broken==(solo ? 1u : 2u) && rush.start_frame==start);
    hit(start+1,0,1);
    hit(start,1,2);
    assert(rush.broken==2 && rush.broken_frame[1]==start+solo);
    hit(start+2,0,2);
    hit(start+2,1,2);
    hit(start+3,solo?0:1,3);
    assert(rush.broken==4 && rush.start_frame==start && !run.hearts());
    const int final=start+deadline;
    hit(final,solo?0:1,4);
    hit(final+1,0,4);
    if (deadline>=900) {
        assert(rush.expired && !rush.cleared && !run.hearts() && rush.broken==4);
        assert(rush.broken_frame[4]==-1 && room.leave(run,visit,6));
        return;
    }
    assert(rush.cleared && !rush.expired && rush.broken_frame[4]==final);
    const auto prize=room_objects::reward(rush);
    assert(prize.visible && prize.x==rush.targets[4].x);
    auto later=rush;
    later.frame=final+54;
    assert(!room_objects::reward(later).visible);
    assert(run.hearts()==1 && !run.award_target_rush(visit));
    assert(room.preview(run)->hearts==1 && !run.goals_met());
    if (!solo) {
        room.votes[0]=Choice::heal_a;
        assert(!room.leave(run,visit,6) && run.revote());
        assert(!TargetRush::begin(run) && !run.award_target_rush(visit));
        room={};
    }
    for (unsigned player=0;player<(solo?1u:2u);++player)
        room.observe(final+2,player,14,-66,0,0);
    for (unsigned player=0;player<(solo?1u:2u);++player)
        room.observe(final+3,player,14,-66,0,Portal::take);
    const auto opening=room.preview(run);
    assert(opening && !opening->hearts && !opening->damage[0]);
    assert(room.leave(run,visit,6) && run.review().spent==3);
    assert(!run.hearts() && !run.damage(Player::a) && !run.award_target_rush(visit));
    run.restart();
    for (unsigned n=1;n<=3;++n) {
        win(run);
        if (n<3) assert(Portal{}.leave(run,run.id(),6));
    }
    assert(!run.award_target_rush(visit) && TargetRush::begin(run));
}

int main() {
    geometry();
    for (bool solo:{false,true}) {
        play(solo,899);
        play(solo,900);
    }
    for (auto mode:{Mode::classic,Mode::adventure,Mode::roguelike})
        for (auto length:{7u,13u,25u}) for (auto goals:{Goals::classic,Goals::off}) {
            Classic cfg{length,Difficulty::easy,42};
            cfg.mode=mode;
            cfg.goals=goals;
            Run run(cfg);
            unsigned slot=0;
            for (unsigned n=1;n<length;++n) {
                assert(!TargetRush::begin(run));
                win(run);
                const bool scheduled=length==7 ? n==3 : length==13 ? n==4 || n==9 :
                    n==4 || n==10 || n==16 || n==22;
                Portal room;
                room.rush=TargetRush::begin(run);
                assert(bool(room.rush)==(scheduled && goals!=Goals::off));
                const auto balance=run.hearts();
                if (!room.rush) assert(!run.award_target_rush(run.id()));
                else {
                    const auto& course=TargetRush::courses[(cfg.seed+slot++)%4];
                    const auto p=course[0];
                    room.rush->observe(run,0,0,p.x,p.y-8,false);
                    assert(room.rush->broken_frame[0]==0);
                }
                assert(room.leave(run,run.id(),6) && run.hearts()==balance);
            }
        }
}

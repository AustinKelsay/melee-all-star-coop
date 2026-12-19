#include "partner.hpp"
#include "observation.hpp"
#include <cassert>
#include <cstring>
using coop_probe::Partner;

static void word(uint8_t* out,uint32_t value) {
    for(int i=0;i<4;++i) out[i]=uint8_t(value>>(24-i*8));
}

static void number(uint8_t* out,float value) {
    uint32_t bits;
    std::memcpy(&bits,&value,4);
    word(out,bits);
}

static void time_correction() {
    using Clock = coop_probe::PolicyClock;
    Clock clock;
    assert(clock.step(0,0,true)==Clock::restart);
    for (unsigned t=1;t<120;++t) {
        // Actual Slippi trace after the countdown. The game repeats
        // frame 26, advances without sampling frame 27 and then asks for 28.
        if (t==27 || t==32 || t==37) {
            clock.advance();
            ++t;
            assert(clock.step(t-2,t,false)==Clock::catch_up);
        } else assert(clock.step(t-1,t,false)==Clock::consecutive);
        if (t>=18) {
            const auto due=t-18;
            assert(clock.requested(due)==((due==27 || due==32 || due==37)?due-1:due));
        }
    }
    // A normal next sample consumes an unused notice. Only an explicit
    // correction can skip one observation. Larger gaps and resets rewarm.
    clock.advance();
    assert(clock.step(119,120,false)==Clock::consecutive);
    assert(clock.step(120,122,false)==Clock::restart);
    clock.advance();
    assert(clock.step(122,125,false)==Clock::restart);
    clock.advance();
    assert(clock.step(125,127,true)==Clock::restart);
    clock.advance();
    assert(clock.step(127,129,false)==Clock::catch_up);
    assert(clock.step(129,0,true)==Clock::restart);
    assert(clock.requested(128)==128);

    coop_probe::OpponentHistory history;
    for (unsigned t : {25,26,28,29,30}) {
        MuGhostObs obs{};
        obs.opp.num[0]=t;
        obs.opp_nana=t==26;
        obs.opp_nana_f.num[0]=t==26 ? -26 : 0;
        history.apply(obs,2,t==25,t==28);
        const auto expected=t<28?25:t==29?26:t-2;
        assert(obs.opp.num[0]==expected);
        assert(obs.opp_nana==(expected==26));
        assert(obs.opp_nana_f.num[0]==(expected==26 ? -26 : 0));
    }
}

static void reaction() {
    coop_probe::OpponentHistory history;
    for (unsigned delay=0;delay<=4;++delay) {
        for (unsigned frame=0;frame<=10;++frame) {
            MuGhostObs obs{};
            obs.frame=frame;
            obs.self.num[0]=float(frame);
            obs.applied.ly=frame%2;
            obs.opp.num[0]=float(100+frame);
            obs.opp.motion=200+frame;
            obs.opp_nana=frame!=4;
            obs.opp_nana_f.num[0]=float(300+frame);
            obs.self_nana=1;
            obs.self_nana_f.num[0]=float(400+frame);
            const auto recorded=obs;
            history.apply(obs,delay,frame==0);
            const unsigned seen=frame>delay ? frame-delay : 0;
            assert(obs.opp.num[0]==100+seen && obs.opp.motion==200+seen);
            assert(obs.opp_nana==(seen!=4));
            assert(obs.opp_nana_f.num[0]==(seen!=4 ? 300+seen : 0));
            assert(obs.self_nana && obs.self_nana_f.num[0]==400+frame);
            assert(obs.self.num[0]==frame && obs.applied.ly==recorded.applied.ly && obs.frame==frame);
        }
    }
    MuGhostObs new_target{};
    new_target.opp.kind=12;
    history.apply(new_target,4,true);
    assert(new_target.opp.kind==12 && !new_target.opp_nana);
}

static void enrage_transition(unsigned fighter) {
    coop_probe::OpponentHistory history;
    coop_probe::PolicyClock clock;
    std::deque<unsigned> queued;
    for (unsigned t=0;t<60;++t) {
        const auto step=clock.step(t-1,t,t==0);
        assert((step==coop_probe::PolicyClock::restart)==(t==0));
        MuGhostObs obs{};
        obs.opp.num[0]=float(t);
        history.apply(obs,t<24?4:0,t==0);
        const auto seen=[](unsigned frame) { return frame>=24 ? frame : frame>4 ? frame-4 : 0; };
        assert(obs.opp.num[0]==seen(t));
        queued.push_back(unsigned(obs.opp.num[0]));
        if (t>=campaign::policy_delay(fighter)) {
            const auto due=clock.requested(t-campaign::policy_delay(fighter));
            assert(queued.front()==seen(due));
            queued.pop_front();
        }
    }
    MuGhostObs check{};
    history.apply(check,4,false);
    assert(check.opp.num[0]==56); // zero offset did not clear the previous views
}

static void rivals() {
    coop_probe::Rivals team;
    auto post=[&](int frame,unsigned port,float x,bool air=false,int stocks=1,int kind=1,float damage=0) {
        uint8_t p[76]{};
        word(p,frame);
        p[4]=port; p[5]=kind==11; p[6]=kind; p[8]=14;
        number(p+9,x); number(p+21,damage);
        p[32]=stocks; p[46]=air;
        team.observe(p,sizeof p);
    };
    auto frame=[&](int f,float a,float b,float c,float d,bool air=false,int stocks=1) {
        team.begin_frame(f);
        post(f,3,d); post(f,1,b); post(f,0,a,false,stocks,10); post(f,2,c,air);
    };
    auto sample=[&](int f,unsigned slot) {
        MuGhostObs o{};
        o.match_frame=f+1; o.slot=slot;
        o.opp_nana=1; o.opp_nana_f.kind=99;
        team.apply(o);
        return o;
    };
    auto check=[&](int f,float c,float d) {
        for (unsigned slot:{3,2,2,3}) {
            auto o=sample(f,slot);
            assert(o.opp.num[0]==(slot==2?c:d));
            assert(!o.opp_nana && !o.opp_nana_f.kind);
        }
    };
    frame(0,20,-22,0,21); check(0,-22,20);
    frame(0,20,-22,21,0); check(0,20,-22);
    frame(0,20,-22,0,0); check(0,20,-22);
    frame(1,20,-22,-80,21,true); check(1,20,20);
    frame(2,20,-22,-80,21,true,0); check(2,-22,-22);
    frame(3,20,-22,19,21); check(3,20,20);
    frame(4,20,-22,0,21); check(4,-22,20);
    frame(5,20,-22,0,21); check(5,-22,20);
    // Replace the entire prediction including a follower and its target history.
    frame(6,20,-22,19,21); post(6,0,5,false,1,11);
    auto ice=sample(6,2);
    assert(ice.opp.kind==10 && ice.opp_nana && ice.opp_nana_f.num[0]==5);
    frame(6,20,-22,10,21,true); check(6,-22,20);
    frame(7,20,-22,10,21); check(7,20,20);
    frame(8,20,-40,0,21); check(8,20,20);
    frame(9,20,-22,0,0); check(9,20,-22);
    frame(10,20,-22,0,0); check(10,20,-22);
    team={};
    frame(0,20,-22,0,0);
    post(0,1,-22,true,1,1,130);
    check(0,-22,20);
    // A solo survivor can take the edgeguard on acquisition, but cannot
    // abandon a close threat. P4 can also be an ordinary, unswitchable CPU.
    frame(0,20,-22,0,0); post(0,3,0,false,0); post(0,1,-22,true,1,1,130);
    assert(sample(0,2).opp.num[0]==-22);
    frame(0,10,-11,0,0); post(0,3,0,false,0); post(0,1,-11,true,1,1,130);
    assert(sample(0,2).opp.num[0]==10);
    team.trained=1;
    frame(0,20,-22,0,0); check(0,-22,20);
    team.trained=2;
    frame(0,20,-22,0,0); check(0,20,-22);
    // Never reuse stale observations when the shim is ahead.
    assert(sample(1,2).opp_nana_f.kind==99);
}

int main() {
    rivals();
    campaign::Encounter fight{31,"captain",{2,20}};
    fight.ai=campaign::AIStyle::pro;
    for (bool swapped:{true,false}) {
        fight.captain=true;
        for (unsigned slot=0;slot<4;++slot)
            assert(coop_probe::boss_seat(fight,slot,swapped,false,false)==(slot==2+unsigned(swapped)));
        fight.captain=false;
        for (unsigned slot:{2,3}) {
            assert(!coop_probe::boss_seat(fight,slot,swapped,false,false));
            assert(coop_probe::boss_seat(fight,slot,swapped,true,false));
            assert(coop_probe::boss_seat(fight,slot,swapped,false,true));
        }
    }
    fight.ai=campaign::AIStyle::vanilla;
    assert(!coop_probe::boss_seat(fight,2,false,true,true));
    enrage_transition(20);
    enrage_transition(0);
    time_correction();
    reaction();
    Partner p;
    unsigned calls=0;
    MuGhostObs last{};
    auto act=[&](const MuGhostObs& v, MuGhostAct& result) {
        ++calls;
        last=v;
        result={-1,0.5f,-2,2,0.5f,2,0xffffffff};
        return true;
    };
    auto post=[&](int frame,unsigned port,float x,int stocks=1,int motion=14,bool follower=false,bool airborne=false,unsigned kind=256) {
        uint8_t buf[76]{};
        word(buf,frame);
        buf[4]=port; buf[5]=follower;
        buf[6]=kind<256 ? kind : follower ? 11 : port==1 ? 22 : port+1;
        buf[7]=motion>>8; buf[8]=motion;
        number(buf+9,x); number(buf+17,-1); number(buf+21,11.5f);
        buf[32]=stocks; number(buf+33,3); buf[41]=127; word(buf+42,0x7fc00000);
        buf[46]=airborne; buf[49]=2; buf[51]=2; number(buf+60,-3); number(buf+72,4);
        p.observe(buf,sizeof buf);
    };
    // Item updates have a frame number and a spawn ID. The kind, state
    // and position include character projectiles even with drops turned off.
    auto item=[&](int frame,unsigned spawn,float x=5,float y=-4,unsigned size=44) {
        uint8_t buf[44]{};
        word(buf,frame);
        buf[4]=1; buf[5]=2; buf[6]=3;
        number(buf+19,x); number(buf+23,y);
        word(buf+33,spawn);
        p.observe_item(buf,size);
    };
    // No seat, no opponent, no own fighter or only a follower means no pad.
    post(0,1,0); post(0,2,20);
    assert(!p.pad(act).button && !calls);
    p.begin(1,*campaign::pilot_for(20),31);
    post(-123,1,0); post(-123,0,1); post(-123,2,6,1,14,true);
    assert(!p.pad(act).button && !calls);
    post(-122,1,0,1,14,false,true); post(-122,2,12); post(-122,3,13);
    auto pad=p.pad(act);
    assert(calls==1 && last.reset && last.match_frame==-121 && last.stage==31);
    assert(last.pro==0 && last.slot==1 && last.self.kind==22 && last.opp.kind==3);
    assert(last.self.num[2]==-1 && last.self.num[3]==11.5 && last.self.num[5]==1);
    assert(last.self.num[6]==3 && last.self.num[7]==0 && last.self.flags[4]==127);
    assert(last.self.num[8]==1 && last.self.num[9]==2 && last.self.hurtbox==2);
    assert(last.self.num[12]==-3 && last.self.num[15]==4);
    assert(pad.button==0x0f7f && pad.stick_x==-80 && pad.stick_y==40 &&
           pad.sub_x==-127 && pad.sub_y==127 && pad.trig_l==70 && pad.trig_r==255);
    assert(p.pad(act).button==pad.button && calls==1);
    // Stay on one opponent through a close crossover. Switch for a clear
    // approach or a KO. Do not train a second time on an older post-frame.
    post(-121,1,0); post(-121,2,12); post(-121,3,9);
    post(-122,3,1);
    assert(p.pad(act).button && calls==2 && !last.reset && last.opp.kind==3);
    post(-120,1,0); post(-120,2,12); post(-120,3,7);
    assert(p.pad(act).button && last.opp.kind==4);
    post(-119,1,0); post(-119,2,12); post(-119,3,6,0);
    assert(p.pad(act).button && last.opp.kind==3);
    post(-118,1,0); post(-118,2,12,1,11); post(-118,3,7,0);
    assert(!p.pad(act).button && calls==4);
    post(-117,2,7);
    assert(!p.pad(act).button && calls==4);
    post(-116,1,0,0); post(-116,2,7);
    assert(!p.pad(act).button && calls==4);
    p.begin(1,*campaign::pilot_for(20),32);
    assert(!p.pad(act).button);
    post(-123,1,0); post(-123,3,20);
    assert(p.pad(act).button && last.reset && calls==5 && last.stage==32);
    // A real launch off the left ledge saw distances change from 19/27 to
    // 18/28. A mid-air swap restarted the policy just as P2 needed to recover.
    post(1412,1,0,1,79,false,true); post(1412,2,19); post(1412,3,27);
    assert(p.pad(act).button && last.opp.kind==4);
    post(1413,1,0,1,79,false,true); post(1413,2,18); post(1413,3,28);
    assert(p.pad(act).button && last.opp.kind==4);
    post(1414,1,0); post(1414,2,18); post(1414,3,28);
    assert(p.pad(act).button && last.opp.kind==3);
    post(1415,1,0,1,79,false,true); post(1415,2,18,0); post(1415,3,28);
    assert(p.pad(act).button && last.opp.kind==4);
    // Cover the unmarked rival if P1 already has the near one in reach.
    p.begin(1,*campaign::pilot_for(20),31);
    post(1,0,21); post(1,1,0); post(1,2,20); post(1,3,-22);
    assert(p.pad(act).button && last.opp.kind==4);
    // P1 being KO'd or an immediate threat should beat spacing.
    for (int f:{2,3}) {
        p.begin(1,*campaign::pilot_for(20),31);
        post(f,0,21,f==2?0:1); post(f,1,0); post(f,2,f==2?20:3); post(f,3,-22);
        assert(p.pad(act).button && last.opp.kind==3);
    }
    // Nana can arrive before or after Popo. She belongs to this port and
    // frame only. A closer follower is never a second target.
    p.begin(1,*campaign::pilot_for(20),31);
    auto popo=[&](int frame){post(frame,2,9,1,14,false,false,10);};
    post(0,1,0); post(0,2,3,1,35,true); popo(0);
    assert(p.pad(act).button && last.reset && last.opp.kind==10 && last.opp.num[0]==9);
    assert(last.opp_nana && last.opp_nana_f.kind==11 && last.opp_nana_f.num[0]==3);
    const auto taken=calls;
    post(0,2,8,1,35,true);
    assert(p.pad(act).button && calls==taken && last.opp_nana_f.num[0]==3);
    post(1,1,0); popo(1); post(1,2,-2,1,36,true);
    assert(p.pad(act).button && last.opp_nana && last.opp_nana_f.motion==36);
    post(2,1,0); popo(2); post(1,2,7,1,14,true);
    assert(p.pad(act).button && !last.opp_nana && !last.opp_nana_f.kind);
    post(3,1,0); popo(3); post(3,2,1,1,14,true); post(3,3,4);
    assert(p.pad(act).button && last.opp.kind==4 && !last.opp_nana);
    post(4,1,0); popo(4); post(4,2,5,1,14,true);
    assert(p.pad(act).button && last.opp_nana);
    p.begin(1,*campaign::pilot_for(20),31);
    post(0,1,0); popo(0);
    assert(p.pad(act).button && last.reset && !last.opp_nana);
    // A new item cannot trigger a decision before the fighter sample.
    p.begin(1,*campaign::pilot_for(20),31);
    item(-1,0x12345678);
    assert(!p.pad(act).button);
    post(-1,1,0); post(-1,2,12);
    assert(p.pad(act).button && last.item_count==1);
    const auto first=last.items[0];
    assert(first.exists && first.kind==258 && first.state==3 && first.spawn==0x12345678);
    assert(first.x==5 && first.y==-4);
    post(0,1,0); post(0,2,12);
    item(-1,13); // Too late for the previous decision.
    assert(p.pad(act).button && !last.item_count && !last.items[0].exists);
    item(1,14,7,-9,36); // Missing a byte of the spawn ID.
    item(1,15,NAN); item(1,16,0,INFINITY);
    item(1,17); item(1,18,4,6);
    post(1,1,0); post(1,2,12);
    assert(p.pad(act).button && last.item_count==2);
    assert(last.items[0].spawn==17 && last.items[1].spawn==18 && last.items[1].y==6);
    item(2,19);
    post(2,1,0); post(2,2,15);
    item(1,20);
    for (unsigned i=0;i<20;++i) item(2,20+i);
    assert(p.pad(act).button && last.item_count==MU_GHOST_ITEMS);
    assert(last.items[0].spawn==19 && last.items[MU_GHOST_ITEMS-1].spawn==18+MU_GHOST_ITEMS);
    p.begin(1,*campaign::pilot_for(20),31);
    post(2,1,0); post(2,2,15);
    assert(p.pad(act).button && last.reset && !last.item_count);
    p={};
    assert(!p.pad(act).button);
    // A transformed Sheik has no policy as Zelda. Only the model may
    // request the normal down-special input to return to its trained form.
    p.begin(1,*campaign::pilot_for(19,true),31);
    auto model=[&](const MuGhostObs& observation, MuGhostAct& pad) {
        if (coop_probe::return_to_sheik(observation,pad)) return true;
        assert(observation.self.kind==7 && observation.pro==7);
        pad.lx=1;
        return true;
    };
    int presses=0;
    for (int i=0;i<24;++i) {
        post(i,1,0,1,14,false,false,19); post(i,3,5);
        auto change=p.pad(model);
        assert(change.button==p.pad(model).button);
        if (change.button) {
            assert(change.button==0x200 && change.stick_y==-80);
            ++presses;
        }
    }
    assert(presses>0 && presses<12);
    post(24,1,0,1,14,false,false,7); post(24,3,5);
    assert(p.pad(model).stick_x==80);
    MuGhostObs o{};
    MuGhostAct out{};
    o.self.kind=19;
    o.slot=3;
    o.pro=6;
    assert(!coop_probe::return_to_sheik(o,out));
    o.pro=7;
    assert(coop_probe::return_to_sheik(o,out));
    o.slot=0;
    assert(!coop_probe::return_to_sheik(o,out));
}

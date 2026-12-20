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
    for (unsigned delay=0;delay<=8;++delay) {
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
    for (unsigned t=0;t<40;++t) {
        MuGhostObs sample{};
        sample.opp.num[0]=float(t);
        const unsigned delay=t<20 ? 8 : t<30 ? 4 : 8;
        history.apply(sample,t==39 ? 999 : delay,t==0);
        assert(sample.opp.num[0]==float(t>delay ? t-delay : 0));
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
    team.solo=true;
    team.enemies=3;
    frame(0,20,-22,0,21); check(0,20,20);
    team.enemies=1;
    MuGhostObs obs{};
    obs.slot=2; obs.match_frame=1;
    MuGhostAct act{};
    act.buttons=0x110;
    team.guard(obs,true,act);
    assert(act.buttons==0x110);
    team={};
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

static coop_probe::FighterFrame doubles() {
    coop_probe::FighterFrame f;
    f.seen=15;
    for (auto& p:f.posts) {
        p.motion=14;
        p.num[2]=p.num[5]=1;
    }
    f.posts[0].num[0]=40;
    f.posts[2].num[0]=4;
    f.posts[3].num[0]=-10;
    return f;
}

static void priorities() {
    auto f=doubles();
    auto& p1=f.posts[0];
    auto& self=f.posts[1];
    auto& front=f.posts[2];
    auto& back=f.posts[3];
    auto target=[&]{return f.opponent(1,2,true);};
    for (int attack:{0x2c,0x3c,0x45,0xd4,0xd6,0x157}) {
        back.motion=attack;
        assert(target()==3);
        back.num[2]=-1;
        assert(target()==2);
        back.num[2]=1;
        back.num[1]=13;
        assert(target()==2);
        back.num[1]=0;
    }
    for (int idle:{0x2b,0x46,0x4a,0x4b,0xd8,0xda,0xeb,0x108}) {
        back.motion=idle;
        assert(target()==2);
    }
    // Character-specific motion 341 isn't always an attack.
    for (auto [kind,motion]:std::array<std::pair<int,int>,8>{{
             {4,350},{15,345},{9,341},{14,342},{7,361},{19,357},{22,370},{1,65535}}}) {
        back.kind=kind;
        back.motion=motion;
        assert(target()==2);
    }
    back.kind=1; back.motion=341;
    assert(target()==3);
    back.motion=0x32;
    back.num[0]=-17;
    assert(target()==2);
    back.num[0]=-10;
    self.num[8]=1;
    self.motion=25;
    assert(target()==3);
    self.num[1]=-1;
    assert(target()==2);
    self.num[1]=0;
    self.motion=0x23;
    assert(target()==2);
    self.num[8]=0;
    self.motion=14;
    back.motion=14;
    back.num[0]=42;
    for (int hurt:{0xdf,0xe3,0xef,0xf3,0x4b,0x5b,0x26}) {
        p1.motion=hurt;
        assert(target()==3);
    }
    for (int escape:{0xe5,0xe9,0xeb,0xec,0xee}) {
        p1.motion=escape;
        assert(target()==2);
    }
    p1.motion=14;
    p1.flags[3]=2;
    assert(target()==3);
    p1.flags[3]=0;
    // Pick the actual grabber over an idle player closer to P1.
    front.num[0]=39;
    back.motion=0xd8;
    p1.motion=0xe3;
    assert(target()==3);
    back.motion=0x3c;
    back.num[2]=-1;
    p1.motion=0x50;
    assert(target()==3);
    front.num[0]=4;
    back.motion=14;
    back.num[0]=59;
    assert(target()==2);
    back.num[0]=42;
    front.motion=0xd4;
    front.num[2]=-1;
    assert(target()==2);
    front.motion=14;
    self.num[8]=1;
    self.num[1]=-5;
    assert(target()==2);
    self.num[8]=self.num[1]=0;
    p1.motion=14;
    // Keep the low recovery despite an idle rival standing much closer.
    back.num[8]=1;
    back.num[1]=-6;
    assert(f.opponent(1,3,true)==3);
    back.num[1]=1;
    back.motion=0x23;
    assert(f.opponent(1,3,true)==3);
    front.motion=0x3f;
    assert(f.opponent(1,3,true)==2);
}

static void guard() {
    const MuGhostAct strike{.8f,-.7f,1,-1,.5f,.8f,MU_GHOST_ACT_OWN_RECOVERY|0xf70};
    for (unsigned slot:{1,2,3}) {
        auto f=doubles();
        auto& me=f.posts[slot];
        auto& ally=f.posts[slot^1];
        me.num[0]=0;
        ally.num[0]=10;
        auto unchanged=[&](bool enabled=true) {
            auto a=strike;
            f.guard_friendly_fire(slot,enabled,a);
            assert(!std::memcmp(&a,&strike,sizeof a));
        };
        auto guarded=[&] {
            auto a=strike;
            f.guard_friendly_fire(slot,true,a);
            assert(a.buttons==(MU_GHOST_ACT_OWN_RECOVERY|0xc60));
            assert(a.l==strike.l && a.r==strike.r && a.lx==strike.lx && a.ly==strike.ly);
            assert(!a.cx && !a.cy);
        };
        guarded();
        unchanged(false);
        for (float y:{0.f,-1.f,1.f}) {
            MuGhostAct b{0,y,.2f,.1f,0,0,0x200};
            f.guard_friendly_fire(slot,true,b);
            assert(b.buttons==(y==1 ? 0x200u : 0u));
            assert(b.cx==.2f && b.cy==.1f);
        }
        ally.num[5]=0;
        unchanged();
        ally.num[5]=1;
        ally.num[1]=9;
        unchanged();
        ally.num[1]=0;
        me.num[2]=-1;
        unchanged();
        ally.num[0]=-10;
        guarded();
        me.num[0]=-58;
        ally.num[0]=-79;
        unchanged();
        ally.num[8]=1;
        ally.num[1]=-12;
        ally.motion=0x24;
        guarded();
        ally.motion=0x1d;
        guarded();
        ally.num[1]=-25;
        unchanged();
        me.num[0]=-73;
        ally.num[1]=0;
        me.num[8]=1;
        me.motion=25;
        unchanged();
        me.num[0]=-60;
        ally.num[0]=-65;
        me.num[1]=-1;
        unchanged();
        me.num[1]=0;
        me.motion=0x23;
        unchanged();
        me.num[8]=0;
        me.motion=0xfd;
        unchanged();
    }
}

static void rival_defense() {
    coop_probe::Rivals r;
    auto post=[&](int t,unsigned port,float x,int motion,float facing,float y=0) {
        uint8_t p[76]{};
        word(p,t);
        p[4]=port; p[7]=motion>>8; p[8]=motion;
        number(p+9,x); number(p+13,y); number(p+17,facing);
        p[32]=1; p[46]=y!=0;
        r.observe(p,sizeof p);
    };
    auto check=[&](int t,unsigned slot,unsigned expected,bool guarded) {
        MuGhostObs o{};
        o.match_frame=t+1; o.slot=slot;
        assert(r.apply(o)==expected);
        MuGhostAct a{};
        a.buttons=0x100;
        r.guard(o,true,a);
        assert((a.buttons==0)==guarded);
    };
    for (unsigned seat:{2,3}) {
        r={};
        auto frame=[&](int t,bool attack,bool reverse) {
            r.begin_frame(t);
            post(t,seat,0,14,1);
            if (!reverse) post(t,seat^1,1,14,1);
            post(t,0,13,14,-1);
            post(t,1,-15,attack ? 0x3c : 14,1);
            if (reverse) post(t,seat^1,1,14,1);
        };
        frame(0,true,false);
        // Both choose the attack even when the spare lane costs less.
        for (unsigned i:{seat,seat^1,seat}) check(0,i,1,i==seat);
        frame(0,true,true);
        for (unsigned i:{seat^1,seat}) check(0,i,1,i==seat);
        // A replacement with no ally must clear both the attack and guard.
        r.begin_frame(0);
        post(0,seat,0,14,1);
        post(0,0,2,14,-1);
        post(0,1,-15,14,1);
        check(0,seat,0,false);
        r.begin_frame(1);
        post(1,seat,0,14,1);
        post(1,0,15,14,-1,-1);
        post(1,1,-3,14,1);
        check(1,seat,0,false);
        post(1,1,-3,0xd6,1);
        check(1,seat,1,false);
        check(17,seat,4,false);
    }
}

static void commands() {
    using T=coop_probe::PartnerTactic;
    coop_probe::PartnerCommands c;
    c.update(1,-1,2);
    c.update(1,0,2); // Held at Go.
    assert(c.tactic==T::Split && !c.banner());
    c.update(1,1,0);
    c.update(1,2,2);
    assert(c.banner()==T::Focus);
    c.update(1,151,2);
    assert(c.banner()==T::Focus);
    c.update(1,152,2);
    assert(!c.banner() && c.tactic==T::Focus);
    c.update(1,153,0);
    c.update(1,154,2);
    assert(!c.banner()); // Re-selecting the same command is silent.
    c.update(1,155,2|8);
    assert(c.banner()==T::Protect);
    c.update(1,156,8); // No second press on release.
    assert(c.banner()==T::Protect);
    c.update(1,157,4);
    assert(c.banner()==T::Safe);
    c.update(1,158,1);
    assert(c.banner()==T::Split);
    c.update(1,159,2);
    assert(c.for_game(c.packed(),1)==T::Focus && c.for_game(c.packed(),2)==T::Split);
    c.update(2,0,2);
    assert(c.tactic==T::Split && !c.banner());

    auto f=doubles();
    auto& me=f.posts[1];
    auto& near=f.posts[2];
    auto& other=f.posts[3];
    f.posts[0].num[0]=21;
    near.num[0]=20;
    other.num[0]=-22;
    auto pick=[&](T t,unsigned current=4) { return f.opponent(1,current,true,t); };
    assert(pick(T::Split)==3 && pick(T::Focus,3)==2 && pick(T::Protect,3)==2);
    // A rival winding up on P1 outranks a closer idle player in Protect.
    other.num[0]=30; other.motion=0x3c; other.num[2]=-1;
    assert(pick(T::Protect)==3 && pick(T::Focus)==2);
    other.num[0]=8;
    assert(pick(T::Focus)==3); // Self-defense takes priority.
    other.motion=14;
    other.num[8]=1;
    other.num[1]=-3;
    assert(pick(T::Split,3)==3 && pick(T::Safe,3)==2);
    other.num[8]=other.num[1]=0;
    other.num[0]=23;
    assert(pick(T::Safe,3)==3);
    me.num[3]=100;
    assert(pick(T::Safe,3)==2);
    me.num[8]=1; me.motion=25; me.num[0]=70;
    for (T tactic:{T::Split,T::Focus,T::Protect,T::Safe}) assert(pick(tactic,3)==3);
    me.num[0]=60;
    other.num[0]=68;
    other.motion=0x2c;
    assert(pick(T::Split,2)==3);
    f.stage=8; // The same x is already off Yoshi's Story.
    assert(pick(T::Split,2)==2);
    for (unsigned stage:{8,29,30}) {
        f.stage=stage;
        me.num[0]=48;
        other.num[0]=55;
        assert(pick(T::Split,2)==3);
        me.num[8]=0; me.motion=14;
        me.num[1]=-1;
        assert(pick(T::Split,2)==3); // Ground on a sloping floor.
        me.num[8]=1; me.motion=25;
        assert(pick(T::Split,2)==2); // Conservative below the lip.
        me.num[1]=0;
    }
}

int main() {
    commands();
    guard();
    rival_defense();
    priorities();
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
    fight.boss_mode=campaign::BossMode::off;
    assert(!coop_probe::boss_seat(fight,2,false,true,true));
    fight.boss_mode=campaign::BossMode::all;
    for (unsigned slot=0;slot<4;++slot)
        assert(coop_probe::boss_seat(fight,slot,false,false,false)==(slot>=2));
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
    // Filter the outgoing Solo pad once. Repeat polls keep the exact same
    // answer even if another command arrives before the next observation.
    using T=coop_probe::PartnerTactic;
    p.begin(1,*campaign::pilot_for(20),31);
    post(0,1,0); post(0,0,-5); post(0,2,20); post(0,3,-22);
    const auto filtered=p.pad(act,true,T::Focus);
    assert(last.opp.kind==4 && filtered.button==0xc6f && filtered.sub_x==0 && filtered.sub_y==0);
    assert(p.pad(act,false,T::Split).button==filtered.button);
    post(1,1,0); post(1,0,-5); post(1,2,20); post(1,3,-22);
    assert(p.pad(act,false,T::Focus).button==0xf7f);

    // When there is no onstage alternative, Safe brakes a plain run
    // toward a low target, earlier at high damage. Never brake a jump.
    p.begin(1,*campaign::pilot_for(20),31);
    auto chase=[&](int t,float x,float damage,T tactic,bool airborne=false) {
        uint8_t buf[76]{};
        word(buf,t);
        buf[4]=1; buf[6]=22; buf[8]=airborne?25:21;
        number(buf+9,x); number(buf+21,damage);
        buf[32]=1; buf[46]=airborne;
        p.observe(buf,sizeof buf);
        post(t,2,77,1,0x23,false,true);
        return p.pad([](const MuGhostObs&,MuGhostAct& a){ a.lx=1; return true; },false,tactic);
    };
    assert(chase(0,64,100,T::Split).stick_x==80);
    assert(chase(1,64,30,T::Safe).stick_x==0);
    assert(chase(2,56,99,T::Safe).stick_x==80);
    assert(chase(3,56,100,T::Safe).stick_x==0);
    assert(chase(4,71,100,T::Safe,true).stick_x==80);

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

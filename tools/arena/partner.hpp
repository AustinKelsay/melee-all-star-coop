#pragma once
#include "host.h"
#include "tactics.hpp"
#include "../abi/mu_ghost_ai.h"
#include "run.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace coop_probe {

// Payloads omit the event byte. These are the game's big-endian post-frame
// values, the same observation format used by the built-in Pro AI seat.
inline uint32_t u32(const uint8_t* b) {
    return uint32_t(b[0])<<24 | uint32_t(b[1])<<16 | uint32_t(b[2])<<8 | b[3];
}
inline float real32(const uint8_t* b) {
    const auto bits=u32(b);
    float value;
    std::memcpy(&value,&bits,sizeof value);
    return value;
}

// The shim and Solo both consume the preceding post-frame. A follower is
// part of its own leader's observation, never an independent target.
struct FighterFrame {
    int frame=-124;
    unsigned stage=31, seen=0, followers=0;
    MuGhostFighter posts[4]{}, nana[4]{};

    void observe(const uint8_t* p,uint32_t size) {
        if (size<76 || p[4]>=4 || int32_t(u32(p))!=frame) return;
        const unsigned port=p[4];
        const bool follower=p[5]!=0;
        if (follower && p[6]!=11) return;
        (follower ? followers : seen)|=1u<<port;
        auto& f=follower ? nana[port] : posts[port];
        f.kind=p[6];
        f.motion=p[7]*256+p[8];
        for (int i=0;i<5;++i) f.num[i]=real32(p+9+i*4);
        f.num[5]=p[32];
        f.num[6]=real32(p+33);
        std::memcpy(f.flags,p+37,5);
        // This is a union in the game. Non-float states can contain NaN.
        const auto misc=real32(p+42);
        f.num[7]=std::isfinite(misc) ? misc : 0;
        f.num[8]=p[46]; f.num[9]=p[49]; f.hurtbox=p[51];
        for (int i=0;i<6;++i) f.num[10+i]=real32(p+52+i*4);
    }

    bool live(unsigned i) const {
        return i<4 && (seen & (1u<<i)) && posts[i].num[5]>0 && posts[i].motion>11;
    }

    float distance(unsigned a,unsigned b) const {
        // Square float deltas exactly so FMA contraction on one peer
        // cannot round a borderline strike differently from the other.
        const double dx=posts[a].num[0]-posts[b].num[0];
        const double dy=posts[a].num[1]-posts[b].num[1];
        return float(dx*dx+dy*dy);
    }

    // Main floor half-widths in Slippi stage order. Use the host's
    // mu_pc_stage_ledge values plus the scaled outer grabbable endpoints
    // in GrOy and GrOk for the two N64 stages in the Variety pool.
    float edge() const {
        switch (stage) {
        case 3: return 87.75f;
        case 8: return 56.f;
        case 28: return 77.27f;
        case 29: return 69.25f;
        case 30: return 71.f;
        case 31: return 68.4f;
        case 32: return 85.57f;
        default: return 0;
        }
    }

    bool onstage(unsigned i) const {
        const auto& f=posts[i];
        if (f.motion>=0xfc && f.motion<=0x107) return false;
        // Ground contact is authoritative on sloping floors. Airborne
        // below zero is always left alone, including jumps under a lip.
        if (!f.num[8]) return f.num[1]>=0 || stage==8 || stage==29 || stage==30;
        return f.num[1]>=0 && std::abs(f.num[0])<edge();
    }

    bool can_react(unsigned slot) const {
        const auto& f=posts[slot];
        return onstage(slot) && (!f.num[8] || (f.motion>=25 && f.motion<=34));
    }

    static bool helpless(unsigned m) { return m>=0x23 && m<=0x25; }
    static bool captured(unsigned m) {
        // CaptureCut/Jump are escapes. Rolls, dodges and rebounds precede ThrownF.
        return (m>=0xdf && m<=0xe4) || m==0xe7 || m==0xe8 || (m>=0xef && m<=0xf3);
    }
    static bool holding(unsigned m) {
        return (m>=0xd5 && m<=0xd9 && m!=0xd6) || (m>=0xdb && m<=0xde);
    }

    // SlippiStats character action tables, indexed by internal fighter
    // kind. A character-specific motion can also be a jump, shield, taunt,
    // landing or transformation. Include startup, not just active hitboxes.
    static bool special(const MuGhostFighter& a) {
        const auto m=a.motion;
        if (m<341 || m>537) return false;
        switch (a.kind) {
        case 0: case 21: return m>=343 && m<=350; // Mario, Dr. Mario
        case 1: case 22: // Fox/Falco blaster, side B, fire and shine startup
            return m<=342 || (m>=344 && m<=345) || (m>=347 && m<=348) ||
                   (m>=350 && m<=351) || (m>=353 && m<=356) || m==360 || m==365;
        case 2: case 25: return m>=347 && m<=359; // Falcon, Ganondorf
        case 3: return m==372 || m==373 || (m>=377 && m<=384); // DK
        case 4: return m>=351; // Kirby's first ten are aerial jumps
        case 7: return m==344 || (m>=348 && m<=360); // Sheik
        case 9: return m>=344 && m<=368 && m!=352 && m!=353; // Peach
        case 14: return m>=346 && m<=368; // Yoshi
        case 15: return m>=346 && m<=372; // Puff
        case 19: return m<=354; // Zelda
        case 20: return m==341 || (m>=344 && m<=361); // Young Link
        case 24: return m<=380 && (m<350 || m>352); // Game & Watch
        default: return m<=375;
        }
    }

    bool threatens(unsigned from,unsigned to) const {
        if (!live(from)) return false;
        const auto& a=posts[from];
        const auto m=a.motion;
        // Like the host's pc_is_attack, exclude landing lag and already
        // connected grabs. Character actions are a proxy, not hitbox data.
        if (!((m>=0x2c && m<=0x45) || m==0xd4 || m==0xd6 || special(a))) return false;
        return (posts[to].num[0]-a.num[0])*a.num[2]>0 &&
               std::abs(posts[to].num[1]-a.num[1])<=10 && distance(from,to)<=16*16;
    }

    bool vulnerable(unsigned i) const {
        const auto& f=posts[i];
        return f.num[8] && (f.num[1]<0 || f.num[3]>=100 || helpless(f.motion));
    }

    static constexpr float reach=12*12;
    bool splittable(unsigned slot,unsigned marked,unsigned other) const {
        return !posts[slot].num[8] && onstage(slot) && live(other) && distance(slot,marked)>reach &&
               !threatens(marked,slot) && !vulnerable(marked) &&
               distance(slot,other)*16<=distance(slot,marked)*25;
    }

    unsigned nearest(unsigned slot) const {
        const unsigned first=slot<2?2:0;
        if (!live(first)) return live(first+1) ? first+1 : 4;
        return live(first+1) && distance(slot,first+1)<distance(slot,first) ? first+1 : first;
    }

    unsigned pressure(unsigned ally,unsigned closest) const {
        return !threatens(closest,ally) && threatens(closest^1,ally) ? closest^1 : closest;
    }

    unsigned opponent(unsigned slot,unsigned target,bool solo=false,
                      PartnerTactic tactic=PartnerTactic::Split) const {
        const unsigned best=nearest(slot);
        if (best==4 || !live(best^1)) return best;
        const auto& self=posts[slot];
        // Normal jumps/falls over the floor can react. Never break a
        // recovery, tumble or special to look at a different opponent.
        if (!can_react(slot))
            return live(target) ? target : best;
        if (threatens(best,slot)) return best;
        if (threatens(best^1,slot)) return best^1;
        const unsigned ally=slot^1;
        if (solo && live(ally)) {
            const unsigned closest=nearest(ally);
            const auto m=posts[ally].motion;
            // Replay flag x221C_b6 also catches hitstun outside Damage*.
            const bool hurt=(posts[ally].flags[3]&2) || m==0x26 || (m>=0x4b && m<=0x5b);
            if ((captured(m) || hurt) && distance(ally,closest)<=16*16) {
                // A grabber can stand behind a closer bystander.
                if (captured(m)) {
                    if (!holding(posts[closest].motion) && holding(posts[closest^1].motion) &&
                        distance(ally,closest^1)<=16*16) return closest^1;
                    return closest;
                }
                return pressure(ally,closest);
            }
            if (tactic==PartnerTactic::Focus) return closest;
            if (tactic==PartnerTactic::Protect) return pressure(ally,closest);
        }
        if (solo && tactic==PartnerTactic::Safe) {
            if (onstage(best)!=onstage(best^1)) return onstage(best) ? best : best^1;
            if (self.num[3]>=100) return best;
        }
        // Retain the incumbent until another rival closes to under 2/3.
        if (live(target) && (self.num[8] || vulnerable(target) ||
            distance(slot,target)*(4.f/9.f)<=distance(slot,best))) return target;
        if (!solo && !live(ally) && splittable(slot,best,best^1) &&
            vulnerable(best^1)) return best^1;
        if (solo && live(ally) && splittable(slot,best,best^1) &&
            distance(ally,best)<=reach && distance(ally,best^1)>distance(slot,best^1))
            return best^1;
        return best;
    }

    // In Safe, don't run off the same side as the last recovery target.
    // Only brake ordinary ground movement, never a move, DI or recovery.
    void avoid_chase(unsigned slot,unsigned target,MuGhostAct& act) const {
        const auto& me=posts[slot];
        const float x=me.num[0];
        if (!edge() || !onstage(slot) || me.num[8] || me.motion<14 || me.motion>22 ||
            onstage(target) || x*posts[target].num[0]<=0 || x*act.lx<=0) return;
        if ((act.buttons&0xf70) || act.l>0 || act.r>0 || std::abs(act.ly)>=.3f ||
            std::max(std::abs(act.cx),std::abs(act.cy))>=.5f) return;
        if (std::abs(x)>=edge()-(me.num[3]>=100 ? 14 : 8)) act.lx=0;
    }

    void guard_friendly_fire(unsigned slot,bool enabled,MuGhostAct& act,unsigned ally=4) const {
        if (ally==4) ally=slot^1;
        if (!enabled || !live(slot) || !live(ally) || !can_react(slot)) return;
        const auto& me=posts[slot];
        const auto& mate=posts[ally];
        const float ahead=(mate.num[0]-me.num[0])*me.num[2];
        const float dy=mate.num[1]-me.num[1];
        if (!(ahead>0)) return;
        const bool close=ahead<=14 && std::abs(dy)<=8;
        const bool ledge=mate.motion==0xfc || mate.motion==0xfd ||
            (mate.num[8] && (mate.num[1]<0 || (edge() && std::abs(mate.num[0])>=edge()) ||
                             (edge() && helpless(mate.motion) && std::abs(mate.num[0])>=edge()-6)));
        if (!close && !(ledge && ahead<=24 && dy>=-18 && dy<=8)) return;

        act.buttons&=~0x110u; // A and Z. Keep triggers, jumps and policy flags.
        if (!(act.ly>=.5f && act.ly>=std::abs(act.lx))) act.buttons&=~0x200u;
        if (std::max(std::abs(act.cx),std::abs(act.cy))>=.5f) act.cx=act.cy=0;
    }

    void apply(MuGhostObs& obs,unsigned target) const {
        obs.opp=posts[target];
        obs.opp_nana=obs.opp.kind==10 && (followers & (1u<<target));
        obs.opp_nana_f=obs.opp_nana ? nana[target] : MuGhostFighter{};
    }
};

inline bool boss_seat(const campaign::Encounter& fight,unsigned slot,bool swapped,bool finale,bool enraged) {
    if (slot<2 || slot>=4 || fight.boss_mode==campaign::BossMode::off) return false;
    const unsigned index=(slot-2)^unsigned(swapped);
    return fight.pilot(fight.opponents[index]) &&
        (fight.boss_mode==campaign::BossMode::all || finale || enraged || (fight.captain && index==0));
}

// Frame starts replace whole predictions, even when a corrected frame
// omits a fighter. Both assignments derive from the same prior frame,
// independently of which client owns the pad or skips a poll for time sync.
class Rivals {
    struct Frame : FighterFrame {
        unsigned target[2]{4,4};
        void assign(const Frame& previous,unsigned trained) {
            for (unsigned i=0;i<2;++i) {
                const unsigned prior=previous.frame==frame-1 ? previous.target[i] : 4;
                target[i]=live(i+2) ? opponent(i+2,prior) : 4;
            }
            const unsigned marked=target[0], other=marked^1;
            if (marked>=2 || target[1]!=marked || !live(other)) return;
            // A regular CPU cannot be told to cover the spare lane.
            const bool a=(trained&1) && splittable(2,marked,other);
            const bool b=(trained&2) && splittable(3,marked,other);
            if (!a && !b) return;
            // Leave the better positioned defender on the close player.
            // On equal travel costs give P3 the vulnerable recovery.
            const float cost2=distance(2,other)-distance(2,marked);
            const float cost3=distance(3,other)-distance(3,marked);
            const bool guard=cost2==cost3 && vulnerable(other) && !vulnerable(marked);
            target[a && (!b || cost2<cost3 || guard) ? 0 : 1]=other;
        }
    };
    Frame history[16]{}; // prediction window, predecessor and current frame
    Frame& at(int frame) { return history[unsigned(frame)%std::size(history)]; }
public:
    unsigned stage=31;
    bool solo=false;
    unsigned enemies=2;
    unsigned trained=3; // bit 0 for P3, bit 1 for P4
    void begin_frame(int frame) {
        auto& current=at(frame);
        current=Frame{};
        current.frame=frame;
        current.stage=stage;
    }
    void observe(const uint8_t* p,uint32_t size) {
        if (size<76) return;
        const int frame=int32_t(u32(p));
        if (frame < -123) return;
        auto& current=at(frame);
        if (current.frame!=frame) return;
        current.observe(p,size);
        if (!p[5]) current.assign(at(frame-1),trained);
    }
    void guard(const MuGhostObs& obs,bool enabled,MuGhostAct& act) {
        if (!enabled || obs.slot<2 || obs.slot>=4 || obs.match_frame<=-123) return;
        const auto& f=at(obs.match_frame-1);
        if (f.frame!=obs.match_frame-1 || enemies==1) return;
        f.guard_friendly_fire(obs.slot,enabled,act);
        if (enemies==3) f.guard_friendly_fire(obs.slot,enabled,act,1);
    }
    unsigned apply(MuGhostObs& obs) {
        if (obs.slot<2 || obs.slot>=4 || obs.match_frame<=-123) return 4;
        const auto& f=at(obs.match_frame-1);
        if (f.frame!=obs.match_frame-1) return 4;
        const unsigned target=solo ? (f.live(0) ? 0u : 4u) : f.target[obs.slot-2];
        if (target<2) f.apply(obs,target);
        return target;
    }
};

// In Solo the hidden local client owns P2. Its normal pad can run a policy
// even when each machine is already running an extra pad for a trained rival.
// Both the replay hook and the pad poll run on that client's game thread.
class Partner : private FighterFrame {
    const campaign::Pilot* pilot=nullptr;
    unsigned slot=0, target=4;
    int sampled=-124;
    bool restart=true;
    // Item events normally arrive just before this frame's fighter events.
    // Their own frame must never start a poll or advance the fighter clock.
    int item_frame=-124;
    unsigned item_count=0;
    MuGhostItem items[MU_GHOST_ITEMS]{};
    host::PadState held{};

public:
    void begin(unsigned seat,const campaign::Pilot& model,unsigned arena) {
        *this={};
        slot=seat; pilot=&model; stage=arena;
    }
    void observe_item(const uint8_t* p,uint32_t size) {
        if (!pilot || size<37) return;
        const auto now=int32_t(u32(p));
        if (now<=sampled || now<frame || now<item_frame) return;
        if (now!=item_frame) { item_frame=now; item_count=0; }
        if (item_count>=MU_GHOST_ITEMS) return;
        const auto x=real32(p+19), y=real32(p+23);
        if (!std::isfinite(x) || !std::isfinite(y)) return;
        items[item_count++]={uint16_t(p[4]*256+p[5]),p[6],1,u32(p+33),x,y};
    }
    void observe(const uint8_t* p,uint32_t size) {
        if (!pilot || size<76 || p[4]>=4) return;
        const auto now=int32_t(u32(p));
        if (now<=sampled || now<frame) return;
        if (now!=frame) { frame=now; seen=followers=0; }
        FighterFrame::observe(p,size);
    }

    template<class Model> host::PadState pad(Model act,bool friendly_fire=false,
                                             PartnerTactic tactic=PartnerTactic::Split) {
        if (sampled==frame) return held;
        sampled=frame;
        held={};
        if (!pilot || !(seen & (1u<<slot)) || posts[slot].num[5]<=0 ||
            (posts[slot].kind!=pilot->character &&
             !campaign::transformed_sheik(pilot->controller,posts[slot].kind))) return held;
        target=opponent(slot,target,true,tactic);
        if (target>=4) return held;
        MuGhostObs obs{};
        obs.version=MU_GHOST_VERSION;
        obs.pro=pilot->controller;
        obs.slot=slot;
        obs.stage=stage;
        obs.frame=unsigned(frame)+124;
        obs.match_frame=frame+1;
        obs.self=posts[slot];
        apply(obs,target);
        if (item_frame==frame) {
            obs.item_count=item_count;
            std::copy_n(items,item_count,obs.items);
        }
        obs.reset=restart;
        MuGhostAct a{};
        if (!act(obs,a)) return held;
        if (tactic==PartnerTactic::Safe) avoid_chase(slot,target,a);
        // The fallback's down-B returns Zelda to the trained fighter.
        if (!campaign::transformed_sheik(obs.pro,obs.self.kind))
            guard_friendly_fire(slot,friendly_fire,a);
        restart=false;
        auto axis=[](float x){return std::lround(std::clamp(x*80.f,-127.f,127.f));};
        auto trigger=[](float x){return std::lround(std::clamp(x*140.f,0.f,255.f));};
        held.button=a.buttons & 0x0f7f; // Game buttons only, no Start or policy flags.
        held.stick_x=axis(a.lx); held.stick_y=axis(a.ly);
        held.sub_x=axis(a.cx); held.sub_y=axis(a.cy);
        held.trig_l=trigger(a.l); held.trig_r=trigger(a.r);
        return held;
    }
};
}

#pragma once
#include "host.h"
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
    unsigned seen=0, followers=0;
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
        const float dx=posts[a].num[0]-posts[b].num[0];
        const float dy=posts[a].num[1]-posts[b].num[1];
        return dx*dx+dy*dy;
    }

    static constexpr float reach=12*12;
    bool splittable(unsigned slot,unsigned marked,unsigned other) const {
        return !posts[slot].num[8] && live(other) && distance(slot,marked)>reach &&
               distance(slot,other)*16<=distance(slot,marked)*25;
    }

    bool vulnerable(unsigned i) const {
        return posts[i].num[8] && (posts[i].num[1]<0 || posts[i].num[3]>=100);
    }

    unsigned opponent(unsigned slot,unsigned target,bool solo=false) const {
        unsigned best=4;
        const unsigned first=slot<2?2:0;
        for (unsigned i=first;i<first+2;++i)
            if (live(i) && (best==4 || distance(slot,i)<distance(slot,best))) best=i;
        if (best==4) return best;
        // Airborne recovery locks the target. On the ground the challenger
        // must get closer than two thirds of the incumbent's distance.
        if (live(target) && (posts[slot].num[8] ||
            distance(slot,target)*(4.f/9.f)<=distance(slot,best))) return target;
        if (!solo && !live(slot^1) && splittable(slot,best,best^1) &&
            vulnerable(best^1) && !vulnerable(best)) return best^1;
        if (solo && live(slot^1) && splittable(slot,best,best^1) &&
            distance(slot^1,best)<=reach && distance(slot^1,best^1)>distance(slot,best^1))
            return best^1;
        return best;
    }

    void apply(MuGhostObs& obs,unsigned target) const {
        obs.opp=posts[target];
        obs.opp_nana=obs.opp.kind==10 && (followers & (1u<<target));
        obs.opp_nana_f=obs.opp_nana ? nana[target] : MuGhostFighter{};
    }
};

inline bool boss_seat(const campaign::Encounter& fight,unsigned slot,bool swapped,bool finale,bool enraged) {
    if (slot<2 || slot>=4) return false;
    const unsigned index=(slot-2)^unsigned(swapped);
    return fight.pilot(fight.opponents[index]) && (finale || enraged || (fight.captain && index==0));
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
    unsigned trained=3; // bit 0 for P3, bit 1 for P4
    void begin_frame(int frame) {
        auto& current=at(frame);
        current=Frame{};
        current.frame=frame;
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
    unsigned apply(MuGhostObs& obs) {
        if (obs.slot<2 || obs.slot>=4 || obs.match_frame<=-123) return 4;
        const auto& f=at(obs.match_frame-1);
        if (f.frame!=obs.match_frame-1) return 4;
        const unsigned target=f.target[obs.slot-2];
        if (target<2) f.apply(obs,target);
        return target;
    }
};

// In Solo the hidden local client owns P2. Its normal pad can run a policy
// even when each machine is already running an extra pad for a trained rival.
// Both the replay hook and the pad poll run on that client's game thread.
class Partner : private FighterFrame {
    const campaign::Pilot* pilot=nullptr;
    unsigned slot=0, stage=0, target=4;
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

    template<class Model> host::PadState pad(Model act) {
        if (sampled==frame) return held;
        sampled=frame;
        held={};
        if (!pilot || !(seen & (1u<<slot)) || posts[slot].num[5]<=0 ||
            (posts[slot].kind!=pilot->character &&
             !campaign::transformed_sheik(pilot->controller,posts[slot].kind))) return held;
        target=opponent(slot,target,true);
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

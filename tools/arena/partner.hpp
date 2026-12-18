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

// In Solo the hidden local client owns P2. Its normal pad can run a policy
// even when each machine is already running an extra pad for a trained rival.
// Both the replay hook and the pad poll run on that client's game thread.
class Partner {
    const campaign::Pilot* pilot=nullptr;
    unsigned slot=0, stage=0, seen=0, followers=0, target=4;
    int frame=-124, sampled=-124;
    bool restart=true;
    MuGhostFighter posts[4]{}, nana[4]{};
    // Item events normally arrive just before this frame's fighter events.
    // Their own frame must never start a poll or advance the fighter clock.
    int item_frame=-124;
    unsigned item_count=0;
    MuGhostItem items[MU_GHOST_ITEMS]{};
    host::PadState held{};

    unsigned opponent() const {
        // Keep a live target through a crossover. Switch if the other rival
        // closes to under two thirds of its distance, as the native seat does.
        float distance[4]{};
        unsigned best=4;
        bool still_live=false;
        for (unsigned i=2;i<4;++i) {
            if (!(seen & (1u<<i)) || posts[i].num[5]<=0 || posts[i].motion<=11) continue;
            if (i==target) still_live=true;
            const float dx=posts[i].num[0]-posts[slot].num[0];
            const float dy=posts[i].num[1]-posts[slot].num[1];
            distance[i]=dx*dx+dy*dy;
            if (best==4 || distance[i]<distance[best]) best=i;
        }
        // Keep the same observation history while jumping or recovering.
        // A KO still releases the previous target.
        if (still_live && (posts[slot].num[8] || distance[target]*(4.f/9.f)<=distance[best]))
            return target;
        // When acquiring a target from the ground, cover the other lane
        // if P1 is already in reach of our nearest rival. Do not abandon
        // close defence or travel over 25% farther for a better pairing.
        if (best<4 && !posts[slot].num[8] && (seen & 1) && posts[0].num[5]>0 &&
            posts[0].motion>11 && distance[best]>12*12) {
            const unsigned other=5-best;
            const auto from_player=[&](unsigned i) {
                const float dx=posts[i].num[0]-posts[0].num[0];
                const float dy=posts[i].num[1]-posts[0].num[1];
                return dx*dx+dy*dy;
            };
            if (distance[other]>0 && distance[other]*16<=distance[best]*25 &&
                from_player(best)<=12*12 && from_player(other)>distance[other])
                return other;
        }
        return best;
    }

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
        const auto port=p[4];
        const bool follower=p[5]!=0;
        // A Nana is part of a rival's observation, never a target of her own.
        if (follower && (port<2 || p[6]!=11)) return;
        const auto now=int32_t(u32(p));
        if (now<=sampled || now<frame) return;
        if (now!=frame) { frame=now; seen=followers=0; }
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

    template<class Model> host::PadState pad(Model act) {
        if (sampled==frame) return held;
        sampled=frame;
        held={};
        if (!pilot || !(seen & (1u<<slot)) || posts[slot].num[5]<=0 ||
            (posts[slot].kind!=pilot->character &&
             !campaign::transformed_sheik(pilot->controller,posts[slot].kind))) return held;
        target=opponent();
        if (target>=4) return held;
        MuGhostObs obs{};
        obs.version=MU_GHOST_VERSION;
        obs.pro=pilot->controller;
        obs.slot=slot;
        obs.stage=stage;
        obs.frame=unsigned(frame)+124;
        obs.match_frame=frame+1;
        obs.self=posts[slot];
        obs.opp=posts[target];
        if (followers & (1u<<target)) {
            obs.opp_nana=1;
            obs.opp_nana_f=nana[target];
        }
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

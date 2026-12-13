#pragma once
#include "canvas.hpp"
#include "field_preview.hpp"

namespace local_play::art {
inline void trail_symbol(Canvas& c,float x,float y,bool trial,ImU32 tone) {
    c.d->AddCircleFilled(c.pt(x,y),29*c.scale,ink,40);
    c.d->AddCircle(c.pt(x,y),29*c.scale,tone,40,2*c.scale);
    if (trial) {
        c.tri(x-21,y+12,x-7,y-10,x+6,y+12,tone);
        c.tri(x-7,y+12,x+6,y-16,x+21,y+12,tone);
        c.tri(x-4,y+12,x+6,y-8,x+16,y+12,ink);
        c.glint(x-10,y-14,6,white);
    } else {
        for (int i=0;i<3;++i) {
            const float w=18-3*i;
            c.d->AddEllipse(c.pt(x,y+6+i*5),{w*c.scale,3*c.scale},tone,0,28,c.scale*1.8f);
        }
        c.tri(x,y-19,x+7,y-4,x-7,y-4,tone);
        c.d->AddCircleFilled(c.pt(x,y-5),7*c.scale,tone,24);
        c.glint(x-3,y-6,4,white);
    }
}

inline bool highlighted(const Panel& p, unsigned option) {
    return p.selection[0]==option || p.selection[1]==option;
}
inline void votes(Canvas& c,const View& v,bool cpu,unsigned option,float x,float y,float width) {
    const auto& p=v.panel;
    const float w=std::min(188.f,(width-38)/2);
    for (unsigned i=0;i<(cpu?1u:2u);++i) {
        if (p.selection[i]!=option) continue;
        const float cx=cpu?x:x+(i?1:-1)*(w+10)*.5f;
        const bool lock=p.locked[i];
        c.box(cx-w/2,y-16,w,32,accent[i],7);
        if (!lock) c.box(cx-w/2+2,y-14,w-4,28,ink,6);
        c.label(cx,y,20,lock?ink:accent[i],std::string(i?"P2":"P1")+(lock?"    READY":"    PICK"),true,w-10);
    }
}

inline void fork_card(Canvas& c,const View& v,bool cpu,unsigned side,float x) {
    const auto& p=v.panel;
    const bool focus=highlighted(p,side);
    const auto tone=side?accent[1]:accent[0];
    const auto& f=side?v.journey.alternative[v.encounter]:v.upcoming;
    const FieldPreview field(f,false);
    const bool adventure=v.classic->mode==Mode::adventure;
    const std::string name=adventure?(side?"TRIAL":"SPRING"):(side?"EVENT":"SHOP");
    const float y=focus ? 175 : 183;
    const ImU32 muted=IM_COL32(100,99,151,222);
    c.box(x-279,y+7,558,362,IM_COL32(15,12,34,115),18);
    c.box(x-279,y,558,362,focus?tone:muted,18);
    c.box(x-276,y+3,552,356,IM_COL32(14,15,42,255),16);
    c.box(x-268,y+10,536,75,side?IM_COL32(81,34,75,255):IM_COL32(13,60,78,255),10);
    trail_symbol(c,x-195,y+48,side,tone);
    c.label(x,y+48,46,tone,name);
    c.label(x,y+117,31,white,field.opponent[0]+"  +  "+field.opponent[1],true,507);
    c.label(x,y+157,25,dim,std::string(f.name)+"     /     CPU LV "+std::to_string(f.level),true,515);
    c.line(x-235,y+187,x+235,y+187,muted);
    if (adventure && !side) {
        c.label(x,y+219,27,gold,"Recover up to "+std::to_string(Journey::spring)+"% each now");
        auto preview=[&](unsigned i) {
            const auto d=v.damage[i];
            return std::string(i?"P2    ":"P1    ")+std::to_string(d)+"%  to  "+std::to_string(d-std::min(d,Journey::spring))+"%";
        };
        c.label(x,y+262,23,white,preview(0)+"        "+preview(1),false,498);
    } else {
        const bool goal=f.challenge!=Challenge::none;
        const std::string prize=goal ? std::string(field.bonus.title)+"     +1 HEART" : "Win the fight for +1 Heart";
        c.label(x,y+219,27,gold,prize,true,493);
        c.label(x,y+262,23,white,goal ? field.bonus.first+" "+field.bonus.second :
                "No extra goal required",false,507);
    }
    votes(c,v,cpu,side,x,y+319,550);
}

inline void decision_prompt(Canvas& c,const View& v,bool cpu) {
    const auto& p=v.panel;
    const bool split=p.selection[0]!=p.selection[1];
    const auto notice=cpu?"Your CPU partner follows your choice." :
        p.both() ? "Checking team choice..." :
        p.locked[0] ? "P1 ready. Waiting for P2." : p.locked[1] ? "P2 ready. Waiting for P1." :
        split ? "Different picks. Choose the same option." :
        v.revote ? "Votes split last time. Picks now match. Confirm together." :
                   "Picks match. Both players confirm.";
    c.label(640,589,26,split ? gold:white,notice,false,1100);
    auto prompt=[&](unsigned seat) {
        const bool pad=v.inputs[seat].pad;
        const bool p2keys=seat && v.seat<0;
        const auto keys=pad?"STICK    MOVE      A    CONFIRM" :
                        p2keys?"LEFT / RIGHT    MOVE      J    CONFIRM":"A / D    MOVE      F    CONFIRM";
        const float x=cpu || v.seat>=0 ? 640 : seat ? 940 : 340;
        c.label(x,656,23,accent[seat],std::string(seat?"P2     ":"P1     ")+keys,true,552);
    };
    if (v.seat>=0) prompt(unsigned(v.seat));
    else {
        prompt(0);
        if (!cpu) prompt(1);
    }
}

inline void draw_decision(Canvas& c,const View& v,bool cpu) {
    const auto n=v.encounter+1;
    c.label(640,37,20,gold,v.campaign_title()+"    /    FIGHT "+std::to_string(n)+" OF "+std::to_string(v.total));
    c.label(194,54,20,dim,"P1   "+std::to_string(v.damage[0])+"%     P2   "+std::to_string(v.damage[1])+"%");
    c.label(1086,54,20,dim,std::to_string(v.hearts)+(v.hearts==1?" HEART":" HEARTS"));
    c.label(640,94,57,ink,"Choose your path");
    c.label(640,90,57,white,"Choose your path");
    for (int i=0;i<2;++i) {
        const float x=i?940:340;
        const bool focus=highlighted(v.panel,i);
        const auto tone=focus?accent[i]:IM_COL32(133,123,170,200);
        c.line(640,140,x,140,tone,3);
        c.line(x,140,x,184,tone,3);
        if (focus) c.glint(640+(x-640)*std::fmod(.75f*c.time,1.f),140,8,white);
        fork_card(c,v,cpu,i,x);
    }
    c.glint(640,140,13,gold);
    decision_prompt(c,v,cpu);
}
}

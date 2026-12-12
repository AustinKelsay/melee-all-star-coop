#pragma once
#include "route_map.hpp"

namespace local_play::art {

inline std::string guide_prompt(const View& v, bool cpu, bool scout=false) {
    const auto key=scout ? shield_key : guide_key;
    if (v.seat>=0) return key(v,unsigned(v.seat));
    const auto a=key(v,0), b=key(v,1);
    return cpu || v.inputs[1].remote || a==b ? a : a+" / "+b;
}

// Bit order belongs to the local records report. No career data is sent to a peer.
inline constexpr struct { const char* title; const char* first; const char* second; } medals[]={
        {"Teamwork", "Earn a bonus Heart", "from a fight goal."},
        {"First clear", "Win the last fight", "of a Classic Run."},
        {"Comeback", "Use a continue", "and win the Run."},
        {"Last Heart", "Win the finale", "with zero Hearts."},
        {"Clean Sweep", "Opt in. Both survive", "every fight."},
        {"Double Act", "Earn two Doubles", "Hearts in one Run."}
    };
static_assert((1u<<std::size(medals))-1==Awards::all);

inline std::string rest_trophy(const View& v) {
    if (!v.awards) return {};
    const auto fresh=v.awards->fresh();
    if (fresh & Awards::double_act) return medals[5].title;
    if (fresh & 1) return medals[0].title;
    return {};
}
inline std::string new_medals(unsigned mask) {
    std::string text;
    for (unsigned i=0;i<std::size(medals);++i) if (mask & (1u<<i)) {
        if (!text.empty()) text+="     /     ";
        text+=medals[i].title;
    }
    return text;
}

inline void draw_gallery(Canvas& c, const View& v) {
    const auto& record=v.awards;
    const unsigned mask=record ? record->earned() : 0;
    unsigned count=0;
    for (unsigned n=mask;n;n>>=1) count+=n&1;
    c.label(640,56,55,white,"Trophy Room");
    unsigned clears=0;
    for (auto finale : {Finale::elite, Finale::encore, Finale::boss}) {
        const float x=62+390*unsigned(finale);
        const bool won=record && record->cleared(finale);
        clears+=won;
        c.box(x,144,368,70,IM_COL32(13,14,39,228),16);
        c.d->AddCircle(c.pt(x+37,179),17*c.scale,won?gold:dim,32,2*c.scale);
        if (won) c.glint(x+37,179,12,gold);
        c.label(x+130,179,26,won?gold:white,finale_name(finale),true,145);
        const auto rule=finale==Finale::elite ? "1 + 1 stocks" :
                        finale==Finale::encore ? "2 + 1 stocks" : "2 + 2 stocks";
        c.label(x+282,179,20,won?gold:dim,won?"CLEARED":rule,true,145);
    }
    c.label(640,111,22,dim,record ? std::to_string(count)+" of "+std::to_string(std::size(medals))+
            " medals     /     "+std::to_string(clears)+" of 3 finales cleared on this computer" :
            v.seat==1 ? "Guest view    /    Career records stay on the host computer" :
            "Preview    /    No career record loaded",false);
    for (unsigned i=0;i<std::size(medals);++i) {
        const auto& medal=medals[i];
        const float x=128+390*(i%3), y=308+175*(i/3);
        const bool won=mask & (1u<<i);
        const auto tone=won?gold:dim;
        const auto edge=won ? IM_COL32(235,167,77,255) : IM_COL32(126,120,172,205);
        c.box(x-66,y-70,368,154,IM_COL32(13,14,39,228),19);
        c.box(x+70,y-70,96,4,edge,2);
        for (int side : {-1,1}) {
            c.tri(x+side*6,y+22,x+side*31,y+14,x+side*36,y+63,won?accent[1]:edge);
            c.tri(x+side*5,y+21,x+side*36,y+63,x+side*9,y+52,won?accent[1]:edge);
        }
        c.d->AddCircleFilled(c.pt(x,y),44*c.scale,edge,48);
        c.d->AddCircleFilled(c.pt(x,y),39*c.scale,won?gold:ink,48);
        if (won) {
            c.glint(x,y,24,ink);
            c.glint(x+36,y-27,10+3*std::sin(c.time*2+i),white);
        } else {
            c.d->PathArcTo(c.pt(x,y-4),10*c.scale,3.14159f,6.28318f,20);
            c.d->PathStroke(tone,0,4*c.scale);
            c.box(x-15,y-4,30,22,tone,5);
            c.d->AddCircleFilled(c.pt(x,y+6),3*c.scale,ink,12);
        }
        c.label(x+174,y-29,30,won?gold:white,medal.title,true,235);
        c.label(x+174,y+13,21,dim,medal.first,false,235);
        c.label(x+174,y+41,21,dim,medal.second,false,235);
    }
    if (record) {
        const auto key=v.inputs[v.gallery.owner].pad ? "X" : v.gallery.owner?"L":"H";
        const auto prompt=!(mask&3) ? std::string("Teamwork unlocks Aurora     /     First clear unlocks Sunrise") :
            !std::getenv("COOP_SKY") ? "Sky setting unavailable" :
            v.sky.error ? "Could not save sky" :
            std::string(key)+"    Change sky       /       "+v.sky.name()+
            (!(mask&2) ? "       /       First clear unlocks Sunrise" : !(mask&1) ? "       /       Teamwork unlocks Aurora" : "");
        c.label(640,608,22,gold,prompt);
    }
    c.label(640,658,22,accent[v.gallery.owner],"Release "+guide_key(v,v.gallery.owner)+" to return to fighter select",false);
}
}

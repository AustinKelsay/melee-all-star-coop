#pragma once
#include "route_map.hpp"
#include "medal_text.hpp"

namespace local_play::art {

inline std::string guide_prompt(const View& v, bool cpu, bool scout=false) {
    const auto key=scout ? shield_key : guide_key;
    if (v.seat>=0) return key(v,unsigned(v.seat));
    const auto a=key(v,0), b=key(v,1);
    return cpu || v.inputs[1].remote || a==b ? a : a+" / "+b;
}

inline std::string rest_trophy(const View& v) {
    if (!v.awards) return {};
    const auto fresh=v.awards->fresh();
    if (fresh & Awards::double_act) return medals[5].title;
    if (fresh & 1) return medals[0].title;
    return {};
}
inline void draw_medals(Canvas& c, const View& v) {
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
        c.plate(x,144,368,70,won?gold:silver);
        c.d->AddCircle(c.pt(x+37,179),17*c.scale,won?gold:dim,32,2*c.scale);
        if (won) c.glint(x+37,179,12,gold);
        c.label(x+130,179,26,won?gold:white,v.true_solo() && finale==Finale::boss?"Boss":finale_name(finale),true,145);
        const auto rule=v.true_solo() ? (v.classic->solo_format==SoloFormat::outnumbered?"1 + 1 + 1 stocks":finale==Finale::elite?"2 stocks":"3 stocks") : finale==Finale::elite ? "1 + 1 stocks" :
                        finale==Finale::encore ? "2 + 1 stocks" : "2 + 2 stocks";
        c.label(x+282,179,20,won?gold:dim,won?"CLEARED":rule,true,145);
    }
    c.label(640,111,22,dim,record ? std::to_string(count)+" of "+std::to_string(std::size(medals))+
            " medals     /     "+std::to_string(clears)+" of 3 finales cleared on this computer" :
            "Preview    /    No career record loaded",false);
    for (unsigned i=0;i<std::size(medals);++i) {
        const auto& medal=medals[i];
        const float x=120+390*(i%3), y=274+114*(i/3);
        const bool won=mask & medal_bits[i];
        const auto tone=won?gold:dim;
        const auto edge=won ? IM_COL32(235,167,77,255) : IM_COL32(126,120,172,205);
        c.panel(x-58,y-53,368,108,edge);
        c.box(x+72,y-53,96,4,edge,2);
        for (int side : {-1,1}) {
            c.tri(x+side*6,y+22,x+side*31,y+14,x+side*36,y+49,won?accent[1]:edge);
            c.tri(x+side*5,y+21,x+side*36,y+49,x+side*9,y+43,won?accent[1]:edge);
        }
        c.d->AddCircleFilled(c.pt(x,y),35*c.scale,edge,48);
        c.d->AddCircleFilled(c.pt(x,y),31*c.scale,won?gold:ink,48);
        if (won) {
            c.glint(x,y,24,ink);
            c.glint(x+27,y-23,10+3*std::sin(c.time*2+i),white);
        } else {
            c.d->PathArcTo(c.pt(x,y-4),10*c.scale,3.14159f,6.28318f,20);
            c.d->PathStroke(tone,0,4*c.scale);
            c.box(x-15,y-4,30,22,tone,5);
            c.d->AddCircleFilled(c.pt(x,y+6),3*c.scale,ink,12);
        }
        c.label(x+161,y-27,27,won?gold:white,medal.title,true,182);
        c.label(x+161,y+7,19,dim,v.true_solo() && i==4?"Opt in. Survive":medal.first,false,182);
        c.label(x+161,y+32,19,dim,medal.second,false,182);
    }
    if (record) {
        const auto key=team_key(v,v.gallery.owner);
        std::string hints;
        unsigned available=1;
        auto hint=[&](Sky::Look look,const char* rule) {
            if (Sky::unlocked(look,*record)) { ++available; return; }
            if (!hints.empty()) hints+="    /    ";
            hints+=std::string(Sky::names[look])+"  ·  "+rule;
        };
        hint(Sky::aurora,"Teamwork");
        hint(Sky::sunrise,"First clear");
        hint(Sky::eclipse,"Clear Boss Duo");
        hint(Sky::golden_zenith,"Clean Sweep or clear with 5 fighters");
        hint(Sky::meteor,"Clear all 3 finales");
        std::string prompt=std::string("Sky    /    ")+v.sky.name();
        if (v.sky.error) prompt+="      /      Could not save sky";
        else if (available>1) prompt+=!room_options().sky ? "      /      Sky setting unavailable" :
            "      /      "+std::string(key)+"   Change sky";
        c.label(640,hints.empty()?598:585,22,gold,prompt);
        c.label(640,612,19,white,hints,false,1170);
    }
}

inline void draw_wall(Canvas& c, const View& v, unsigned mask, unsigned count) {
    static_assert(std::size(names)==Awards::fighter_count);
    const bool complete=count==std::size(names);
    c.label(640,48,50,complete?gold:white,"Fighter Clear Wall");
    const auto progress=std::to_string(count)+" / 26 FIGHTERS CLEARED";
    c.label(640,99,26,gold,v.awards ? progress+(complete?"     /     WALL COMPLETE!":"     /     All campaigns count, as host or guest") :
            "Preview    /    No career record loaded");
    // One segment per fighter. Match the character selector's centered last row.
    for (unsigned i=0;i<std::size(names);++i) {
        c.chip(109+41*i,125,37,10,i<count?gold:steel);
        const float x=640+166*(int(column(i))-3), y=206+112*(i/7);
        const bool won=mask & (1u<<i);
        c.box(x-78,y-50,156,100,won?gold:steel,10);
        c.box(x-75,y-47,150,94,won?IM_COL32(82,54,24,255):ink,8);
        c.stock(x,y-13,50,i);
        if (won) {
            c.glint(x-52,y-26,10+2*std::sin(c.time*3+i),gold);
            c.d->AddCircleFilled(c.pt(x+53,y-26),14*c.scale,gold,24);
            c.line(x+46,y-26,x+51,y-21,ink,4);
            c.line(x+51,y-21,x+60,y-32,ink,4);
        }
        const auto name=i==0?"Falcon":i==1?"DK":i==3?"Mr. G&W":i==14?"Climbers":names[i];
        c.label(x,y+29,23,won?gold:dim,name,true,141);
    }
}

inline void draw_gallery(Canvas& c, const View& v) {
    const auto owner=v.gallery.owner;
    const unsigned mask=v.awards?v.awards->fighter_clears:0;
    unsigned count=0;
    for (auto n=mask;n;n>>=1) count+=n&1;
    if (v.gallery.wall) draw_wall(c,v,mask,count);
    else draw_medals(c,v);
    const std::string keys=v.inputs[owner].pad ? "LEFT / RIGHT   or   L / R" :
                           owner && v.seat<0 ? "LEFT / RIGHT   or   U" : "A / D   or   R";
    const auto next=v.gallery.wall ? "MEDALS & FINALES" :
        "CLEAR WALL"+(v.awards ? "   ("+std::to_string(count)+" / 26)" : std::string{});
    c.chip(230,632,820,40,ink);
    c.label(640,652,23,accent[0],keys+"      /      "+next,true,775);
    c.label(640,694,21,white,"Release "+guide_key(v,owner)+" to return to fighter select",false);
}
}

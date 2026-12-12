#pragma once
#include "gallery.hpp"
#include "field_preview.hpp"
#include "sweep_prompt.hpp"

namespace local_play::art {
inline void fighter_grid(Canvas& c,const View& v,bool cpu,bool editable) {
    const auto& p=v.panel;
    const auto& r=*v.classic;
    const bool pair=v.seat>=0;
    const auto sweep=sweep_prompt(v,cpu);
    const std::string mode=v.single?"SINGLE FIGHT":cpu?"SOLO + CPU":pair?(v.seat?"GUEST   /   P2":"HOST   /   P1"):"LOCAL CO-OP";
    c.box(0,0,1280,89,IM_COL32(9,10,28,203));
    c.label(258,41,40,white,"Select fighters");
    c.label(640,32,21,gold,mode);
    c.label(640,62,19,dim,std::string(r.label())+"    /    "+std::to_string(v.total)+" fights    /    "+
           (v.single?"No credit":std::to_string(v.hearts)+" Hearts"));
    if (!v.single) {
        c.label(1032,33,20,accent[0],"Hold "+guide_prompt(v,cpu,true)+"    Route map");
        c.label(1032,62,20,accent[1],"Hold "+guide_prompt(v,cpu)+"    Trophies");
    } else c.label(1032,45,23,gold,"FIGHT "+std::to_string(v.encounter)+" / "+std::to_string(v.total));

    // Name tiles stay in roster order. Opposite corners keep both markers
    // readable even if the players choose the same fighter.
    for (unsigned n=0;n<26;++n) {
        const float x=640+164*(int(column(n))-3), y=137+67*(n/7);
        const bool first=p.fighter[0]==n, second=p.fighter[1]==n;
        const auto tint=first && second ? gold : first ? accent[0] : cpu ? gold : accent[1];
        const bool hot=first || second;
        c.box(x-79,y-26,158,58,IM_COL32(7,7,28,185),7);
        c.box(x-79,y-29,158,57,hot?tint:IM_COL32(45,43,80,247),7);
        const bool picked=(first && p.placed[0]) || (second && (cpu || p.placed[1]));
        c.box(x-76,y-26,152,51,picked?tint:hot?ink:IM_COL32(26,25,55,245),5);
        c.label(x,y,23,picked?ink:hot?white:dim,names[n],true,141);
        for (int i=0;i<2;++i) {
            if (p.fighter[i]!=n) continue;
            const bool bot=cpu && i, fixed=bot || p.placed[i];
            const float u=x+(i?56:-56), w=y-25-(fixed?0:3*std::sin(c.time*5));
            const auto color=bot?gold:accent[i];
            if (!fixed) c.tri(u-7,w+10,u+7,w+10,u,w+17,color);
            c.box(u-23,w-13,46,26,ink,12);
            c.box(u-21,w-11,42,22,color,10);
            c.label(u,w,17,ink,bot?"CPU":i?"P2":"P1");
        }
    }

    const auto goal=v.single ? rematch_line(v.upcoming,v.encounter,v.total) :
        v.challenge!=Challenge::none ? "FIGHT 1     /     "+bonus_line(v.challenge) :
        std::string("FIGHT 1     /     ")+team_name(v.upcoming.opponents)+"     /     "+v.upcoming.name;
    c.label(640,394,21,gold,goal,true,1110);
    for (unsigned i=0;i<2;++i) {
        const bool bot=cpu && i, away=pair && int(i)!=v.seat;
        const auto& in=v.inputs[i];
        const bool pad=in.pad, right=i && !pair;
        const std::string a=pad?"A":right?"J":"F", b=pad?"B":right?"K":"G";
        const auto tint=bot?gold:accent[i];
        const float x=i?932:348;
        const std::string device=bot ? "CPU LV "+std::to_string(v.setup.saved_level) :
            away ? "PARTNER" : in.remote ? (pad?"ONLINE":"WAITING") : in.port ? "GC PORT "+std::to_string(in.port) :
            pad ? "GAMEPAD" : "KEYBOARD";
        c.box(x-281,418,562,150,ink,13);
        c.box(x-278,420,556,35,tint,9);
        c.box(x-278,441,556,15,tint);
        c.label(x-163,438,20,ink,std::string(i?"P2    /    ":"P1    /    ")+device,true,200);
        if (in.active && !bot) c.glint(x-48,438,11,ink);
        const std::string status=bot?"CPU PARTNER":p.locked[i]?"READY":p.placed[i]?"PICKED":"CHOOSING";
        c.label(x+182,438,20,ink,status);
        c.label(x-95,491,36,white,names[p.fighter[i]],true,328);
        constexpr ImU32 colors[]={IM_COL32(255,95,107,255),IM_COL32(110,168,255,255),IM_COL32(103,235,146,255)};
        constexpr const char* teams[]={"Red","Blue","Green"};
        const auto color=colors[p.team_color];
        c.d->AddCircleFilled(c.pt(x+107,491),8*c.scale,color);
        c.label(x+178,491,22,color,std::string(teams[p.team_color])+" team");
        std::string hint;
        if (bot) hint="Y    Change partner and level";
        else if (away) hint=p.locked[i]?"Waiting for you":p.placed[i]?"Checking pick":"Choosing fighter";
        else if (p.locked[i]) hint=pair?"Ready is final":b+"    Change pick";
        else {
            const auto change=i?"":pad?"C-stick  Team":"1 / 2  Team";
            hint=(p.placed[i]?b+"  Back":pad?std::string("Stick  Move"):right?"Arrows  Move":"WASD  Move")+
                 "      "+change+"      "+a+(p.placed[i]?"  Ready":"  Pick");
        }
        c.label(x,540,21,tint,hint,true,509);
    }
    c.box(0,581,1280,139,IM_COL32(9,10,28,243));
    if (!v.single) {
        for (unsigned i=0;i<2;++i) {
            if (cpu && i) continue;
            c.label(i?1045:235,605,18,accent[i],sweep.label[i],true,320);
        }
        c.label(640,605,18,white,sweep.message,false,470);
    } else c.label(640,605,21,white,"0% start     /     Unlimited retries     /     No career credit");
    const bool picked=p.placed[0] && (cpu || p.placed[1]);
    const bool pad=v.inputs[pair?v.seat:0].pad || (!pair && v.inputs[1].pad);
    const bool busy=p.locked[0] || p.locked[1];
    const std::string options=editable && !busy ? (v.single?"P1    Y   Fight settings":"P1    Y   Run settings") :
                              pair ? "Ready is final" : "";
    const auto launch=busy ? (p.locked[0]?"Waiting for P2":"Waiting for P1") :
        pad ? (picked?"Press Start or A to ready":"Start   Quick ready") :
        picked ? (cpu || pair?"Press F to ready":"F   P1 ready      J   P2 ready") : "Pick a fighter";
    if (picked) c.box(0,624,1280,36,gold);
    c.label(640,642,22,picked?ink:gold,options+(options.empty()?"":"         /         ")+launch);
    const auto* best=std::getenv("COOP_BEST");
    const auto line=std::string(r.stage_label())+"   /   "+r.ai_label()+" AI   /   Items "+r.items_label()+
        "   /   "+r.lineup_label()+"   /   "+r.goals_label()+"   /   "+r.finale_label()+"   /   Seed "+std::to_string(r.seed);
    c.label(640,677,18,dim,line,true,1140);
    if (!v.single && v.seat!=1 && best && *best) c.label(640,701,16,dim,best,false,960);
}

// The game draws its roster, hand, coin and fighter card. The lower right
// normally offers Direct code entry. Replace just those instructions.
inline void draw_game_select(Canvas& c,const View& v) {
    if (!v.roster_visible) {
        c.d->AddRectFilled({0,0},c.size,IM_COL32(4,11,23,255));
        c.label(640,351,33,white,"Loading character select");
        return;
    }
    c.scale=std::min(c.size.x/788.f,c.size.y/648.f);
    const auto& p=v.panel;
    const bool pad=v.inputs[0].pad;
    const auto bg=IM_COL32(5,15,30,255);
    const auto yellow=IM_COL32(255,218,46,255);
    c.box(508,386,506,174,bg,6);
    c.line(512,387,1010,387,IM_COL32(134,153,179,255),2);
    c.label(761,408,21,white,std::string(v.single?"PRACTICE":"CLASSIC")+"     /     "+
            v.classic->label()+"     /     Fight "+std::to_string(v.encounter)+" of "+std::to_string(v.total));
    c.label(761,436,20,dim,std::string("CPU   ")+names[p.fighter[1]]+"   Lv "+std::to_string(v.setup.saved_level)+
            "      /      "+(p.team_color==0?"Red":p.team_color==1?"Blue":"Green")+" team",true,474);
    c.box(509,455,504,39,p.placed[0]?yellow:IM_COL32(44,60,81,255));
    const char* hint=p.placed[0] ? (pad?"START   Fight        B   Change":"P   Fight        G   Change") :
                                     (pad?"A   Pick a fighter":"WASD   Move        F   Pick a fighter");
    c.label(761,474,23,p.placed[0]?ink:white,hint);
    std::string settings=pad?"Y   Settings       C-stick   Team":"Y   Settings       1 / 2   Team";
    if (!v.single) settings+=pad?"       L / R   Map":"       R   Map";
    c.label(761,513,18,white,settings);
    if (v.single) c.label(761,540,17,dim,"Single fight     /     No career credit");
    else c.label(761,540,17,dim,sweep_prompt(v,true).label[0]+(pad?"          Z   Trophies":"          Q   Trophies"));
}
}

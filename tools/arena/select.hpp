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

// Classic owns this strip. The game still owns the hand and all 26 portraits.
inline void rules_bar(Canvas& c,const View& v,bool doubles) {
    c.scale=std::min(c.size.x/788.f,c.size.y/648.f);
    const int owner=v.seat>=0?v.seat:0;
    const bool review=v.seat>=0;
    const bool hot=v.rules_hover && !v.setup.open;
    const float width=doubles?568:413;
    const float mid=467+width*.5f;
    const auto gold_bar=IM_COL32(255,219,55,255);
    const std::string action=hot?(v.inputs[owner].pad?"A":"F"):"Y";
    const std::string title=v.single?"Practice":"Classic";
    const std::string color=v.panel.team_color==0?"Red":v.panel.team_color==1?"Blue":"Green";
    c.box(467,81,width,49,hot?gold_bar:IM_COL32(8,16,32,255));
    c.line(467,129,467+width,129,hot?ink:IM_COL32(129,149,174,255),hot?3:1);
    if (v.setup.open || v.panel.locked[owner]) {
        const auto& draft=v.setup.draft;
        c.label(mid,105,23,white,v.setup.open?
                title+"    /    "+draft.label()+"    /    "+std::to_string(draft.length)+" fights":"Ready",true,width-24);
        return;
    }
    if (hot) {
        c.label(mid,105,25,ink,action+(review?"    View rules":"    Change rules"));
        return;
    }
    c.label(533,105,22,gold_bar,action+"   Rules");
    c.line(595,91,595,119,IM_COL32(129,149,174,255),1);
    std::string summary=title+"   /   "+v.classic->label();
    if (doubles) summary+="   /   "+color+" team";
    c.label(mid+64,105,22,white,summary,true,width-146);
}

inline void draw_team_select(Canvas& c,const View& v,bool cpu) {
    c.scale=std::min(c.size.x/788.f,c.size.y/648.f);
    const auto& p=v.panel;
    const bool pair=v.seat>=0;
    const int me=pair?v.seat:0;
    const bool pad=v.inputs[me].pad;
    const bool reconnect=v.reconnect[0] || v.reconnect[1];
    const bool ready=!reconnect && p.placed[me] && (cpu || pair || p.placed[1]);
    const auto bg=IM_COL32(8,16,32,255);
    const auto yellow=IM_COL32(255,218,46,255);
    rules_bar(c,v,true);
    c.box(643,382,356,183,bg,6);
    for (int i=0;i<2;++i) {
        std::string player=(cpu && i)?"CPU  Lv "+std::to_string(v.setup.saved_level):i?"P2":"P1";
        if (pair && me==i) player+="  (you)";
        std::string action;
        if (cpu && i) action="Y   Change partner";
        else if (p.locked[i]) action="Ready";
        else if (pair && me!=i) action=p.placed[i]?"Picked":"Choosing";
        else if (v.inputs[i].pad) action=p.placed[i]?"B   Change":"A   Pick";
        else if (i && !pair) action=p.placed[i]?"K   Change":"Arrows   /   J   Pick";
        else action=p.placed[i]?"G   Change":"WASD   /   F   Pick";
        c.label(704,407+i*30,19,accent[i],player,true,106);
        c.label(875,407+i*30,20,white,action,true,215);
    }
    c.box(646,457,350,41,ready?yellow:IM_COL32(44,60,81,255));
    const auto start=p.locked[me]?"Waiting for partner":pair?(pad?"START   Ready":"P   Ready"):
                      pad || (!cpu && v.inputs[1].pad)?"START   Fight":"P   Fight";
    c.label(821,477,23,ready?ink:white,ready?start:reconnect?
            (v.reconnect[0]?"P1   Lift coin to rejoin":"P2   Lift coin to rejoin"):
            cpu?"Pick your fighter":"Choose your fighters");
    std::string line="Fight "+std::to_string(v.encounter)+" / "+std::to_string(v.total);
    if (!me) line+=pad?"      C-stick   Team":"      1 / 2   Team";
    c.label(821,517,18,white,line);
    if (v.single) line="Single fight    /    No career credit";
    else if (p.challenge()) line="Clean Sweep    /    Both survive every fight";
    else if (p.opted[0]!=p.opted[1]) {
        const int other=p.opted[0]?1:0;
        line=p.locked[other]?"Clean Sweep off":pair && other!=me?"Waiting for partner to join goal":
            std::string(other?"P2":"P1")+"   "+(v.inputs[other].pad?"X":other && !pair?"L":"H")+"   Join goal / both survive every fight";
    }
    else line=std::string(pad?"L / R   Map     Z   Trophies":"R   Map     Q   Trophies")+
              (pad?"     X   Goal":pair || cpu?"     H   Goal":"     H / L   Goal");
    c.label(821,545,17,dim,line,true,338);
}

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
    rules_bar(c,v,false);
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
    std::string settings=pad?"C-stick   Team":"1 / 2   Team";
    if (!v.single) settings+=pad?"     L / R   Map     Z   Trophies":"     R   Map     Q   Trophies";
    c.label(761,513,18,white,settings,true,482);
    if (v.single) c.label(761,540,17,dim,"Single fight     /     No career credit");
    else c.label(761,540,17,dim,std::string(pad?"X":"H")+
                 (p.challenge()?"   Clean Sweep ON   /   Both survive every fight":
                                "   Clean Sweep OFF   /   Both survive every fight"),true,480);
}
}

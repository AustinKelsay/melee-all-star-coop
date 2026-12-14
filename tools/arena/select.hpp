#pragma once
#include "gallery.hpp"
#include "field_preview.hpp"
#include "sweep_prompt.hpp"
#include "roster_prompt.hpp"

namespace local_play::art {
inline void draw_menu_return(Canvas& c,const View& v,float x,float y) {
    if (!v.menu_hold) return;
    const auto progress=*v.menu_hold;
    c.label(x-68,y,17,dim,"P1 Hold");
    c.hint(Canvas::Button::B,"G",v.inputs[0].pad,x-9,y,"Menu");
    if (progress) {
        c.line(x-100,y+15,x+100,y+15,IM_COL32(65,81,103,255),3);
        c.line(x-100,y+15,x-100+2*progress,y+15,accent[0],3);
    }
}

inline void fighter_grid(Canvas& c,const View& v,bool cpu,bool editable) {
    const auto& p=v.panel;
    const auto& r=*v.classic;
    const bool pair=v.seat>=0;
    const auto sweep=sweep_prompt(v,cpu);
    const PartnerLabel partner(v.setup);
    const std::string seat=v.single?"SINGLE FIGHT":cpu?"SOLO + "+partner.marker:
                           pair?(v.seat?"GUEST   /   P2":"HOST   /   P1"):"LOCAL CO-OP";
    const auto mode=r.mode==Mode::classic ? seat : std::string(r.mode_label())+"    /    "+seat;
    c.box(0,0,1280,89,IM_COL32(9,10,28,203));
    c.label(258,41,40,white,"Select fighters");
    c.label(640,32,21,gold,mode,true,r.mode==Mode::classic?1050:300);
    const auto scope=v.single ? "Unlimited retries" :
        std::to_string(v.total)+" fights    /    "+std::to_string(v.hearts)+" Hearts";
    c.label(640,62,19,dim,std::string(r.label())+"    /    "+scope);
    if (!v.single) {
        c.label(1032,33,20,accent[0],"Hold "+guide_prompt(v,cpu,true)+"    Route map");
        if (r.mode==Mode::classic) c.label(1032,62,20,accent[1],"Hold "+guide_prompt(v,cpu)+"    Trophies");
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
            c.label(u,w,17,ink,bot?partner.marker:i?"P2":"P1");
        }
    }

    const auto goal=v.single ? rematch_line(v.upcoming,v.encounter,v.total) :
        v.challenge!=Challenge::none ? "FIGHT 1     /     "+bonus_line(v,v.upcoming) :
        std::string("FIGHT 1     /     ")+rival_pair(v.upcoming)+"     /     "+v.upcoming.name;
    c.label(640,394,21,gold,goal,true,1110);
    for (unsigned i=0;i<2;++i) {
        const bool bot=cpu && i, away=pair && int(i)!=v.seat;
        const auto& in=v.inputs[i];
        const bool pad=in.pad, right=i && !pair;
        const std::string a=pad?"A":right?"J":"F", b=pad?"B":right?"K":"G";
        const auto tint=bot?gold:accent[i];
        const float x=i?932:348;
        const std::string device=bot ? partner.source :
            away ? "PARTNER" : in.remote ? (pad?"ONLINE":"WAITING") : in.port ? "GC PORT "+std::to_string(in.port) :
            pad ? "GAMEPAD" : "KEYBOARD";
        c.box(x-281,418,562,150,ink,13);
        c.box(x-278,420,556,35,tint,9);
        c.box(x-278,441,556,15,tint);
        c.label(x-163,438,20,ink,std::string(i?"P2    /    ":"P1    /    ")+device,true,200);
        if (in.active && !bot) c.glint(x-48,438,11,ink);
        const std::string status=bot?partner.status:p.locked[i]?"READY":p.placed[i]?"PICKED":"CHOOSING";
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
    const std::string options=editable && !busy ? (r.mode==Mode::classic?"P1    Y   Mode & rules":"P1    Y   Run settings") :
                              pair ? (p.locked[v.seat]?"Ready is final":"Y   View rules") : "";
    const auto launch=busy ? (p.locked[0]?"Waiting for P2":"Waiting for P1") :
        pad ? (picked?"Press Start or A to ready":"Start   Quick ready") :
        picked ? (cpu || pair?"Press F to ready":"F   P1 ready      J   P2 ready") : "Pick a fighter";
    const auto release=release_prompt(v.roster_guide());
    if (!release.empty()) {
        c.box(0,624,1280,36,gold);
        c.label(640,642,23,ink,release);
    } else {
        if (picked) c.box(0,624,1280,36,gold);
        c.label(640,642,22,picked?ink:gold,options+(options.empty()?"":"         /         ")+launch);
        draw_menu_return(c,v,1045,642);
    }
    const auto* best=std::getenv("COOP_BEST");
    Setup live;
    live.draft=r;
    const auto line=rule_value(live,Setup::stages_row)+"   /   "+rule_value(live,Setup::cpu_row)+
        "   /   Items "+rule_value(live,Setup::items_row)+"   /   "+rule_value(live,Setup::lineup_row)+
        "   /   "+rule_value(live,Setup::goals_row)+"   /   "+rule_value(live,Setup::finale_row)+"   /   Seed "+std::to_string(r.seed);
    c.label(640,677,18,dim,line,true,1140);
    if (r.mode==Mode::classic && !v.single && v.seat!=1 && best && *best) c.label(640,701,16,dim,best,false,960);
}

// Keep the native hit area and align the bar to the game's 73:60 field.
inline void rules_bar(Canvas& c,const View& v,bool doubles) {
    c.scale=std::min(c.size.x/788.f,c.size.y/648.f);
    const int owner=v.seat>=0?v.seat:0;
    const bool review=v.seat>=0;
    const bool pad=v.inputs[owner].pad;
    const bool hot=v.rules_hover && !v.setup.open && !v.panel.locked[owner];
    const float width=doubles?568:413;
    const float mid=467+width*.5f;
    const auto yellow=IM_COL32(255,219,55,255);
    c.box(467,81,width,49,IM_COL32(8,16,32,255));
    c.line(467,129,467+width,129,hot?yellow:IM_COL32(129,149,174,255),hot?3:1);
    if (v.setup.open) {
        const std::string title=review?"Invite rules":rule_value(v.setup,Setup::preset_row)+" rules";
        c.label(mid,105,22,white,title+"      /      Seed "+std::to_string(v.setup.draft.seed),true,width-22);
        return;
    }
    // The glove stays on the bar after Apply. Keep the new fight and color visible.
    if (hot) c.box(467,81,113,48,yellow);
    const bool locked=v.panel.locked[owner];
    const auto& r=*v.classic;
    const auto color=v.panel.team_color;
    constexpr ImU32 swatch[]={IM_COL32(255,109,118,255),IM_COL32(117,181,255,255),IM_COL32(113,231,145,255)};
    const std::string name=color==0?"Red":color==1?"Blue":"Green";
    const std::string team=std::string(owner || locked ? "" : pad?"C-stick   ":"1 / 2   ")+name+" team";
    const std::string mode=v.single ? "Single Fight "+std::to_string(v.encounter)+" / "+std::to_string(v.total) :
                                       std::string(preset_names[unsigned(v.setup.active_preset(r))])+"   "+std::to_string(v.total);
    const float split=467+width*.70f;
    if (locked) c.label(524,105,21,yellow,"Ready");
    else {
        if (pad) c.button(hot?Canvas::Button::A:Canvas::Button::Y,493,105,26);
        else c.keycap(hot?"F":"Y",493,105,25);
        c.label(545,105,20,hot?ink:yellow,review?"View":"Rules",true,59);
    }
    c.line(580,92,580,118,IM_COL32(129,149,174,255));
    c.label((580+split)/2,105,22,white,mode+"    /    "+r.label(),true,split-592);
    c.line(split,92,split,118,IM_COL32(129,149,174,255));
    c.label(split+width*.15f,105,21,swatch[color],team,true,width*.30f-12);
}

inline void roster_panel(Canvas& c,const View& v,bool cpu,bool doubles) {
    const auto& p=v.panel;
    const bool pair=v.seat>=0;
    const int me=pair?v.seat:0;
    const RosterPrompt prompt(v,cpu);
    const float left=doubles?643:508, width=doubles?356:506, mid=left+width/2;
    const auto yellow=IM_COL32(255,219,55,255);
    const auto navy=IM_COL32(8,16,32,255);
    c.box(left,382,width,v.menu_hold?222:186,navy,5);
    draw_menu_return(c,v,mid,582);
    for (int i=0;i<2;++i) {
        const bool bot=cpu && i;
        const float y=402+i*35;
        const auto hue=bot?gold:accent[i];
        std::string player=i?"P2":"P1";
        if (bot && v.setup.saved_pro) player=std::string("Pro ")+names[p.fighter[1]];
        else if (bot) player=(doubles?"CPU":std::string(names[p.fighter[1]]))+"   Lv "+std::to_string(v.setup.saved_level);
        else if (pair && me==i) player+="   You";
        const float x=left+width*.21f;
        c.label(x,y,21,hue,player,true,width*.37f);
        const auto& key=prompt.key[i];
        if (!key.empty()) {
            const bool move=!bot && !p.placed[i] && !v.inputs[i].pad;
            if (move) c.label(mid-9,y,17,dim,i && !pair?"Arrows":"WASD");
            const float key_x=left+width*.645f;
            if (v.inputs[bot?0:i].pad)
                c.button(bot?Canvas::Button::Y:p.placed[i]?Canvas::Button::B:Canvas::Button::A,key_x,y,26);
            else c.keycap(key,key_x,y,25);
        }
        c.label(left+width*(key.empty()?.72f:.835f),y,21,p.locked[i]?yellow:white,prompt.action[i],true,width*.28f);
    }

    const FieldPreview card(v.upcoming,v.encounter==v.total);
    const auto opponents=card.opponent[0]+" + "+card.opponent[1];
    const bool reconnect=v.reconnect[0] || v.reconnect[1];
    const bool start=!prompt.start.empty();
    const bool waiting=p.locked[me];
    const bool blocked=!prompt.release.empty();
    const auto banner=blocked?prompt.release:start?(pair?"Ready":"Fight"):
        reconnect?std::string(v.reconnect[0]?"P1":"P2")+"   Lift coin to rejoin":
        waiting?std::string("Waiting for ")+(me?"P1":"P2"):
        "VS    "+opponents;
    c.box(left+4,458,width-8,40,start || blocked?yellow:IM_COL32(34,49,73,255));
    if (start) {
        if (prompt.start=="START") c.button(Canvas::Button::Start,mid-47,478,36);
        else c.keycap(prompt.start,mid-47,478,27);
    }
    c.label(mid+(start?21:0),478,start?25:21,start || blocked?ink:reconnect?yellow:white,banner,true,width-24);
    if (blocked) {
        c.label(mid,529,19,dim,"Center the stick and let go.",false,width-20);
        return;
    }
    if (v.single) {
        const auto stage=std::string(v.upcoming.name)+"   /   "+cpu_level(v.upcoming);
        c.label(mid,518,20,white,start?opponents:stage,true,width-18);
        c.label(mid,546,18,dim,start?stage+"   /   No credit":"Practice only   /   No credit",true,width-16);
        return;
    }
    const bool pad=v.inputs[me].pad;
    const float map_x=mid-(v.classic->mode==Mode::classic?127:42);
    c.hint(Canvas::Button::L,shield_key(v,me),pad,map_x,517,"Hold  Map");
    if (v.classic->mode==Mode::classic)
        c.hint(Canvas::Button::Z,guide_key(v,me),pad,mid+12,517,"Hold  Trophies");
    const bool active=p.opted[0] || p.opted[1];
    if (prompt.sweep_button)
        c.hint(Canvas::Button::X,prompt.sweep_key,prompt.sweep_pad,mid-74,547,"Clean Sweep");
    else c.label(mid,546,19,active?gold:white,prompt.sweep,true,width-14);
}

inline void draw_team_select(Canvas& c,const View& v,bool cpu) {
    rules_bar(c,v,true);
    roster_panel(c,v,cpu,true);
}

inline void draw_game_select(Canvas& c,const View& v) {
    if (!v.roster_visible) {
        c.d->AddRectFilled({0,0},c.size,IM_COL32(4,11,23,255));
        c.label(640,351,33,white,"Loading character select");
        return;
    }
    rules_bar(c,v,false);
    roster_panel(c,v,true,false);
}
}

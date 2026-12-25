#pragma once
#include "gallery.hpp"
#include "field_preview.hpp"
#include "sweep_prompt.hpp"
#include "roster_prompt.hpp"

namespace local_play::art {
inline void draw_menu_return(Canvas& c,const View& v,float x,float y) {
    if (!v.menu_hold) return;
    const auto progress=*v.menu_hold;
    c.label(x-68,y,17,dim,v.seat<0?"P1 Hold":"Hold");
    c.hint(Canvas::Button::B,"G",v.inputs[v.seat==1].pad,x-9,y,v.seat<0?"Menu":"Lobby");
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
    const PartnerLabel partner(v.setup,v.panel.fighter[1]);
    const std::string seat=v.single?"SINGLE FIGHT":v.true_solo()?(r.solo_format==SoloFormat::one_v_one?"PURE 1V1":"OUTNUMBERED"):cpu?"SOLO + "+partner.marker:
                           pair?(v.seat?"GUEST   /   P2":"HOST   /   P1"):"LOCAL CO-OP";
    const auto mode=r.mode==Mode::classic ? seat : std::string(r.mode_label())+"    /    "+seat;
    c.panel(2,2,1276,87,gold);
    c.label(258,41,40,white,v.true_solo()?"Select fighter":"Select fighters");
    c.label(640,32,21,gold,mode,true,r.mode==Mode::classic?1050:300);
    const auto scope=v.single ? "Unlimited retries" :
        std::to_string(v.total)+" fights    /    "+std::to_string(v.hearts)+(v.hearts==1?" Heart":" Hearts");
    c.label(640,62,19,dim,std::string(r.label())+"    /    "+scope);
    if (!v.single) {
        c.label(1032,33,20,accent[0],"Hold "+guide_prompt(v,cpu,true)+"    Route map");
        c.label(1032,62,20,accent[1],"Hold "+guide_prompt(v,cpu)+"    Trophies");
    } else c.label(1032,45,23,gold,"FIGHT "+std::to_string(v.encounter)+" / "+std::to_string(v.total));

    // Name tiles stay in roster order. Draw plates and text in one font-batched
    // pass, then stamp the stock icons in a second pass to avoid 52 texture swaps.
    std::array<bool,26> has_icon{};
    for (unsigned n=0;n<26;++n) {
        const float x=640+164*(int(column(n))-3), y=137+67*(n/7);
        const bool first=p.fighter[0]==n, second=!v.true_solo() && p.fighter[1]==n;
        const auto tint=first && second ? gold : first ? port_color(0) : cpu ? gold : port_color(1);
        const bool hot=first || second;
        c.plate(x-79,y-29,158,57,hot?tint:steel,hot?cobalt:IM_COL32(23,47,89,255));
        const bool picked=(first && p.placed[0]) || (second && (cpu || p.placed[1]));
        if (picked) c.chip(x-76,y-26,152,51,tint);
        has_icon[n]=fighters.stock(n)!=nullptr;
        c.label(x+(has_icon[n]?15:0),y+3,23,picked?ink:hot?white:dim,names[n],true,has_icon[n]?101:132);
        for (unsigned i=0;i<v.players();++i) {
            if (p.fighter[i]!=n) continue;
            const bool bot=cpu && i, fixed=bot || p.placed[i];
            const float u=x+(i?56:-56), w=y-25-(fixed?0:3*std::sin(c.time*5));
            const auto color=bot?gold:port_color(i);
            if (!fixed) c.tri(u-7,w+10,u+7,w+10,u,w+17,color);
            c.chip(u-23,w-13,46,26,ink);
            c.chip(u-21,w-11,42,22,color);
            c.label(u,w,17,ink,bot?partner.marker:i?"P2":"P1");
        }
    }
    for (unsigned n=0;n<26;++n) {
        if (!has_icon[n]) continue;
        const float x=640+164*(int(column(n))-3), y=137+67*(n/7);
        c.stock(x-51,y+3,24,n);
    }

    const auto goal=v.single ? rematch_line(v.upcoming,v.encounter,v.total) :
        v.challenge!=Challenge::none ? "FIGHT 1     /     "+bonus_line(v,v.upcoming) :
        std::string("FIGHT 1     /     ")+rival_pair(v.upcoming)+"     /     "+v.upcoming.name;
    c.label(640,394,21,gold,goal,true,1110);
    for (unsigned i=0;i<v.players();++i) {
        const bool bot=cpu && i, away=pair && int(i)!=v.seat;
        const auto& in=v.inputs[i];
        const bool pad=in.pad, right=i && !pair;
        const std::string a=pad?"A":right?"J":"F", b=pad?"B":right?"K":"G";
        const auto tint=bot?gold:port_color(i);
        const float x=v.true_solo()?640:i?932:348;
        const std::string device=bot ? partner.source :
            away ? "PARTNER" : in.remote ? (pad?"ONLINE":"WAITING") : in.port ? "GC PORT "+std::to_string(in.port) :
            pad ? "GAMEPAD" : "KEYBOARD";
        c.panel(x-281,418,562,150,tint);
        c.chip(x-278,421,556,35,tint);
        c.label(x-163,438,20,ink,std::string(i?"P2    /    ":"P1    /    ")+device,true,200);
        if (in.active && !bot) c.glint(x-48,438,11,ink);
        const std::string status=bot?partner.status:p.locked[i]?"READY":p.placed[i]?"PICKED":"CHOOSING";
        c.label(x+182,438,20,ink,status);
        c.stock(x-234,491,42,p.fighter[i]);
        c.label(x-59,491,36,white,names[p.fighter[i]],true,288);
        constexpr ImU32 colors[]={IM_COL32(255,95,107,255),IM_COL32(110,168,255,255),IM_COL32(103,235,146,255)};
        constexpr const char* teams[]={"Red","Blue","Green"};
        const auto color=colors[p.team_color];
        c.d->AddCircleFilled(c.pt(x+107,491),8*c.scale,color);
        c.label(x+178,491,22,color,std::string(teams[p.team_color])+" team");
        std::string hint;
        if (bot) hint=v.from_launcher ? "Set in Rules / Match" : "Y    Change partner and level";
        else if (away) hint=p.locked[i]?"Waiting for you":p.placed[i]?"Checking pick":"Choosing fighter";
        else if (p.locked[i]) hint=pair?"Ready locks your pick":b+"    Change pick";
        else {
            const auto change=i || v.true_solo()?"":pad?"C-stick  Team":"1 / 2  Team";
            hint=(p.placed[i]?b+"  Back":pad?std::string("Stick  Move"):right?"Arrows  Move":"WASD  Move")+
                 "      "+change+"      "+a+(p.placed[i]?"  Ready":"  Pick");
        }
        c.label(x,540,21,white,hint,true,509);
    }
    c.panel(2,581,1276,137);
    if (!v.single) {
        for (unsigned i=0;i<v.players();++i) {
            if (cpu && i) continue;
            const float x=i?1045:235;
            c.chip(x-151,593,302,24,port_color(i));
            c.label(x,605,18,ink,sweep.label[i],true,278);
        }
        c.label(640,605,18,white,sweep.message,false,470);
    } else c.label(640,605,21,white,std::to_string(opening_damage(v.upcoming.twist,0))+"% start     /     Unlimited retries     /     No career credit");
    const bool picked=p.placed[0] && (cpu || p.placed[1]);
    const bool pad=v.inputs[pair?v.seat:0].pad || (!pair && v.inputs[1].pad);
    const bool busy=p.locked[0] || p.locked[1];
    const std::string options=editable && !busy ? (r.mode==Mode::classic?"P1    Y   Mode & rules":"P1    Y   Run settings") :
                              (pair || v.from_launcher) ? (p.locked[pair?v.seat:0]?"Ready locks your pick":"Y   View rules") : "";
    const auto launch=busy && v.true_solo() ? "Ready" : busy ? (p.locked[0]?"Waiting for P2":"Waiting for P1") :
        pad ? (picked?"Press Start or A to ready":"Start   Quick ready") :
        picked ? (cpu || pair?"Press F to ready":"F   P1 ready      J   P2 ready") : "Pick a fighter";
    const auto release=release_prompt(v.roster_guide());
    if (!release.empty()) {
        c.chip(38,624,1204,36,gold);
        c.label(640,642,23,ink,release);
    } else {
        if (picked) c.chip(38,624,v.menu_hold?885:1204,36,gold);
        c.label(v.menu_hold?482:640,642,22,picked?ink:gold,options+(options.empty()?"":"         /         ")+launch,true,v.menu_hold?836:1080);
        draw_menu_return(c,v,1045,642);
    }
    const auto& best=room_options().best;
    Setup live;
    live.draft=r;
    const auto line=rule_value(live,Setup::stages_row)+"   /   "+rule_value(live,Setup::cpu_row)+
        "   /   Items "+rule_value(live,Setup::items_row)+"   /   "+rule_value(live,Setup::lineup_row)+
        "   /   "+rule_value(live,Setup::goals_row)+"   /   "+rule_value(live,Setup::finale_row)+"   /   Seed "+std::to_string(r.seed);
    c.label(640,677,18,dim,line,true,1140);
    if (!v.single && !best.empty()) c.label(640,701,16,dim,best,false,960);
}

// Keep the native hit area and align the bar to the game's 73:60 field.
inline void rules_bar(Canvas& c,const View& v,bool doubles) {
    c.scale=std::min(c.size.x/788.f,c.size.y/648.f);
    const int owner=v.seat>=0?v.seat:0;
    const bool review=v.seat>=0 || v.from_launcher;
    const bool pad=v.inputs[owner].pad;
    const bool hot=v.rules_hover && !v.setup.open && !v.panel.locked[owner];
    const float width=doubles?568:413;
    const float mid=467+width*.5f;
    c.box(467,81,width,49,ink);
    c.plate(467,81,width,49,hot?gold:silver);
    if (v.setup.open) {
        const std::string title=v.seat>=0?"Invite rules":v.from_launcher?"Launcher rules":rule_value(v.setup,Setup::preset_row)+" rules";
        c.label(mid,105,22,white,title+"      /      Seed "+std::to_string(v.setup.draft.seed),true,width-22);
        return;
    }
    // The glove stays on the bar after Apply. Keep the new fight and color visible.
    if (hot) c.chip(470,84,111,42,gold);
    const bool locked=v.panel.locked[owner];
    const auto& r=*v.classic;
    const auto color=v.panel.team_color;
    constexpr ImU32 swatch[]={IM_COL32(255,109,118,255),IM_COL32(117,181,255,255),IM_COL32(113,231,145,255)};
    const std::string name=color==0?"Red":color==1?"Blue":"Green";
    const std::string team=v.true_solo() ? (r.solo_format==SoloFormat::one_v_one?"1 vs 1":"Outnumbered") : std::string(owner || locked ? "" : pad?"C-stick   ":"1 / 2   ")+name+" team";
    const std::string mode=v.single ? "Single Fight "+std::to_string(v.encounter)+" / "+std::to_string(v.total) :
                                       std::string(preset_names[unsigned(v.setup.active_preset(r))])+"   "+std::to_string(v.total);
    const float split=467+width*.70f;
    if (locked) c.label(524,105,21,gold,"Ready");
    else {
        if (pad) c.button(hot?Canvas::Button::A:Canvas::Button::Y,493,105,26);
        else c.keycap(hot?"F":"Y",493,105,25);
        c.label(545,105,20,hot?ink:review?accent[0]:gold,v.from_launcher?"Info":review?"View":"Rules",true,59);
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
    c.panel(left,382,width,v.menu_hold?222:186,gold);
    draw_menu_return(c,v,mid,582);
    for (int i=0;i<2;++i) {
        const bool bot=cpu && i;
        const float y=402+i*35;
        const auto hue=bot?gold:port_color(i);
        std::string player=i?"P2":"P1";
        if (bot && v.setup.saved_pro) player=std::string("Pro ")+names[p.fighter[1]];
        else if (bot) player=(doubles?"CPU":std::string(names[p.fighter[1]]))+"   Lv "+std::to_string(v.setup.saved_level);
        else if (pair && me==i) player+="   You";
        const float x=left+width*.21f;
        c.chip(left+7,y-14,width*.38f,28,hue);
        c.label(x,y,21,ink,player,true,width*.33f);
        const auto& key=prompt.key[i];
        if (!key.empty()) {
            const bool move=!bot && !p.placed[i] && !v.inputs[i].pad;
            if (move) c.label(mid-9,y,17,dim,i && !pair?"Arrows":"WASD");
            const float key_x=left+width*.645f;
            if (v.inputs[bot?0:i].pad)
                c.button(bot?Canvas::Button::Y:p.placed[i]?Canvas::Button::B:Canvas::Button::A,key_x,y,26);
            else c.keycap(key,key_x,y,25);
        }
        c.label(left+width*(key.empty()?.72f:.835f),y,21,p.locked[i]?gold:white,prompt.action[i],true,width*.28f);
    }

    const FieldPreview card(v.upcoming,v.encounter==v.total);
    const auto opponents=card.names();
    const bool reconnect=v.reconnect[0] || v.reconnect[1];
    const bool start=!prompt.start.empty();
    const bool waiting=p.locked[me];
    const bool blocked=!prompt.release.empty();
    const auto banner=blocked?prompt.release:start?(pair?"Ready":"Fight"):
        reconnect?std::string(v.reconnect[0]?"P1":"P2")+"   Lift your coin to rejoin":
        waiting?std::string("Waiting for ")+(me?"P1":"P2"):
        "VS    "+opponents;
    c.chip(left+4,458,width-8,40,start || blocked?gold:cobalt);
    if (start) {
        if (prompt.start=="START") c.button(Canvas::Button::Start,mid-47,478,36);
        else c.keycap(prompt.start,mid-47,478,27);
    }
    c.label(mid+(start?21:0),478,start?25:21,start || blocked?ink:reconnect?gold:white,banner,true,width-24);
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
    const float map_x=mid-127;
    c.hint(Canvas::Button::L,shield_key(v,me),pad,map_x,517,"Hold  Map");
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
        c.backdrop();
        c.plate(345,315,590,72,gold);
        c.label(640,351,33,white,"Loading character select");
        return;
    }
    rules_bar(c,v,false);
    if (!v.true_solo()) {
        roster_panel(c,v,true,false);
        return;
    }
    const auto& p=v.panel;
    const bool pad=v.inputs[0].pad, picked=p.placed[0];
    const auto release=release_prompt(v.roster_guide());
    c.panel(508,382,506,188,gold);
    c.label(761,406,21,white,"VS    "+rival_pair(v.upcoming),true,460);
    c.chip(516,426,490,44,cobalt);
    if (v.menu_hold && *v.menu_hold) c.label(761,448,21,gold,"Menu    "+std::to_string(*v.menu_hold)+"%",true,448);
    else if (!release.empty()) c.label(761,448,21,gold,release,true,448);
    else {
        c.hint(picked?Canvas::Button::B:Canvas::Button::A,picked?"G":"F",pad,567,448,picked?"Change":"Place coin");
        if (picked) c.hint(Canvas::Button::Start,"P",pad,800,448,"Fight");
        else c.hint(Canvas::Button::B,"G",pad,800,448,"Hold  Menu");
    }
    c.hint(Canvas::Button::L,shield_key(v,0),pad,567,498,"Hold  Map");
    c.hint(Canvas::Button::Z,guide_key(v,0),pad,800,498,"Hold  Trophies");
    c.hint(Canvas::Button::X,"H",pad,567,540,p.opted[0]?"Clean Sweep ON":"Clean Sweep");
    c.label(891,540,18,dim,std::to_string(v.hearts)+" Hearts",true,174);
}
}

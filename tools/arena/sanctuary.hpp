#pragma once
#include "gallery.hpp"
#include "upgrade_text.hpp"

namespace local_play::art {

inline std::string match_modifiers(const View& v) {
    if (!v.classic) return {};
    std::string text;
    if (!v.classic->friendly_fire) text="TEAM ATTACK OFF";
    if (v.classic->launch!=Launch::standard) {
        if (!text.empty()) text+="  ·  ";
        text+=v.classic->launch==Launch::spicy ? "LAUNCH 1.25x" : "LAUNCH 1.5x";
    }
    return text;
}

inline std::string sanctuary_status(const View& v) {
    const auto rules=match_modifiers(v);
    if (!roguelike(v)) return rules;
    const auto& bag=v.journey.inventory;
    if (!bag.owned && bag.next_tonic==Tonic::none) return rules;
    const auto count=std::count_if(upgrades.begin(),upgrades.end(),[&](Good g){return bag.has(g);});
    std::string text;
    if (count) text=std::to_string(count)+(count==1?" RELIC":" RELICS");
    const auto power=preview_combat(v);
    const char* tonic=power.size ? "GIANT BREW ARMED" : power.metal ? "METAL TONIC ARMED" : "";
    // Reserve space for the armed tonic and both rules. The detailed bonus
    // list remains visible even when the compact line groups synergies.
    const unsigned limit=4-unsigned(*tonic!=0)-unsigned(!v.classic->friendly_fire)
                           -unsigned(v.classic->launch!=Launch::standard);
    unsigned synergies=0;
    auto add=[&](const std::string& part) {
        if (!text.empty()) text+="  ·  ";
        text+=part;
    };
    auto synergy=[&](bool active,const char* name) {
        if (active && ++synergies<=limit) add(name);
    };
    synergy(bag.juggernaut(),"JUGGERNAUT");
    synergy(power.clutch && bag.last_stand(),"LAST STAND");
    synergy(power.clutch && bag.blood_rush(),"BLOOD RUSH");
    synergy(bag.golden_age(),"GOLDEN AGE");
    synergy(bag.second_serving(),"SECOND SERVING");
    synergy(power.anchor && bag.unbreakable(),"UNBREAKABLE");
    synergy(bag.crimson_pact(),"CRIMSON PACT");
    synergy(bag.high_roller(),"HIGH ROLLER");
    synergy(power.momentum && bag.overdrive(),"OVERDRIVE");
    if (synergies>limit) text+=" +"+std::to_string(synergies-limit);
    if (*tonic) add(tonic);
    if (!rules.empty()) add(rules);
    return text;
}

inline void build_strip(Canvas& c,const std::string& text,float y) {
    const float width=std::min(796.f,c.heading->CalcTextSizeA(19*c.scale,10000,0,text.c_str()).x/c.scale);
    c.chip(620-width/2,y-12,width+40,24,ink);
    for (int side:{-1,1}) c.glint(640+side*(width/2+10),y,6,gold);
    c.label(640,y,19,accent[0],text,true,width);
}

inline ImU32 bonus_color(const ActiveBonus& b) {
    return b.tone==BonusTone::gold ? gold : b.tone==BonusTone::aqua ? accent[0] : accent[1];
}

// Keep large builds readable in two rows instead of scaling a sentence
// to the width of a single line. Conditional bonuses always show ON/OFF.
inline void bonus_strip(Canvas& c,const std::vector<ActiveBonus>& list,float y,const char* title) {
    if (list.empty()) return;
    c.label(134,y,18,accent[0],title,true,158);
    const unsigned rows=list.size()>8 ? 2 : 1;
    const unsigned cols=(list.size()+rows-1)/rows;
    const float step=1000.f/cols;
    for (unsigned i=0;i<list.size();++i) {
        const auto& b=list[i];
        const auto text=list.size()<=3 ? b.caption()+"  "+b.detail : b.caption();
        c.label(228+step*(i%cols+.5f),y+(rows==1?0.f:i<cols?-11.f:11.f),
                18,bonus_color(b),text,true,step-9);
    }
}

inline void bottom_bonuses(Canvas& c,const std::vector<ActiveBonus>& list) {
    if (list.empty()) return;
    const float bottom=360+.5f*c.size.y/c.scale-10;
    const float h=list.size()>8 ? 52 : 34;
    c.plate(32,bottom-h,1216,h,accent[0]);
    bonus_strip(c,list,bottom-h/2,"BONUSES");
}

inline void bonus_column(Canvas& c,const std::vector<ActiveBonus>& list,float x,float top,float bottom) {
    if (list.empty()) return;
    const auto step=std::min(42.f,(bottom-top)/list.size());
    const bool details=step>=36;
    for (unsigned i=0;i<list.size();++i) {
        const auto& b=list[i];
        const float y=top+step*(i+.5f);
        c.label(x,y-(details?9:0),std::min(17.f,step-1),bonus_color(b),b.caption(),true,156);
        if (details) c.label(x,y+9,15,dim,b.detail,false,156);
    }
}

// Keep the original fighter names alongside the named team in both histories.
inline void history_pair(Canvas& c,float x,float y,float width,float size,
                         const Encounter& fight,const char* theme) {
    std::string title=theme ? theme : "";
    if (fight.twist!=Twist::none)
        title=std::string(fight.twist_label())+(title.empty()?"":"    /    "+title);
    if (!title.empty()) c.label(x,y-10,18,gold,title,true,width);
    c.matchup(x,title.empty()?y:y+10,title.empty()?size:19,white,history_rivals(fight),width,fight,22);
}

// A held local view. No menu packets or campaign decisions depend on it.
inline void hall(Canvas& c, const View& v) {
    const auto wins = v.encounter;
    const unsigned columns = (wins+7)/8, rows = (wins+columns-1)/columns;
    const auto tally=v.goals_played ? "     /     "+std::to_string(v.goals_met)+" OF "+
        std::to_string(v.goals_played)+" GOALS MET" : "";
    c.plate(39,40,1202,44,gold);
    c.label(640,62,23,gold,"SANCTUARY     /     "+std::to_string(wins)+" OF "+std::to_string(v.total)+" WON"+tally+v.doubles_note()+v.sweep_note(),true,1150);
    c.label(640,129,62,white,v.true_solo()?"Defeated rivals":"Defeated teams");
    if (v.walking && (v.prize.any() || !v.goal_result.empty()))
        c.label(640,174,20,v.prize.any()?accent[0]:accent[1],result_line(v),true,1080);
    else c.matchup(640,174,19,dim,"NEXT    /    "+rival_pair(v.upcoming),1020,v.upcoming,22);
    const float width = std::min(535.f,1180.f/columns);
    for (unsigned i=0; i<wins; ++i) {
        float x = 640 + (int(i/rows)-(columns-1)*.5f)*width;
        float y = 400 + (int(i%rows)-(rows-1)*.5f)*53;
        c.plate(x-width*.5f+7,y-23,width-14,46);
        const auto& defeated=v.itinerary[i];
        c.glint(x-width*.5f+29,y,defeated.theme?12:8,defeated.theme?gold:accent[0]);
        c.label(x-width*.5f+56,y,19,gold,std::to_string(i+1));
        history_pair(c,x+32,y,width-100,24,defeated,defeated.theme);
    }
    if (v.score.rounds==v.attempts) {
        for (unsigned i=0;i<v.players();++i) {
            const auto& p=v.score.players[i];
            const auto stat=std::string(i?"P2":"P1")+"    /    "+std::to_string(p.kos)+" KO"+
                (p.kos==1?"":"s")+"    /    "+std::to_string(std::lround(p.dealt))+"% dealt";
            c.label(v.true_solo()?640:i?938:342,649,22,port_color(i),stat);
        }
    }
    if (v.walking) {
        const auto owner=v.guide.owner;
        const auto step=v.inputs[owner].pad || (v.seat<0 && owner)?"LEFT / RIGHT":"A / D";
        c.label(640,685,20,port_color(owner),std::string(step)+"    ROUTE MAP"+duo_prompt(v,owner)+"       "+team_key(v,owner)+(v.true_solo()?"    RUN STATS":"    TEAM STATS")+"       /       RELEASE "+guide_key(v,owner)+"    RETURN");
    } else c.label(640,685,19,dim,"Release up to return");

}

inline void ellipse(Canvas& c, float x, float y, float a, float b, ImU32 color, float stroke=0) {
    ImVec2 r{a*c.scale,b*c.scale};
    const int segs=std::clamp(int(std::max(r.x,r.y)*.32f)+12,16,40);
    if (stroke) c.d->AddEllipse(c.pt(x,y),r,color,0,segs,c.scale*stroke);
    else c.d->AddEllipseFilled(c.pt(x,y),r,color,0,segs);
}

inline void portal(Canvas& c, float x) {
    constexpr float y=317;
    c.glow(x,y,113,125,IM_COL32(255,184,97,220));
    ellipse(c,x,y,76,102,ink);
    ellipse(c,x,y,74,100,gold,2);
    ellipse(c,x,y,66,92,silver,3);
    c.radial(x,y,60,84,IM_COL32(44,38,99,255),IM_COL32(164,86,195,255));
    for (int i=0; i<22; ++i) {
        float a=i*2.4f+c.time*.38f, radius=13+float(i*31%45);
        c.glint(x+radius*std::cos(a),y+1.4f*radius*std::sin(a),2+(i%4),i%3?dim:gold);
    }
    c.glint(x,y,19+3*std::sin(c.time*3),white);
    for (int side:{-1,1}) {
        float u=x+side*86;
        c.box(u-8,302,16,111,ink);
        c.box(u-13,298,26,10,gold,3);
        c.tri(u-9,292,u+9,292,u,271,gold);
        c.line(u,315,u,364,IM_COL32(213,146,93,255),3);
    }
    c.glint(x,217,16,gold);
}

inline void plinth(Canvas& c, float x, ImU32 color) {
    constexpr auto stone=steel;
    c.box(x-128,409,256,24,stone,8);
    ellipse(c,x,432,125,14,stone);
    ellipse(c,x,410,129,17,ink);
    ellipse(c,x,410,128,16,color,2);
    ellipse(c,x,410,93,10,IM_COL32(181,170,240,85),1);
    for (int i=-3; i<=3; ++i)
        c.glint(x+i*30,433-std::abs(i)*1.2f,i?3:6,color);
}

// Each player steers a light between the three stations. Interpolate only
// the on-screen path. Fast confirms always act on the current menu choice.
struct Guide {
    float x=0, from=0, target=0, began=0;
    void draw(Canvas& c, float destination, unsigned player, bool ready, bool reset) {
        if (reset || !target) x=target=from=destination;
        if (target!=destination) {
            from=x;
            target=destination;
            began=c.time;
        }
        const float t=std::clamp((c.time-began)/.25f,0.f,1.f);
        x=from+(target-from)*t*t*(3-2*t);
        const float y=399-4*std::sin(c.time*3+player*2)-4*t*(1-t)*52;
        const auto color=port_color(player);
        ellipse(c,x,411,24,5,IM_COL32(1,2,23,184));
        c.glow(x,y,38,35,fade_color(color,.48f));
        c.tri(x-15,y-9,x-9,y-31,x+3,y-14,color);
        ellipse(c,x,y,23,20,color);
        ellipse(c,x,y,23,20,ready?white:ink,2);
        c.label(x,y,18,ink,player?"P2":"P1");
        if (ready) {
            c.chip(x-33,y-51,66,24,ink);
            c.label(x,y-39,15,color,"VOTED");
        }
    }
};

inline void draw_sanctuary(Canvas& c, const View& v, bool cpu) {
    if (v.panel.map_fight) return draw_route_map(c,v);
    if (v.panel.history) return hall(c,v);
    const auto& menu=v.panel;
    const auto& f=v.upcoming;
    const bool finale=v.encounter+1==v.total;
    const auto progress=std::to_string(v.encounter)+" / "+std::to_string(v.total)+" WON";
    const auto medal=rest_trophy(v);
    c.panel(10,20,1260,183,gold);
    c.label(206,47,21,dim,progress+(medal.empty() ? "" : v.doubles_note()),true,380);
    const bool trophy=!medal.empty() || !v.double_act().empty();
    const auto heading=!medal.empty() ? "NEW TROPHY    /    "+medal : trophy ? v.double_act() : "SANCTUARY";
    c.label(640,47,24,gold,heading,true,trophy?342:190);
    for (int side:{-1,1}) {
        c.line(640+side*(trophy?177:103),47,640+side*192,47,IM_COL32(255,209,107,138));
        c.glint(640+side*202,47,8,gold);
    }
    const auto wallet=roguelike(v)?coins(v.journey.inventory.coins)+"    /    ":"";
    c.label(1074,47,22,v.hearts?gold:dim,wallet+std::to_string(v.hearts)+(v.hearts==1?" HEART":" HEARTS"),true,366);
    c.matchup(640,103,46,white,rival_pair(f),1070,f,41);
    const std::string next=f.twist!=Twist::none ? std::string(f.twist_label())+"    /    "+f.twist_detail() :
        v.true_solo() ? stock_rule(f) :
        f.captain ? std::string("CAPTAIN    /    ")+names[f.opponents[0]]+" has 2 stocks" :
        f.finale==Finale::boss ? "BOSS DUO    /    Both rivals have 2 stocks" :
        f.finale==Finale::encore?std::string("ENCORE    /    ")+names[f.opponents[0]]+" has 2 stocks":
        finale?"FINALE":f.theme?std::string("THEMED DUO    /    ")+f.theme:"UP NEXT";
    const std::string stop=f.path==Path::gauntlet ? "DOUBLE STAKES    /    " :
                           f.path==Path::shrine && v.true_solo() ? "SHRINE    /    P1 AT 0%    /    " : f.path==Path::shrine ? "SHRINE    /    BOTH AT 0%    /    " : "";
    c.label(640,149,23,(f.twist!=Twist::none || f.extra_stocks() || f.theme)?gold:dim,stop+next+"     /     "+f.name+"     /     "+cpu_level(f),true,1110);
    if (!offer_text(f).empty()) c.label(640,187,21,gold,bonus_line(v,f),true,1070);
    else if (v.prize.any() || v.challenge!=Challenge::none)
        c.label(640,187,22,v.prize.any()?gold:accent[1],result_line(v),true,1060);

    const float stations[]={v.true_solo()?430.f:250.f,v.true_solo()?850.f:640.f,1030};
    // Stone terrace and three connected stations.
    c.d->AddRectFilledMultiColor(c.pt(0,412),c.pt(1280,615),IM_COL32(34,25,73,232),
        IM_COL32(34,25,73,232),ink,ink);
    c.line(0,410,1280,410,IM_COL32(168,149,220,150),2);
    for(int i=0;i<16;++i) {
        const float x=440+(i%8)*20-68+(i/8)*390;
        c.glint(x,410,3+1.5f*std::sin(i-c.time*3),dim);
    }
    portal(c,stations[0]);
    plinth(c,stations[0],gold);
    c.label(stations[0],475,31,white,"Take portal");
    c.label(stations[0],511,21,gold,v.hearts?"Save your Hearts":"Next fight");
    for (unsigned i=0; i<v.players(); ++i) {
        const float x=stations[i+1];
        const auto color=v.hearts?port_color(i):dim;
        c.chip(x-151,221,302,38,ink);
        c.port_badge(x-112,240,i);
        c.label(x+28,240,23,white,names[menu.fighter[i]],true,204);
        if (v.hearts) c.heart(x,318+4*std::sin(c.time*2+i));
        else {
            ellipse(c,x,318,52,52,IM_COL32(21,20,48,185));
            c.glint(x,318,19,dim);
        }
        plinth(c,x,color);
        c.label(x,475,31,v.hearts?white:dim,i?"Heal P2":"Heal P1");
        c.label(x,511,22,color,std::to_string(v.damage[i])+(v.hearts?"%  to  0%":"%     /     Empty"));
    }
    static Guide lights[2];
    static unsigned last_stop=0;
    for (unsigned i=0; i<(cpu?1u:2u); ++i) {
        const auto destination=stations[unsigned(menu.choice[i])]+(cpu?0:(i?36:-36));
        lights[i].draw(c,destination,i,menu.locked[i],last_stop!=v.encounter);
    }
    last_stop=v.encounter;
    if (v.revote) c.label(640,559,24,gold,"Split vote. Choose the same spot to continue.");
    else if (!v.hearts) c.label(640,559,23,white,"No Hearts left. Confirm at the portal.");
    else if (v.journey.inventory.has(Good::bond))
        c.label(640,559,23,white,"Spend one Heart to heal your pick and up to "+std::to_string(bond_heal)+"% for the partner.");
    else c.label(640,559,23,white,v.true_solo()?"Heal with one Heart or take the portal to save it.":cpu?"Heal one teammate or go straight to the next fight.":
        "Meet at the same spot. Healing costs one shared Heart.");
    const auto bonuses=active_bonuses(v,false);
    if (bonuses.empty())
        c.label(640,595,19,dim,"DEFEATED     /     "+rival_pair(v.itinerary[v.encounter-1])+v.sweep_note(),true,1120);
    else bonus_strip(c,bonuses,594,"ACTIVE BONUSES");
    c.chrome_rule(68,619,1144);
    const bool pair=v.seat>=0;
    for (int i=0; i<2; ++i) {
        if ((cpu && i) || (pair && v.seat!=i)) continue;
        bool pad=v.inputs[i].pad;
        std::string commands = pad?"STICK    MOVE      A    CONFIRM":pair || i==0 ?
                                  "A / D    MOVE      F    CONFIRM":"ARROWS    MOVE      J    CONFIRM";
        const float x=cpu||pair?640:i?949:331;
        c.port_badge(x-190,650,i);
        c.label(x+25,650,22,white,commands,true,350);
    }
    const bool pad=v.inputs[pair?v.seat:0].pad;
    const char* history=cpu || pair ? (pad?"HOLD UP":"HOLD W") : (pad?"HOLD UP":"HOLD W OR UP");
    const auto map = cpu || pair ? (pad?"X":"H") : pad && v.inputs[1].pad ? "X" :
                     pad ? "X OR L" : v.inputs[1].pad ? "H OR X" : "H OR L";
    c.label(640,688,18,dim,std::string(history)+"    /    DEFEATED TEAMS          HOLD "+map+"    /    ROUTE MAP");
}

} // namespace local_play::art

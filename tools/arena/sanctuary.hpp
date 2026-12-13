#pragma once
#include "gallery.hpp"

namespace local_play::art {

inline std::string result_line(const View& v,bool show_number=true) {
    const std::string prefix=show_number ? "FIGHT "+std::to_string(v.encounter)+"    /    " : "";
    if (v.trial_prize(v.encounter)) return prefix+"Trial cleared    /    +1 HEART EARNED";
    if (v.goal_result.empty()) return {};
    return prefix+describe(v.challenge).title+
           "    /    "+v.goal_result+(v.rewarded?"    /    +1 HEART EARNED":"    /    BONUS MISSED");
}

inline std::string team_name(const std::array<std::uint8_t,2>& pair) {
    return std::string(names[pair[0]])+"  +  "+names[pair[1]];
}

// Keep the original fighter names alongside the named team in both histories.
inline void history_pair(Canvas& c,float x,float y,float width,float size,
                         const std::array<std::uint8_t,2>& pair,const char* theme) {
    if (theme) c.label(x,y-10,18,gold,theme,true,width);
    c.label(x,theme?y+10:y,theme?19:size,white,team_name(pair),true,width);
}

// A held local view. No menu packets or campaign decisions depend on it.
inline void hall(Canvas& c, const View& v) {
    const auto wins = v.encounter;
    const unsigned columns = (wins+7)/8, rows = (wins+columns-1)/columns;
    const auto tally=v.goals_played ? "     /     "+std::to_string(v.earned_hearts)+" OF "+
        std::to_string(v.goals_played)+" GOALS MET" : "";
    c.label(640,62,23,gold,"SANCTUARY     /     "+std::to_string(wins)+" OF "+std::to_string(v.total)+" WON"+tally+v.doubles_note()+v.sweep_note(),true,1150);
    c.label(640,129,62,white,"Defeated teams");
    if (v.walking && (v.rewarded || !v.goal_result.empty()))
        c.label(640,174,20,v.rewarded?accent[0]:accent[1],result_line(v),true,1080);
    else c.label(640,174,19,dim,"NEXT    /    "+team_name(v.upcoming.opponents));
    const float width = std::min(535.f,1180.f/columns);
    for (unsigned i=0; i<wins; ++i) {
        float x = 640 + (int(i/rows)-(columns-1)*.5f)*width;
        float y = 400 + (int(i%rows)-(rows-1)*.5f)*53;
        c.box(x-width*.5f+7,y-23,width-14,46,IM_COL32(11,14,39,226),9);
        const auto& defeated=v.itinerary[i];
        c.glint(x-width*.5f+29,y,defeated.theme?12:8,defeated.theme?gold:accent[0]);
        c.label(x-width*.5f+56,y,19,gold,std::to_string(i+1));
        history_pair(c,x+32,y,width-100,24,defeated.opponents,defeated.theme);
    }
    if (v.score.rounds==v.attempts) {
        for (unsigned i=0;i<2;++i) {
            const auto& p=v.score.players[i];
            const auto stat=std::string(i?"P2":"P1")+"    /    "+std::to_string(p.kos)+" KO"+
                (p.kos==1?"":"s")+"    /    "+std::to_string(std::lround(p.dealt))+"% dealt";
            c.label(i?938:342,649,22,accent[i],stat);
        }
    }
    if (v.walking) {
        const auto owner=v.guide.owner;
        const auto step=v.inputs[owner].pad || (v.seat<0 && owner)?"LEFT / RIGHT":"A / D";
        c.label(640,685,20,accent[owner],std::string(step)+"    ROUTE MAP"+duo_prompt(v,owner)+"       "+team_key(v,owner)+"    TEAM STATS       /       RELEASE "+guide_key(v,owner)+"    RETURN");
    } else c.label(640,685,19,dim,"Release up to return");

}

inline void ellipse(Canvas& c, float x, float y, float a, float b, ImU32 color, float stroke=0) {
    ImVec2 r{a*c.scale,b*c.scale};
    if (stroke) c.d->AddEllipse(c.pt(x,y),r,color,0,52,c.scale*stroke);
    else c.d->AddEllipseFilled(c.pt(x,y),r,color,0,52);
}

inline void portal(Canvas& c, float x) {
    constexpr float y=317;
    for (int i=9; i>0; --i) ellipse(c,x,y,68+i*5,89+i*4,IM_COL32(255,184,97,9));
    ellipse(c,x,y,76,102,ink);
    ellipse(c,x,y,74,100,gold,2);
    ellipse(c,x,y,66,92,IM_COL32(170,110,173,255),3);
    for (int i=12; i>0; --i)
        ellipse(c,x,y,5*i,7*i,IM_COL32(44+10*i,38+4*i,99+8*i,255));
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
    constexpr auto stone=IM_COL32(39,32,76,255);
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
        const auto color=accent[player];
        ellipse(c,x,411,24,5,IM_COL32(1,2,23,184));
        for (int i=3; i; --i) ellipse(c,x,y,23+i*5,20+i*5,(color&0xffffff)|IM_COL32(0,0,0,18));
        c.tri(x-15,y-9,x-9,y-31,x+3,y-14,color);
        ellipse(c,x,y,23,20,color);
        ellipse(c,x,y,23,20,ready?white:ink,2);
        c.label(x,y,18,ink,player?"P2":"P1");
        if (ready) {
            c.box(x-33,y-51,66,24,ink,6);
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
    c.label(640,103,46,white,team_name(f.opponents),true,1070);
    const std::string next=f.finale==Finale::boss ? "BOSS DUO    /    Both rivals have 2 stocks" :
        f.finale==Finale::encore?std::string("ENCORE    /    ")+names[f.opponents[0]]+" has 2 stocks":
        finale?"FINALE":f.theme?std::string("THEMED DUO    /    ")+f.theme:"UP NEXT";
    c.label(640,149,23,(f.finale!=Finale::elite || f.theme)?gold:dim,next+"     /     "+f.name+"     /     "+cpu_level(f));
    if (f.challenge!=Challenge::none) c.label(640,187,21,gold,bonus_line(v,f.challenge));
    else if (v.trial_prize(v.encounter+1)) c.label(640,187,21,gold,"TRIAL    /    WIN FOR +1 HEART");
    else if (v.rewarded || v.challenge!=Challenge::none)
        c.label(640,187,22,v.rewarded?gold:accent[1],result_line(v),true,1060);

    constexpr float stations[]={250,640,1030};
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
    for (unsigned i=0; i<2; ++i) {
        const float x=stations[i+1];
        const auto color=v.hearts?accent[i]:dim;
        c.label(x,240,23,color,std::string(i?"P2   /   ":"P1   /   ")+names[menu.fighter[i]],true,315);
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
    else c.label(640,559,23,white,cpu?"Heal one teammate or go straight to the next fight.":
        "Meet at the same spot. Healing costs one shared Heart.");
    c.label(640,595,19,dim,"DEFEATED     /     "+team_name(v.itinerary[v.encounter-1].opponents)+v.sweep_note(),true,1100);
    c.line(68,619,1212,619,IM_COL32(106,103,145,100));
    const bool pair=v.seat>=0;
    for (int i=0; i<2; ++i) {
        if ((cpu && i) || (pair && v.seat!=i)) continue;
        bool pad=v.inputs[i].pad;
        std::string commands = pad?"STICK    MOVE      A    CONFIRM":pair || i==0 ?
                                  "A / D    MOVE      F    CONFIRM":"ARROWS    MOVE      J    CONFIRM";
        c.label(cpu||pair?640:i?949:331,650,22,accent[i],std::string(i?"P2      ":"P1      ")+commands);
    }
    const bool pad=v.inputs[pair?v.seat:0].pad;
    const char* history=cpu || pair ? (pad?"HOLD UP":"HOLD W") : (pad?"HOLD UP":"HOLD W OR UP");
    const auto map = cpu || pair ? (pad?"X":"H") : pad && v.inputs[1].pad ? "X" :
                     pad ? "X OR L" : v.inputs[1].pad ? "H OR X" : "H OR L";
    c.label(640,688,18,dim,std::string(history)+"    /    DEFEATED TEAMS          HOLD "+map+"    /    ROUTE MAP");
}

} // namespace local_play::art

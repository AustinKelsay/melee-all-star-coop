#pragma once
#include "canvas.hpp"
#include "field_preview.hpp"

namespace local_play::art {

inline void bonus_marker(Canvas& c, float x, float y) {
    for (float dx : {-4.f,4.f})
        c.d->AddCircleFilled(c.pt(x+dx,y-2),5.5f*c.scale,accent[1],18);
    c.tri(x-9,y,x+9,y,x,y+10,accent[1]);
}

// Browse the actual campaign plan. The highlighted fight stays local.
inline std::string guide_key(const View& v, unsigned owner) {
    if (v.inputs[owner].pad) return "Z";
    return (owner && v.seat<0) ? "O" : "Q";
}

inline std::string team_key(const View& v, unsigned owner) {
    if (v.inputs[owner].pad) return "X";
    return (owner && v.seat<0) ? "L" : "H";
}

inline std::string shield_key(const View& v, unsigned owner) {
    if (v.inputs[owner].pad) return "L OR R";
    return (owner && v.seat<0) ? "U" : "R";
}

inline std::string duo_prompt(const View& v, unsigned owner) {
    if (v.classic->lineup!=Lineup::themed) return "";
    const auto button=v.inputs[owner].pad ? "A" : owner && v.seat<0 ? "J" : "F";
    return std::string("       ")+button+"    NEXT DUO";
}

inline void draw_route_map(Canvas& c, const View& v) {
    const bool scout=v.preview.open;
    const auto& guide=scout ? v.preview : v.guide;
    const auto selected = guide.open ? guide.fight : v.panel.map_fight;
    const auto next = scout ? 1u : v.encounter+1;
    const auto& fight = v.itinerary.at(selected-1);
    const auto owner = guide.open ? guide.owner : v.panel.map_owner;
    const bool pad = v.inputs[owner].pad;
    const bool p2keys = owner && v.seat<0;
    const auto status = selected<next ? "CLEARED" : selected==next ? "UP NEXT" : "AHEAD";
    c.label(177,48,20,dim,std::to_string(v.cleared)+" / "+std::to_string(v.total)+" WON");
    c.label(640,48,23,gold,"CLASSIC    /    ROUTE MAP");
    c.label(1098,48,20,dim,"SEED "+std::to_string(v.classic->seed));
    c.label(640,108,51,white,std::string(names[fight.opponents[0]])+"  +  "+names[fight.opponents[1]],true,1100);
    const auto feature=FieldPreview(fight,selected==v.total).feature;
    const auto title=feature.empty() ? "FIGHT" : feature;
    c.label(640,155,24,dim,std::string(title)+"    /    "+fight.name+"    /    "+cpu_level(fight));
    if (fight.finale!=Finale::elite)
        c.label(640,192,22,gold,stock_rule(fight));
    else if (fight.challenge!=Challenge::none)
        c.label(640,192,21,accent[1],selected<next ? std::string("GOAL    /    ")+describe(fight.challenge).title :
                bonus_line(fight.challenge));
    else if (fight.theme) c.label(640,192,21,gold,"THEMED DUO");

    const bool two = v.total>13;
    auto point = [&](unsigned number) {
        const bool returning = number>13;
        const float t = returning ? (25-number)/11.f : (number-1)/float(std::min(v.total,13u)-1);
        const float bend = std::sin(3.141593f*t);
        return ImVec2{112+1056*t, two ? (returning ? 445+21*bend : 300-21*bend) : 385-50*bend};
    };
    for (unsigned n=1; n<v.total; ++n) {
        auto p=point(n), q=point(n+1);
        c.line(p.x,p.y,q.x,q.y,n<next ? accent[0] : IM_COL32(191,180,225,160),3);
    }
    for (unsigned n=1; n<=v.total; ++n) {
        const auto& row=v.itinerary[n-1];
        auto p=point(n);
        const bool won=n<next, focus=n==selected;
        const auto edge = n==next ? gold : won ? accent[0] : dim;
        c.d->AddCircleFilled(c.pt(p.x,p.y),24*c.scale,won?accent[0]:ink,44);
        c.d->AddCircle(c.pt(p.x,p.y),24*c.scale,edge,44,(n==next?4:1.5f)*c.scale);
        if (focus) c.d->AddCircle(c.pt(p.x,p.y),(31+2*std::sin(c.time*3))*c.scale,white,48,2*c.scale);
        c.label(p.x,p.y,24,won?ink:edge,std::to_string(n));
        const bool special=row.theme || n==v.total;
        if (special) c.glint(p.x-(row.challenge==Challenge::none?0:12),p.y-47,13,gold);
        if (row.challenge!=Challenge::none) bonus_marker(c,p.x+(special?12:0),p.y-47);
        if (focus) c.label(p.x,p.y+51,17,white,status);
    }
    c.box(150,553,980,52,IM_COL32(12,14,41,225),13);
    c.label(277,579,20,accent[0],"CLEARED");
    c.label(472,579,20,gold,"NEXT    /    "+std::to_string(next));
    c.glint(608,579,13,gold);
    c.label(751,579,20,white,"THEMED DUO OR FINALE");
    bonus_marker(c,934,579);
    c.label(1011,579,20,white,"BONUS");
    const auto horizontal=pad || p2keys ? "LEFT / RIGHT" : "A / D";
    if (v.walking) {
        c.label(640,643,21,accent[owner],std::string(owner?"P2     ":"P1     ")+horizontal+"    BROWSE       "+
                (pad || p2keys?"UP    ROSTER       DOWN    FINALE":"W    ROSTER       S    FINALE")+duo_prompt(v,owner));
        c.label(640,684,19,dim,team_key(v,owner)+"    TEAM STATS       /       RELEASE "+guide_key(v,owner)+"    RETURN");
        return;
    }
    const auto vertical=pad || p2keys ? "UP    NEXT       DOWN    FINALE" : "W    NEXT       S    FINALE";
    c.label(640,642,21,accent[owner],std::string(owner?"P2    /    ":"P1    /    ")+horizontal+
            "    BROWSE       "+vertical+duo_prompt(v,owner));
    if (scout)
        c.label(640,684,19,dim,"Release "+(pad?std::string("shield"):shield_key(v,owner))+" to return to fighter select");
    else
        c.label(640,684,19,dim,std::string("Release ")+(pad?"X":p2keys?"L":"H")+" to return to the vote");
}
} // namespace local_play::art

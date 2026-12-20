#pragma once
#include "canvas.hpp"
#include "field_preview.hpp"

namespace local_play::art {

inline std::string coins(unsigned n) {
    return std::to_string(n)+(n==1?" COIN":" COINS");
}
inline std::string offer_name(Offer o,bool solo=false) {
    if (o.item==Good::coins) return coins(event_coins);
    if (o.item==Good::pass) return "Saved coins";
    return std::string(describe(o.item,solo).name)+(o.price?"  "+coins(o.price):"");
}
inline std::string market_options(const Market& stop,bool shopping,bool solo=false) {
    if (!shopping) return offer_name(stop.event[0],solo)+"   or   "+offer_name(stop.event[1],solo);
    std::string text;
    for (auto offer:stop.shop) {
        if (!text.empty()) text+="  /  ";
        text+=std::string(describe(offer.item,solo).name)+" "+std::to_string(offer.price);
    }
    return text;
}
inline std::string equipped(const Inventory& bag,bool solo=false) {
    std::string list;
    for (auto item:upgrades) if (bag.has(item)) {
        if (!list.empty()) list+="    /    ";
        list+=describe(item,solo).name;
    }
    return list.empty()?"No upgrades yet":list;
}

inline void pro_marker(Canvas& c, float x, float y, bool faded=false) {
    c.chip(x-22,y-10,44,20,faded?dim:accent[0]);
    c.label(x,y,16,ink,"PRO");
}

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
    if (v.classic->lineup==Lineup::shuffle) return "";
    const auto button=v.inputs[owner].pad ? "A" : owner && v.seat<0 ? "J" : "F";
    return std::string("       ")+button+"    NEXT DUO";
}

inline void hidden_card(Canvas& c,const std::string& title,unsigned number,unsigned window) {
    c.plate(114,99,1052,119,steel,IM_COL32(19,41,78,255));
    for (int i=0;i<7;++i) for (int side:{-1,1})
        c.chip(636+side*(364+i*17)-12,113,32,86,IM_COL32(121,172,238,22+i*6));
    c.label(640,134,32,gold,"FOG OF WAR     /     "+title,true,686);
    c.label(640,185,21,dim,"Fight "+std::to_string(number)+"    /    Clear fight "+
            std::to_string(number-window)+" to reveal the rivals");
}

inline void route_node(Canvas& c,ImVec2 p,ImU32 edge,bool won,bool focused) {
    if (focused) {
        const float pulse=2*std::sin(c.time*3);
        c.chip(p.x-36,p.y-28-pulse,72,56+2*pulse,white);
        c.chip(p.x-34,p.y-26,68,52,ink);
    }
    c.plate(p.x-31,p.y-22,62,44,edge,won?accent[0]:edge==gold?cobalt:ink);
    if (won) c.chip(p.x-28,p.y-19,56,37,accent[0]);
}

// Branch cards and their paths use the same confirmed Journey as the vote.
// The itinerary holds the confirmed fight. The alternative stores the
// unchosen encounter, so both remain available for review.
inline void draw_trail_map(Canvas& c, const View& v) {
    const bool scout=v.preview.open;
    const bool deciding=v.panel.screen==Screen::decision;
    const auto& guide=scout ? v.preview : deciding ? v.pack : v.guide;
    const auto selected=guide.open ? guide.fight : v.panel.map_fight;
    const auto next=scout ? 1u : v.encounter+1;
    const auto owner=guide.open ? guide.owner : v.panel.map_owner;
    const bool pad=v.inputs[owner].pad, p2keys=owner && v.seat<0;
    const bool adventure=v.classic->mode==Mode::adventure;
    const bool fork=v.journey.fork(selected);
    const unsigned choice=v.journey.choice[selected-1];
    const auto& fight=v.itinerary.at(selected-1);
    const auto status=selected<next ? "CLEARED" : selected==next ? "UP NEXT" : "AHEAD";
    c.plate(50,24,1180,48,gold);
    c.label(177,48,20,dim,std::to_string(v.cleared)+" / "+std::to_string(v.total)+" WON");
    c.label(640,48,23,gold,std::string(adventure?"ADVENTURE":"ROGUELIKE")+"    /    ROUTE MAP");
    c.label(1098,48,20,dim,"SEED "+std::to_string(v.classic->seed));
    c.label(640,83,19,white,"FIGHT "+std::to_string(selected)+"    /    "+status);

    auto card=[&](float x, float width, const Encounter& f, const std::string& title,
                  unsigned side) {
        const bool chosen=side && choice==side;
        const bool rejected=side && choice && !chosen;
        const auto color=chosen?gold:rejected?dim:side==2?accent[1]:accent[0];
        c.panel(x-width/2,102,width,140,color);
        c.chip(x-width/2+7,108,width-14,28,ink);
        const auto twist=f.twist==Twist::none ? "" : "    /    "+std::string(f.twist_label());
        const auto bounty=f.bounty ? "    /    "+stock_reward(f) : "";
        c.label(x,122,20,color,title+twist+bounty+(chosen?"    /    CHOSEN":rejected?"    /    NOT CHOSEN":""),true,width-24);
        const FieldPreview field(f,selected==v.total);
        c.matchup(x,149,25,white,field.names(),width-30,f,23);
        c.label(x,176,20,dim,std::string(f.name)+"    /    "+cpu_level(f,true)+
                (f.theme?"    /    "+std::string(f.theme):""),true,width-28);
        const bool goal=f.challenge!=Challenge::none;
        const std::string title_line=goal ? std::string(field.bonus.title)+"     "+offer_text(f)+goal_coins_text(v) :
                                     selected==v.total ? field.feature : "NO BONUS GOAL";
        c.label(x,200,19,goal?accent[1]:dim,title_line,true,width-24);
        const auto detail=goal ? field.bonus.first+" "+field.bonus.second : stock_rule(f);
        std::string reward=detail;
        if (side && adventure && !goal)
            reward=f.path==Path::refuge ? (v.true_solo()?"HEAL P1 NOW":"HEAL THE HIGHER DAMAGE TO 0% NOW") :
                f.path==Path::shrine ? (v.true_solo()?"P1 AT 0% NOW":"BOTH AT 0% NOW") : f.path==Path::cache ? "+1 HEART NOW" : f.path==Path::spring ?
                "HEAL UP TO "+std::to_string(Journey::spring)+(v.true_solo()?"% NOW":"% EACH NOW") : offer_text(f);
        if (side && !adventure) {
            const auto& stop=v.journey.markets[selected-1];
            if (chosen && stop.receipt)
                reward="Picked    /    "+offer_name(stop.offer(side==1,stop.receipt-1),v.true_solo());
            else reward=market_options(stop,side==1,v.true_solo());
        }
        c.label(x,224,19,gold,reward,true,width-24);
    };
    const auto hidden=hidden_route_title(*v.classic,selected,next);
    if (!hidden.empty()) hidden_card(c,hidden,selected,v.classic->fog_window());
    else if (fork) {
        const auto& other=v.journey.alternative[selected-1];
        const auto& left=choice==2?other:fight;
        const auto& right=choice==2?fight:other;
        card(335,550,left,adventure?path_title(left.path):"SHOP",1);
        card(945,550,right,adventure?path_title(right.path):v.journey.markets[selected-1].event_name(),2);
    } else card(640,1160,fight,"ENCOUNTER",0);

    const bool two=v.total>13;
    auto point=[&](unsigned n) {
        const bool returning=n>13;
        const float t=returning ? (25-n)/11.f : (n-1)/float(std::min(v.total,13u)-1);
        return ImVec2{112+1056*t,two ? (returning?475.f:325.f) : 385.f};
    };
    const auto path=IM_COL32(192,184,226,110);
    for (unsigned n=1;n<v.total;++n) {
        const auto a=point(n), b=point(n+1);
        c.line(a.x,a.y,b.x,b.y,n<next?accent[0]:path,2.5f);
    }
    for (unsigned n=1;n<=v.total;++n) {
        const auto p=point(n);
        const auto edge=n==next?gold:n<next?accent[0]:dim;
        const bool focused=n==selected;
        const bool visible=v.classic->fight_visible(n,next);
        if (visible && v.journey.fork(n)) {
            const auto pick=v.journey.choice[n-1];
            for (unsigned side=1;side<=2;++side) {
                const float y=p.y+(side==1?-39.f:39.f);
                const bool chosen=pick==side, faded=pick && !chosen;
                const auto tone=faded?path:chosen?gold:side==1?accent[0]:accent[1];
                c.line(p.x-35,p.y,p.x,y,tone,2);
                c.line(p.x,y,p.x+35,p.y,tone,2);
                c.d->AddCircleFilled(c.pt(p.x,y),16*c.scale,ink,24);
                c.d->AddCircle(c.pt(p.x,y),16*c.scale,tone,24,(chosen?3.f:1.5f)*c.scale);
                const auto& market=v.journey.markets[n-1];
                const bool forge=!adventure && side==2 && (market.forge() || market.relic_forge());
                if (forge) c.glint(p.x,y,11,faded?dim:gold);
                else c.label(p.x,y,20,tone,side==1?(adventure?"+":"$"):(adventure?"!":"?"));
                if (focused) c.d->AddCircle(c.pt(p.x,y),21*c.scale,white,24,1.5f*c.scale);
                const bool primary=side==(pick ? pick : 1);
                const auto& encounter=primary?v.itinerary[n-1]:v.journey.alternative[n-1];
                if (encounter.pilot_count()) pro_marker(c,p.x+43,y,faded);
            }
            c.chip(p.x-21,p.y-14,42,28,ink);
            c.label(p.x,p.y,20,focused?white:edge,std::to_string(n));
        } else {
            route_node(c,p,edge,n<next,focused);
            c.label(p.x,p.y,20,n<next?ink:edge,visible || n==v.total ? std::to_string(n) : "?");
            if (n==v.total) c.glint(p.x,p.y-39,11,gold);
            if (visible && v.itinerary[n-1].pilot_count()) pro_marker(c,p.x,p.y+41);
        }
    }
    c.plate(150,553,980,52);
    c.label(adventure?300:238,579,19,accent[0],adventure?"+    GET NOW":"$    SHOP");
    c.label(adventure?512:378,579,19,accent[1],adventure?"!    EARN IT":"?    EVENT");
    if (!adventure) {
        c.glint(477,579,9,gold);
        c.label(528,579,19,gold,"FORGE");
    }
    c.label(744,579,19,gold,"GOLD    CHOSEN / NEXT");
    c.label(1020,579,19,dim,"DIM    NOT CHOSEN");
    c.plate(106,620,1068,44,port_color(owner));
    const auto horizontal=pad || p2keys ? "LEFT / RIGHT" : "A / D";
    if (deciding) {
        const auto home=adventure ? "NEXT" : "UPGRADES";
        c.label(640,643,21,white,std::string(horizontal)+"    BROWSE       "+
                (pad || p2keys?"UP    ":"W    ")+home+(pad || p2keys?"       DOWN    FINALE":"       S    FINALE")+duo_prompt(v,owner));
        c.label(640,684,19,dim,"Release "+guide_key(v,owner)+" to return to the choice");
        return;
    }
    if (v.walking) {
        c.label(640,643,21,white,std::string(owner?"P2     ":"P1     ")+horizontal+"    BROWSE       "+
                (pad || p2keys?"UP    ROSTER       DOWN    FINALE":"W    ROSTER       S    FINALE")+duo_prompt(v,owner));
        c.label(640,684,19,dim,team_key(v,owner)+(v.true_solo()?"    RUN STATS":"    TEAM STATS")+"       /       RELEASE "+guide_key(v,owner)+"    RETURN");
        return;
    }
    const auto vertical=pad || p2keys ? "UP    NEXT       DOWN    FINALE" : "W    NEXT       S    FINALE";
    c.label(640,642,21,white,std::string(owner?"P2    /    ":"P1    /    ")+horizontal+
            "    BROWSE       "+vertical+duo_prompt(v,owner));
    if (scout)
        c.label(640,684,19,dim,"Release "+(pad?std::string("shield"):shield_key(v,owner))+" to return to fighter select");
    else
        c.label(640,684,19,dim,std::string("Release ")+(pad?"X":p2keys?"L":"H")+" to return to the vote");
}

inline void draw_route_map(Canvas& c, const View& v) {
    if (branching(v.classic->mode)) return draw_trail_map(c,v);
    const bool scout=v.preview.open;
    const auto& guide=scout ? v.preview : v.guide;
    const auto selected = guide.open ? guide.fight : v.panel.map_fight;
    const auto next = scout ? 1u : v.encounter+1;
    const auto& fight = v.itinerary.at(selected-1);
    const auto owner = guide.open ? guide.owner : v.panel.map_owner;
    const bool pad = v.inputs[owner].pad;
    const bool p2keys = owner && v.seat<0;
    const auto status = selected<next ? "CLEARED" : selected==next ? "UP NEXT" : "AHEAD";
    c.plate(50,24,1180,48,gold);
    c.label(177,48,20,dim,std::to_string(v.cleared)+" / "+std::to_string(v.total)+" WON");
    c.label(640,48,23,gold,v.campaign_title()+"    /    ROUTE MAP");
    c.label(1098,48,20,dim,"SEED "+std::to_string(v.classic->seed));
    const auto hidden=hidden_route_title(*v.classic,selected,next);
    if (!hidden.empty()) hidden_card(c,hidden,selected,v.classic->fog_window());
    else {
        c.plate(51,76,1178,141,gold);
        const FieldPreview card(fight,selected==v.total);
        c.matchup(640,108,51,white,card.names(),1100,fight,43);
        const auto& feature=card.feature;
        const auto title=feature.empty() ? "FIGHT" : feature;
        c.label(640,155,24,dim,std::string(title)+"    /    "+fight.name+"    /    "+cpu_level(fight),true,1110);
        if (fight.finale!=Finale::elite || (fight.captain && fight.challenge==Challenge::none))
            c.label(640,192,22,gold,stock_rule(fight));
        else if (fight.challenge!=Challenge::none)
            c.label(640,192,21,accent[1],selected<next ? std::string("GOAL    /    ")+describe(fight.challenge,false,v.true_solo()).title :
                    bonus_line(v,fight));
        else if (fight.twist!=Twist::none) c.label(640,192,21,gold,fight.twist_detail());
        else if (fight.theme) c.label(640,192,21,gold,"THEMED DUO");
    }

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
        route_node(c,p,edge,won,focus);
        if (!v.classic->fight_visible(n,next)) {
            if (n==v.total) c.glint(p.x,p.y,15,gold);
            else c.label(p.x,p.y,24,dim,"?");
            continue;
        }
        c.label(p.x,p.y,24,won?ink:edge,std::to_string(n));
        const bool special=row.twist!=Twist::none || row.theme || n==v.total;
        if (special) c.glint(p.x-(row.challenge==Challenge::none?0:12),p.y-47,13,gold);
        if (row.challenge!=Challenge::none) bonus_marker(c,p.x+(special?12:0),p.y-47);
        const bool pro=row.pilot_count();
        if (pro) pro_marker(c,p.x,p.y+49);
        if (focus) c.label(p.x,p.y+(pro?73:51),17,white,status);
    }
    c.plate(150,553,980,52);
    c.label(277,579,20,accent[0],"CLEARED");
    c.label(472,579,20,gold,"NEXT    /    "+std::to_string(next));
    c.glint(608,579,13,gold);
    c.label(751,579,20,white,"FEATURED FIGHT");
    bonus_marker(c,934,579);
    c.label(1011,579,20,white,"BONUS");
    c.plate(106,620,1068,44,port_color(owner));
    const auto horizontal=pad || p2keys ? "LEFT / RIGHT" : "A / D";
    if (v.walking) {
        c.label(640,643,21,white,std::string(owner?"P2     ":"P1     ")+horizontal+"    BROWSE       "+
                (pad || p2keys?"UP    ROSTER       DOWN    FINALE":"W    ROSTER       S    FINALE")+duo_prompt(v,owner));
        c.label(640,684,19,dim,team_key(v,owner)+(v.true_solo()?"    RUN STATS":"    TEAM STATS")+"       /       RELEASE "+guide_key(v,owner)+"    RETURN");
        return;
    }
    const auto vertical=pad || p2keys ? "UP    NEXT       DOWN    FINALE" : "W    NEXT       S    FINALE";
    c.label(640,642,21,white,std::string(owner?"P2    /    ":"P1    /    ")+horizontal+
            "    BROWSE       "+vertical+duo_prompt(v,owner));
    if (scout)
        c.label(640,684,19,dim,"Release "+(pad?std::string("shield"):shield_key(v,owner))+" to return to fighter select");
    else
        c.label(640,684,19,dim,std::string("Release ")+(pad?"X":p2keys?"L":"H")+" to return to the vote");
}
} // namespace local_play::art

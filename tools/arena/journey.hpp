#pragma once
#include "canvas.hpp"
#include "decision_prompt.hpp"
#include "market_art.hpp"
#include "recovery.hpp"

namespace local_play::art {
inline void trail_symbol(Canvas& c,float x,float y,Path path,ImU32 tone) {
    c.d->AddCircleFilled(c.pt(x,y),29*c.scale,ink,40);
    c.d->AddCircle(c.pt(x,y),29*c.scale,tone,40,2*c.scale);
    if (path==Path::cache) {
        c.box(x-18,y-14,36,29,tone,5);
        c.box(x-15,y-11,30,23,ink,3);
        c.line(x-16,y-2,x+16,y-2,tone,3);
        c.box(x-5,y-6,10,12,gold,2);
        c.glint(x+14,y-13,7,white);
    } else if (path==Path::refuge) {
        c.tri(x-21,y+14,x,y-20,x+21,y+14,tone);
        c.tri(x-10,y+14,x,y-5,x+10,y+14,ink);
        c.glint(x+14,y-12,7,gold);
    } else if (path==Path::shrine) {
        c.tri(x-21,y-7,x,y-21,x+21,y-7,tone);
        c.box(x-18,y-7,36,3,gold);
        for (int side:{-1,1}) c.box(x+side*13-2,y-4,4,18,tone);
        c.box(x-19,y+14,38,4,tone,2);
        c.box(x-3,y-2,6,14,white,1);
        c.box(x-7,y+2,14,6,white,1);
        c.glint(x,y-13,5,white);
    } else if (path==Path::gauntlet) {
        // Twin chevrons for the two guaranteed Hearts.
        for (int offset:{-9,4}) {
            c.line(x-16,y+offset,x,y+offset+10,tone,6);
            c.line(x+16,y+offset,x,y+offset+10,tone,6);
        }
        c.glint(x,y-12,9,gold);
    } else if (path==Path::captain) {
        c.tri(x-18,y-11,x-13,y+8,x,y+8,gold);
        c.tri(x+18,y-11,x+13,y+8,x,y+8,gold);
        c.tri(x-11,y+8,x,y-17,x+11,y+8,gold);
        c.box(x-13,y+11,26,4,gold,2);
        c.glint(x,y+1,5,ink);
        c.glint(x,y-17,5,white);
    } else if (path==Path::trial) {
        c.line(x-11,y-17,x-11,y+16,tone,3);
        c.tri(x-10,y-15,x+18,y-6,x-10,y+4,tone);
        c.line(x-17,y+16,x-5,y+16,tone,3);
        c.glint(x-11,y-17,5,white);
    } else if (path==Path::summit) {
        c.tri(x-21,y+12,x-7,y-10,x+6,y+12,tone);
        c.tri(x-7,y+12,x+6,y-16,x+21,y+12,tone);
        c.tri(x-4,y+12,x+6,y-8,x+16,y+12,ink);
        c.glint(x-10,y-14,6,white);
    } else {
        for (int i=0;i<3;++i) {
            const float w=18-3*i;
            c.d->AddEllipse(c.pt(x,y+6+i*5),{w*c.scale,3*c.scale},tone,0,28,c.scale*1.8f);
        }
        c.tri(x,y-19,x+7,y-4,x-7,y-4,tone);
        c.d->AddCircleFilled(c.pt(x,y-5),7*c.scale,tone,24);
        c.glint(x-3,y-6,4,white);
    }
}

inline bool highlighted(const Panel& p, unsigned option) {
    return p.selection[0]==option || p.selection[1]==option;
}
inline void votes(Canvas& c,const View& v,bool cpu,unsigned option,float x,float y,float width) {
    const auto& p=v.panel;
    const float w=std::min(188.f,(width-38)/2);
    for (unsigned i=0;i<(cpu?1u:2u);++i) {
        if (p.selection[i]!=option) continue;
        const float cx=cpu?x:x+(i?1:-1)*(w+10)*.5f;
        const bool lock=p.locked[i];
        c.chip(cx-w/2,y-16,w,32,port_color(i));
        if (!lock) c.chip(cx-w/2+2,y-14,w-4,28,ink);
        c.label(cx,y,20,lock?ink:white,std::string(i?"P2":"P1")+(lock?"    READY":"    PICK"),true,w-10);
    }
}

inline void fork_card(Canvas& c,const View& v,bool cpu,unsigned side,float x) {
    const auto& p=v.panel;
    const bool focus=highlighted(p,side);
    const auto tone=side?accent[1]:accent[0];
    const auto& f=side?v.journey.alternative[v.encounter]:v.upcoming;
    const FieldPreview field(f,false);
    const bool adventure=v.classic->mode==Mode::adventure;
    const auto& market=v.journey.markets[v.encounter];
    const std::string name=adventure ? path_title(f.path) : (side?market.event_name():"Shop");
    const float y=focus ? 175 : 183;
    const ImU32 muted=IM_COL32(100,99,151,222);
    c.panel(x-279,y,558,362,focus?gold:muted);
    c.plate(x-268,y+10,536,75,focus?gold:muted,side?IM_COL32(92,34,88,255):IM_COL32(13,80,101,255));
    if (adventure) trail_symbol(c,x-195,y+48,f.path,tone);
    else good_icon(c,x-206,y+48,side?market.event[0].item:Good::coins,tone,1.2f);
    if (f.path==Path::gauntlet) {
        c.label(x,y+33,35,tone,name,true,328);
        c.label(x+24,y+67,20,gold,f.extra_stocks()?"DOUBLE STAKES    /    2-STOCK CAPTAIN":"DOUBLE STAKES",true,360);
    } else if (f.bounty) {
        c.label(x,y+33,35,tone,name,true,328);
        c.label(x,y+67,20,gold,"CAPTAIN    /    "+stock_reward(f),true,338);
    } else c.label(x,y+48,46,tone,name,true,328);
    if (!adventure && side && (market.forge() || market.relic_forge())) {
        c.glint(x+200,y+43,16,gold);
        c.glint(x+219,y+59,7,white);
    }
    c.matchup(x,y+117,31,white,field.names(),507,f,33);
    const auto twist=f.twist==Twist::none ? "" : std::string(f.twist_label())+"    /    ";
    c.label(x,y+157,25,dim,twist+f.name+"     /     "+cpu_level(f,true),true,515);
    c.line(x-235,y+187,x+235,y+187,muted);
    const bool full=!v.damage[0] && !v.damage[1];
    if (!adventure) {
        c.label(x,y+209,24,gold,market_options(market,!side,v.true_solo()),true,514);
        const bool short_on_coins=!side && !v.journey.inventory.can_buy(market);
        const auto is_meal=[](Offer o) {return o.item==Good::meal;};
        const bool meal=side ? std::any_of(market.event.begin(),market.event.end(),is_meal)
                             : std::any_of(market.shop.begin(),market.shop.end(),is_meal);
        const std::string hint=short_on_coins ? "No affordable items. You can still save coins." :
            side && market.altar() ? "CURSED   /   A permanent bonus with a drawback." :
            meal ? meal_hint(side,v.damage[0],v.damage[1],v.true_solo()) :
            side && market.armory() ? "Choose a free tonic for the next fight only." :
            side && (market.forge() || market.relic_forge()) ? "Rare event. Choose one free upgrade for this Run." :
            side ? "Choose one free gift before the fight" : "Spend coins on one item or save them";
        c.label(x,y+239,19,short_on_coins || (meal && full)?accent[1]:dim,hint,false,490);
        if (f.challenge==Challenge::none) c.label(x,y+273,21,dim,"No bonus goal");
        else {
            c.label(x,y+264,21,white,std::string(field.bonus.title)+"    /    "+offer_text(f)+goal_coins_text(v),true,510);
            c.label(x,y+286,19,dim,field.bonus.first+" "+field.bonus.second,false,511);
        }
    } else if (f.path==Path::refuge) {
        const unsigned seat=refuge_seat(v.damage[0],v.damage[1]);
        c.label(x,y+219,27,gold,v.true_solo()?"Fully heal now":"Fully heal the more hurt teammate now");
        c.label(x,y+262,23,full?accent[1]:white,full ? (v.true_solo()?"Already at 0%":"Both already at 0%") :
                "P"+std::to_string(seat+1)+"   /   "+std::to_string(v.damage[seat])+"% to 0%",false,498);
    } else if (f.path==Path::cache) {
        c.label(x,y+219,27,gold,"Take 1 shared Heart now");
        c.label(x,y+262,23,white,std::to_string(v.hearts)+" to "+std::to_string(v.hearts+1)+
                " Hearts    /    Use it or save it",false,498);
    } else if (f.path==Path::spring || f.path==Path::shrine) {
        const bool shrine=f.path==Path::shrine;
        const auto heal=shrine ? std::max(v.damage[0],v.damage[1]) : Journey::spring;
        c.label(x,y+219,27,gold,shrine ? (v.true_solo()?"Fully heal now":"Fully heal both players now") :
                "Recover up to "+std::to_string(heal)+(v.true_solo()?"% now":"% each now"));
        c.label(x,y+262,23,full?accent[1]:white,recovery_summary(v.damage[0],v.damage[1],heal,v.true_solo()),false,498);
    } else {
        const bool goal=f.challenge!=Challenge::none;
        const auto payout=f.path==Path::trial && goal ? "GOAL REWARD    /    "+offer_text(f) : offer_text(f);
        c.label(x,y+(goal?211:219),26,gold,payout,true,499);
        if (goal) {
            c.label(x,y+246,24,white,field.bonus.title,true,498);
            c.label(x,y+275,21,dim,field.bonus.first+" "+field.bonus.second,false,508);
        } else c.label(x,y+262,23,white,"No extra goal required",false,507);
    }
    votes(c,v,cpu,side,x,y+319,550);
}

inline void decision_prompt(Canvas& c,const View& v,bool cpu) {
    const DecisionNotice notice(v,cpu);
    if (notice.releasing) {
        c.label(640,589,29,gold,notice.text);
        c.label(640,656,23,white,release_help);
        return;
    }
    c.label(640,589,26,notice.blocked?accent[1]:notice.split?gold:white,notice.text,false,1100);
    if (v.panel.both()) return;
    auto prompt=[&](unsigned seat) {
        const float x=cpu || v.seat>=0 ? 640 : seat ? 940 : 340;
        c.label(x,656,23,port_color(seat),std::string(seat?"P2     ":"P1     ")+decision_keys(v,seat),true,552);
    };
    if (v.seat>=0) prompt(unsigned(v.seat));
    else {
        prompt(0);
        if (!cpu) prompt(1);
    }
    const auto seat=v.seat>=0?unsigned(v.seat):0u;
    const auto key=guide_key(v,seat);
    const auto hint=cpu || v.seat>=0 || key==guide_key(v,1)?key:key+" / "+guide_key(v,1);
    c.label(640,695,19,dim,"Hold "+hint+(v.classic->mode==Mode::adventure ?
            "   Route map":"   Upgrades and route map"),false,640);
}

inline void draw_stop(Canvas& c,const View& v,bool cpu) {
    const bool shopping=v.journey.pending==Decision::shop;
    const auto& bag=v.journey.inventory;
    const auto& market=v.journey.markets[v.encounter];
    c.label(640,96,54,white,shopping ? (v.true_solo()?"Shop":"Team shop") : market.event_name());
    const auto count=shopping?market.shop.size():market.event.size();
    const bool forge=!shopping && market.forge();
    const char* hint=!shopping && market.relic_forge() ? (v.true_solo()?"Forge one free upgrade.":"Forge one free upgrade for the team.") :
        !shopping && market.altar() ? "The curse lasts for this Run. Take the other gift to avoid it." :
        forge ? "Rare event. Choose one free upgrade for this Run." :
        !shopping && market.armory() ? "Transform for one fight. Choose a tonic for free." :
        !shopping ? (v.true_solo()?"Choose one free gift.":"Choose one free gift for your team.") :
        market.rerolled ? "Choose one of the new offers or save your coins." :
        bag.can_buy(market) ? "Buy one item, save coins or reroll once." :
        "No affordable items. Save coins to continue.";
    c.label(640,144,22,dim,hint,false);
    for (unsigned i=0;i<count;++i) {
        const auto offer=market.offer(shopping,i);
        const auto item=offer.item;
        const auto info=stop_detail(item,v.damage[0],v.damage[1],v.true_solo());
        const bool focus=highlighted(v.panel,i);
        const bool available=shopping ? bag.can_choose(market,i) : bag.affordable(offer);
        const auto color=!available || cursed(item)?accent[1]:upgrade(item)?accent[0]:gold;
        const auto trim=focus?color:IM_COL32(96,93,140,232);
        const float x=shopping ? 252+388*i : 340+600*i;
        const float w=shopping ? 362 : 550;
        const float y=(shopping?172:209)+(focus?0:6);
        c.panel(x-w/2,y,w,291,trim);
        c.plate(x-w/2+8,y+9,w-16,60,focus?gold:trim);
        good_icon(c,x-w/2+42,y+39,item,color,.95f);
        c.label(x+23,y+39,30,white,info.name,true,w-90);
        const auto kind=cursed(item) ? "CURSED   /   THIS RUN" : upgrade(item) ? "THIS RUN" :
                          tonic(item)!=Tonic::none ? "NEXT FIGHT" : "INSTANT";
        const auto price=shopping ? coins(offer.price)+"    /    " : "";
        c.label(x,y+91,21,color,price+kind,true,w-28);
        c.label(x,y+123,23,white,info.first,false,w-28);
        const bool no_heal=item==Good::meal && !v.damage[0] && !v.damage[1];
        c.label(x,y+150,23,no_heal?accent[1]:white,info.second,no_heal,w-28);
        c.label(x,y+181,20,accent[0],synergy_preview(item,bag),true,w-28);
        std::string change;
        if (!available) change=bag.coins<offer.price?coins(offer.price-bag.coins)+" SHORT":"ALREADY OWNED";
        else if (shopping) change=coins(bag.coins-offer.price)+" LEFT";
        else if (forge) change=forge_preview(item,bag,v.upcoming,v.encounter+1);
        else if (item==Good::coins) change=coins(bag.coins+event_coins)+" TOTAL";
        else if (item==Good::heart) change=std::to_string(v.hearts+1)+(v.hearts?" HEARTS TOTAL":" HEART TOTAL");
        else if (item==Good::meal) change=no_heal ? "FREE GIFT" : "UP TO "+std::to_string(meal_heal)+(v.true_solo()?"%":"% EACH");
        else change="FREE UPGRADE";
        if (!available && rejected_offer(v,i)) {
            c.chip(x-112,y+197,224,34,accent[1]);
            c.label(x,y+214,21,ink,change,true,212);
        } else c.label(x,y+214,20,available?gold:accent[1],change,true,w-30);
        votes(c,v,cpu,i,x,y+257,w);
    }
    if (!shopping) return;
    auto action=[&](unsigned option,float x,const char* title,const std::string& detail) {
        const bool available=bag.can_choose(market,option);
        const auto tone=available?gold:accent[1];
        c.panel(x-285,486,570,70,highlighted(v.panel,option)?tone:steel);
        c.label(x-132,508,24,available?white:dim,title,true,260);
        c.label(x-132,536,18,tone,detail,true,260);
        votes(c,v,cpu,option,x+139,521,276);
    };
    action(Market::save,340,"Save coins",coins(bag.coins)+" LEFT");
    action(Market::reroll,940,"Reroll Shop",market.rerolled?"USED THIS STOP":
           bag.reroll_cost()?coins(bag.reroll_cost()):"FREE");
}

inline void draw_decision(Canvas& c,const View& v,bool cpu) {
    if (v.pack.open) {
        if (v.pack.fight) draw_route_map(c,v);
        else draw_pack(c,v);
        return;
    }
    const auto n=v.encounter+1;
    const auto& bag=v.journey.inventory;
    const bool rogue=v.classic->mode==Mode::roguelike;
    c.label(640,37,20,gold,v.campaign_title()+"    /    FIGHT "+std::to_string(n)+" OF "+std::to_string(v.total));
    c.label(194,54,20,dim,"P1   "+std::to_string(v.damage[0])+"%"+(v.true_solo()?"":"     P2   "+std::to_string(v.damage[1])+"%"));
    const auto stock=std::to_string(v.hearts)+(v.hearts==1?" HEART":" HEARTS");
    if (rogue) {
        c.label(1086,46,24,gold,coins(bag.coins)+"      /      "+stock,true,303);
        const auto earned=v.journey.pending==Decision::fork ? "+"+std::to_string(bag.last_income)+" from last fight" : v.true_solo()?"":"Shared by both players";
        c.label(1086,77,19,dim,earned,false,305);
        if (v.journey.pending==Decision::fork)
            c.label(1086,105,18,gold,win_effects(bag),true,330);
    } else c.label(1086,54,20,dim,stock);
    if (v.journey.pending!=Decision::fork) {
        draw_stop(c,v,cpu);
        decision_prompt(c,v,cpu);
        return;
    }
    c.label(640,94,57,ink,"Choose your path");
    c.label(640,90,57,white,"Choose your path");
    for (int i=0;i<2;++i) {
        const float x=i?940:340;
        const bool focus=highlighted(v.panel,i);
        const auto tone=focus?accent[i]:IM_COL32(133,123,170,200);
        c.line(640,140,x,140,tone,3);
        c.line(x,140,x,184,tone,3);
        if (focus) c.glint(640+(x-640)*std::fmod(.75f*c.time,1.f),140,8,white);
        fork_card(c,v,cpu,i,x);
    }
    c.glint(640,140,13,gold);
    decision_prompt(c,v,cpu);
}
}

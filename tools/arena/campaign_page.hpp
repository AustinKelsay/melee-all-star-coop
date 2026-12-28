#pragma once
#include "room_objects.hpp"
#include "view.hpp"
#include <cstdio>
#include "result_prompt.hpp"
#include "rules_text.hpp"
#include "medal_text.hpp"
#include "exit_prompt.hpp"
#include "treatment.hpp"
#include "fight_label.hpp"
#include "decision_prompt.hpp"
#include "market_text.hpp"
#include "recovery.hpp"
#include "upgrade_text.hpp"
#include "roster_prompt.hpp"
#include "../desktop/home.hpp"

namespace local_play {
inline void line(CampaignPage& page,int i,const std::string& text) {
    std::snprintf(page.text[i],sizeof page.text[i],"%s",text.c_str());
}
inline void medal_page(CampaignPage& p,unsigned mask) {
    p.kind=LH_CAREER;
    p.section=1;
    line(p,0,"CAREER    /    MEDALS");
    for(unsigned i=0;i<std::size(art::medals);++i) {
        const auto& m=art::medals[i];
        if(mask&art::medal_bits[i]) p.goal|=1<<i;
        line(p,i+1,std::string(m.title)+"    /    "+m.first+" "+m.second);
    }
}
inline void trophy_page(CampaignPage& p,int id,int angle,int zoom,unsigned clears) {
    p.kind=LH_TROPHY;
    p.model[0]=id+1;
    p.angle=angle;
    p.zoom=zoom;
    p.goal=clears;
    p.cursor=id;
    line(p,0,"TROPHY ROOM");
    line(p,1,campaign::names[id]);
    line(p,2,clears&(1u<<id)?"Run cleared with this fighter":"Clear a Run with this fighter");
    unsigned count=0;
    for(;clears;clears>>=1) count+=clears&1;
    line(p,3,std::to_string(count)+" / 26 cleared");
}
inline void main_page(CampaignPage& p,const launcher::Home& h,bool pad) {
    p.kind=LH_MAIN;
    p.cursor=h.row;
    p.rows=h.count();
    line(p,0,"THE LAST HEART");
    using launcher::Page;
    p.section=int(h.page);
    constexpr const char* modes[]={"All-Star","Adventure","Roguelike","Boss Rush"};
    constexpr const char* levels[]={"Easy","Normal","Hard","Very Hard"};
    constexpr const char* style[]={"1 vs 1","Outnumbered","CPU Partner","Couch Co-op"};
    constexpr const char* items[]={"Preset","Off","Scrambles","Light","All"};
    constexpr const char* fire[]={"Preset","Off","On"};
    constexpr const char* launch[]={"Preset","1.0x","1.25x","1.5x"};
    constexpr const char* specials[]={"Preset","Off","Occasional","Mixed","Frequent"};
    if(h.page==Page::collection) {
        line(p,1,"CAREER & PRACTICE");
        line(p,2,"Career");
        line(p,4,"Trophy Room");
        line(p,6,"Practice");
        line(p,15,h.row==2?"Choose one All-Star fight. No career credit.":h.row?"Inspect all 26 fighters and your clear wall.":"Local records, medals and recent Runs.");
        line(p,17,pad?"A   Select       B   Back":"F   Select       G   Back");
        return;
    } else if(h.page==Page::career) {
        p.kind=LH_CAREER;
        p.section=h.career_tab;
        if(p.section==1) medal_page(p,h.medals);
        else if(p.section==3) {
            line(p,0,"CAREER    /    SANCTUARY SKIES");
            for(int i=0;i<6;++i) line(p,1+i,h.records[7+i]);
            if(h.can_cycle_sky()) line(p,16,pad?"A   Cycle unlocked skies":"F   Cycle unlocked skies");
        } else {
            line(p,0,p.section?"CAREER    /    RECENT RUNS":"CAREER    /    RECORDS");
            for(int i=0;i<(p.section?5:7);++i) line(p,1+i,h.records[i+(p.section?13:0)]);
            if(p.section && *p.text[1]) line(p,16,pad?"A   Browse Runs":"F   Browse Runs");
            if(!*p.text[1]) line(p,1,p.section?"No recorded Runs yet":"Career unavailable");
        }
        line(p,17,pad?"Left / Right   Page        B   Back":"Left / Right   Page        G   Back");
        return;
    } else if(h.page==Page::trophies) {
        trophy_page(p,h.fighter,h.angle,h.zoom,h.clears);
        line(p,17,pad?"Left / Right   Browse     Up / Down   Turn     A   Zoom     B   Back":
                      "Left / Right   Browse     Up / Down   Turn     F   Zoom     G   Back");
        return;
    } else if(h.page==Page::practice) {
        line(p,1,"PRACTICE    /    ALL-STAR");
        line(p,2,"Choose Fighters");
        line(p,4,"Fight"); line(p,5,std::to_string(h.drill));
        line(p,6,"Fight Range"); line(p,7,"1 to "+std::to_string(h.lengths[h.length]));
        line(p,8,"Difficulty"); line(p,9,levels[h.difficulty]);
        line(p,10,"Team"); line(p,11,style[h.practice_team]);
        line(p,15,"Practice one fight. No career credit.");
        line(p,17,pad?"Stick   Edit       Start   Play       B   Back":"WASD   Edit       P   Play       G   Back");
        return;
    } else if(h.page==Page::online) {
        line(p,1,"ONLINE CO-OP");
        line(p,2,"Create Room");
        line(p,4,"Join Room");
        line(p,15,h.failed?h.reason:"Play a Run with a friend using a four-character code.");
        line(p,17,pad?"A   Select          B   Back":"F   Select          G   Back");
        return;
    } else if(h.page==Page::code) {
        p.section=20;
        p.cursor=h.cursor;
        p.rows=0;
        line(p,1,"JOIN ROOM");
        line(p,2,h.code+std::string(4-h.code.size(),'-'));
        p.count=int(h.code.size());
        line(p,16,h.reason);
        line(p,15,h.code.size()==4?"Press A or Enter to join":"Choose a character or type the room code");
        line(p,17,pad?"Stick   Move       A   Choose       B   Erase / Back":"Arrows   Move       Enter   Choose       Esc   Erase / Back");
        return;
    } else if(h.page==Page::room) {
        p.section=21;
        p.rows=0;
        line(p,1,h.connected?h.connection():h.hosting?"SHARE THIS ROOM CODE":"JOINING ROOM");
        line(p,2,h.connected?"TEAM LOBBY":h.roomCode.empty()?"Connecting...":h.roomCode);
        const auto split=h.roomRules.find('\n');
        line(p,3,h.roomRules.substr(0,split));
        if(split!=std::string::npos) line(p,6,h.roomRules.substr(split+1));
        p.goal=h.hostReady+2*h.guestReady;
        line(p,4,h.hosting?"P1   YOU":"P1   HOST");
        line(p,5,h.hosting?"P2   GUEST":"P2   YOU");
        line(p,15,h.failed?"Could not start. Check both game files.":!h.connected?"Waiting for both players":
            h.ready()?"Ready! Waiting for your partner.":"Ready up when you want to play.");
        line(p,17,(h.connected?std::string(pad?"A   ":"F   ")+(h.ready()?"Cancel":"Ready")+"         ":"")+
            (pad?"B   Leave":"G   Leave"));
        return;
    } else if(h.page==Page::options) {
        const bool more=h.origin==Page::home;
        line(p,1,more?"OPTIONS":"FIGHT RULES");
        if(more) line(p,2,"Run Library & Settings");
        const int first=more?4:2;
        line(p,first,"Items"); line(p,first+1,items[h.items]);
        line(p,first+2,"Team Attack"); line(p,first+3,fire[h.team_attack]);
        line(p,first+4,"Launch Ratio"); line(p,first+5,launch[h.launch]);
        line(p,first+6,"Special Fights"); line(p,first+7,specials[h.special]);
        line(p,15,!h.row && more?"Presets, favorites, Run Codes and local settings.":"Preset uses the campaign default.");
        std::string controls=more && !h.row ?
            (pad?"A   Open       B   Back":"F   Open       G   Back") :
            (pad?"Stick   Edit       B   Back":"WASD   Edit       G   Back");
        if(more) controls+="       X   Direct & Setup";
        line(p,17,controls);
        return;
    } else if (!h.setup()) {
        line(p,1,"CHOOSE A MODE");
        line(p,2,"Solo");
        line(p,4,"Couch Co-op");
        line(p,6,"Online Co-op");
        line(p,8,h.engine?"Career & Practice":"More Options");
        if(h.engine) line(p,10,"More Options");
        constexpr const char* tips[]={"Fight alone or bring a CPU partner.","Two controllers. One shared pool of Hearts.",
            "Host a room or join with a code.","Run Library, settings and advanced rules."};
        if(h.engine && h.row<2) {
            std::string setup=std::string(modes[h.mode])+"   /   "+std::to_string(h.lengths[h.length])+
                              " fights   /   "+levels[h.difficulty];
            if(!h.row) setup+=std::string("   /   ")+style[h.format];
            line(p,15,setup);
            std::string overrides;
            auto add=[&](const char* label,const char* value) {
                if(!overrides.empty()) overrides+="  /  ";
                overrides+=label;
                overrides+=value;
            };
            if(h.items) add("Items ",items[h.items]);
            if(h.team_attack) add("Team Attack ",fire[h.team_attack]);
            if(h.launch) add("Launch ",launch[h.launch]);
            if(h.special) add("Specials ",specials[h.special]);
            line(p,16,overrides.empty()?"Edit rules and teams on the next screen.":overrides);
            line(p,17,pad?"A   Choose Fighters       B   Quit":"WASD   Move       F   Choose Fighters       G   Quit");
            return;
        }
        line(p,15,h.engine && h.row==3?"Records, 3D trophies and single-fight practice.":tips[std::min(3,h.row)]);
        line(p,17,pad?"A   Select       B   Quit":"WASD   Move       F   Select       G   Quit");
        return;
    } else {
        line(p,1,h.page==Page::host?"HOST ONLINE":h.party?"COUCH CO-OP":"SOLO");
        line(p,2,h.page==Page::host?"Create Room":"Choose Fighters");
        line(p,4,"Campaign");
        line(p,5,modes[h.mode]);
        line(p,6,"Run Length");
        line(p,7,std::to_string(h.lengths[h.length])+" fights");
        line(p,8,"Difficulty");
        line(p,9,levels[h.difficulty]);
        if(h.page==Page::run && !h.party) {
            line(p,10,"Team");
            line(p,11,style[h.format]);
        }
        if(h.page==Page::host) line(p,16,h.reason);
        line(p,15,"Left / Right   Change       Y   Fight Rules");
    }
    line(p,17,pad?"A   Select          B   Back          Start   Play":"WASD   Move          F   Select          G   Back          P   Play");
}

inline void choice_page(CampaignPage& p,const View& v,bool cpu) {
    using namespace campaign;
    const auto& menu=v.panel;
    const auto& bag=v.journey.inventory;
    const auto& market=v.journey.markets[v.encounter];
    const bool shop=v.journey.pending==Decision::shop;
    const bool fork=v.journey.pending==Decision::fork;
    const bool rogue=art::roguelike(v);
    p.kind=LH_CHOICE;
    p.rows=shop?Market::reroll+1:2;
    p.cursor=menu.selection[0];
    p.goal=cpu || v.true_solo()?-1:int(menu.selection[1]);
    p.count=menu.locked[0]+2*menu.locked[1];
    line(p,0,fork?"CHOOSE YOUR PATH":shop?"SHOP":market.event_name());
    line(p,1,"Fight "+std::to_string(v.encounter+1)+" / "+std::to_string(v.total)+"     P1  "+
        std::to_string(v.damage[0])+"%"+(v.true_solo()?"":"     P2  "+std::to_string(v.damage[1])+"%")+
        "     "+std::to_string(v.hearts)+(v.hearts==1?" Heart":" Hearts")+(rogue?"     "+art::coins(bag.coins):""));
    for(int i=0;i<p.rows;++i) {
        std::string name,detail;
        if(fork) {
            const auto& f=i?v.journey.alternative[v.encounter]:v.upcoming;
            name=rogue?(i?market.event_name():"Shop"):path_title(f.path);
            name+="     /     "+art::rival_pair(f);
            detail=f.name+std::string("    ")+art::cpu_level(f,true);
            if(f.twist!=Twist::none) detail+="    "+std::string(f.twist_label());
            std::string benefit;
            if(rogue) benefit=art::market_options(market,!i,v.true_solo());
            else if(f.path==Path::refuge) benefit="Heal P"+std::to_string(1+refuge_seat(v.damage[0],v.damage[1]))+" to 0%";
            else if(f.path==Path::cache) benefit="+1 Heart now";
            else if(f.path==Path::spring || f.path==Path::shrine)
                benefit=art::recovery_summary(v.damage[0],v.damage[1],f.path==Path::spring?Journey::spring:999,v.true_solo());
            line(p,12+i,benefit);
            line(p,14+i,art::bonus_line(v,f));
        } else if(i==Market::save) {
            name="Save coins";
            detail=art::coins(bag.coins)+" left";
        } else if(i==Market::reroll) {
            name="Reroll shop";
            detail=market.rerolled?"Already used":bag.reroll_cost()?art::coins(bag.reroll_cost()):"Free";
        } else {
            const auto offer=market.offer(shop,i);
            p.goods[i]=1+int(offer.item);
            const auto info=art::stop_detail(offer.item,v.damage[0],v.damage[1],v.true_solo());
            name=art::offer_name(offer,v.true_solo());
            detail=std::string(info.first)+"   "+info.second+"   "+art::synergy_preview(offer.item,bag);
        }
        if(shop && !bag.can_choose(market,i)) p.total|=1<<i;
        line(p,2+2*i,name);
        line(p,3+2*i,detail);
    }
    line(p,16,DecisionNotice(v,cpu).text);
    std::string keys;
    for(int i=0;i<(cpu?1:2);++i)
        if(v.seat<0 || v.seat==i) keys+=std::string(i?"   P2   ":"P1   ")+decision_keys(v,i);
    line(p,17,keys);
    line(p,18,std::string(v.inputs[v.seat<0?0:v.seat].pad?"Hold Z":"Hold Q")+
         (rogue?"   Upgrades and map":"   Route map"));
}

inline std::string bonus_strip(const View& v,bool fight) {
    std::string list=art::roguelike(v)?art::coins(v.journey.inventory.coins):"";
    for(const auto& bonus:art::active_bonuses(v,fight)) {
        if(!list.empty()) list+="   /   ";
        list+=bonus.caption();
    }
    return list;
}

inline void guide_details(CampaignPage& p,const View& v) {
    using namespace campaign;
    p.kind=LH_GUIDE;
    const auto& bag=v.journey.inventory;
    if(v.pack.open) {
        p.section=2;
        std::array<Good,std::size(upgrades)> available{};
        for(auto id:upgrades) {
            if(v.true_solo() && (id==Good::bell || id==Good::bond || id==Good::phoenix)) continue;
            if(bag.has(id)) p.goal|=1<<p.total;
            available[p.total++]=id;
        }
        p.cursor=(v.pack.bonus_step%p.total+p.total)%p.total;
        const Good item=available[p.cursor];
        p.goods[0]=int(item)+1;
        const auto info=describe(item,v.true_solo());
        line(p,0,"UPGRADES    /    "+art::coins(bag.coins));
        line(p,1,info.name);
        line(p,2,art::upgrade_label(item,bag,v.true_solo()));
        line(p,3,std::string(info.first)+" "+info.second);
        line(p,4,art::synergy_preview(item,bag));
        line(p,5,art::equipped(bag,v.true_solo()));
        line(p,6,team_combat_summary(art::preview_combat(v)));
        line(p,17,v.inputs[v.pack.owner].pad?"C-stick   Inspect     Left / Right   Map     Release Z   Back":
            v.pack.owner && v.seat<0?"7 / 8   Inspect     Arrows   Map     Release O   Back":"1 / 2   Inspect     A / D   Map     Release Q   Back");
    } else if(v.guide.team) {
        p.section=1;
        p.players=v.players();
        line(p,0,v.true_solo()?"RUN STATS":"TEAM STATS");
        for(int i=0;i<p.players;++i) {
            const int k=1+4*i;
            line(p,k,std::string(i?"P2   ":"P1   ")+names[v.panel.fighter[i]]);
            line(p,k+1,std::string(v.score.fell[i]?"Revived   ":"Carryover   ")+std::to_string(v.damage[i])+"%");
            for(int j=0;j<2;++j) {
                const auto& st=j?v.score.players[i]:v.score.last[i];
                line(p,k+2+j,v.score.rounds && v.score.rounds==v.attempts?
                    std::to_string(st.kos)+" KO   /   "+art::stat_percent(st.dealt)+" dealt   /   "+art::stat_percent(st.taken)+" taken":"Stats unavailable");
            }
        }
        line(p,9,std::to_string(v.hearts)+" Hearts    /    "+(v.opening?
            std::string("Next   P1  ")+std::to_string(team_opening(bag,v.upcoming.twist,v.opening->damage[0]))+"%"+
            (v.true_solo()?"":"    P2  "+std::to_string(team_opening(bag,v.upcoming.twist,v.opening->damage[1]))+"%"):"Votes differ"));
        auto bonuses=art::active_bonuses(v,false);
        if(!bonuses.empty()) {
            int n=bonuses.size(),i=(v.guide.bonus_step%n+n)%n;
            line(p,10,std::to_string(i+1)+" / "+std::to_string(n)+"    "+bonuses[i].caption()+"    "+bonuses[i].detail);
        }
        if(art::roguelike(v)) line(p,11,art::coins(bag.coins)+"    "+team_combat_summary(art::preview_combat(v)));
        line(p,17,"Left / Right   Bonuses      "+std::string(v.inputs[v.guide.owner].pad?"X":v.guide.owner && v.seat<0?"L":"H")+"   Back      Release   Resume");
    } else {
        line(p,0,"SANCTUARY    /    DEFEATED RIVALS");
        const auto ids=room_objects::defeated(v.itinerary,v.encounter);
        for(size_t i=0;i<ids.size();i+=2) {
            std::string row=names[ids[i]];
            if(i+1<ids.size()) row+="     /     "+std::string(names[ids[i+1]]);
            line(p,1+i/2,row);
        }
        line(p,15,std::to_string(ids.size())+" / 26 defeated     "+v.doubles_note()+v.sweep_note());
        line(p,17,"Left / Right   Map     "+std::string(v.inputs[v.guide.owner].pad?"X":v.guide.owner && v.seat<0?"L":"H")+"   Stats     Release   Resume");
    }
}

inline bool guide_page(CampaignPage& p,const View& v) {
    using namespace campaign;
    if(v.gallery.open) {
        const auto& g=v.gallery;
        const bool pad=v.inputs[g.owner].pad;
        if(g.wall) {
            trophy_page(p,g.fighter,g.angle,g.zoom,v.awards?v.awards->fighter_clears:0);
            line(p,17,pad?"Up / Down   Browse     C   Turn     A   Zoom     Left   Medals     Release Z   Back":
                 "Up / Down   Browse     1 / 2   Turn     F   Zoom     Left   Medals     Release   Back");
        } else {
            medal_page(p,v.awards?v.awards->earned():0);
            line(p,16,std::string("Sky   ")+v.sky.name()+(v.sky.error?"    Save failed":""));
            line(p,17,pad?"Right   Trophy Room       X   Sky       Release Z   Back":
                         "Right   Trophy Room       H   Sky       Release   Back");
        }
        return true;
    }
    const auto& g=v.preview.open?v.preview:v.pack.open?v.pack:v.guide;
    if(g.open && (g.team || !g.fight)) {
        guide_details(p,v);
        return true;
    }
    const auto selected=g.open?g.fight:v.panel.screen==Screen::rest?v.panel.map_fight:0u;
    if(g.team || !selected || selected>v.total) return false;
    const auto next=v.preview.open?1u:v.encounter+1;
    p.kind=LH_MAP;
    p.cursor=selected;
    p.count=next;
    p.total=v.total;
    line(p,0,v.campaign_title()+"    /    ROUTE MAP");
    line(p,1,"Fight "+std::to_string(selected)+" / "+std::to_string(v.total)+
         (selected<next?"    CLEARED":selected==next?"    UP NEXT":"    AHEAD"));
    for(unsigned i=0;i<v.total && i<25;++i) {
        if(!v.classic->fight_visible(i+1,next)) continue;
        p.revealed|=1u<<i;
        if(branching(v.classic->mode) && v.journey.fork(i+1)) {
            p.forks|=1u<<i;
            const auto& market=v.journey.markets[i];
            if(art::roguelike(v) && (market.forge() || market.relic_forge())) p.goal|=1u<<i;
            if(v.journey.choice[i]==1) p.path_a|=1u<<i;
            if(v.journey.choice[i]==2) p.path_b|=1u<<i;
        }
    }
    const auto k=selected-1;
    if(!v.classic->fight_visible(selected,next)) {
        line(p,2,art::hidden_route_title(*v.classic,selected,next));
        line(p,3,"Clear fight "+std::to_string(selected-v.classic->fog_window())+" to reveal this encounter");
    } else {
        const bool fork=p.forks&(1u<<k);
        const int pick=fork?v.journey.choice[k]:0;
        p.rows=fork?2:1;
        for(int i=0;i<p.rows;++i) {
            const auto& f=fork && ((pick==2) != bool(i))?v.journey.alternative[k]:v.itinerary[k];
            const auto col=2+5*i;
            const auto& stop=v.journey.markets[k];
            const std::string title=!fork?selected==v.total?"FINALE":"ENCOUNTER":
                art::roguelike(v)?i?stop.event_name():"SHOP":path_title(f.path);
            const auto twist=f.twist==Twist::none?"":"    /    "+std::string(f.twist_label());
            line(p,col,title+twist+(pick==i+1?"    /    CHOSEN":""));
            line(p,col+1,art::rival_pair(f));
            line(p,col+2,std::string(f.name)+"    /    "+art::cpu_level(f,true));
            line(p,col+3,art::bonus_line(v,f));
            if(fork && art::roguelike(v)) {
                if(pick==i+1 && stop.receipt)
                    line(p,col+4,"Picked    /    "+art::offer_name(stop.offer(i==0,stop.receipt-1),v.true_solo()));
                else line(p,col+4,art::market_options(stop,i==0,v.true_solo()));
            }
            else if(fork) line(p,col+4,f.path==Path::cache?"+1 Heart":f.path==Path::refuge?"Fully heal the most hurt fighter":
                f.path==Path::spring?"Heal up to "+std::to_string(Journey::spring)+"%":f.path==Path::shrine?"Full recovery":art::stock_rule(f));
            else line(p,col+4,f.twist!=Twist::none?f.twist_detail():art::stock_rule(f));
            for(unsigned j=0;j<f.enemy_count && j<(fork?1u:3u);++j)
                p.model[i+j]=int(f.opponents[j])+1;
            p.players=fork?2:std::min(3u,unsigned(f.enemy_count));
        }
    }
    line(p,16,"Seed "+std::to_string(v.classic->seed)+"      /      "+std::to_string(v.cleared)+" cleared");
    const char* home=v.preview.open?"First":v.pack.open && art::roguelike(v)?"Upgrades":
        v.guide.open?"Roster":"Next";
    line(p,17,std::string("Left / Right   Browse     Up   ")+home+"     Down   Finale     Release   Back");
    return true;
}

// Match stage IDs are not the menu's archive indices. Only expose a
// known stage. Zero means there is no establishing shot for this arena.
inline int stage_card(unsigned stage) {
    switch(stage) {
    case 3: return 19; case 4: return 1; case 5: return 3;
    case 6: return 13; case 7: return 11; case 8: return 7;
    case 9: return 15; case 10: return 17; case 12: return 4;
    case 13: return 5; case 14: return 6; case 17: return 10;
    case 28: return 27; case 29: return 28; case 30: return 29;
    case 31: return 25; case 32: return 26;
    default: return 0;
    }
}

inline void campaign_page(CampaignPage& p,const View& v,bool cpu,bool continuous=false) {
    using namespace campaign;
    // Keep the same lineup through the game's VS splash. Dropping LH_LOAD
    // here briefly restores the old portrait card before the countdown.
    if (!v.classic) return;
    if (v.true_solo() && p.costume_count && (v.game_over || v.panel.screen==Screen::loading || is_result(v.panel.screen))) {
        const int fighter=v.panel.fighter[0];
        if (fighter<26) p.outfit=1+lh_costume_index(v.panel.costume_steps,p.costume_count(fighter));
    }
    if (v.game_over) {
        p.kind=LH_HANDOFF;
        return;
    }
    if (v.intro && v.panel.screen!=Screen::loading) return;
    auto text=[&](int i,const std::string& label){ line(p,i,label); };
    const auto& menu=v.panel;
    const int me=v.seat<0?0:v.seat;
    const bool gamepad=v.inputs[me].pad;
    const int team=v.true_solo()?1:1+menu.team_color%3;
    const int rival=team==2?1:2;
    if(guide_page(p,v)) return;
    if(menu.screen==Screen::decision && !v.pack.open) {
        choice_page(p,v,cpu);
        return;
    }
    if(menu.screen==Screen::loading || (menu.screen==Screen::lobby && v.game_select && !v.roster_visible)) {
        p.kind=LH_LOAD;
        text(0,v.campaign_title());
        text(1,menu.screen==Screen::lobby?"CHOOSE FIGHTERS":v.walking?"SANCTUARY":
             "FIGHT "+std::to_string(v.encounter)+" / "+std::to_string(v.total));
        if(menu.screen!=Screen::lobby) {
            // Sanctuary shows the carry. The VS card shows what the game will load.
            const auto start=[&](int i) {
                return v.walking ? v.damage[i] : team_opening(v.journey.inventory,v.upcoming.twist,v.damage[i]);
            };
            const auto bonus=!v.walking && v.upcoming.twist==Twist::blitz ?
                "+"+std::to_string(blitz_damage)+"% each    /    " : std::string{};
            text(5,bonus+"P1   "+std::to_string(start(0))+"%    /    "+std::to_string(v.hearts)+(v.hearts==1?" Heart":" Hearts")+
                 (v.true_solo()?"":"    /    P2   "+std::to_string(start(1))+"%"));
        }
        if(v.walking) {
            text(2,v.revote?"VOTES SPLIT":"FIGHT "+std::to_string(v.encounter)+" CLEAR");
            text(3,v.revote?"No Heart spent":art::result_line(v,false));
            if(art::roguelike(v)) text(4,art::coins(v.journey.inventory.coins)+"    "+art::win_effects(v.journey.inventory));
        } else if(menu.screen!=Screen::lobby) {
            const auto& fight=v.upcoming;
            p.players=v.players();
            p.total=std::min<int>(fight.enemy_count,4-p.players);
            p.rows=stage_card(fight.stage);
            const bool boss=fight.finale==Finale::boss || (v.classic && v.classic->mode==Mode::bossrush);
            p.goal=boss || fight.captain;
            const art::FieldPreview preview(fight,v.encounter==v.total);
            text(2,boss?"BOSS BATTLE":fight.captain?"CAPTAIN":fight.finale==Finale::encore?"ENCORE":
                   v.encounter==v.total?"FINAL FIGHT":fight.twist==Twist::blitz?fight.twist_label():"");
            for(int i=0;i<p.players+p.total;++i) {
                const int id=i<p.players?menu.fighter[i]:fight.opponents[i-p.players];
                if(id>=26) continue;
                p.model[i]=id+1;
                p.team[i]=i<p.players?team:rival;
                text(10+i,i<p.players?names[id]:preview.opponent[i-p.players]);
            }
            text(3,v.upcoming.name);
            auto bonus=art::bonus_line(v,fight);
            if(bonus.empty()) {
                unsigned stocks=0;
                for(auto fighter:fight.enemies()) stocks+=fight.stocks(fighter);
                bonus=art::cpu_level(fight,true)+"    /    "+std::to_string(stocks)+
                    (stocks==1?" rival stock":" rival stocks");
            }
            text(4,bonus);
        }
        return;
    }
    if(v.walking) {
        if(menu.screen!=Screen::fight || v.guide.open) return;
        p.kind=LH_REST;
        p.players=v.players();
        p.section=v.native;
        p.count=int(v.portal.treatment());
        p.cursor=v.portal.agreed()?0:1;
        const auto& room=v.portal;
        const art::ExitPrompt exit(room,v.hearts,v.seat,v.inputs[0].pad,v.inputs[1].pad);
        text(10,exit.exit_label());
        text(14,exit.exit_label()+"  >");
        text(15,"<  "+exit.exit_label());
        text(11,exit.warning());
        text(12,exit.action);
        text(13,exit.undo);
        if(v.hearts && room.treatment()==Choice::save) for(unsigned i=0;i<v.players();++i) {
            art::HeartPrompt prompt(room,i,v.seat,v.inputs[0].pad,v.inputs[1].pad);
            const std::string name=i?"P2":"P1";
            std::string tag=name+"   "+(v.damage[i]?std::to_string(v.damage[i])+"%":"FULL");
            if(prompt.proposer>=0) tag+=prompt.proposer?"   P2 asks":"   P1 asks";
            else if(!prompt.key.empty() && !*v.guide.waiting_for()) {
                tag=prompt.key+"  Heal "+tag;
                p.goal|=1<<i;
            }
            text(8+i,tag);
        }
        text(7,bonus_strip(v,false));
        if(*v.guide.waiting_for()) text(7,v.guide.waiting_for());
        text(0,std::to_string(v.opening?v.opening->hearts:v.hearts));
        text(1,!v.portal.agreed()?"VOTES DIFFER":!v.hearts?"NO HEARTS":
               v.portal.treatment()==Choice::save?"SAVE HEARTS":
               v.portal.treatment()==Choice::heal_a?"HEAL P1":"HEAL P2");
        text(2,"NEXT   "+std::to_string(v.encounter+1)+" / "+std::to_string(v.total));
        text(3,art::rival_pair(v.upcoming));
        text(4,std::string(v.upcoming.name)+"   /   "+art::cpu_level(v.upcoming,true));
        text(5,gamepad?"Z   Guide":v.seat>=0 || cpu?"Q   Guide":"Q / O   Guide");
        if(v.upcoming.twist==Twist::blitz) {
            std::string preview="BLITZ +"+std::to_string(blitz_damage)+"%";
            if(v.opening) {
                auto start=[&](int i) {
                    return std::to_string(team_opening(v.journey.inventory,v.upcoming.twist,v.opening->damage[i]))+"%";
                };
                preview+=v.true_solo() ? "   /   Start at "+start(0) : "   /   P1 "+start(0)+"   P2 "+start(1);
            }
            text(16,preview);
        }
        const auto& next=v.upcoming;
        if(next.challenge==Challenge::none) text(6,art::offer_text(next));
        else {
            const auto goal=describe(next.challenge,next.extra_stocks(),v.true_solo());
            text(6,goal.first+" "+goal.second+"   /   "+art::goal_reward(next)+art::goal_coins_text(v));
            // A Captain or bounty pays for the win even if the goal is missed.
            text(18,art::stock_reward(next));
        }
        if(v.portal.rush) {
            const auto& rush=*v.portal.rush;
            text(17,rush.cleared?"CLEARED    +1 HEART":rush.expired?"TIME UP":rush.broken?v.rush_label():"BREAK 5 TARGETS    +1 HEART");
        }
        return;
    }
    if(menu.screen==Screen::lobby && v.game_select && v.roster_visible && !v.setup.open &&
       !v.preview.open && !v.gallery.open && !v.practice) {
        p.kind=LH_SELECT;
        p.section=continuous;
        p.rows=stage_card(v.upcoming.stage);
        p.team[0]=team;
        p.team[1]=v.true_solo()?rival:team;
        p.players=v.players();
        p.goal=v.rules_hover && !menu.locked[me];
        const RosterPrompt prompt(v,cpu);
        text(0,std::string(p.goal?(gamepad?"A":"F"):"Y")+(v.from_launcher || v.seat>=0?"   Info":"   Rules"));
        text(1,std::string(preset_names[unsigned(v.setup.active_preset(*v.classic))])+"  "+
             std::to_string(v.total)+"  /  "+v.classic->label());
        constexpr const char* teams[]={"Red","Blue","Green"};
        if(cpu && !v.single && v.seat<0 && !v.from_launcher) {
            text(14,std::string("Difficulty   ")+v.classic->label());
            text(15,std::string("Partner   ")+(v.true_solo()?"Off":v.setup.saved_pro?"Pro":"CPU"));
            text(17,std::string(preset_names[unsigned(v.setup.active_preset(*v.classic))])+"  /  "+
                    std::to_string(v.total)+" fights");
        }
        if (v.true_solo()) {
            text(2,gamepad?"C-Stick   Color":"1 / 2   Color");
            text(13,v.classic->solo_format==SoloFormat::one_v_one?"1 vs 1":"Outnumbered");
        } else text(2,std::string(gamepad?"C   ":"1 / 2   ")+teams[menu.team_color%3]+" team");
        for(int i=0;i<p.players;++i) {
            const bool bot=cpu && i;
            auto who=std::string(i?"P2":"P1");
            if(bot) who=v.setup.saved_pro?"Pro":"CPU Lv "+std::to_string(v.setup.saved_level);
            else if(v.seat==i) who+="   You";
            if((menu.placed[i] || menu.locked[i] || bot) && menu.fighter[i]<26) {
                p.model[i]=menu.fighter[i]+1;
                line(p,11+i,names[menu.fighter[i]]);
                p.count|=1<<i;
            } else if(p.hover[i]>0 && p.hover[i]<=26) {
                p.model[i]=p.hover[i];
                line(p,11+i,names[p.hover[i]-1]);
            }
            text(3+2*i,who);
            if(bot && *p.text[14] && *p.text[12]) text(6,p.text[12]);
            else if(v.true_solo() && !p.model[i] && prompt.action[i]=="Pick")
                text(4,gamepad?"Stick   Move hand       A   Pick":"WASD   Move hand       F   Pick");
            else text(4+2*i,prompt.key[i]+"   "+(prompt.action[i]=="Change"?"Repick":prompt.action[i]));
        }
        if(p.players==1 && p.model[0] && p.costume_count) {
            const int count=p.costume_count(p.model[0]-1);
            p.outfit=1+lh_costume_index(menu.costume_steps,count);
            text(3,"P1    Color "+std::to_string(p.outfit)+" / "+std::to_string(count));
            // The engine owns each fighter's palette order, including nonstandard costumes.
            if(p.team_costume) for(int t=1;t<=3;++t)
                if(p.team_costume(t,p.model[0]-1)==p.outfit-1) {
                    text(16,teams[t-1]);
                    break;
                }
            if(!*p.text[16] && p.outfit==1) text(16,"Default");
        }
        if(p.players==1 && v.upcoming.enemy_count && v.upcoming.opponents[0]<26) {
            p.model[1]=v.upcoming.opponents[0]+1;
            text(12,names[v.upcoming.opponents[0]]);
        }
        p.cursor=!prompt.start.empty();
        text(7,!prompt.release.empty()?prompt.release:p.cursor?prompt.start+(v.seat>=0?"   Ready":"   Fight"):
             menu.locked[me]?"Waiting for partner":"VS   "+art::rival_pair(v.upcoming));
        text(8,gamepad?"Hold L   Map       Z   Trophies":"Hold R   Map       Q   Trophies");
        if(v.single) {
            text(0,"PRACTICE");
            text(8,"Fight "+std::to_string(v.encounter)+" / "+std::to_string(v.total));
            text(9,"One fight   /   No career credit");
        } else text(9,prompt.sweep);
        text(10,v.menu_hold && *v.menu_hold?"Returning   "+std::to_string(*v.menu_hold)+"%":menu_shortcut(v));
        return;
    }
    if (v.panel.screen==Screen::lobby && v.setup.open && (!v.game_select || v.roster_visible)) {
        const auto& s=v.setup;
        const bool pad=v.inputs[v.seat<0?0:v.seat].pad;
        p.kind=LH_RULES;
        const auto list=s.layout(cpu);
        unsigned cursor=0;
        for(unsigned i=0;i<list.count;++i) if(list.fields[i]==s.row) cursor=i+1;
        const unsigned first=std::min(cursor>1?cursor-1:0u,list.count>3?list.count-3:0u);
        p.cursor=cursor-first;
        p.rows=std::min(4u,list.count+1);
        const char* tabs[]={"RUN","TEAM & OPTIONS","ENCOUNTER TYPES"};
        text(0,s.reviewing?"ROOM RULES":"FIGHT RULES");
        text(1,std::string(tabs[s.page])+"    /    "+std::to_string(cursor+1)+" of "+std::to_string(list.count+1));
        for(int i=0;i<p.rows;++i) {
            const auto at=first+i;
            const auto f=at?list.fields[at-1]:unsigned(Setup::preset_row);
            text(2+2*i,s.draft.true_solo() && f==Setup::level_row?"Scaling":rule_name(f));
            const auto label=rule_value(s,f);
            text(3+2*i,i==p.cursor && s.editable(f) && (!s.reviewing || f==Setup::encounters_row)?"<  "+label+"  >":label);
        }
        text(14,rule_value(s,Setup::preset_row)+"    /    Seed "+std::to_string(s.draft.seed));
        const auto detail=rules_detail(s);
        auto split=detail.size()>64?detail.rfind(' ',64):std::string::npos;
        text(15,detail.substr(0,split));
        if(split!=std::string::npos) text(16,detail.substr(split+1));
        else if(s.fight) text(16,v.rules_summary.matchup);
        const auto navigation=s.reviewing?"":pad?"Stick   Edit       ":"W / S   Move       A / D   Change       ";
        text(17,std::string(navigation)+(pad?"L / R   Page":"1 / 2   Page")+(s.reviewing?(pad?"       B   Back":"       G   Back"):
                    pad?"       A   Apply       B   Cancel":"       F   Apply       G   Cancel"));
    } else if (v.panel.screen==Screen::fight) {
        p.kind=LH_FIGHT;
        text(5,art::fight_callout(v));
        if(v.partner_banner) {
            using T=coop_probe::PartnerTactic;
            auto tactic=*v.partner_banner;
            text(6,tactic==T::Focus?"FOCUS TARGET":tactic==T::Protect?"PROTECT P1":
                 tactic==T::Safe?"PLAY SAFE":"SPLIT LANES");
        }
        if(v.enrage_banner) text(6,"RIVAL ENRAGED!");
        if(!v.single) text(7,bonus_strip(v,true));
        p.count=v.encounter;
        p.total=v.total;
        const auto& f=v.upcoming;
        text(0,std::to_string(v.hearts));
        const bool boss=f.captain || (v.encounter==v.total && f.finale==Finale::boss) || v.classic->mode==Mode::bossrush;
        text(1,std::string(boss?"BOSS  ":"FIGHT  ")+std::to_string(v.encounter)+"/"+std::to_string(v.total));
        if(v.rivals) {
            const auto left=v.rivals->total-v.rivals->taken();
            text(4,std::string(v.enraged?"ENRAGED   ":"")+(left==1?"LAST STOCK":std::to_string(left)+" STOCKS LEFT"));
        }
        if(v.challenge!=Challenge::none) {
            const auto goal=describe(v.challenge,f.extra_stocks(),v.true_solo());
            text(2,goal.title);
            text(3,v.meter.detail+"  "+art::goal_reward(f));
            p.goal=v.meter.pending?0:v.meter.on_target?1:-1;
        } else if(f.twist!=Twist::none) {
            text(2,f.twist_label());
            text(3,f.twist_detail());
        } else if(boss || f.theme) {
            text(2,f.theme?f.theme:"Boss battle");
            text(3,art::stock_reward(f));
        }
    } else if(is_result(v.panel.screen) && v.recap.open) {
        p.kind=LH_RECAP;
        text(0,v.campaign_title()+"    /    RUN RECAP");
        text(1,"Wins   "+std::to_string(v.cleared)+"     Attempts   "+std::to_string(v.attempts)+"     Hearts   "+std::to_string(v.hearts));
        p.players=v.players();
        for(int i=0;i<p.players;++i) {
            p.model[i]=menu.fighter[i]+1;
            p.team[i]=team;
            const auto& stats=v.score.players[i];
            text(2+2*i,names[menu.fighter[i]]);
            text(3+2*i,std::to_string(stats.kos)+(stats.kos==1?" KO    ":" KOs    ")+art::stat_percent(stats.dealt)+" dealt    "+art::stat_percent(stats.taken)+" taken");
        }
        text(6,art::roguelike(v)?art::equipped(v.journey.inventory,v.true_solo()):v.sweep_note()+v.doubles_note());
        const unsigned page=std::max(1u,unsigned(v.recap.fight));
        const auto& book=v.review;
        text(7,book.pages()>1?"Left / Right   Page "+std::to_string(page)+" of "+std::to_string(book.pages())+
             "       Release to return":"Release to return");
        p.total=v.total;
        p.count=v.cleared;
        const auto start=(page-1)*7;
        p.rows=std::min(7u,unsigned(book.rows.size())-std::min(start,unsigned(book.rows.size())));
        for(unsigned j=start;j<book.rows.size() && j<start+7;++j) {
            const auto& row=book.rows[j];
            const auto& fight=v.itinerary[row.number-1];
            const art::RecapGoal goal(row,fight,v.can_continue);
            auto detail=goal.label+"  "+goal.detail;
            const auto& ending=v.score.finale;
            if(row.number==v.total && ending.tries && v.score.rounds==v.attempts)
                detail="Finale   Last "+std::to_string(ending.last.taken())+"   Best "+std::to_string(ending.best)+
                    " / "+std::to_string(ending.last.total);
            // Goal and finale descriptions contain their own spaced labels.
            // Only tabs separate columns in the rendered recap.
            text(8+j-start,std::to_string(row.number)+"\t"+art::rival_pair(fight)+(row.won?"\tWON":"\tLOST")+
                "\tx"+std::to_string(row.attempts)+"\t"+detail+"\t"+art::recap_heart(row));
        }
        text(15,"Seed "+std::to_string(v.classic->seed)+"     Continues   "+std::to_string(book.continues)+
             "     Hearts spent   "+std::to_string(book.spent)+"     Goals met   "+std::to_string(v.goals_met));
    } else if(is_result(v.panel.screen)) {
        const ResultPrompt prompt(v,cpu);
        p.kind=v.panel.screen==Screen::victory?LH_WIN:v.can_continue?LH_CONTINUE:LH_OVER;
        p.players=v.players();
        text(0,v.single?"SINGLE FIGHT":"THE LAST HEART     /     "+v.campaign_title());
        text(1,v.single?prompt.title:p.kind==LH_WIN?"VICTORY":p.kind==LH_CONTINUE?"CONTINUE?":"GAME OVER");
        for(int i=0;i<p.players;++i) {
            p.team[i]=team;
            const auto& player=v.score.players[i];
            p.stats[i*2]=prompt.recorded?int(player.kos):-1;
            p.stats[i*2+1]=prompt.recorded?int(player.dealt):-1;
            text(2+i,names[v.panel.fighter[i]]);
            text(4+i,prompt.recorded?art::stat_percent(player.dealt):"Stats unavailable");
        }
        // Only the confirmed career event can award a medal. Store each
        // announcement separately so a multi-unlock clear never shrinks it.
        p.medal=!prompt.unlocks.empty() && v.awards ? v.awards->run_medals() : 0;
        auto announce=[&](std::string label) {
            if(p.rows>=9) return;
            const auto mark=label.find("·");
            if(mark!=std::string::npos) label.replace(mark,2,"/");
            text(10+p.rows++,label);
        };
        for(const auto& u:prompt.unlocks) announce(u);
        for(const auto& sky:prompt.skies) announce(sky);
        std::string honors;
        for(const auto& badge:prompt.unlocks.empty()?prompt.badges:prompt.unlocks)
            honors+=(honors.empty()?"":"    /    ")+badge;
        for(const auto& sky:prompt.skies)
            honors+=(honors.empty()?"":"    /    ")+sky;
        text(6,honors.empty()?prompt.build:honors);
        text(7,prompt.summary);
        p.count=menu.locked[0]+2*menu.locked[1];
        text(8,prompt.action);
        std::string keys;
        for(int i=0;i<(cpu?1:2);++i)
            keys+=std::string(i?"     P2   ":"P1   ")+prompt.key[i]+" "+prompt.status[i];
        if(!prompt.reselect.empty()) keys+="      "+prompt.reselect+(continuous?"   Menu":"   Fighters");
        if(!v.single) keys+=v.inputs[v.seat<0?0:v.seat].pad?"      Z   Recap":"      Q   Recap";
        text(9,prompt.releasing?release_help:keys);
    }
}
}

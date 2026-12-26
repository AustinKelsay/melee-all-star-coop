#pragma once
#include "room_objects.hpp"
#include "view.hpp"
#include <cstdio>
#include "result_prompt.hpp"
#include "rules_text.hpp"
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
inline void main_page(CampaignPage& p,const launcher::Home& h,bool pad) {
    p.kind=LH_MAIN;
    p.cursor=h.row;
    p.rows=h.count();
    line(p,0,"THE LAST HEART");
    using launcher::Page;
    p.section=int(h.page);
    if(h.page==Page::online) {
        line(p,1,"ONLINE CO-OP");
        line(p,2,"Create Room");
        line(p,4,"Join Room");
        line(p,15,h.failed?"Room closed. Check the code and matching builds.":"Play a Run with a friend using a four-character code.");
        line(p,17,pad?"A   Select          B   Back":"Enter   Select          Esc   Back");
        return;
    } else if(h.page==Page::code) {
        p.section=20;
        p.cursor=h.cursor;
        p.rows=0;
        line(p,1,"JOIN ROOM");
        line(p,2,h.code+std::string(4-h.code.size(),'-'));
        p.count=int(h.code.size());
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
        line(p,17,(h.connected?std::string(pad?"A   ":"Enter   ")+(h.ready()?"Cancel":"Ready")+"         ":"")+
            (pad?"B   Leave":"Esc   Leave"));
        return;
    } else if(h.page==Page::options) {
        line(p,1,"ADVANCED RULES");
        line(p,2,"Done");
        constexpr const char* items[]={"Preset","Off","Scrambles","Light","All"};
        constexpr const char* fire[]={"Preset","Off","On"};
        constexpr const char* launch[]={"Preset","1.0x","1.25x","1.5x"};
        constexpr const char* specials[]={"Preset","Off","Occasional","Mixed","Frequent"};
        line(p,4,"Items"); line(p,5,items[h.items]);
        line(p,6,"Team Attack"); line(p,7,fire[h.team_attack]);
        line(p,8,"Launch Ratio"); line(p,9,launch[h.launch]);
        line(p,10,"Special Fights"); line(p,11,specials[h.special]);
        line(p,15,"Applies to local Runs and rooms you host.");
        line(p,17,pad?"Stick   Edit       B   Back       X   Full Launcher":"WASD   Edit       G   Back       X   Full Launcher");
        return;
    } else if (!h.setup()) {
        line(p,1,"CHOOSE A MODE");
        line(p,2,"Solo");
        line(p,4,"Couch Co-op");
        line(p,6,"Online Co-op");
        line(p,8,"More Options");
        constexpr const char* tips[]={"Fight alone or bring a CPU partner.","Two controllers. One shared pool of Hearts.",
            "Host a room or join with a code.","Items, team attack, launch ratio and special fights."};
        line(p,15,tips[h.row]);
    } else {
        line(p,1,h.page==Page::host?"HOST ONLINE":h.party?"COUCH CO-OP":"SOLO");
        line(p,2,h.page==Page::host?"Create Room":"Choose Fighters");
        line(p,4,"Campaign");
        constexpr const char* modes[]={"All-Star","Adventure","Roguelike","Boss Rush"};
        line(p,5,modes[h.mode]);
        line(p,6,"Run Length");
        line(p,7,std::to_string(h.lengths[h.length])+" fights");
        line(p,8,"Difficulty");
        constexpr const char* levels[]={"Easy","Normal","Hard","Very Hard"};
        line(p,9,levels[h.difficulty]);
        if(h.page==Page::run && !h.party) {
            line(p,10,"Team");
            constexpr const char* style[]={"1 vs 1","Outnumbered","CPU Partner"};
            line(p,11,style[h.format]);
        }
        line(p,15,"Left / Right   Change       Y   Advanced rules");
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
        "     "+std::to_string(v.hearts)+" Hearts"+(rogue?"     "+art::coins(bag.coins):""));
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

inline void campaign_page(CampaignPage& p,const View& v,bool cpu) {
    using namespace campaign;
    if (!v.classic || v.game_over || v.intro) return;
    auto text=[&](int i,const std::string& label){ line(p,i,label); };
    const auto& menu=v.panel;
    const int me=v.seat<0?0:v.seat;
    const bool gamepad=v.inputs[me].pad;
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
            text(5,"P1   "+std::to_string(v.damage[0])+"%       /       "+std::to_string(v.hearts)+" Hearts"+
                 (v.true_solo()?"":"       /       P2   "+std::to_string(v.damage[1])+"%"));
        }
        if(v.walking) {
            text(2,v.revote?"VOTES SPLIT":"FIGHT "+std::to_string(v.encounter)+" CLEAR");
            text(3,v.revote?"No Heart spent":art::result_line(v,false));
            if(art::roguelike(v)) text(4,art::coins(v.journey.inventory.coins)+"    "+art::win_effects(v.journey.inventory));
        } else if(menu.screen!=Screen::lobby) {
            text(2,art::rival_pair(v.upcoming));
            text(3,v.upcoming.name);
            text(4,art::bonus_line(v,v.upcoming));
        }
        return;
    }
    if(v.walking) {
        if(menu.screen!=Screen::fight || v.guide.open) return;
        p.kind=LH_REST;
        p.section=v.native;
        text(7,bonus_strip(v,false));
        if(*v.guide.waiting_for()) text(7,v.guide.waiting_for());
        text(0,std::to_string(v.opening?v.opening->hearts:v.hearts));
        text(1,!v.portal.agreed()?"VOTES DIFFER":!v.hearts?"NO HEARTS":
               v.portal.treatment()==Choice::save?"SAVE HEARTS":
               v.portal.treatment()==Choice::heal_a?"HEAL P1":"HEAL P2");
        text(2,"NEXT   "+std::to_string(v.encounter+1)+" / "+std::to_string(v.total));
        text(3,art::rival_pair(v.upcoming));
        text(4,v.upcoming.name);
        text(5,gamepad?"Z   Guide":v.seat>=0 || cpu?"Q   Guide":"Q / O   Guide");
        text(6,v.portal.rush?v.rush_label():art::offer_text(v.upcoming));
        if(v.portal.rush) {
            const auto& rush=*v.portal.rush;
            text(6,rush.cleared?"CLEARED    +1 HEART":rush.expired?"TIME UP":rush.broken?v.rush_label():"BREAK 5 TARGETS    +1 HEART");
        }
        return;
    }
    if(menu.screen==Screen::lobby && v.game_select && v.roster_visible && !v.setup.open &&
       !v.preview.open && !v.gallery.open && !v.practice) {
        p.kind=LH_SELECT;
        p.players=v.players();
        p.goal=v.rules_hover && !menu.locked[me];
        const RosterPrompt prompt(v,cpu);
        text(0,std::string(p.goal?(gamepad?"A":"F"):"Y")+(v.from_launcher || v.seat>=0?"   Info":"   Rules"));
        text(1,std::string(preset_names[unsigned(v.setup.active_preset(*v.classic))])+"  "+
             std::to_string(v.total)+"  /  "+v.classic->label());
        constexpr const char* teams[]={"Red","Blue","Green"};
        text(2,v.true_solo()?v.classic->solo_format==SoloFormat::one_v_one?"1 vs 1":"Outnumbered":
             std::string(gamepad?"C   ":"1 / 2   ")+teams[menu.team_color%3]+" team");
        for(int i=0;i<p.players;++i) {
            const bool bot=cpu && i;
            auto who=std::string(i?"P2":"P1");
            if(bot) who=v.setup.saved_pro?"Pro":"CPU Lv "+std::to_string(v.setup.saved_level);
            else if(v.seat==i) who+="   You";
            text(3+2*i,who);
            text(4+2*i,prompt.key[i]+"   "+prompt.action[i]);
        }
        p.cursor=!prompt.start.empty();
        text(7,!prompt.release.empty()?prompt.release:p.cursor?prompt.start+(v.seat>=0?"   Ready":"   Fight"):
             menu.locked[me]?"Waiting for partner":"VS   "+art::rival_pair(v.upcoming));
        text(8,gamepad?"Hold L   Map       Z   Trophies":"Hold R   Map       Q   Trophies");
        text(9,prompt.sweep);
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
        text(0,s.reviewing?"ROOM RULES":"THE LAST HEART");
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
        text(17,std::string(pad?"L / R   Page":"1 / 2   Page")+(s.reviewing?(pad?"       B   Back":"       G   Back"):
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
            const auto& stats=v.score.players[i];
            text(2+2*i,names[menu.fighter[i]]);
            text(3+2*i,std::to_string(stats.kos)+(stats.kos==1?" KO    ":" KOs    ")+art::stat_percent(stats.dealt)+" dealt    "+art::stat_percent(stats.taken)+" taken");
        }
        text(6,art::roguelike(v)?art::equipped(v.journey.inventory,v.true_solo()):v.sweep_note()+v.doubles_note());
        const unsigned page=std::max(1u,unsigned(v.recap.fight));
        const auto& book=v.review;
        text(7,book.pages()>1?"Left / Right   Page "+std::to_string(page)+" of "+std::to_string(book.pages())+
             "       Release to return":"Release to return");
        const auto start=(page-1)*7;
        for(unsigned j=start;j<book.rows.size() && j<start+7;++j) {
            const auto& row=book.rows[j];
            const auto& fight=v.itinerary[row.number-1];
            const art::RecapGoal goal(row,fight,v.can_continue);
            auto detail=goal.label+"  "+goal.detail;
            const auto& ending=v.score.finale;
            if(row.number==v.total && ending.tries && v.score.rounds==v.attempts)
                detail="Finale   Last "+std::to_string(ending.last.taken())+"   Best "+std::to_string(ending.best)+
                    " / "+std::to_string(ending.last.total);
            text(8+j-start,std::to_string(row.number)+"    "+art::rival_pair(fight)+(row.won?"    WON":"    LOST")+
                "    x"+std::to_string(row.attempts)+"     "+detail+"     "+art::recap_heart(row));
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
            const auto& player=v.score.players[i];
            text(2+i,names[v.panel.fighter[i]]);
            text(4+i,prompt.recorded?std::to_string(player.kos)+(player.kos==1?" KO     ":" KOs     ")+std::to_string(int(player.dealt))+"% dealt":"Stats unavailable");
        }
        std::string honors;
        for(const auto& badge:prompt.unlocks.empty()?prompt.badges:prompt.unlocks)
            honors+=(honors.empty()?"":"    /    ")+badge;
        for(const auto& sky:prompt.skies)
            honors+=(honors.empty()?"":"    /    ")+sky;
        text(6,honors.empty()?prompt.build:honors);
        text(7,prompt.summary);
        text(8,prompt.action);
        std::string keys;
        for(int i=0;i<(cpu?1:2);++i)
            keys+=std::string(i?"     P2   ":"P1   ")+prompt.key[i]+" "+prompt.status[i];
        if(!prompt.reselect.empty()) keys+="      "+prompt.reselect+"   Fighters";
        if(!v.single) keys+=v.inputs[v.seat<0?0:v.seat].pad?"      Z   Recap":"      Q   Recap";
        text(9,prompt.releasing?release_help:keys);
    }
}
}

#pragma once
#include "room_objects.hpp"
#include "view.hpp"
#include <cstdio>
#include "result_prompt.hpp"
#include "rules_text.hpp"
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
    if (!h.setup()) {
        line(p,1,"CHOOSE A MODE");
        line(p,2,"Solo");
        line(p,4,"Couch Co-op");
        line(p,6,"Online Co-op");
        line(p,8,"More Options");
        constexpr const char* tips[]={"Fight alone or bring a CPU partner.","Two controllers. One shared pool of Hearts.",
            "Host a room or join with a code.","Records, controls, display and advanced settings."};
        line(p,15,tips[h.row]);
    } else {
        line(p,1,h.party?"COUCH CO-OP":"SOLO");
        line(p,2,"Choose Fighters");
        line(p,4,"Campaign");
        constexpr const char* modes[]={"All-Star","Adventure","Roguelike","Boss Rush"};
        line(p,5,modes[h.mode]);
        line(p,6,"Run Length");
        line(p,7,std::to_string(h.lengths[h.length])+" fights");
        line(p,8,"Difficulty");
        constexpr const char* levels[]={"Easy","Normal","Hard","Very Hard"};
        line(p,9,levels[h.difficulty]);
        if(!h.party) {
            line(p,10,"Team");
            constexpr const char* style[]={"1 vs 1","Outnumbered","CPU Partner"};
            line(p,11,style[h.format]);
        }
        line(p,15,"Left / Right   Change       Y at fighter select   All rules");
    }
    line(p,17,pad?"A   Select          B   Back          Start   Play":"WASD   Move          F   Select          G   Back          P   Play");
}

inline void campaign_page(CampaignPage& p,const View& v,bool cpu) {
    using namespace campaign;
    if (!v.classic || v.walking || v.game_over || v.intro) return;
    auto text=[&](int i,const std::string& label){ line(p,i,label); };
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
    } else if(is_result(v.panel.screen) && !v.recap.open) {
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

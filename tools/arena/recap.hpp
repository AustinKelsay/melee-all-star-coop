#pragma once
#include "gallery.hpp"
#include "sanctuary.hpp"
#include "treatment.hpp"

namespace local_play::art {
inline void draw_recap(Canvas& c,const View& v) {
    const bool clear=v.panel.screen==Screen::victory;
    const auto& book=v.review;
    const auto page=v.recap.fight;
    const auto owner=v.recap.owner;
    const auto tone=clear ? accent[0] : accent[1];
    c.label(640,46,20,gold,v.campaign_title()+"     /     RUN RECAP     /     SEED "+std::to_string(v.classic->seed)+v.doubles_note()+v.sweep_note(),true,1140);
    c.label(640,107,54,white,clear?"Team victory":v.can_continue?"Team down":"Run over");
    c.label(640,166,22,tone,std::to_string(v.cleared)+" / "+std::to_string(v.total)+" WON      "+
        "CONTINUES USED   "+std::to_string(book.continues)+"      HEARTS SPENT   "+std::to_string(book.spent)+"      "+
        (v.classic->goals==Goals::off ? "GOALS OFF" :
         std::to_string(v.goals_met)+" MET    "+std::to_string(v.goals_played-v.goals_met)+" MISSED"),true,1130);
    const float x[]={112,338,558,690,895,1118};
    const char* head[]={"FIGHT","OPPONENTS","RESULT","TRIES",v.score.finale.tries?"GOAL / FINALE":"GOAL","HEART"};
    for(unsigned i=0;i<6;++i) c.label(x[i],222,18,dim,head[i]);
    const auto start=(page-1)*7;
    for (unsigned i=start;i<book.rows.size() && i<start+7;++i) {
        const auto& row=book.rows[i];
        const auto y=268.f+49*(i-start);
        c.box(63,y-21,1154,43,IM_COL32(10,12,33,227),9);
        const auto route=v.journey.choice[row.number-1];
        c.label(x[0],y-(route?9:0),22,gold,std::to_string(row.number));
        const auto& fight=v.itinerary[row.number-1];
        const bool forge=route==2 && v.journey.markets[row.number-1].forge();
        if (route) c.label(x[0],y+11,14,accent[route-1],v.classic->mode==Mode::adventure ?
                          path_title(fight.path):(route==1?"SHOP":forge?"FORGE":"EVENT"));
        history_pair(c,x[1],y,330,22,row.pair,row.number==v.total?v.classic->finale_label():row.theme,
                     fight.captain);
        c.label(x[2],y,19,row.won?accent[0]:accent[1],row.won?"WON":"LOST");
        c.label(x[3],y,21,row.attempts>1?gold:white,std::to_string(row.attempts));
        const auto& ending=v.score.finale;
        if (row.number==v.total && ending.tries && v.score.rounds==v.attempts) {
            const auto total=std::to_string(ending.last.total);
            c.label(x[4],y-10,18,gold,"RIVAL STOCKS TAKEN",true,272);
            c.label(x[4],y+10,18,white,"Last "+std::to_string(ending.last.taken())+"/"+total+
                    "    /    Best "+std::to_string(ending.best)+"/"+total,false,272);
        } else {
            const bool goal=row.goal!=Challenge::none;
            const auto status=row.status(v.can_continue);
            const auto path=fight.path;
            const auto prize=prize_text(row.prize);
            const auto label=goal ? std::string(describe(row.goal).title)+"    /    "+status.label :
                row.prize.any() ? prize : path==Path::cache ? std::string("+1 HEART AT FORK") : std::string(status.label);
            const auto detail=fight.bounty && row.won ? "CAPTAIN   +"+coins(fight.bounty) :
                goal && path!=Path::plain && row.prize.any() ? prize : row.detail;
            const auto color=goal && row.won && !row.bonus ? accent[1] : row.prize.any() ? gold : dim;
            c.label(x[4],detail.empty()?y:y-10,19,color,label,true,272);
            if (!detail.empty()) c.label(x[4],y+10,18,white,detail,false,272);
        }
        c.label(x[5],y,20,row.heal==Choice::save?dim:accent[0],recap_heart(row));
    }
    const auto keys=v.inputs[owner].pad?"STICK":owner && v.seat<0?"LEFT / RIGHT":"A / D";
    if (roguelike(v)) {
        const auto& bag=v.journey.inventory;
        c.label(640,book.pages()>1?599:619,20,accent[0],
                coins(bag.earned-bag.coins)+" SPENT    /    "+equipped(bag),true,1130);
    }
    if (book.pages()>1)
        c.label(640,624,20,gold,std::string(keys)+"    BROWSE      /      PAGE "+std::to_string(page)+" OF "+std::to_string(book.pages()));
    c.label(640,670,22,accent[owner],"Release "+guide_key(v,owner)+" to return to results",false);
}
}

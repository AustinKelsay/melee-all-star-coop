#pragma once
#include "recap.hpp"
#include "result_prompt.hpp"

namespace local_play::art {

// Sloped ends keep the two players on a single scoreboard.
inline void result_band(Canvas& c,float x,float y,float w,float h,ImU32 color) {
    const float cut=h*.27f;
    c.d->AddQuadFilled(c.pt(x+cut,y),c.pt(x+w,y),c.pt(x+w-cut,y+h),c.pt(x,y+h),color);
}

inline void draw_results(Canvas& c,const View& v,bool cpu,float age) {
    const auto& menu=v.panel;
    const ResultPrompt prompt(v,cpu);
    const bool won=menu.screen==Screen::victory;
    const bool recorded=prompt.recorded;
    const bool full=v.classic && !v.single;
    const auto tint=won ? gold : v.can_continue ? accent[0] : accent[1];
    const std::string progress=std::to_string(v.encounter)+" / "+std::to_string(v.total);
    // A brief sweep follows Game! without holding the inputs or obscuring the prompt.
    const float t=std::clamp(age/.24f,0.f,1.f);
    const float slide=(1-t)*(1-t);
    c.d->AddRectFilled({0,0},c.size,IM_COL32(4,4,20,69));
    const std::string mode=v.single ? "FIGHT PRACTICE" : v.classic ?
        v.campaign_title()+(v.practice?" PRACTICE":"")+"    /    "+v.classic->label() : "ALL-STAR";
    c.label(640,52,23,tint,mode+"     /     FIGHT "+progress,true,770);
    const float title_y=125-16*slide;
    c.label(640,title_y+6,94,ink,prompt.title);
    c.label(640,title_y,94,white,prompt.title);
    const auto fade=tint & ~IM_COL32_A_MASK;
    c.d->AddRectFilledMultiColor(c.pt(122,178),c.pt(640,181),fade,tint,tint,fade);
    c.d->AddRectFilledMultiColor(c.pt(640,178),c.pt(1158,181),tint,fade,fade,tint);
    c.glint(640+440*(1-slide),179,8+5*slide,white);

    std::string matchup,detail;
    if (v.classic) {
        const FieldPreview card(v.upcoming,v.encounter==v.total);
        matchup=(card.feature.empty()?"":card.feature+"    /    ")+card.opponent[0]+" + "+card.opponent[1]+
                "    /    "+v.upcoming.name+"    /    "+cpu_level(v.upcoming);
    } else matchup=won?"Both fights cleared":"Team down";
    const auto& ending=v.score.finale;
    if (ending.tries && recorded) {
        const auto total=std::to_string(ending.last.total);
        detail="Attempt "+std::to_string(ending.tries)+"     /     "+std::to_string(ending.last.taken())+
               " of "+total+" rival stocks taken";
        if (!won && ending.tries>1) detail+="     /     Best  "+std::to_string(ending.best)+" of "+total;
    } else if (v.single && v.challenge!=Challenge::none) {
        detail=describe(v.challenge).title;
        detail+=won ? (v.review_goal_met?"    /    MET":"    /    MISSED") : "    /    TEAM DOWN";
        if (!v.goal_result.empty()) detail+="    /    "+v.goal_result;
    } else if (v.can_continue && !offer_text(v.upcoming).empty())
        detail=bonus_line(v,v.upcoming);
    else if (v.objective!=Objective::off) detail="Clean Sweep    /    "+v.sweep_status();
    c.label(640,detail.empty()?222:208,29,white,matchup,true,1110);
    c.label(640,243,22,gold,detail,true,1090);

    c.label(318,289,19,dim,v.single?"FIGHT STATS":"RUN TOTALS");
    const char* labels[]={"KOs","DEALT","TAKEN"};
    for (int k=0;k<3;++k) c.label(604+167*k,289,19,dim,labels[k]);
    for (int i=0;i<2;++i) {
        const float y=342+77*i, dx=(i?1:-1)*54*slide;
        const auto color=accent[i];
        result_band(c,112+dx,y-34,1056,68,IM_COL32(10,12,36,239));
        result_band(c,112+dx,y-34,132,68,color);
        c.label(178+dx,y,34,ink,i?"P2":"P1");
        c.label(373+dx,y,32,white,names[menu.fighter[i]],true,234);
        if (recorded) {
            const auto& stats=v.score.players[i];
            auto percent=[](double value) {return std::to_string(std::lround(value))+"%";};
            c.label(604+dx,y,36,white,std::to_string(stats.kos));
            c.label(771+dx,y,36,white,percent(stats.dealt),true,150);
            c.label(938+dx,y,36,white,percent(stats.taken),true,150);
        } else c.label(771+dx,y,25,dim,"Stats unavailable");
        if (menu.locked[i]) c.label(1081+dx,y,22,color,"READY");
        else if (i && cpu) c.label(1081+dx,y,22,dim,prompt.status[i]);
    }

    c.label(640,496,25,gold,prompt.summary,true,1110);

    result_band(c,113,535,1054,81,IM_COL32(5,7,25,240));
    if (prompt.releasing) {
        c.label(640,558,28,gold,prompt.action);
        c.label(640,593,22,white,release_help);
    } else {
        result_band(c,436,535,408,81,tint);
        c.label(640,575,38,ink,prompt.action);
        for (int i=0;i<2;++i) {
            const float x=i?984:286;
            c.label(x-97,575,24,accent[i],i?"P2":"P1");
            if (!prompt.key[i].empty()) {
                if (v.inputs[i].pad) c.button(menu.locked[i]?Canvas::Button::B:Canvas::Button::A,x-33,575,36);
                else c.keycap(prompt.key[i],x-33,575,33);
            }
            c.label(x+(prompt.key[i].empty()?18:56),575,25,white,prompt.status[i],true,125);
        }
        if (!prompt.reselect.empty()) {
            if (v.inputs[0].pad) c.button(Canvas::Button::B,161,665,36);
            else c.keycap(prompt.reselect,161,665,32);
            c.label(310,665,22,white,cpu?"Character select":"P1   Character select",true,240);
        }
        if (full) {
            const auto owner=v.seat<0?0:v.seat;
            c.label(926,665,21,dim,"Hold");
            c.hint(Canvas::Button::Z,guide_key(v,owner),v.inputs[owner].pad,982,665,"Run recap");
        }
    }
    const auto awards=v.awards ? v.awards->fresh() : 0;
    if (awards & Awards::all)
        c.label(640,665,20,gold,"NEW    /    "+new_medals(awards)+((awards&2)?"   +   Sunrise sky":""),true,402);
    if (full && v.awards && v.awards->new_finale())
        c.label(1058,52,20,gold,std::string("NEW CLEAR   /   ")+v.classic->finale_label(),true,306);
}
}

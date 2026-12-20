#pragma once
#include "recap.hpp"
#include "result_prompt.hpp"

namespace local_play::art {

inline void draw_results(Canvas& c,const View& v,bool cpu,float age) {
    const auto& menu=v.panel;
    const ResultPrompt prompt(v,cpu);
    const bool won=menu.screen==Screen::victory;
    const bool recorded=prompt.recorded;
    const bool full=v.classic && !v.single;
    const auto tint=won ? gold : v.can_continue ? accent[0] : accent[1];
    const std::string progress=std::to_string(v.encounter)+" / "+std::to_string(v.total);
    // A brief sweep follows Game! without holding the inputs or obscuring the prompt.
    const float t=std::clamp(age/.21f,0.f,1.f);
    const float slide=(1-t)*(1-t);
    c.vignette();
    c.d->AddRectFilled({0,0},c.size,IM_COL32(2,9,26,106));
    const bool celebrate=!prompt.unlocks.empty();
    c.plate(245,celebrate?4:29,790,celebrate?30:46,tint);
    const std::string mode=v.single ? "FIGHT PRACTICE" : v.classic ?
        v.campaign_title()+(v.practice?" PRACTICE":"")+"    /    "+v.classic->label() : "ALL-STAR";
    c.label(640,celebrate?19:52,celebrate?20:23,tint,mode+"     /     FIGHT "+progress,true,744);
    if (celebrate) {
        // Share the header by measured width so long names and multi-medal
        // clears fit together even during the title sweep (top edge y=77).
        std::vector<float> widths(prompt.unlocks.size());
        float span=0;
        for (unsigned i=0;i<prompt.unlocks.size();++i) {
            widths[i]=c.heading->CalcTextSizeA(22*c.scale,10000,0,prompt.unlocks[i].c_str()).x/c.scale;
            span+=widths[i];
        }
        const float padding=40*prompt.unlocks.size();
        const float fit=std::min(1.f,(1200-padding)/span);
        float x=640-(span*fit+padding)/2;
        for (unsigned i=0;i<prompt.unlocks.size();++i) {
            const float w=widths[i]*fit+40;
            c.chip(x+4,39,w-8,34,gold);
            c.label(x+w/2,56,22,ink,prompt.unlocks[i],true,w-40);
            x+=w;
        }
    }
    const float title_y=125-6*slide;
    c.label(640,title_y+6,84,ink,prompt.title);
    c.label(640,title_y,84,gold,prompt.title);
    const auto fade=tint & ~IM_COL32_A_MASK;
    c.d->AddRectFilledMultiColor(c.pt(122,178),c.pt(640,181),fade,tint,tint,fade);
    c.d->AddRectFilledMultiColor(c.pt(640,178),c.pt(1158,181),tint,fade,fade,tint);
    c.glint(640+440*(1-slide),179,8+5*slide,white);

    std::string matchup,detail;
    if (v.classic) {
        const FieldPreview card(v.upcoming,v.encounter==v.total);
        matchup=(card.feature.empty()?"":card.feature+"    /    ")+card.names()+
                "    /    "+v.upcoming.name+"    /    "+cpu_level(v.upcoming);
    } else matchup=won?"Rehearsal cleared":"Team down";
    const auto& ending=v.score.finale;
    if (ending.tries && recorded) {
        const auto total=std::to_string(ending.last.total);
        detail="Attempt "+std::to_string(ending.tries)+"     /     "+std::to_string(ending.last.taken())+
               " of "+total+" rival stocks taken";
        if (!won && ending.tries>1) detail+="     /     Best  "+std::to_string(ending.best)+" of "+total;
    } else if (v.single && v.challenge!=Challenge::none) {
        detail=describe(v.challenge,false,v.true_solo()).title;
        detail+=won ? (v.review_goal_met?"    /    MET":"    /    MISSED") : v.true_solo() ? "    /    KO" : "    /    TEAM DOWN";
        if (!v.goal_result.empty()) detail+="    /    "+v.goal_result;
    } else if (v.can_continue && !offer_text(v.upcoming).empty())
        detail=bonus_line(v,v.upcoming);
    else if (v.objective!=Objective::off) detail="Clean Sweep    /    "+v.sweep_status();
    c.plate(66,186,1148,79);
    if (prompt.build.empty()) {
        c.label(640,detail.empty()?222:208,29,white,matchup,true,1110);
        c.label(640,243,22,gold,detail,true,1090);
    } else {
        c.label(640,detail.empty()?208:202,24,white,matchup,true,1110);
        c.label(640,227,19,gold,detail,true,1090);
        c.label(640,250,19,accent[0],prompt.build,true,1100);
    }

    c.chip(117,271,1046,33,ink);
    c.label(318,289,19,dim,v.single?"FIGHT STATS":v.true_solo()?"RUN CARD":"RUN CARD   /   TEAM STATS");
    const char* labels[]={"KOs","DEALT","TAKEN","DEATHS"};
    constexpr float column[]={563,678,815,948};
    for (int k=0;k<4;++k) c.label(column[k],289,19,dim,labels[k]);
    for (unsigned i=0;i<v.players();++i) {
        const float y=(v.true_solo()?375:342)+77*i, dx=(i?1:-1)*54*slide;
        const auto color=port_color(i);
        c.plate(112+dx,y-34,1056,68,color);
        c.chip(116+dx,y-31,128,61,color);
        c.label(178+dx,y,34,ink,i?"P2":"P1");
        c.stock(269+dx,y,38,menu.fighter[i]);
        c.label(408+dx,y,32,white,names[menu.fighter[i]],true,224);
        if (recorded) {
            const auto& stats=v.score.players[i];
            auto percent=[](double value) {return std::to_string(std::lround(value))+"%";};
            c.label(column[0]+dx,y,32,white,std::to_string(stats.kos),true,76);
            c.label(column[1]+dx,y,32,white,percent(stats.dealt),true,130);
            c.label(column[2]+dx,y,32,white,percent(stats.taken),true,130);
            c.label(column[3]+dx,y,32,white,std::to_string(stats.deaths),true,100);
        } else c.label(771+dx,y,25,dim,"Stats unavailable");
        if (menu.locked[i]) c.label(1081+dx,y,22,gold,"READY");
        else if (i && cpu) c.label(1081+dx,y,22,dim,prompt.status[i]);
    }

    const auto& badges=prompt.badges;
    if (!badges.empty()) {
        const float step=std::min(300.f,1180.f/badges.size());
        float x=640-step*(badges.size()-1)/2;
        for (const auto& badge:badges) {
            c.chip(x-step/2+4,462,step-8,38,gold);
            c.chip(x-step/2+7,464,step-14,34,ink);
            c.label(x,481,23,gold,badge,true,step-32);
            x+=step;
        }
    }
    const float summary=badges.empty()?496:526;
    c.chip(64,summary-20,1152,40,ink);
    c.label(640,summary,25,gold,prompt.summary,true,1110);

    const float action=badges.empty()?575:595;
    c.plate(113,action-40,1054,81,tint);
    if (prompt.releasing) {
        c.label(640,action-17,28,gold,prompt.action);
        c.label(640,action+18,22,white,release_help);
    } else {
        c.chip(436,action-37,408,74,tint);
        c.label(640,action,38,ink,prompt.action,true,356);
        for (unsigned i=0;i<v.players();++i) {
            const float x=i?984:286;
            c.port_badge(x-97,action,i);
            if (!prompt.key[i].empty()) {
                if (v.inputs[i].pad) c.button(menu.locked[i]?Canvas::Button::B:Canvas::Button::A,x-33,action,36);
                else c.keycap(prompt.key[i],x-33,action,33);
            }
            c.label(x+(prompt.key[i].empty()?18:56),action,25,white,prompt.status[i],true,125);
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
    // Use the full row below the controls when several skies unlock at once.
    const auto count=prompt.skies.size();
    for (unsigned i=0;i<count;++i) {
        const float x=640+374*(float(i)-.5f*(count-1));
        c.label(x,count>1 ? 700 : 665,20,gold,prompt.skies[i],true,360);
    }
}
}

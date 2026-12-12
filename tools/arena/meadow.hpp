#pragma once
#include "sanctuary.hpp"
#include "field_preview.hpp"
#include "exit_prompt.hpp"

namespace local_play::art {

inline const char* treatment_label(Choice choice) {
    return choice==Choice::heal_a ? "Heal P1" : choice==Choice::heal_b ? "Heal P2" : "Save";
}

// Animate from the same recorded frames as the decision. Reopening the
// guide or rendering at a different refresh rate cannot replay a pickup.
inline void pickup_flash(Canvas& c, const View& v, unsigned i, float x, float y) {
    const int age=v.portal.vote_frame-v.portal.pickup_frame;
    const float t=std::clamp(float(age)/Portal::heal_frames,0.f,1.f);
    if (t>=1) return;
    const float pulse=std::sin(t*3.14159f);
    c.d->AddCircle(c.pt(x,y),c.scale*(22+54*t),IM_COL32(255,236,150,int(235*(1-t))),48,3*c.scale);
    // Trail from the chosen Heart to the recipient's damage digits, in
    // field coordinates so it stays aligned when the window gets narrower.
    const float dest=i==v.portal.leader ? 374.f : 582.f;
    for (int k=0;k<10;++k) {
        const float a=k*.62832f+t*.55f, r=(26+42*t+12*(k%2))*(1-t);
        const float u=std::clamp(1.5f*t-.05f*k,0.f,1.f);
        const float px=x+(dest-x)*u+r*std::cos(a);
        const float py=y+(620-y)*u*u+r*std::sin(a)-40*std::sin(u*3.14159f);
        c.glint(px,py,13*pulse,k%2 ? gold : white);
    }
}

inline void field_heart(Canvas& c, const View& v, unsigned i) {
    const float x=Portal::spot[i];
    const auto foot=v.camera.position(x,i ? .05f : .55f);
    const auto top=v.camera.position(x,Portal::height);
    if (!foot || !top || top->x<162 || top->x>1118 || top->y<45 || top->y>570) return;
    const auto target=i ? Choice::heal_b : Choice::heal_a;
    const auto& room=v.portal;
    if (room.treatment()!=Choice::save) {
        if (room.treatment()==target) pickup_flash(c,v,i,top->x,top->y);
        return;
    }
    const bool near_heart=room.holds[0].nearby==target || room.holds[1].nearby==target;
    const auto hue=near_heart ? gold : accent[i];
    const float width=foot->scale*Portal::reach;
    // A broken ring marks the exact interaction radius on the ground.
    for (int k=0;k<42;++k) {
        const auto a=k*.1496f,b=a+.131f;
        if (std::sin(a)<0 && !near_heart) continue;
        c.line(foot->x+width*std::cos(a),foot->y+10*std::sin(a),
               foot->x+width*std::cos(b),foot->y+10*std::sin(b),hue,near_heart?3:1.8f);
    }
    const float cx=top->x,cy=top->y+3*std::sin(c.time*2.7f+i);
    const float size=std::clamp(.052f*top->scale,.31f,.51f);
    // Use the same original Heart artwork at a camera-dependent scale.
    auto jewel=c;
    jewel.scale*=size;
    jewel.heart(640+(cx-640)/size,360+(cy-360)/size);
    const float label_y=cy-49;
    c.box(cx-61,label_y-16,122,32,IM_COL32(13,13,39,240),13);
    const auto damage=v.opening ? v.opening->damage[i] : v.damage[i];
    c.label(cx,label_y,20,hue,std::string(i?"P2    ":"P1    ")+std::to_string(damage)+"%",true,108);
    if (!room.agreed() && (room.votes[0]==target || room.votes[1]==target)) {
        const unsigned proposer=room.votes[0]==target ? 0 : 1;
        c.box(cx-59,label_y-47,118,27,gold,10);
        c.label(cx,label_y-34,18,ink,proposer?"P2 ASKS":"P1 ASKS");
        c.d->PathArcTo(c.pt(cx,cy),33*c.scale,-1.57f,1.57f,24);
        c.d->PathStroke(gold,0,3*c.scale);
    }
    c.tri(cx-6,cy+34,cx+6,cy+34,cx,cy+42,hue);
    if (room.agreed() && near_heart) {
        const unsigned owner=v.seat>=0 ? unsigned(v.seat) :
            room.holds[0].nearby==target ? 0 : 1;
        if (room.holds[owner].nearby==target) {
            const auto key=v.inputs[owner].pad ? "A" : owner && v.seat<0 ? "J" : "F";
            c.box(cx-61,label_y-46,122,29,gold,11);
            c.label(cx,label_y-32,19,ink,std::string(key)+"   PICK UP",true,110);
        }
    }
    for (unsigned j=0;j<(room.solo?1u:2u);++j) {
        const auto& hold=room.holds[j];
        if (hold.nearby!=target || !hold.count || hold.count>=Portal::crouch_frames) continue;
        c.d->PathArcTo(c.pt(cx,cy),(35+j*5)*c.scale,-1.57f,-1.57f+6.28f*hold.count/Portal::crouch_frames,32);
        c.d->PathStroke(accent[j],0,3*c.scale);
    }
}

inline void draw_team(Canvas& c, const View& v) {
    const auto& score=v.score;
    const auto owner=v.guide.owner;
    const auto& last=v.itinerary[v.encounter-1];
    c.label(640,47,20,gold,"SANCTUARY     /     FIGHT "+std::to_string(v.encounter)+
            " WON     /     "+team_name(last.opponents),true,1120);
    c.label(640,112,59,white,"Team stats");
    const bool recorded=score.rounds==v.attempts && score.rounds;
    for (unsigned i=0;i<2;++i) {
        const float x=i?943:337;
        const auto tint=accent[i];
        c.box(x-278,174,556,303,IM_COL32(12,14,41,239),20);
        c.box(x-56,174,112,5,tint,2);
        const auto label=std::string(i?"P2    /    ":"P1    /    ")+names[v.panel.fighter[i]];
        c.label(x,218,32,tint,label,true,490);
        if (!recorded) {
            c.label(x,352,25,dim,"Stats unavailable");
            continue;
        }
        const auto line=std::string(score.fell[i]?"Revived at ":"Carryover   ")+std::to_string(v.damage[i])+"%";
        c.label(x,255,22,score.fell[i]?gold:white,line,false);
        const char* columns[]={"KOs","DEALT","TAKEN"};
        for (int j=0;j<3;++j)
            c.label(x-46+116*j,306,18,dim,columns[j]);
        c.line(x-249,377,x+249,377,IM_COL32(198,199,228,70));
        for (unsigned row=0;row<2;++row) {
            const auto& stats=row?score.players[i]:score.last[i];
            const float y=row?420:346;
            const auto color=row?white:tint;
            c.label(x-178,y,19,color,row?"RUN TOTAL":"LAST FIGHT");
            c.label(x-46,y,31,color,std::to_string(stats.kos),true,100);
            c.label(x+70,y,31,color,stat_percent(stats.dealt),true,108);
            c.label(x+186,y,31,color,stat_percent(stats.taken),true,108);
        }
    }
    const auto balance=std::to_string(v.hearts)+(v.hearts==1?" HEART":" HEARTS");
    std::string decision;
    if (v.opening) {
        const auto choice=v.portal.treatment();
        if (v.hearts) {
            decision=treatment_label(choice);
            if (choice!=Choice::save) decision+="    /    "+std::to_string(v.opening->hearts)+" left";
            decision+="     /     ";
        }
        decision+="NEXT     P1   "+std::to_string(v.opening->damage[0])+"%       P2   "+
                  std::to_string(v.opening->damage[1])+"%";
    } else {
        decision=std::string("VOTES DIFFER     /     P1   ")+treatment_label(v.portal.votes[0])+
                 "       P2   "+treatment_label(v.portal.votes[1]);
    }
    c.label(640,525,25,gold,balance+"       /       "+decision,true,1110);
    c.label(640,581,21,dim,"Last hit earns KO credit. Damage excludes carryover. Run totals include retries.",false,1090);
    c.label(640,665,22,accent[owner],team_key(v,owner)+(v.guide.fight?"    BACK TO MAP":"    BACK TO ROSTER")+
            "       /       RELEASE "+guide_key(v,owner)+"    RESUME");
}

inline void draw_meadow(Canvas& c, const View& v) {
    if (v.guide.open && v.panel.screen==Screen::fight) {
        c.landscape();
        if (v.guide.team) draw_team(c,v);
        else if (v.guide.fight) draw_route_map(c,v);
        else hall(c,v);
        return;
    }
    const auto& room=v.portal;
    const auto medal=rest_trophy(v);
    const auto badge=v.double_act();
    const auto announcement=medal.empty() ? "" : "NEW TROPHY     /     "+medal;
    const ExitPrompt prompt(room,v.hearts,v.seat,v.inputs[0].pad,v.inputs[1].pad);
    const bool split=prompt.split;
    const auto heal=room.treatment();
    const auto& next=v.upcoming;
    const FieldPreview card(next,v.encounter+1==v.total);
    const auto number="FIGHT "+std::to_string(v.encounter+1)+" / "+std::to_string(v.total);
    const auto level="CPU "+cpu_level(next);
    const bool spending=v.opening && v.opening->hearts<v.hearts;
    const auto left=spending ? v.opening->hearts : v.hearts;
    const auto balance=std::to_string(left)+(left==1?" HEART":" HEARTS");
    const bool no_gain=spending && v.opening->damage[0]==v.damage[0] && v.opening->damage[1]==v.damage[1];
    const auto cost=spending ? "After exit" :
                    split ? "Nothing spent" : v.hearts ? "No cost on exit" : "No vote needed";
    const auto outcome=[&](unsigned i) {
        if (!v.opening) return std::string(treatment_label(room.votes[i]));
        const auto now=std::to_string(v.damage[i])+"%";
        return v.damage[i]==v.opening->damage[i] ? now : now+" to "+std::to_string(v.opening->damage[i])+"%";
    };
    const bool linked=v.seat>=0;
    const unsigned local=linked?unsigned(v.seat):0;
    const auto result_color=v.rewarded?accent[0]:accent[1];
    if (v.panel.screen!=Screen::fight) {
        c.landscape();
        const auto team=v.itinerary[v.encounter-1].theme;
        const auto won="FIGHT "+std::to_string(v.encounter)+" CLEARED"+(team ? std::string("    /    ")+team : "");
        c.label(640,274,24,gold,v.revote?"SPLIT VOTE    /    NO HEART SPENT":won);
        c.label(640,350,72,white,v.revote?"Choose together":"Sanctuary");
        c.label(640,430,27,dim,"Next    /    "+card.opponent[0]+"  +  "+card.opponent[1]);
        if (!announcement.empty()) c.label(640,570,25,gold,announcement);
        if (!badge.empty()) c.label(640,announcement.empty()?570:618,24,gold,badge);
        c.label(640,496,24,result_color,result_line(v));
        return;
    }

    const auto guide=linked ? guide_key(v,local) : room.solo || guide_key(v,0)==guide_key(v,1) ? guide_key(v,0) :
                     guide_key(v,0)+" / "+guide_key(v,1);
    if (v.hearts) {
        auto field=c;
        field.scale=RestCamera::field_scale(c.size.x,c.size.y);
        for (unsigned i=0;i<2;++i) field_heart(field,v,i);
    }
    if (c.size.x < 1.7f*c.size.y) {
        // Pin the compact panel to the window's top edge, above the stations.
        const float top=360-.5f*c.size.y/c.scale+43;
        const bool bonus=*card.bonus.title;
        const float controls=top+(bonus || !v.goal_result.empty()?107:79);
        const auto feature=card.feature.empty()?"":"     /     "+card.feature;
        c.box(125,top,1030,controls-top+50,IM_COL32(13,15,37,237),12);
        c.label(640,top+20,24,gold,number+"     /     "+card.opponent[0]+" + "+card.opponent[1]+feature,true,995);
        // A career announcement and this Run's progress can arrive together.
        // Keep the latter with the result when the announcement needs the stage line.
        const auto note=announcement.empty() ? v.doubles_note() : "     /     "+announcement;
        c.label(640,top+48,22,white,std::string(next.name)+"     /     "+level+v.sweep_note()+note,true,995);
        if (bonus) c.label(640,top+76,22,accent[1],bonus_line(next.challenge),true,995);
        else if (!v.goal_result.empty())
            c.label(640,top+76,22,result_color,result_line(v)+(announcement.empty() ? "" : v.doubles_note()),true,995);
        const auto count=spending ? prompt.status+(no_gain?" already 0%":"")+"   /   "+balance+" left" :
                         v.hearts && !split ? "Save   "+balance : balance;
        const auto verdict=split ? prompt.leader+" exit resets votes" : prompt.leader+" runs right to exit";
        c.label(640,controls,22,split || no_gain?gold:accent[0],count+"     /     P1   "+outcome(0)+
                "     /     P2   "+outcome(1)+"     /     "+verdict,true,995);
        const auto actions=prompt.action+(prompt.undo.empty()?"":"        "+prompt.undo);
        c.label(640,controls+28,21,white,actions+"        Hold "+guide+"   Roster / map / stats",false,995);
        return;
    }
    c.box(0,0,194,720,IM_COL32(9,10,28,248));
    c.box(1086,0,194,720,IM_COL32(9,10,28,248));
    c.label(97,50,18,gold,linked ? (local?"P2    /    REST":"P1    /    REST") : "SANCTUARY");
    c.label(97,101,27,white,balance,true,168);
    c.label(97,137,19,dim,cost,false,165);
    c.line(25,172,169,172,IM_COL32(198,199,228,80));
    for (unsigned i=0;i<2;++i) {
        const float y=218+104*i;
        const auto detail=split ? std::to_string(v.damage[i])+"%" : std::string(names[v.panel.fighter[i]]);
        const bool target=spending && heal==(i ? Choice::heal_b : Choice::heal_a);
        c.label(97,y,20,accent[i],std::string(i?"P2    ":"P1    ")+detail,true,165);
        c.label(97,y+34,26,target?gold:white,outcome(i),true,165);
    }
    c.box(17,409,160,42,split || no_gain?gold:accent[0],11);
    c.label(97,430,20,ink,prompt.status,true,148);
    if (v.hearts) {
        if (no_gain) c.label(97,580,18,gold,"ALREADY 0%",true,163);
        c.label(97,514,21,gold,prompt.action,true,166);
        c.label(97,548,20,white,prompt.undo,true,166);
        if (!spending) {
            c.label(97,612,19,dim,"P1   Tree",false,162);
            c.label(97,642,19,dim,"P2   Trophies",false,162);
        }
    }
    if (!medal.empty()) c.label(97,badge.empty()?684:482,19,gold,"NEW   /   "+medal,true,166);
    if (!badge.empty()) c.label(97,684,20,gold,badge,true,166);
    c.label(1183,50,18,gold,number);
    c.label(1183,94,24,next.stocks(next.opponents[0])>1?gold:white,card.opponent[0],true,166);
    c.label(1183,127,24,next.stocks(next.opponents[1])>1?gold:white,card.opponent[1],true,166);
    c.label(1183,168,20,dim,next.name,false,166);
    c.label(1183,196,19,dim,level);
    c.label(1183,232,20,gold,card.feature,true,166);
    c.line(1111,261,1255,261,IM_COL32(198,199,228,80));
    if (*card.bonus.title) {
        c.label(1183,290,22,accent[1],card.bonus.title,true,166);
        c.label(1183,318,20,white,card.bonus.first,false,166);
        c.label(1183,342,20,white,card.bonus.second,false,166);
        c.label(1183,371,18,accent[1],"+1 HEART");
    } else if (!v.goal_result.empty()) {
        // The draw leaves a gap between offers. Keep the previous result
        // visible here while players move, browse, and decide on a heal.
        c.label(1183,283,17,dim,"FIGHT "+std::to_string(v.encounter)+"    /    RESULT");
        c.label(1183,310,22,white,describe(v.challenge).title,true,166);
        c.label(1183,336,20,white,v.goal_result,false,170);
        c.label(1183,367,20,result_color,v.rewarded?"+1 HEART":"BONUS MISSED",true,166);
    }
    const bool sweep=v.objective!=Objective::off;
    c.label(sweep && !split ? 1159 : 1183,414,22,split?gold:accent[0],split?"WAIT":"PORTAL",true,106);
    c.label(1183,451,20,white,split?prompt.leader+" exit resets":prompt.leader+" runs right",false,166);
    c.label(1183,480,20,white,split?"both votes":"to leave",false);
    if (sweep) {
        c.label(1183,521,18,gold,"CLEAN SWEEP",true,166);
        c.label(1183,548,20,v.review.sweep_loss?accent[1]:accent[0],v.sweep_status(),true,166);
    }
    c.line(1111,575,1255,575,IM_COL32(198,199,228,80));
    c.label(1183,618,21,gold,"HOLD "+guide);
    c.label(1183,653,19,white,"Roster / map / stats",false,166);
    if (!split) {
        // The survival note uses the old arrow row. Keep the exit cue
        // beside the heading when both are present.
        const float x=sweep?1248:1217, y=sweep?414:522;
        c.line(x-(sweep?36:60),y,x-8,y,gold,3);
        c.tri(x-16,y-10,x,y,x-16,y+10,gold);
    }
}
}

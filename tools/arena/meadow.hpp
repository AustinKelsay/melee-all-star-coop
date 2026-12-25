#pragma once
#include "sanctuary.hpp"
#include "field_preview.hpp"
#include "exit_prompt.hpp"
#include "treatment.hpp"
#include "upgrade_text.hpp"
#include "heart_mesh.hpp"
#include "rival_trophies.hpp"

namespace local_play::art {

inline void gem(Canvas& c,float x,float y,float size) {
    auto jewel=c;
    jewel.scale*=size;
    jewel.heart(640+(x-640)/size,360+(y-360)/size);
}

// Use recorded frames for the pickup, so a redraw or guide toggle cannot
// restart the effect. Follow the recipient even when the other player picked.
inline void pickup_flash(Canvas& c, const View& v, const RestCamera& camera, unsigned i, float x, float y) {
    const auto& room=v.portal;
    const int age=room.vote_frame-room.pickup_frame;
    if (age<0 || age>=Portal::heal_frames) return;
    const auto& fighter=room.fighters[i];
    const auto body=camera.position(fighter.x,fighter.y+10);
    const bool found=fighter.frame>=0 && body && body->x>=190 && body->x<=1090 && body->y>=0 && body->y<=720;
    const float fx=found?body->x:x, fy=found?body->y:y;
    constexpr int travel=14;
    if (age<travel) {
        const float t=float(age)/travel;
        const float u=t*t*(3-2*t);
        const float cx=x+(fx-x)*u, cy=y+(fy-y)*u-24*std::sin(3.14159f*t);
        const float wx=Portal::spot[i],wy=Portal::height;
        heart_mesh(c,camera,wx+(found?fighter.x-wx:0)*u,
                   wy+(found?fighter.y+10-wy:0)*u+12*t*(1-t),
                   1-.75f*t*t,3.14159f*t);
        for (int k=0;k<5;++k) {
            const float a=1.25664f*k+3*t, r=(1-t)*30;
            c.glint(cx+r*std::cos(a),cy+r*std::sin(a),4+4*t,k%2?white:gold);
        }
        return;
    }
    const float t=float(age-travel)/(Portal::heal_frames-travel);
    const float pulse=std::sin(t*3.14159f);
    c.d->AddCircle(c.pt(fx,fy),c.scale*(16+54*t),IM_COL32(255,236,150,int(235*(1-t))),48,3*c.scale);
    const float dest=i==room.leader ? 374.f : 582.f;
    for (int k=0;k<10;++k) {
        const float a=k*.62832f+t*.55f, r=(26+42*t+12*(k%2))*(1-t);
        const float u=std::clamp(1.5f*t-.05f*k,0.f,1.f);
        const float px=fx+(dest-fx)*u+r*std::cos(a);
        const float py=fy+(620-fy)*u*u+r*std::sin(a)-40*std::sin(u*3.14159f);
        c.glint(px,py,13*pulse,k%2 ? gold : white);
    }
}

inline void field_heart(Canvas& c, const View& v, const RestCamera& camera, unsigned i) {
    const float x=Portal::spot[i];
    const auto foot=camera.position(x,i ? .05f : .55f);
    const auto top=camera.position(x,Portal::height);
    if (!foot || !top || top->x<162 || top->x>1118 || top->y<98 || top->y>570 ||
        foot->y<0 || foot->y>695 || foot->x<150 || foot->x>1130 || foot->scale>20) return;
    const auto target=i ? Choice::heal_b : Choice::heal_a;
    const auto& room=v.portal;
    const bool pending=room.treatment()!=Choice::save;
    const bool lit=v.hearts && !pending;
    const float px=foot->x,py=foot->y,r=std::clamp(foot->scale*5,23.f,43.f);
    for (int k=1;k<=4;++k)
        ellipse(c,px,py+5,r+4*k,8+2*k,IM_COL32(2,6,18,34));
    ellipse(c,px,py+4,r,11,steel);
    ellipse(c,px,py+2,r,11,lit?silver:steel);
    ellipse(c,px,py,r,11,lit?white:pending?silver:steel);
    ellipse(c,px,py-2,r-3,9,ink);
    ellipse(c,px,py-2,r-6,7,lit?gold:pending?steel:ink,2);
    if (lit) {
        c.glint(px-r*.72f,py-6,6,white);
        c.tri(px-5,py+9,px+5,py+9,px,py+15,gold);
    }
    if (!lit) {
        if (pending && room.treatment()==target && room.pickup_frame>=0)
            pickup_flash(c,v,camera,i,top->x,top->y);
        return;
    }
    HeartPrompt prompt(room,i,v.seat,v.inputs[0].pad,v.inputs[1].pad);
    if (*v.guide.waiting_for()) prompt.key.clear();
    const bool near_heart=!prompt.key.empty() || prompt.proposer>=0;
    const auto hue=near_heart ? gold : port_color(i);
    const float width=foot->scale*Portal::reach;
    // A broken ring marks the exact interaction radius on the ground.
    struct RingArc { float ca, sa, cb, sb; };
    static const std::array<RingArc, 42> ring = [] {
        std::array<RingArc, 42> out{};
        for (int k=0;k<42;++k) {
            const float a=k*.1496f, b=a+.131f;
            out[k]={std::cos(a),std::sin(a),std::cos(b),std::sin(b)};
        }
        return out;
    }();
    for (const auto& seg : ring) {
        if (seg.sa<0 && !near_heart) continue;
        c.line(foot->x+width*seg.ca,foot->y+10*seg.sa,
               foot->x+width*seg.cb,foot->y+10*seg.sb,hue,near_heart?3:1.8f);
    }
    const float cx=top->x,cy=top->y+3*std::sin(c.time*2.7f+i);
    const float pulse=.5f+.5f*std::sin(c.time*5);
    // Tie the Heart to its pad. Brighten only when a pickup is available.
    const float glow=near_heart ? .38f+.1f*pulse : .14f;
    if (py>cy) {
        c.d->AddQuadFilled(c.pt(px-r*.7f,py),c.pt(px+r*.7f,py),
                           c.pt(cx+7,cy),c.pt(cx-7,cy),fade_color(hue,glow*.55f));
        for (int k=0;k<6;++k) {
            const float t=std::fmod(c.time*.62f+.167f*k,1.f);
            const float angle=c.time*2.7f+2.4f*k;
            const float spread=(1-t)*r*.68f;
            c.glint(px+(cx-px)*t+spread*std::cos(angle),
                    py+(cy-py)*t+spread*.21f*std::sin(angle),
                    (near_heart?6:4)*std::sin(t*3.14159f),k%2?white:hue);
        }
    }
    if (!prompt.key.empty()) {
        c.glint(cx-28,cy+9,5+5*pulse,gold);
        c.glint(cx+26,cy-14,10-5*pulse,white);
    }
    const float clock=std::max(0,room.vote_frame)/60.f;
    float wx=x, wy=Portal::height+.55f*std::sin(clock*2.7f+i);
    float spin=.56f*std::sin(clock*1.75f+i), scale=near_heart?1.05f+.05f*pulse:1;
    const auto& origin=room.return_origin[i];
    const int age=room.vote_frame-room.return_frame[i];
    if (room.return_frame[i]>=0 && origin.frame>=0 && age>=0 && age<20) {
        const float t=age/20.f;
        wx=origin.x+(x-origin.x)*t;
        wy=(origin.y+10)*(1-t)+wy*t+36*t*(1-t);
        spin+=3.14159f*(1-t);
        scale*=.35f+.65f*t;
    }
    heart_mesh(c,camera,wx,wy,scale,spin);
    // Anchor the gem and radius to the floor, but keep the complete
    // recipient and input label inside the camera's 73:60 viewport.
    if (cx<202 || cx>1078) return;
    const float keys=prompt.key.empty()?0:prompt.mixed()?75:34;
    const float label_x=std::clamp(cx,263+keys/2,1017-keys/2);
    const float label_y=cy-50;
    const auto recipient=i?"P2":"P1";
    const auto action=std::string(recipient)+"   "+(v.damage[i]?std::to_string(v.damage[i])+"%":"FULL");
    if (!prompt.key.empty()) {
        c.plate(label_x-55-keys/2,label_y-18,110+keys,36,gold);
        auto cap=[&](char key,float pos) {
            if (key=='A') c.button(Canvas::Button::A,pos,label_y,28);
            else c.keycap(std::string(1,key),pos,label_y,26);
        };
        cap(prompt.key.front(),label_x-46-(prompt.mixed()?20:0));
        if (prompt.mixed()) {
            c.label(label_x-46,label_y,16,dim,"/");
            cap(prompt.key.back(),label_x-26);
        }
        c.label(label_x+keys/2,label_y,19,v.damage[i]?white:gold,action,true,85);
        if (prompt.proposer<0) {
            c.chip(label_x-56,label_y-42,112,24,ink);
            c.label(label_x,label_y-30,16,white,"or crouch");
        }
    } else {
        c.plate(label_x-55,label_y-16,110,32,hue);
        c.label(label_x,label_y,19,v.damage[i]?white:gold,action,true,86);
    }
    if (prompt.proposer>=0) {
        c.chip(label_x-55,label_y-45,110,26,gold);
        c.label(label_x,label_y-32,18,ink,prompt.proposer?"P2 ASKS":"P1 ASKS");
        c.d->PathArcTo(c.pt(cx,cy),33*c.scale,-1.57f,1.57f,24);
        c.d->PathStroke(gold,0,3*c.scale);
    }
    c.tri(cx-6,cy+34,cx+6,cy+34,cx,cy+42,hue);
    for (unsigned j=0;j<(room.solo?1u:2u);++j) {
        const auto& hold=room.holds[j];
        if (hold.nearby!=target || !hold.count || hold.count>=Portal::crouch_frames) continue;
        c.d->PathArcTo(c.pt(cx,cy),(35+j*5)*c.scale,-1.57f,-1.57f+6.28f*hold.count/Portal::crouch_frames,32);
        c.d->PathStroke(port_color(j),0,3*c.scale);
    }
}

inline void bullseye(Canvas& c,float x,float y,float r,float pulse,float opacity) {
    constexpr ImU32 red=IM_COL32(221,30,57,255);
    const int segs=std::clamp(int(r*c.scale*.8f)+12,16,28);
    auto disc=[&](float radius,ImU32 color) {
        c.d->AddCircleFilled(c.pt(x,y),radius*c.scale,fade_color(color,opacity),segs);
    };
    c.d->AddCircle(c.pt(x,y),(r+4+3*pulse)*c.scale,fade_color(gold,opacity*(.45f+.45f*pulse)),segs,2*c.scale);
    disc(r+2,ink);
    disc(r,white);
    disc(.88f*r,red);
    disc(.64f*r,white);
    disc(.33f*r,red);
}

inline void field_targets(Canvas& c,const View& v,const RestCamera& camera) {
    const auto& rush=*v.portal.rush;
    const float opacity=rush.expired ? std::max(0.f,1+rush.remaining()/20.f) : 1.f;
    if (!opacity) return;
    bool left=false, right=false;
    c.d->PushClipRect(c.pt(202,0),c.pt(1078,720),true);
    for (unsigned i=0;i<rush.targets.size();++i) {
        const auto [tx,ty]=rush.targets[i];
        const auto p=camera.position(tx,ty);
        if (!p) continue;
        const float x=p->x,y=p->y;
        const float r=std::clamp(3.f*p->scale,14.f,24.f);
        if (rush.broken_frame[i]>=0) {
            const int age=rush.frame-rush.broken_frame[i];
            if (age<0 || age>=20 || x<120 || x>1160 || y<0 || y>720) continue;
            const float t=age/20.f;
            for (int k=0;k<2;++k)
                c.d->AddCircle(c.pt(x,y),(r+t*(26+22*k))*c.scale,fade_color(k?gold:white,1-t),40,(4-3*t)*c.scale);
            for (int k=0;k<8;++k) {
                const float a=.7854f*k+.4f*t, d=r+(32+24*(k%2))*t;
                c.glint(x+d*std::cos(a),y+d*std::sin(a),11-7*t,fade_color(k%2?white:gold,1-t));
            }
        } else if (y<0 || y>720) continue;
        else if (x<202+r) left=true;
        else if (x>1078-r) right=true;
        else {
            const float phase=.06f*rush.frame+i*1.3f;
            bullseye(c,x,y+2*std::sin(phase),r,.5f+.5f*std::sin(phase*2),opacity);
        }
    }
    // The native camera follows the players. Mark each hidden side only once.
    for (int side:{-1,1}) {
        if (!(side<0 ? left : right)) continue;
        const float x=640+402*side;
        bullseye(c,x,360,11,0,opacity);
        c.tri(x+18*side,351,x+30*side,360,x+18*side,369,fade_color(gold,opacity));
    }
    c.d->PopClipRect();
}

// Show only fighters from completed encounters. The playback guide and
// the shelf read the same itinerary, including the chosen Adventure path.
inline void medallion(Canvas& c,float x,float y,float r,unsigned fighter,bool recent) {
    const auto rim=recent?gold:silver;
    c.d->AddCircleFilled(c.pt(x,y),r*c.scale,ink,24);
    c.d->AddCircle(c.pt(x,y),r*c.scale,rim,24,1.7f*c.scale);
    if (!c.stock(x,y,r*1.63f,fighter)) c.label(x,y,r,white,names[fighter],true,r*1.85f);
    c.chip(x-r*.76f,y+r-2,r*1.52f,4,rim);
}

inline void trophy_shelf(Canvas& c,const View& v,float top) {
    if (!v.encounter) return;
    std::array<bool,26> shown{};
    unsigned slot=0;
    const auto& latest=v.itinerary[v.encounter-1];
    c.chrome_rule(15,top,164);
    c.label(97,top+20,18,gold,"DEFEATED");
    for (unsigned n=v.encounter;n>0;--n) {
        const auto& fight=v.itinerary[n-1];
        for (unsigned j=0;j<fight.enemy_count;++j) {
            const auto id=fight.opponents[j];
            if (shown[id]) continue;
            shown[id]=true;
            if (n==v.encounter) {
                const float x=97+52*(float(j)-.5f*(latest.enemy_count-1));
                medallion(c,x,top+59,22,id,true);
            } else {
                medallion(c,33+32*(slot%5),top+110+35*(slot/5),14,id,false);
                ++slot;
            }
        }
    }
}

// Future nodes stay independent of the itinerary, even at the finale.
inline void progress_rail(Canvas& c,const View& v,bool shelf) {
    if (!v.classic) return;
    const bool compact=c.size.x<1.7f*c.size.y;
    const float y=compact ? 360-.5f*c.size.y/c.scale+18 : 23;
    float x=compact ? 72 : 222;
    float width=compact ? (v.portal.rush?565:1136) : 836;
    if (!shelf && v.encounter) {
        const auto& last=v.itinerary[v.encounter-1];
        const float span=100+29*last.enemy_count;
        c.plate(x,y-16,span-4,32,gold);
        c.label(x+46,y,16,gold,"DEFEATED",true,80);
        for (unsigned j=0;j<last.enemy_count;++j)
            medallion(c,x+104+29*j,y,12,last.opponents[j],true);
        x+=span;
        width-=span;
    }
    const float step=std::min(68.f,(width-20)/v.total);
    const unsigned next=v.encounter+1;
    c.plate(x,y-16,width,32);
    for (unsigned n=1;n<=v.total;++n) {
        const float cx=x+width/2+step*(float(n)-(v.total+1)*.5f);
        const bool visible=hidden_route_title(*v.classic,n,next).empty();
        const bool destination=n==v.total;
        const auto tone=n<next?accent[0]:n==next?gold:visible?white:steel;
        const float w=std::min(38.f,step-1);
        c.chip(cx-w/2,y-11,w,22,tone);
        if (destination && !visible) c.glint(cx,y,9,gold);
        else if (!visible) c.label(cx,y,16,dim,"?");
        else c.label(cx,y,17,ink,std::to_string(n),true,w-5);
    }
}

inline void rush_banner(Canvas& c,const View& v,bool strip) {
    const auto& rush=*v.portal.rush;
    const float opacity=rush.expired ? std::clamp((120+rush.remaining())/24.f,0.f,1.f) : 1.f;
    if (!opacity) return;
    const bool compact=c.size.x<1.7f*c.size.y;
    const float x=compact?925:640;
    const float y=compact ? 360-.5f*c.size.y/c.scale+18 : strip?81:66;
    const float h=compact ? 31 : strip?24:42;
    const bool timing=rush.broken && !rush.cleared && !rush.expired;
    const bool ready=!rush.broken && !rush.expired;
    const float width=timing || rush.expired ? 302 : ready ? (compact?560:720) : 480;
    const bool urgent=timing && rush.remaining()<240;
    const float pulse=urgent ? .5f+.5f*std::sin(.25f*rush.frame) : 0;
    const auto text=rush.cleared ? ink : urgent ? gold : white;
    c.chip(x-width/2,y-h/2,width,h,fade_color(gold,opacity));
    if (!rush.cleared) c.chip(x-width/2+3,y-h/2+2,width-6,h-4,fade_color(ink,opacity));
    if (ready) {
        c.chip(x-width/2,y-h/2,width*.53f,h,gold);
        c.label(x-width*.235f,y,strip?20:compact?21:26,ink,"BONUS STAGE — TARGET RUSH!",true,width*.49f);
        c.label(x+width*.26f,y,compact || strip?19:22,white,v.rush_label(),true,width*.43f);
    } else c.label(x,y,(compact || strip?20:23)+2*pulse,fade_color(text,opacity),v.rush_label(),true,width-36);
    if (rush.cleared) {
        c.glint(x-width/2-14,y,11,gold);
        c.glint(x+width/2+14,y,11,gold);
    }
}

inline void draw_team(Canvas& c, const View& v) {
    const auto& score=v.score;
    const auto owner=v.guide.owner;
    const auto& last=v.itinerary[v.encounter-1];
    c.label(640,47,20,gold,"SANCTUARY     /     FIGHT "+std::to_string(v.encounter)+
            " WON     /     "+rival_pair(last),true,1120);
    c.label(640,112,59,white,v.true_solo()?"Run stats":"Team stats");
    const bool recorded=score.rounds==v.attempts && score.rounds;
    for (unsigned i=0;i<v.players();++i) {
        const float x=v.true_solo()?640:i?943:337;
        const auto tint=port_color(i);
        c.panel(x-278,174,556,303,tint);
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
        decision+="NEXT     P1   "+std::to_string(team_opening(v.journey.inventory,v.upcoming.twist,v.opening->damage[0]))+"%";
        if (!v.true_solo()) decision+="       P2   "+
                  std::to_string(team_opening(v.journey.inventory,v.upcoming.twist,v.opening->damage[1]))+"%";
    } else {
        decision=std::string("VOTES DIFFER     /     P1   ")+treatment_label(v.portal.votes[0])+
                 "       P2   "+treatment_label(v.portal.votes[1]);
    }
    c.label(640,525,25,gold,balance+"       /       "+decision,true,1110);
    if (roguelike(v)) {
        const auto bonuses=active_bonuses(v,false);
        const auto wallet=coins(v.journey.inventory.coins);
        if (bonuses.empty()) c.label(640,581,22,accent[0],wallet+"      /      No upgrades yet");
        else {
            const int count=int(bonuses.size());
            const int index=(v.guide.bonus_step%count+count)%count;
            const auto& b=bonuses[index];
            c.plate(110,555,1060,52);
            c.label(223,581,19,gold,wallet,true,190);
            const auto page="BONUS "+std::to_string(index+1)+" / "+std::to_string(count);
            c.label(425,581,19,dim,count>1?"<   "+page+"   >":page,true,190);
            c.label(687,581,23,bonus_color(b),b.caption(),true,300);
            c.label(1005,581,20,white,b.detail,true,302);
        }
        // The shop has closed by the time a tonic is armed. Include it
        // here with the opening stats after the current Heart vote.
        const auto power=team_combat_summary(preview_combat(v));
        if (!power.empty()) c.label(640,626,23,accent[0],"LIVE BUILD    /    "+power,true,1110);
    } else c.label(640,581,21,dim,"Last hit earns KO credit. Damage excludes carryover. Run totals include retries.",false,1090);
    c.label(640,665,22,port_color(owner),team_key(v,owner)+(v.guide.fight?"    BACK TO MAP":"    BACK TO ROSTER")+
            "       /       RELEASE "+guide_key(v,owner)+"    RESUME");
}

inline void draw_exit(Canvas& c, const View& v, const RestCamera& camera, const ExitPrompt& prompt) {
    const auto mark=camera.exit_marker();
    const float x=std::clamp(mark.x,310.f,970.f), y=mark.y;
    const float pulse=3*std::sin(c.time*3);
    if (prompt.split) {
        c.plate(x-81,y-29,162,58,gold);
        c.label(x,y-12,20,white,prompt.exit_label());
        c.label(x,y+11,18,gold,prompt.warning());
    } else if (mark.direction) {
        c.plate(x-54,y-17,108,34);
        c.label(x,y,21,white,prompt.exit_label());
    }
    if (mark.direction) {
        const float edge=x+mark.direction*((prompt.split?82:59)+pulse);
        c.tri(edge,y-12,edge+mark.direction*16,y,edge,y+12,gold);
        return;
    }
    if (prompt.split) return;

    const auto base=camera.position(Portal::exit_x,2.f);
    const auto beam=camera.position(Portal::exit_x,48.f);
    const float approach=v.portal.approach();
    const bool valid=base && beam && base->x>=222 && base->x<=1058 &&
                     base->y>y+85 && base->y<680 && beam->y>=0 && beam->y<base->y && base->scale<20;
    if (valid) {
        const float r=std::clamp(base->scale*6,28.f,58.f);
        const auto glow=fade_color(gold,.47f+.53f*approach);
        const auto clear=gold&~IM_COL32_A_MASK;
        for (float band:{.86f,.49f,.16f}) {
            const auto light=fade_color(gold,.06f+.13f*approach);
            c.d->AddRectFilledMultiColor(c.pt(base->x-r*band,y+40),c.pt(base->x+r*band,base->y),
                                         clear,clear,light,light);
        }
        for (int k=0;k<3;++k) {
            const float radius=r*(.7f+.24f*k);
            ellipse(c,base->x,base->y-2*k,radius,radius*.26f,k==1?white:glow,1.4f+2*approach);
        }
        for (int k=0;k<17;++k) {
            const float t=std::fmod(c.time*.65f+k*.379f,1.f);
            const float side=std::sin(k*2.4f+t*1.6f);
            const float radius=(5+8*approach)*std::sin(t*3.14159f);
            c.glint(base->x+r*side,base->y-(base->y-y-37)*t,radius,k%3?glow:white);
        }
    }

    // The side panel or compact header already names the next fight.
    if (valid && std::abs(x-mark.x)<60 && y+72<base->y) {
        c.plate(x-76,y-27,152,54,gold);
        c.label(x,y-11,17,white,"NEXT FIGHT");
        c.chip(x-65,y+1,130,24,gold);
        c.label(x,y+13,19,ink,prompt.exit_label());
        const float tip=y+48+pulse+8*approach;
        c.tri(mark.x-12,tip-14,mark.x,tip,mark.x+12,tip-14,gold);
    } else {
        c.plate(x-54,y-17,108,34);
        c.label(x,y,21,white,prompt.exit_label());
        c.tri(mark.x-12,y+20,mark.x,y+35+pulse,mark.x+12,y+20,gold);
    }
}

inline void draw_meadow(Canvas& c, const View& v, const RestCamera& camera) {
    if (v.guide.open && v.panel.screen==Screen::fight) {
        c.backdrop();
        if (v.guide.team) draw_team(c,v);
        else if (v.guide.fight) draw_route_map(c,v);
        else hall(c,v);
        return;
    }
    const auto& room=v.portal;
    const std::string waiting=v.guide.waiting_for();
    const ExitPrompt prompt(room,v.hearts,v.seat,v.inputs[0].pad,v.inputs[1].pad);
    auto field=c;
    field.scale=RestCamera::field_scale(c.size.x,c.size.y);
    field.d->PushClipRect(field.pt(202,0),field.pt(1078,720),true);
    field_trophies(field,v,camera);
    for (unsigned i=0;i<v.players();++i) field_heart(field,v,camera,i);
    draw_exit(field,v,camera,prompt);
    field.d->PopClipRect();
    if (room.rush) field_targets(field,v,camera);
    const auto bonuses=active_bonuses(v,false);
    const bool shelf=c.size.x>=1.7f*c.size.y && bonuses.empty() && !roguelike(v);
    progress_rail(c,v,shelf);
    const auto status=sanctuary_status(v);
    const bool strip=!status.empty();
    if (room.rush) rush_banner(c,v,strip);
    if (strip) {
        // Between the rail and the exit billboard. Target Rush shares the
        // rail in 4:3 and takes a second row below this strip in widescreen.
        const float y=c.size.x<1.7f*c.size.y ? 360-.5f*c.size.y/c.scale+50 : room.rush?54:64;
        build_strip(c,status,y);
    }

    const bool spending=v.opening && v.opening->hearts<v.hearts;
    const auto left=spending ? v.opening->hearts : v.hearts;
    const bool no_gain=spending && v.opening->damage[0]==v.damage[0] && v.opening->damage[1]==v.damage[1];
    const auto status_color=prompt.split || no_gain ? gold : accent[0];
    const bool linked=v.seat>=0;
    const unsigned local=linked?unsigned(v.seat):0;
    const auto guide=linked || room.solo || guide_key(v,0)==guide_key(v,1) ? guide_key(v,local) :
                     guide_key(v,0)+" / "+guide_key(v,1);
    const std::string owner=linked ? (local?"P2    /    ":"P1    /    ") : "";
    const bool bond=v.journey.inventory.has(Good::bond) && v.hearts;
    std::string partner;
    if (bond) {
        partner="Also heal up to "+std::to_string(bond_heal)+"%";
        if (spending) {
            const unsigned other=room.treatment()==Choice::heal_a ? 1 : 0;
            partner=std::string(other?"P2    ":"P1    ")+std::to_string(v.damage[other])+"% to "+
                    std::to_string(v.opening->damage[other])+"%";
        }
    }
    const auto note=prompt.contested ? std::string("P1  ")+treatment_label(room.votes[0])+
                                 "     P2  "+treatment_label(room.votes[1]) :
                    no_gain ? "ALREADY 0%" : partner;
    const auto& next=v.upcoming;
    const FieldPreview card(next,v.encounter+1==v.total);
    const auto number="FIGHT "+std::to_string(v.encounter+1)+" / "+std::to_string(v.total);
    const auto level=cpu_level(next,true);
    const auto medal=rest_trophy(v);
    const auto result_color=v.prize.any()?accent[0]:accent[1];
    const RestResult result(v);
    if (c.size.x < 1.7f*c.size.y) {
        // In 4:3 keep both groups above the pickups, even with a bonus and a vote.
        // Tighten row spacing when the strip occupies the first 30 units.
        // Keep the bottom of the entire header above the field's exit cue.
        const float top=360-.5f*c.size.y/c.scale+(strip?66:36);
        const float first=top+(strip?16:20), mid=top+(strip?40:49), last=top+(strip?63:78);
        const float height=strip?77:98;
        const auto balance=std::to_string(left)+(v.true_solo()?"":" SHARED")+(left==1?" HEART":" HEARTS")+(spending?" LEFT":"");
        const auto actions=waiting.empty() ?
            prompt.action+(prompt.action.empty() || prompt.undo.empty()?"":"      ")+prompt.undo :
            waiting+"    /    Release controls to resume";
        const auto feature=card.feature.empty()?"":"    /    "+card.feature;
        const bool carry_result=!result.source.empty() && (!offer_text(next).empty() || !medal.empty());
        std::string footer=carry_result ? result.line() : "";
        if (roguelike(v)) {
            const auto& bag=v.journey.inventory;
            const auto effects=win_effects(bag);
            if (!footer.empty()) footer+="      /      ";
            footer+=coins(bag.coins)+(effects.empty() ? "" : "      /      "+effects);
        }
        c.panel(82,top,1116,height+(footer.empty()?0:strip?22:31),gold);
        bottom_bonuses(c,bonuses);
        if (!footer.empty()) {
            c.line(104,top+height-2,1176,top+height-2,IM_COL32(198,199,228,65));
            c.label(640,top+height+(strip?9:14),20,carry_result?result_color:gold,footer,true,1065);
        }
        c.line(536,top+12,536,top+height-12,IM_COL32(198,199,228,90));
        c.label(309,actions.empty()?(first+mid)/2:first,23,status_color,owner+balance+"    /    "+prompt.status,true,422);
        c.label(309,mid,21,waiting.empty()?white:gold,actions,true,422);
        const auto tip=waiting.empty() ? note+(note.empty()?"":"     /     ")+"Hold "+guide+"   Guide" :
            note.empty() ? "Let go of buttons and sticks" : note;
        c.label(309,actions.empty()?(mid+last)/2:last,19,note.empty()?dim:gold,tip,true,422);
        c.matchup(867,first,23,gold,number+"     /     "+card.names(),628,next,25);
        c.label(867,mid,21,white,std::string(next.name)+"    /    "+level+feature,true,628);
        if (!offer_text(next).empty()) c.label(867,last,20,accent[1],bonus_line(v,next),true,628);
        else if (!medal.empty()) c.label(867,last,20,gold,"NEW TROPHY    /    "+medal,true,628);
        else if (!result.source.empty()) c.label(867,last,20,result_color,result.line(),true,628);
        return;
    }

    for (float x:{1.f,1087.f}) {
        c.panel(x,1,192,718,gold);
        c.plate(x+6,34,180,44,gold);
        c.chrome_rule(x+14,160,164);
    }
    // Keep the native playfield untouched. The spare rail below the
    // controls can carry the selected sky when there is no gear list.
    if (bonuses.empty() && (c.sky==Sky::eclipse || c.sky==Sky::golden_zenith || c.sky==Sky::meteor)) {
        c.d->PushClipRect(c.pt(4,380),c.pt(190,665),true);
        c.sky_light(97,538,32);
        c.d->PopClipRect();
    }
    c.label(97,56,19,gold,owner+(spending?"AFTER EXIT":v.true_solo()?"HEARTS":"SHARED HEARTS"),true,155);
    if (left) gem(c,62,118,.38f);
    else ellipse(c,62,118,20,9,steel,3);
    c.label(124,118,38,white,"x "+std::to_string(left));
    c.label(97,186,22,status_color,prompt.status,true,170);
    if (prompt.contested) {
        for (unsigned i=0;i<v.players();++i)
            c.label(97,210+22*i,18,port_color(i),std::string(i?"P2    ":"P1    ")+treatment_label(room.votes[i]),true,168);
    } else if (no_gain) c.label(97,221,19,gold,note);
    const float controls=prompt.contested ? 255 : no_gain ? 248 : 225;
    if (!waiting.empty()) {
        c.label(97,controls,20,gold,waiting,true,168);
        c.label(97,controls+24,18,white,"Release to resume",true,168);
    } else {
        c.label(97,controls,20,white,prompt.action,true,168);
        c.label(97,controls+(prompt.action.empty()?0:24),20,gold,prompt.undo,true,168);
        c.label(97,695,20,dim,"Hold "+guide+"   Guide",true,168);
    }
    float side_y=controls+52;
    if (roguelike(v)) {
        const auto& bag=v.journey.inventory;
        c.chrome_rule(15,side_y-10,164);
        c.label(97,side_y+8,20,gold,coins(bag.coins),true,168);
        side_y+=32;
        if (bag.last_bounty) { c.label(97,side_y,17,gold,"CAPTAIN +"+coins(bag.last_bounty),true,168); side_y+=21; }
        if (bag.last_charm) { c.label(97,side_y,16,accent[0],"CHARM -"+std::to_string(bag.last_charm)+"%",true,168); side_y+=21; }
        if (bag.last_bell) { c.label(97,side_y,16,accent[0],"BELL -"+std::to_string(bag.last_bell)+"%",true,168); side_y+=21; }
        if (bond && spending) { c.label(97,side_y,16,accent[0],partner,true,168); side_y+=21; }
    } else if (!medal.empty()) {
        c.label(97,side_y+12,18,gold,"NEW   /   "+medal,true,168);
        side_y+=36;
    }
    if (v.continues) {
        c.label(97,side_y,17,dim,std::to_string(*v.continues)+(*v.continues==1?" CONTINUE":" CONTINUES"),true,168);
        side_y+=20;
    }
    if (shelf) trophy_shelf(c,v,std::max(385.f,side_y));
    if (!bonuses.empty()) {
        c.chrome_rule(15,side_y,164);
        c.label(97,side_y+15,16,accent[0],"ACTIVE BONUSES",true,168);
        bonus_column(c,bonuses,97,side_y+28,676);
    }

    c.label(1183,56,19,gold,number);
    for (unsigned i=0;i<next.enemy_count;++i) {
        c.stock(1112,92+32*i,28,next.opponents[i]);
        c.label(1199,92+32*i,25,next.stocks(next.opponents[i])>1?gold:white,card.opponent[i],true,135);
    }
    c.label(1183,193,21,dim,next.name,false,168);
    c.label(1183,222,19,dim,level,true,168);
    c.label(1183,261,20,gold,card.feature,true,168);
    if (next.twist!=Twist::none) c.label(1183,290,18,white,next.twist_detail(),true,168);
    if (next.path==Path::shrine || next.path==Path::gauntlet)
        c.label(1183,next.twist==Twist::none ? 290 : 316,18,gold,
                next.path==Path::shrine ? (v.true_solo()?"P1 AT 0%":"BOTH AT 0%") : "DOUBLE STAKES",true,168);
    if (next.bounty) c.label(1183,next.twist==Twist::none ? 290 : 316,18,gold,stock_reward(next),true,168);
    if (*card.bonus.title) {
        c.label(1183,350,22,accent[1],card.bonus.title,true,168);
        c.label(1183,381,20,white,card.bonus.first,false,168);
        c.label(1183,406,20,white,card.bonus.second,false,168);
        if (captain_hearts(next.path)) {
            c.label(1183,441,18,gold,stock_reward(next),true,168);
            c.label(1183,468,18,accent[1],goal_reward(next));
        } else c.label(1183,441,18,accent[1],prize_text(next.prize_on_win(true),v.true_solo()),true,168);
        if (roguelike(v)) c.label(1183,468,18,gold,"+"+coins(v.journey.inventory.goal_income()));
    } else if (next.prize_on_win(false).any()) {
        c.label(1183,350,22,gold,"WIN FOR");
        c.label(1183,381,20,white,prize_text(next.prize_on_win(false),v.true_solo()),true,168);
    }
    if (!result.source.empty()) {
        const float shift=result.detail.empty()?0:30;
        c.label(1183,589-shift,19,dim,result.source,true,168);
        c.label(1183,619-shift,20,white,result.title,true,168);
        if (shift) c.label(1183,619,18,dim,result.detail,false,168);
        c.label(1183,649,20,result_color,result.outcome,true,168);
    }
}
}

#pragma once
#include "route_map.hpp"
#include "upgrade_text.hpp"

namespace local_play::art {
// Original small emblems, in the same coordinates as the route markers.
inline void good_icon(Canvas& c,float x,float y,Good item,ImU32 color,float s=1) {
    auto point=[&](float a,float b){return c.pt(x+a*s,y+b*s);};
    auto circle=[&](float a,float b,float r,ImU32 tone){
        c.d->AddCircleFilled(point(a,b),r*s*c.scale,tone,32);
    };
    auto line=[&](float a,float b,float u,float v,float w,ImU32 tone){
        c.d->AddLine(point(a,b),point(u,v),tone,w*s*c.scale);
    };
    auto tri=[&](float a,float b,float u,float v,float d,float e,ImU32 tone){
        c.d->AddTriangleFilled(point(a,b),point(u,v),point(d,e),tone);
    };
    auto heart=[&](float a,float b,float size,ImU32 tone){
        circle(a-size*.44f,b-size*.24f,size*.56f,tone);
        circle(a+size*.44f,b-size*.24f,size*.56f,tone);
        tri(a-size*.88f,b+size*.10f,a+size*.88f,b+size*.10f,a,b+size,tone);
    };
    auto coin=[&](float a,float b,float size) {
        circle(a,b,size,gold);
        circle(a,b,size-2,ink);
        circle(a,b,size-4,gold);
        tri(a,b-size*.58f,a-size*.29f,b,a+size*.29f,b,ink);
        tri(a,b+size*.58f,a-size*.29f,b,a+size*.29f,b,ink);
    };
    switch(item) {
    case Good::tea:
    case Good::meal:
        if (item==Good::tea) {
            circle(13,3,8,color);
            circle(13,3,5,ink);
        }
        circle(-2,1,15,color);
        c.box(x-18*s,y-15*s,32*s,13*s,ink);
        line(-20,-2,16,-2,3,color);
        line(-15,18,11,18,3,color);
        for(int i=-1;i<=1;++i) {
            line(-3+i*8,-7,-5+i*8,-12,2,color);
            line(-5+i*8,-12,-2+i*8,-17,2,color);
        }
        break;
    case Good::wind:
        for(int i=0;i<3;++i) {
            const float a=i*8;
            tri(-18+a,1+a,21,-20+a*1.4f,-10+a,9+a*.65f,color);
        }
        break;
    case Good::bond:
        heart(-9,-4,13,color);
        heart(9,5,15,ink);
        heart(9,5,12,gold);
        break;
    case Good::spirit:
        for(int i:{-1,1}) {
            circle(i*10,-8,6,color);
            tri(i*10,0,i*19,16,i*1,16,color);
        }
        c.glint(x,y-18*s,7*s,gold);
        break;
    case Good::seed:
        line(0,20,0,-2,3,color);
        heart(0,-10,11,accent[1]);
        for(int i:{-1,1}) {
            circle(i*12,6,6,color);
            tri(i*18,6,i*12,0,0,14,color);
        }
        break;
    case Good::charm:
        line(-12,-21,-4,-9,5,color);
        line(12,-21,4,-9,5,color);
        tri(-8,8,-15,21,0,14,color);
        tri(8,8,15,21,0,14,color);
        coin(0,0,15);
        c.glint(x+10*s,y-10*s,7*s,white);
        break;
    case Good::bell:
        line(0,-20,0,-13,4,color);
        circle(0,15,5,gold);
        circle(0,-3,13,color);
        tri(-12,-6,12,-6,18,10,color);
        tri(-12,-6,-18,10,18,10,color);
        line(-19,10,19,10,3,gold);
        line(-18,-10,-20,-4,2,gold);
        line(18,-10,20,-4,2,gold);
        heart(0,-2,7,ink);
        break;
    case Good::spark:
        circle(0,0,19,color);
        circle(0,0,15,ink);
        tri(6,-20,-12,3,1,3,gold);
        tri(-6,20,12,-3,-1,-3,gold);
        break;
    case Good::glass:
        // Faceted crystal with a jagged fracture.
        tri(-20,-6,0,21,20,-6,color);
        for (int i:{-1,1}) {
            tri(i*20,-6,i*11,-17,0,-6,color);
            tri(i*11,-17,0,-17,0,-6,color);
            line(i*19,-6,0,-6,2,ink);
        }
        line(3,-17,-4,0,3,ink);
        line(-4,0,4,0,3,ink);
        line(4,0,0,17,3,ink);
        break;
    case Good::titan:
        for (int i:{-1,1}) {
            tri(0,-21,i*18,-14,0,21,color);
            tri(i*18,-14,i*15,7,0,21,color);
            line(0,-13,i*11,-9,3,ink);
            line(i*11,-9,i*9,4,3,ink);
            line(i*9,4,0,13,3,ink);
        }
        c.glint(x,y-2*s,8*s,gold);
        break;
    case Good::berserk:
        for (int i:{-1,1}) {
            tri(i*18,-11,i*4,-7,i*6,20,color);
            tri(i*20,-20,i*5,-12,i*16,-15,gold);
            line(i*14,-6,i*9,6,2,ink);
        }
        break;
    case Good::giant_brew:
    case Good::metal_brew:
        circle(0,5,16,color);
        line(0,-16,0,-4,14,color);
        line(-9,-17,9,-17,5,gold);
        circle(0,5,12,ink);
        if (item==Good::giant_brew) {
            tri(0,-4,-9,5,9,5,gold);
            line(0,4,0,14,6,gold);
        } else {
            for (int i:{-1,1}) {
                line(-6,5+i*4,6,5+i*4,5,silver);
                circle(i*5,5+i*4,1.5f,ink);
            }
        }
        break;
    case Good::heart: heart(0,-1,19,accent[1]); break;
    case Good::purse:
        tri(-13,-20,13,-20,0,-4,color);
        circle(0,5,16,color);
        line(-10,-9,10,-9,3,ink);
        coin(0,6,10);
        break;
    case Good::coins:
        coin(-9,-4,14);
        circle(8,5,16,ink);
        coin(8,5,14);
        break;
    case Good::pass: coin(0,0,20); break;
    }
}

inline void draw_pack(Canvas& c,const View& v) {
    const auto& bag=v.journey.inventory;
    const auto owner=v.pack.owner;
    const bool p2keys=owner && v.seat<0;
    const bool pad=v.inputs[owner].pad;
    c.label(640,27,20,gold,"ROGUELIKE     /     "+coins(bag.coins)+"     /     "+
            std::to_string(v.hearts)+(v.hearts==1?" HEART":" HEARTS"));
    c.label(640,72,47,white,"Team upgrades");
    const auto tc=preview_combat(v);
    const auto power=team_combat_summary(tc);
    if (!power.empty()) c.label(640,112,23,accent[0],"LIVE BUILD    /    "+power,true,1110);
    else c.label(640,112,19,dim,"Upgrades stay on a continue and expire when the Run ends.",false);
    for (unsigned i=0;i<upgrades.size();++i) {
        const auto item=upgrades[i];
        const auto text=describe(item);
        const bool active=bag.has(item);
        const bool rare=item==Good::charm || item==Good::bell;
        const auto tone=active?accent[0]:dim;
        const float x=184+304*(i%4),y=198+134*(i/4);
        c.panel(x-143,y-62,286,124,active?accent[0]:rare?gold:steel);
        c.chip(x-137,y+54,274,4,active?accent[0]:rare?gold:steel);
        good_icon(c,x-113,y-35,item,tone,.72f);
        c.label(x+18,y-35,24,active?white:dim,text.name,true,210);
        c.label(x,y-7,19,tone,text.first,false,263);
        c.label(x,y+14,19,tone,text.second,false,263);
        c.label(x,y+39,17,active || rare?gold:dim,upgrade_label(item,bag),true,263);
    }
    const bool armed=bag.next_tonic!=Tonic::none;
    const auto brew=tc.metal ? Good::metal_brew : Good::giant_brew;
    c.panel(41,541,382,48,armed?gold:steel);
    if (armed) good_icon(c,70,565,brew,gold,.78f);
    c.label(armed?250:232,565,20,armed?gold:dim,
            armed ? std::string(describe(brew).name)+"   /   NEXT FIGHT" : "No tonic armed",true,320);
    c.panel(449,541,382,48,bag.juggernaut()?gold:steel);
    c.label(640,565,20,bag.juggernaut()?gold:dim,
            bag.juggernaut()?"Juggernaut   /   ACTIVE":"Juggernaut   /   Glass + Titan",true,360);
    c.panel(857,541,382,48,bag.last_stand()?gold:steel);
    c.label(1048,565,20,bag.last_stand()?gold:dim,bag.last_stand()?
            (tc.clutch?"Last Stand   /   ACTIVE":"Last Stand   /   Fang idle"):"Last Stand   /   Fang + Wind or Bell",true,360);
    const auto goals=v.classic->goals==Goals::off?"Goals off":"+"+coins(goal_coins)+" for each goal";
    c.label(640,612,19,dim,"+"+coins(win_coins)+" at each later Rest     /     "+goals+"     /     +"+coins(bounty_coins)+" for a bounty",false,1110);
    c.label(640,640,20,white,"Coins earned   "+std::to_string(bag.earned)+"        /        Spent   "+
            std::to_string(bag.earned-bag.coins),false);
    c.label(640,682,23,port_color(owner),std::string(pad || p2keys ? "LEFT / RIGHT" : "A / D")+
            "    ROUTE MAP       /       RELEASE "+guide_key(v,owner)+"    RETURN");
}
}

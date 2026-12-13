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
    c.label(640,46,22,gold,"ROGUELIKE     /     "+coins(bag.coins)+"     /     "+
            std::to_string(v.hearts)+(v.hearts==1?" HEART":" HEARTS"));
    c.label(640,108,58,white,"Team upgrades");
    c.label(640,166,23,dim,"Upgrades stay on a continue and expire when the Run ends.",false);
    for (unsigned i=0;i<upgrades.size();++i) {
        const auto item=upgrades[i];
        const auto text=describe(item);
        const bool active=bag.has(item);
        const bool rare=item==Good::charm || item==Good::bell;
        const auto tone=active?accent[0]:dim;
        const float x=184+304*(i%4),y=285+185*(i/4);
        c.box(x-143,y-80,286,162,active?IM_COL32(10,36,52,252):IM_COL32(13,15,41,242),12);
        c.line(x-127,y-79,x+127,y-79,active?accent[0]:rare?gold:IM_COL32(101,101,143,210),3);
        good_icon(c,x-111,y-43,item,tone,.78f);
        c.label(x+19,y-43,25,active?white:dim,text.name,true,205);
        c.label(x,y-1,20,tone,text.first,false,263);
        c.label(x,y+23,20,tone,text.second,false,263);
        c.label(x,y+59,18,active || rare?gold:dim,upgrade_label(item,bag),true,263);
    }
    const auto goals=v.classic->goals==Goals::off?"Goals off":"+"+coins(goal_coins)+" for each goal";
    c.label(640,590,21,dim,"+"+coins(win_coins)+" at each later Rest     /     "+goals+"     /     +"+coins(bounty_coins)+" for a bounty",false,1110);
    c.label(640,625,22,white,"Coins earned   "+std::to_string(bag.earned)+"        /        Spent   "+
            std::to_string(bag.earned-bag.coins),false);
    c.label(640,674,23,accent[owner],std::string(pad || p2keys ? "LEFT / RIGHT" : "A / D")+
            "    ROUTE MAP       /       RELEASE "+guide_key(v,owner)+"    RETURN");
}
}

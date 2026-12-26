#pragma once
#include "room_objects.hpp"
#include "market.hpp"
#include <cmath>
#include <vector>

namespace local_play {
// A small lathe for the shop's colored, faceted trophies. Each horizontal
// ring supplies its own radius and enamel color. Facets rotate in depth.
struct ShopModel {
    std::vector<LHVertex> vertices;
    LHMesh mesh{};
    float angle=0;
    void band(float y,float r,float top,float radius,unsigned color,int sides=12,float x=0) {
        const float turn=6.2831853f/sides;
        for(int i=0;i<sides;++i) {
            const float a=angle+i*turn;
            const float light=.68f+.38f*std::cos(a+.7f);
            unsigned tint=255;
            for(int shift:{8,16,24})
                tint|=unsigned(std::min(255.f,((color>>shift)&255)*light))<<shift;
            auto point=[&](float h,float width,float phi) {
                float z=width*std::cos(phi)-x*std::sin(angle);
                return LHVertex{x*std::cos(angle)+width*std::sin(phi),h-.19f*z,z+.19f*h,.5f,.5f,tint};
            };
            auto v=point(y,r,a),w=point(y,r,a+turn),u=point(top,radius,a+turn),t=point(top,radius,a);
            vertices.insert(vertices.end(),{v,w,u,v,u,t});
        }
    }
    void draw(campaign::Good item,float yaw) {
        using campaign::Good;
        static const auto white=[] { std::array<unsigned char,256*256*4> a; a.fill(255); return a; }();
        angle=yaw;
        vertices.clear();
        constexpr unsigned gold=0xffcb56ff,cream=0xfff7ddff,red=0xff385cff;
        constexpr unsigned shades[]={0x66f6caff,0xffbf57ff,0x7acaffff,0xee8bffff,0xff7283ff,0xa6f564ff};
        unsigned tone=campaign::cursed(item)?red:shades[int(item)%6];
        if(item==Good::heart) {
            for(int i:{-1,1}) {
                band(-.39f,.01f,.12f,.264f,red,10,i*.146f);
                band(.12f,.264f,.32f,.157f,0xff6f85ff,10,i*.146f);
                band(.32f,.157f,.36f,0,cream,10,i*.146f);
            }
        } else if(item==Good::giant_brew || item==Good::metal_brew || item==Good::tea || item==Good::meal) {
            band(-.4f,0,-.35f,.24f,gold);
            band(-.35f,.24f,-.07f,.34f,tone);
            band(-.07f,.34f,.16f,.14f,cream);
            band(.16f,.14f,.31f,.14f,tone);
            band(.31f,.18f,.41f,.18f,gold);
            band(.41f,.18f,.41f,0,cream);
        } else if(item==Good::coins || item==Good::charm || item==Good::purse || item==Good::bounty) {
            for(int i=-1;i<=1;++i) {
                float h=i*.2f;
                band(h-.09f,.33f,h+.06f,.33f,gold,14,i*.06f);
                band(h+.06f,.33f,h+.09f,0,cream,14,i*.06f);
            }
        } else {
            const int n=4+int(item)%5;
            band(-.45f,0,-.08f,.39f,tone,n);
            band(-.08f,.39f,.02f,.42f,gold,n);
            band(.02f,.42f,.28f,.24f,tone,n);
            band(.28f,.24f,.37f,0,cream,n);
            if(campaign::cursed(item)) for(int i:{-1,1})
                band(.04f,.12f,.45f,0,gold,5,i*.27f);
        }
        mesh={vertices.data(),white.data(),unsigned(vertices.size())};
    }
};

inline void shop_models(CampaignPage& p) {
    static ShopModel objects[3];
    for(int i=0;i<3;++i) if(p.goods[i]) {
        const bool focus=p.kind==LH_GUIDE || p.cursor==i || p.goal==i;
        objects[i].draw(campaign::Good(p.goods[i]-1),p.age*(focus?.033f:.009f)+i);
        p.mesh[i]=&objects[i].mesh;
    }
}
}

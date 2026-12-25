#pragma once
#include "canvas.hpp"
#include "ground.hpp"

namespace local_play::art {
// A cut stone in stage units. Front and back facets meet along the girdle.
// Sort the faces in camera depth, including the turn during pickup and undo.
inline void heart_mesh(Canvas& c,const RestCamera& camera,float x,float y,float size,float angle) {
    struct Vertex { float x,y,z; };
    static constexpr Vertex outline[]={
        {0,1.85f,0},{1.52f,2.96f,0},{2.8f,2.62f,0},{3.56f,1.47f,0},
        {3.34f,.14f,0},{0,-3.22f,0},{-3.34f,.14f,0},{-3.56f,1.47f,0},
        {-2.8f,2.62f,0},{-1.52f,2.96f,0}
    };
    constexpr int count=std::size(outline);
    const float co=std::cos(angle),si=std::sin(angle);
    auto rotate=[&](Vertex v) {
        return Vertex{x+size*(co*v.x+si*v.z),y+size*v.y,size*(co*v.z-si*v.x)};
    };
    struct Face { RestCamera::Point a,b,d; float depth; ImU32 color; };
    std::array<Face,6*count> faces;
    unsigned filled=0;
    for(int side:{-1,1}) {
        auto inner=[&](Vertex v) { return Vertex{v.x*.7f,v.y*.7f,side*1.12f}; };
        for(int i=0;i<count;++i) {
            const auto a=outline[i], b=outline[(i+1)%count];
            const auto u=inner(a), v=inner(b);
            auto facet=[&](Vertex p,Vertex q,Vertex r,float shine) {
                const auto m=rotate(p), n=rotate(q), o=rotate(r);
                const auto ma=camera.position(m.x,m.y,m.z), mb=camera.position(n.x,n.y,n.z),
                           mc=camera.position(o.x,o.y,o.z);
                if(!ma || !mb || !mc) return;
                const auto light=std::clamp(shine+.19f*si*side,0.f,1.f);
                const auto color=i==4 && side==1?IM_COL32(239,45,91,255):IM_COL32(int(160+95*std::min(1.f,light*2)),int(7+140*light*light),
                                          int(41+140*light),255);
                faces[filled++]={*ma,*mb,*mc,ma->scale+mb->scale+mc->scale,color};
            };
            const float light=.42f+.13f*a.y-.06f*a.x;
            facet(a,b,u,light);
            facet(u,b,v,light+.11f);
            facet(u,v,{0,.55f,side*1.93f},.25f+light*.57f);
        }
    }
    std::sort(faces.begin(),faces.begin()+filled,[](const Face& a,const Face& b){return a.depth<b.depth;});
    const auto flags=c.d->Flags;
    c.d->Flags&=~ImDrawListFlags_AntiAliasedFill;
    for(unsigned i=0;i<filled;++i) {
        const auto& f=faces[i];
        c.tri(f.a.x,f.a.y,f.b.x,f.b.y,f.d.x,f.d.y,f.color);
    }
    c.d->Flags=flags;
    const auto spark=rotate({-1.94f,1.85f,co>0?1.15f:-1.15f});
    if(auto p=camera.position(spark.x,spark.y,spark.z))
        c.glint(p->x,p->y,p->scale*size,white);
}
}

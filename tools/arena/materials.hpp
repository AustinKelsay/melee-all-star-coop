#pragma once
#include <algorithm>
#include <cstdint>
#include <numeric>
#include <vector>

namespace local_play {
// The game can stage either three small images or one full display sheet.
// Preserve the source dimensions whenever they fit. One replicated texel
// around each image keeps bilinear samples away from other materials.
struct MaterialSheet {
    struct Tile { int source_w,source_h,x=0,y=0,w=0,h=0; };
    std::vector<Tile> tiles;

    void add(int w,int h) { tiles.push_back({w,h}); }

    bool pack(int width,int height) {
        std::vector<size_t> order(tiles.size());
        std::iota(order.begin(),order.end(),0);
        std::stable_sort(order.begin(),order.end(),[&](size_t a,size_t b) {
            return tiles[a].source_h>tiles[b].source_h;
        });
        // Each column records the first free scanline. Reserve the last
        // texel for untextured surfaces and the silhouette outline.
        std::vector<int> top(width);
        for(int scale=64;scale>0;--scale) {
            std::fill(top.begin(),top.end(),0);
            bool fits=true;
            for(auto i:order) {
                auto& t=tiles[i];
                if(t.source_w<1 || t.source_h<1) return false;
                t.w=std::max(1,t.source_w*scale/64);
                t.h=std::max(1,t.source_h*scale/64);
                const int w=t.w+2,h=t.h+2;
                int best=height;
                for(int x=0;x+w<=width;++x) {
                    int y=*std::max_element(top.begin()+x,top.begin()+x+w);
                    if(y+h>height || (x+w==width && y+h==height) || y>=best) continue;
                    t.x=x+1;
                    t.y=y+1;
                    best=y;
                    if(!y) break;
                }
                if(best==height) { fits=false; break; }
                std::fill_n(top.begin()+t.x-1,w,best+h);
            }
            if(fits) return true;
        }
        return false;
    }

    // Integrate the exact source footprint in integer units, weighting color
    // by opacity. The source stores red in the low byte and alpha in the high.
    static uint32_t sample(const uint32_t* pixels,int w,int h,int dw,int dh,int x,int y) {
        if(w==dw && h==dh) return pixels[y*w+x];
        const int x0=x*w,x1=x0+w,y0=y*h,y1=y0+h;
        uint64_t a=0,r=0,g=0,b=0;
        for(int j=y0/dh;j*dh<y1;++j) {
            const int dy=std::min(y1,(j+1)*dh)-std::max(y0,j*dh);
            for(int i=x0/dw;i*dw<x1;++i) {
                const int dx=std::min(x1,(i+1)*dw)-std::max(x0,i*dw);
                uint32_t c=pixels[j*w+i];
                uint64_t weight=uint64_t(dx)*dy*(c>>24);
                a+=weight;
                r+=weight*(c&255);
                g+=weight*((c>>8)&255);
                b+=weight*((c>>16)&255);
            }
        }
        if(!a) return 0;
        uint64_t area=uint64_t(w)*h;
        return uint32_t((((a+area/2)/area)<<24) | (((b+a/2)/a)<<16) |
                        (((g+a/2)/a)<<8) | ((r+a/2)/a));
    }
};
}

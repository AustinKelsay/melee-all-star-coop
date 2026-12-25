#pragma once
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <optional>

namespace local_play {
// Read-only scenery projection for the private Rest area. The gameplay
// coordinates and all collision tests live independently in Portal.
struct RestCamera {
    // The host presents the native 73:60 field inside the window. Match its
    // letterboxing independently of the 16:9 menu canvas.
    static float field_scale(float width, float height) {
        return std::min(width/(720.f*73/60),height/720.f);
    }
    struct Point { float x, y, scale; };
    float focal=0, xx=0, xy=0, tx=0, yx=0, yy=0, ty=0, zx=0, zy=0, tz=0;
    float xz=0, yz=0, zz=1;
    std::optional<Point> position(float x, float y, float z=0) const {
        const float depth=-(zx*x+zy*y+zz*z+tz);
        if (!(depth>1 && focal>0)) return {};
        const float scale=360*focal/depth;
        Point p{640+scale*(xx*x+xy*y+xz*z+tx),360-scale*(yx*x+yy*y+yz*z+ty),scale};
        if (!std::isfinite(p.x) || !std::isfinite(p.y) || !std::isfinite(scale)) return {};
        return p;
    }

    // Anchor the tip above the native beam. Outside the 73:60 field
    // use a direction instead of pointing down onto unrelated scenery.
    struct Marker { float x, y; int direction; };
    Marker exit_marker() const {
        const auto beam=position(22.f,48.f);
        if (!beam || beam->x>1048) return {990,164,1};
        if (beam->x<232) return {290,164,-1};
        return {beam->x,std::clamp(beam->y,164.f,248.f),0};
    }
};

template <typename Draws>
RestCamera rest_camera(const Draws& draws) {
    // In the pinned build, the Rest field's first rigid mesh has 86
    // vertices and a 1.1 model scale. Strip only that scale from its
    // view axes. If the scene changes, leave the side-panel cues intact.
    for (const auto& d : draws) {
        if (d.vertex_count!=86 || d.xf_regs[0x26]!=0) continue;
        const auto offset=4*(d.matrix_index_a&63);
        if (offset+12>256) continue;
        const auto* a=d.posMatrices+offset;
        float focal;
        std::memcpy(&focal,&d.xf_regs[0x22],sizeof focal);
        if (!(focal>5.13f && focal<5.16f && a[11]<-50)) continue;
        auto valid=[&](unsigned i) {
            return std::abs(a[i]*a[i]+a[i+1]*a[i+1]+a[i+2]*a[i+2]-1.21f)<.01f;
        };
        if (!valid(0) || !valid(4) || !valid(8)) continue;
        return {focal,a[0]/1.1f,a[1]/1.1f,a[3],a[4]/1.1f,a[5]/1.1f,a[7],
                a[8]/1.1f,a[9]/1.1f,a[11],a[2]/1.1f,a[6]/1.1f,a[10]/1.1f};
    }
    return {};
}

inline std::atomic<bool> tracking_rest{false};
void present_camera(RestCamera camera);
}

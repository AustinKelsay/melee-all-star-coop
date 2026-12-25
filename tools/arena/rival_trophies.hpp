#pragma once
#include "canvas.hpp"
#include "view.hpp"
#include "sanctuary.hpp"
#include "ground.hpp"
#ifndef COOP_HUD_TEST
#include "host.h"
#include "hsd_model_renderer.h"
#include <future>
#endif

namespace local_play::art {
// Most recent win first, once per fighter. Never request a model from the
// hidden route, a skipped fork or a palette belonging to a different seat.
inline std::vector<unsigned> trophy_order(const View& v) {
    std::array<bool,26> seen{};
    std::vector<unsigned> ids;
    for(unsigned n=v.encounter;n>0;--n) {
        const auto& fight=v.itinerary[n-1];
        for(unsigned j=0;j<fight.enemy_count;++j) {
            const auto id=fight.opponents[j];
            if(id>=seen.size() || seen[id]) continue;
            seen[id]=true;
            ids.push_back(id);
        }
    }
    return ids;
}

#ifndef COOP_HUD_TEST
class TrophyModels {
    using Bytes=std::vector<uint8_t>;
    static constexpr int side=160;
    std::array<FighterArt::Picture,26> models;
    std::future<Bytes> worker;
    unsigned pending=0;

    static Bytes read(const std::string& file) {
        uint32_t offset=0,size=0;
        if(file.empty() || !host::disc_find_file(file,&offset,&size) || !size || size>16*1024*1024) return {};
        Bytes data(size);
        if(!host::disc_read(offset,data.data(),size)) return {};
        return data;
    }
    static Bytes pose(int id) {
        using namespace host::hsd_render;
        auto costume=read(fighter_costume_filename(id,0));
        if(costume.empty()) return {};
        auto fighter=read(fighter_data_filename(id));
        auto motion=read(fighter_result_anim_filename(id));
        if(motion.empty()) motion=read(fighter_wait_anim_filename(id));
        FighterRenderOptions opt{};
        opt.preset=FighterPreset::FullBody;
        opt.ckind=id;
        opt.rim_rgb[0]=255; opt.rim_rgb[1]=215; opt.rim_rgb[2]=126;
        Bytes partner, partner_data;
        if(id==14) {
            partner=read(fighter_nana_costume_filename(0));
            partner_data=read("PlNn.dat");
            opt.partner_costume_dat=partner.data(); opt.partner_costume_size=partner.size();
            opt.partner_fighter_dat=partner_data.data(); opt.partner_fighter_size=partner_data.size();
        }
        Bytes pixels;
        if(!render_fighter(costume.data(),costume.size(),fighter.data(),fighter.size(),
                           motion.data(),motion.size(),side,side,opt,&pixels)) return {};
        return pixels;
    }
public:
    // Only a confirmed Rest visit can request a new trophy. One background
    // render at a time. ImGui uploads stay on the presentation thread.
    ImTextureData* get(unsigned id) {
        if(id>=models.size()) return nullptr;
        if(worker.valid() && worker.wait_for(std::chrono::seconds(0))==std::future_status::ready) {
            auto rgba=worker.get();
            models[pending].upload(rgba,side,side);
            std::fprintf(stderr,"Sanctuary trophy %u: %s\n",pending,rgba.empty()?"medallion":"full body");
        }
        if(!models[id].attempted && !worker.valid()) {
            pending=id;
            models[id].attempted=true;
            worker=std::async(std::launch::async,pose,int(id));
        }
        return models[id].get();
    }
};
inline TrophyModels models;
#endif

// The original stage's decorative statues sit to the right. A separate
// two-tier gallery grows west of the tree, away from the portal and pads.
inline void field_trophies(Canvas& c,const View& v,const RestCamera& camera) {
#ifndef COOP_HUD_TEST
    if(!v.classic || v.portal.rush || !camera.focal) return;
    const auto ids=trophy_order(v);
    for(int index=int(ids.size())-1;index>=0;--index) {
        const bool upper=index>=13;
        const float x=-81.5f-8.4f*(index%13),y=upper?16.5f:5.5f,z=upper?-10.f:-3.f;
        const auto base=camera.position(x,y,z);
        if(!base || base->x<164 || base->x>1116 || base->y<135 || base->y>680 || base->scale>18) continue;
        const float cx=base->x, cy=base->y, r=base->scale*3.78f;
        auto* image=models.get(ids[index]);
        if(!image) continue;
        const bool latest=unsigned(index)<v.itinerary[v.encounter-1].enemy_count;
        const float side=r*2.54f;
        // Leave a clear silhouette when either player runs through the display.
        bool crossing=false;
        for(unsigned p=0;p<v.players();++p) {
            const auto& f=v.portal.fighters[p];
            if(f.frame>=0 && std::abs(x-f.x)<7 && f.y<y+10) crossing=true;
        }
        const float alpha=crossing?.24f:1.f;
        const auto rim=fade_color(latest?gold:silver,alpha);
        ellipse(c,cx,cy+r*.28f,r*1.11f,r*.28f,fade_color(ink,.46f*alpha));
        ellipse(c,cx,cy+r*.17f,r,r*.27f,rim);
        ellipse(c,cx,cy,r,r*.26f,fade_color(ink,alpha));
        ellipse(c,cx,cy,r*.89f,r*.21f,rim,1.7f);
        c.d->AddImage(image->GetTexRef(),c.pt(cx-side*.5f,cy-side*.94f),
                      c.pt(cx+side*.5f,cy+side*.06f),{0,0},{1,1},fade_color(white,alpha));
        if(latest && !crossing) c.glint(cx+r*.63f,cy+r*.23f,r*.16f,white);
    }
#else
    (void)c; (void)v; (void)camera;
#endif
}
}

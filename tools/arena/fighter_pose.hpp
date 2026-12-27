#pragma once
#include "host.h"
#include "hsd_model_renderer.h"
#include <vector>

namespace local_play {
struct FighterPose {
    using Bytes=std::vector<uint8_t>;
    static constexpr int side=160;
    static Bytes read(const std::string& file) {
        uint32_t offset=0,size=0;
        if(file.empty() || !host::disc_find_file(file,&offset,&size) || !size || size>16*1024*1024) return {};
        Bytes data(size);
        if(!host::disc_read(offset,data.data(),size)) return {};
        return data;
    }
    struct Source {
        Bytes costume,fighter,motion,partner,partner_data;
        host::hsd_render::FighterRenderOptions opt{};
        Source(int id,bool winner,bool live,int color=0) {
            using namespace host::hsd_render;
            costume=read(fighter_costume_filename(id,color));
            if(color && costume.empty()) {
                color=0;
                costume=read(fighter_costume_filename(id,0));
            }
            fighter=read(fighter_data_filename(id));
            if(winner || !live) motion=read(fighter_result_anim_filename(id));
            if(motion.empty()) motion=read(fighter_wait_anim_filename(id));
            opt.preset=FighterPreset::FullBody;
            opt.ckind=id;
            if(winner) opt.preferred_anim="Win1Wait";
            opt.rim_rgb[0]=255; opt.rim_rgb[1]=215; opt.rim_rgb[2]=126;
            if(id==14) {
                partner=read(fighter_nana_costume_filename(color));
                partner_data=read("PlNn.dat");
                opt.partner_costume_dat=partner.data(); opt.partner_costume_size=partner.size();
                opt.partner_fighter_dat=partner_data.data(); opt.partner_fighter_size=partner_data.size();
            }
        }
    };
    static Bytes pose(int id,bool winner=false) {
        Source s(id,winner,false);
        Bytes pixels;
        if(s.costume.empty() || !host::hsd_render::render_fighter(s.costume.data(),s.costume.size(),
            s.fighter.data(),s.fighter.size(),s.motion.data(),s.motion.size(),side,side,s.opt,&pixels)) return {};
        return pixels;
    }
};
}

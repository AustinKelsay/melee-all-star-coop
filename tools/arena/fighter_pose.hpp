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
    static Bytes pose(int id,bool winner=false) {
        using namespace host::hsd_render;
        auto costume=read(fighter_costume_filename(id,0));
        if(costume.empty()) return {};
        auto fighter=read(fighter_data_filename(id));
        auto motion=read(fighter_result_anim_filename(id));
        if(motion.empty()) motion=read(fighter_wait_anim_filename(id));
        FighterRenderOptions opt{};
        opt.preset=FighterPreset::FullBody;
        opt.ckind=id;
        if(winner) opt.preferred_anim="Win1Wait";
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
};
}

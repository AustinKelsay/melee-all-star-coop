#pragma once
#include "user_texture.h"
#include <array>
#include <cstdint>
#include <cstring>
#include <vector>

namespace local_play::art {

// Render thread only. The cache outlives every overlay context. ImTextureData
// owns the CPU pixels, and the current renderer owns its single GPU copy.
class FighterArt {
    using Decode=bool (*)(int,int,std::vector<uint8_t>*,int*,int*);
public:
    struct Picture {
        ImTextureData texture;
        ImGuiContext* context=nullptr;
        bool attempted=false;

        void load(Decode decode,unsigned id,int width,int height) {
            if (attempted || !decode) return;
            attempted=true;
            std::vector<uint8_t> rgba;
            int w=0,h=0;
            if (!decode(int(id),0,&rgba,&w,&h) || w!=width || h!=height ||
                rgba.size()!=std::size_t(width)*height*4) return;
            upload(rgba,w,h);
        }
        void upload(const std::vector<uint8_t>& rgba,int w,int h) {
            if (texture.Pixels || rgba.size()!=std::size_t(w)*h*4) return;
            texture.Create(ImTextureFormat_RGBA32,w,h);
            std::memcpy(texture.GetPixels(),rgba.data(),rgba.size());
            texture.UsedRect={0,0,uint16_t(w),uint16_t(h)};
            texture.UseColors=true;
        }
        ImTextureData* get() {
            if (!texture.Pixels || !ImGui::GetCurrentContext()) return nullptr;
            gx::keep_user_texture(&texture,context);
            return &texture;
        }
    };
private:
    std::array<Picture,26> icons,faces;
    Decode decode_face=nullptr;
public:
    FighterArt()=default;
    FighterArt(const FighterArt&)=delete;
    FighterArt& operator=(const FighterArt&)=delete;

    bool prepared() const { return decode_face!=nullptr; }
    void prepare(Decode icon,Decode portrait) {
        if (prepared()) return;
        for (unsigned i=0;i<icons.size();++i) icons[i].load(icon,i,24,24);
        decode_face=portrait;
    }
    // Combat can only look up an already decoded stock icon.
    ImTextureData* stock(unsigned id) {
        return id<icons.size() ? icons[id].get() : nullptr;
    }
    // Only the VS intermission asks for portraits. Sheik shares Zelda's
    // select cell, while her stock icon has its own column in the HUD.
    ImTextureData* portrait(unsigned id) {
        if (id>=faces.size()) return nullptr;
        if (id==19) id=18;
        faces[id].load(decode_face,id,136,188);
        return faces[id].get();
    }
};

inline FighterArt fighters;
}

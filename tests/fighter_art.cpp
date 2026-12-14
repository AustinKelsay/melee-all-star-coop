#include "fighter_art.hpp"
#include <cassert>
#include <cstdio>

using namespace local_play::art;
static int icons[26], portraits[26];

static bool stock(int id,int costume,std::vector<uint8_t>* pixels,int* w,int* h) {
    assert(id>=0 && id<26 && costume==0);
    ++icons[id];
    *w=*h=24;
    pixels->assign(24*24*4,uint8_t(id));
    return true;
}

static bool portrait(int id,int costume,std::vector<uint8_t>* pixels,int* w,int* h) {
    assert(id>=0 && id<26 && costume==0);
    ++portraits[id];
    *w=136;
    *h=188;
    pixels->assign(136*188*4,uint8_t(id));
    return true;
}

static bool malformed(int id,int costume,std::vector<uint8_t>* pixels,int* w,int* h) {
    portrait(id,costume,pixels,w,h);
    if (id==1) pixels->pop_back();
    if (id==2) pixels->push_back(0);
    if (id==3) *w=-1;
    if (id==4) *h=0x40000000;
    return id!=0;
}

int main() {
    ImGui::CreateContext();
    FighterArt cache;
    assert(!cache.stock(0) && !cache.portrait(0));
    cache.prepare(stock,portrait);
    cache.prepare(stock,portrait);
    for (int i=0;i<26;++i) assert(icons[i]==1 && !portraits[i]);
    for (unsigned i:{26u,255u,~0u}) assert(!cache.stock(i) && !cache.portrait(i));
    for (int pass=0;pass<3;++pass) {
        for (unsigned i=0;i<26;++i) {
            auto* icon=cache.stock(i);
            assert(icon && icon->RefCount==1 && icon->Width==24 && icon->Pixels[0]==i);
            auto* face=cache.portrait(i);
            assert(face && face->Width==136 && face->Height==188 && face->RefCount==1);
            assert(face->Pixels[0]==(i==19 ? 18 : i));
        }
        assert(cache.stock(18)!=cache.stock(19));
        assert(cache.portrait(18)==cache.portrait(19));
        auto* icon=cache.stock(19);
        icon->SetStatus(ImTextureStatus_Destroyed);
        assert(cache.stock(19)->Status==ImTextureStatus_WantCreate);
        icon->SetTexID(123);
        icon->SetStatus(ImTextureStatus_OK);
        ImGui::DestroyContext();
        ImGui::CreateContext();
        assert(cache.stock(19)==icon && icon->RefCount==1);
        assert(icon->Status==ImTextureStatus_WantCreate && icon->TexID==ImTextureID_Invalid);
        assert(ImGui::GetCurrentContext()->UserTextures.Size==1);
    }
    for (int i=0;i<26;++i) assert(icons[i]==1 && portraits[i]==(i!=19));
    FighterArt broken;
    broken.prepare(stock,malformed);
    for (int i=0;i<5;++i) {
        assert(!broken.portrait(i) && !broken.portrait(i));
        assert(portraits[i]==2);
    }
    FighterArt missing;
    static int failures=0;
    auto unavailable=[](int,int,std::vector<uint8_t>*,int*,int*) { ++failures; return false; };
    for (int frame=0;frame<100;++frame) {
        missing.prepare(unavailable,unavailable);
        assert(!missing.stock(19) && !missing.portrait(19));
    }
    assert(failures==27);
    ImGui::DestroyContext();
    std::puts("PASS fighter art decoding, failures, resets and recreated contexts");
}

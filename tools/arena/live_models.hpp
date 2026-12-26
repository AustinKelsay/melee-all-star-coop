#pragma once
#include "room_objects.hpp"
#include "fighter_pose.hpp"
#include "materials.hpp"
#include "play.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <future>
#include <list>

namespace local_play {
inline void tile_pixel(FighterPose::Bytes& bytes,int n,int x,int y,
                       uint8_t r,uint8_t g,uint8_t b,uint8_t a) {
    auto* tile=bytes.data()+64*((y/4)*(n/4)+x/4)+2*((y%4)*4+x%4);
    tile[0]=a; tile[1]=r; tile[32]=g; tile[33]=b;
}

// One material atlas per fighter keeps the entire pose in a single GX batch.
struct LiveModel {
    static constexpr int side=256;
    using Asset=host::hsd_render::LiveFighterAsset;
    std::shared_ptr<Asset> asset;
    FighterPose::Bytes atlas;
    std::vector<float> palette;
    MaterialSheet sheet;
    std::vector<int> tile_for;
    const unsigned short width,height;
    float center[3]{},span=1;
    bool silhouette=false;
    explicit LiveModel(int id,int scene,bool gallery)
        :width(gallery?512:256),height(gallery?384:256) {
        const bool win=scene==1;
        FighterPose::Source s(id,win || id==3,scene!=2);
        if(scene==2) s.opt.preferred_anim="Lose";
        if(s.costume.empty()) return;
        // The ordinary idle camera looks straight along the paper fighter's
        // edge. Face his plane, and separate the two Climbers in depth.
        silhouette=id==3;
        if(silhouette && scene!=2) s.opt.preferred_anim="Win3Wait";
        if(silhouette || (id==14 && !win)) {
            s.opt.use_custom_yaw=true;
            s.opt.yaw_deg=silhouette?0.f:32.f;
        }
        asset=Asset::build(s.costume.data(),s.costume.size(),s.fighter.data(),s.fighter.size(),
                           s.motion.data(),s.motion.size(),s.opt,side,side);
        if(!asset || asset->vertices().empty()) { asset.reset(); return; }
        palette.resize(24*asset->palette_size());
        // Frame the animation as a whole. The port's portrait camera can crop
        // shoes and props, and adjusting the bounds every frame causes bobbing.
        const auto& cam=asset->shading();
        float lo[]={1e8f,1e8f,1e8f}, hi[]={-1e8f,-1e8f,-1e8f};
        for(int tick=0;tick<12;++tick) {
            asset->evaluate_skin_matrices(asset->loop_ticks()*tick/12.f,palette.data());
            for(const auto& v:asset->vertices()) {
                const auto* m=palette.data()+v.skin*24;
                float p[3];
                for(int j=0;j<3;++j) p[j]=dot(m+j*4,v.pos)+m[j*4+3];
                const float xyz[]={dot(p,cam.right),dot(p,cam.up),-dot(p,cam.forward)};
                for(int j=0;j<3;++j) {
                    lo[j]=std::min(lo[j],xyz[j]);
                    hi[j]=std::max(hi[j],xyz[j]);
                }
            }
        }
        for(int j=0;j<3;++j) {
            center[j]=(lo[j]+hi[j])*.5f;
            span=std::max(span,hi[j]-lo[j]);
        }
        const auto& textures=asset->textures();
        // Unused animation variants must not shrink the visible face or
        // costume. Pack only material layers this draw path actually samples.
        tile_for.assign(textures.size(),-1);
        for(const auto& v:asset->vertices()) {
            int index=asset->materials()[v.material&0x7fffffff].tex0;
            if(index<0 || tile_for[index]>=0) continue;
            tile_for[index]=int(sheet.tiles.size());
            sheet.add(textures[index].w,textures[index].h);
        }
        if(!sheet.pack(width,height)) { asset.reset(); return; }
        atlas.assign(width*height*4,255);
        unsigned original=0,used=0;
        for(size_t i=0;i<textures.size();++i) {
            if(tile_for[i]<0) continue;
            const auto& t=textures[i];
            const auto& rect=sheet.tiles[tile_for[i]];
            original+=t.w*t.h;
            used+=rect.w*rect.h;
            for(int y=-1;y<=rect.h;++y) for(int x=-1;x<=rect.w;++x) {
                uint32_t c=MaterialSheet::sample(asset->texels().data()+t.texel_offset,t.w,t.h,rect.w,rect.h,
                                                std::clamp(x,0,rect.w-1),std::clamp(y,0,rect.h-1));
                tile_pixel(atlas,width,rect.x+x,rect.y+y,c,c>>8,c>>16,c>>24);
            }
        }
        std::fprintf(stderr,"Last Heart materials %d: %zu of %zu maps, %u / %u texels\n",
                     id,sheet.tiles.size(),textures.size(),used,original);
        std::fprintf(stderr,"Last Heart live %s %d, %zu triangles, %d ticks\n",
                     win?"winner":scene==2?"defeat":"model",id,asset->vertices().size()/3,asset->loop_ticks());
    }
    static float dot(const float* a,const float* b) {
        return a[0]*b[0]+a[1]*b[1]+a[2]*b[2];
    }
    void draw(std::vector<LHVertex>& out,float ticks,float yaw,bool win) {
        asset->evaluate_skin_matrices(ticks,palette.data());
        const auto& cam=asset->shading();
        const float c=std::cos(yaw),s=std::sin(yaw);
        const float depth=span*5;
        const size_t count=asset->vertices().size();
        out.resize(count*(silhouette?5:1));
        size_t i=0;
        for(const auto& v:asset->vertices()) {
            auto& o=out[i++];
            const auto* m=palette.data()+24*v.skin;
            float p[3],n[3];
            for(int j=0;j<3;++j) {
                p[j]=dot(m+j*4,v.pos)+m[j*4+3];
                n[j]=dot(m+12+j*4,v.nrm);
            }
            const float x=dot(p,cam.right)-center[0],z=-dot(p,cam.forward)-center[2];
            const float near_z=c*z-s*x;
            const float perspective=depth/std::max(depth*.25f,depth-near_z);
            o.x=(c*x+s*z)*perspective/span;
            o.y=(dot(p,cam.up)-center[1])*perspective/span;
            o.z=near_z/span;
            // The paper rig scales its depth by 0.01. Normalize transformed
            // normals before lighting so specular edges stay in range.
            const float inv=1.f/std::sqrt(std::max(1e-8f,dot(n,n)));
            for(float& value:n) value*=inv;
            const float nx=c*dot(n,cam.right)-s*dot(n,cam.forward);
            const float ny=dot(n,cam.up);
            const float nz=-c*dot(n,cam.forward)-s*dot(n,cam.right);
            const auto& mat=asset->materials()[v.material&0x7fffffff];
            int index=mat.tex0;
            float u=0,w=0;
            if(index>=0) {
                const auto& t=asset->textures()[index];
                if((mat.tex0_flags&15)==1) { u=.5f+.5f*nx; w=.5f-.5f*ny; }
                else { u=v.uv0[0]*t.repeat_u+t.offset_u; w=v.uv0[1]*t.repeat_v+t.offset_v; }
                const auto& rect=sheet.tiles[tile_for[index]];
                o.s=(rect.x+std::clamp(u,0.f,1.f)*rect.w)/width;
                o.t=(rect.y+std::clamp(w,0.f,1.f)*rect.h)/height;
            } else {
                o.s=1.f;
                o.t=1.f;
            }
            const float key=std::max(0.f,-.38f*nx+.58f*ny+.72f*nz);
            const float rim=std::max(0.f,.8f*nx+.35f*ny-.48f*nz);
            auto channel=[&](int k,float light) {
                return unsigned(std::clamp(v.rgba[k]*mat.mat_rgba[k]*light*255.f,0.f,255.f));
            };
            const float base=(mat.flags&3)?1.f:.72f+key*.62f;
            o.color=channel(0,base+(win?.16f:.06f)*key)<<24 |
                    channel(1,base+rim*.34f)<<16 | channel(2,base+rim*.46f)<<8 | channel(3,1);
        }
        // A pale edge keeps the dark paper costume visible on the night sky.
        // Draw behind the actual silhouette, using the spare white atlas cell.
        if(silhouette) for(int k=0;k<4;++k) {
            const float dx=k<2?(k?-.009f:.009f):0;
            const float dy=k>=2?(k==2?-.009f:.009f):0;
            for(size_t j=0;j<count;++j)
                out[(k+1)*count+j]={out[j].x+dx,out[j].y+dy,-.95f,1.f,1.f,0xfff9eaffu};
        }
    }
};

// Called only by the game draw hook. Separate vertex buffers let two players
// use the same fighter. An in-flight decode never invalidates a visible pose.
void live_models(CampaignPage* p) {
    using Clock=std::chrono::steady_clock;
    struct Entry { int key; std::unique_ptr<LiveModel> model; };
    static std::list<Entry> cache;
    static std::future<Entry> pending;
    static std::vector<LHVertex> vertices[3];
    static LHMesh meshes[3];
    static const auto origin=Clock::now();
    if(pending.valid() && pending.wait_for(std::chrono::seconds(0))==std::future_status::ready) {
        cache.push_front(pending.get());
        if(cache.size()>6) cache.pop_back();
    }
    const bool win=p->kind==LH_WIN;
    const bool lost=p->kind==LH_OVER || p->kind==LH_CONTINUE;
    const int scene=lost?2:int(win);
    const bool gallery=p->kind==LH_TROPHY;
    const float seconds=std::chrono::duration<float>(Clock::now()-origin).count();
    for(int i=0;i<3;++i) {
        const int id=p->model[i]-1;
        if(id<0 || id>=26) continue;
        const int key=id+26*(gallery?3:scene);
        auto it=std::find_if(cache.begin(),cache.end(),[key](const Entry& e){return e.key==key;});
        if(it==cache.end()) {
            if(!pending.valid()) pending=std::async(std::launch::async,[id,scene,key,gallery] {
                return Entry{key,std::make_unique<LiveModel>(id,scene,gallery)};
            });
            continue;
        }
        cache.splice(cache.begin(),cache,it);
        if(p->age<0) continue;
        auto& model=*it->model;
        if(!model.asset) {
            if((win || lost) && i<2) p->poses[i]=result_pose(id,win);
            continue;
        }
        float yaw=p->angle*.017453293f;
        if(win) yaw+=.48f*std::exp(-p->age/36.f)+.12f*std::sin(p->age*.023f);
        if(lost) yaw+=(i?1:-1)*(.52f*std::exp(-p->age/44.f)+.09f*std::sin(p->age*.015f));
        model.draw(vertices[i],(win || lost)?float(p->age):seconds*60,yaw,win);
        meshes[i]={vertices[i].data(),model.atlas.data(),unsigned(vertices[i].size()),model.width,model.height};
        p->mesh[i]=&meshes[i];
    }
}
}

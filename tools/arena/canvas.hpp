#pragma once
#include "goal_text.hpp"
#include "rules_text.hpp"
#include "roster.hpp"
#include "fighter_art.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <string>

namespace local_play::art {
using namespace campaign;
constexpr ImU32 white=IM_COL32(250,252,255,255), gold=IM_COL32(255,215,56,255),
    dim=IM_COL32(193,210,237,255), ink=IM_COL32(7,19,41,255), cobalt=IM_COL32(18,62,145,255),
    silver=IM_COL32(169,192,219,255), steel=IM_COL32(61,83,114,255);
// Success / warning and the two paths remain independent of controller ports.
constexpr ImU32 accent[] = {IM_COL32(110,241,238,255),IM_COL32(255,150,184,255)};
constexpr ImU32 port_color(unsigned player) {
    return player ? IM_COL32(57,132,255,255) : IM_COL32(238,70,75,255);
}

inline ImU32 fade_color(ImU32 color,float opacity) {
    return (color & ~IM_COL32_A_MASK) | (ImU32((color>>IM_COL32_A_SHIFT)*opacity)<<IM_COL32_A_SHIFT);
}

#ifdef COOP_HUD_TEST
void record_label(const std::string& text,ImVec2 pos,ImVec2 extent,const ImDrawList& list);
#endif

struct Canvas {
    ImFont* heading;
    ImFont* body;
    ImDrawList* d = ImGui::GetForegroundDrawList();
    ImVec2 size = ImGui::GetIO().DisplaySize;
    float scale = std::min(size.x/1280.f, size.y/720.f);
    float time = float(ImGui::GetTime());
    Sky::Look sky = Sky::starlight;
    ImVec2 pt(float x,float y) const {
        return {size.x*.5f+(x-640)*scale,size.y*.5f+(y-360)*scale};
    }
    void box(float x,float y,float w,float h,ImU32 c,float r=0) {
        d->AddRectFilled(pt(x,y),pt(x+w,y+h),c,r*scale);
    }
    void line(float x,float y,float u,float v,ImU32 c,float width=1) {
        d->AddLine(pt(x,y),pt(u,v),c,width*scale);
    }
    void tri(float x,float y,float u,float v,float a,float b,ImU32 c) {
        d->AddTriangleFilled(pt(x,y),pt(u,v),pt(a,b),c);
    }
    void label(float x,float y,float sz,ImU32 color,const std::string& text,bool bold=true,float limit=1050) {
        auto* f = bold ? heading : body;
        float w=f->CalcTextSizeA(sz*scale,10000,0,text.c_str()).x;
        if (w>limit*scale) { sz*=limit*scale/w; w=limit*scale; }
        auto p=pt(x,y-sz*.5f);
        p.x-=w*.5f;
#ifdef COOP_HUD_TEST
        record_label(text,p,{w,sz*scale},*d);
#endif
        d->AddText(f,sz*scale,p,color,text.c_str());
    }
    bool stock(float x,float y,float side,unsigned id) {
        auto* icon=fighters.stock(id);
        if (!icon) return false;
        const float r=side/2;
        d->AddImage(icon->GetTexRef(),pt(x-r,y-r),pt(x+r,y+r));
        return true;
    }
    // Fit the icons to the actual line, including the long-name scale limit.
    void matchup(float x,float y,float size,ImU32 color,const std::string& text,
                 float width,const Encounter& fight,float side) {
        if (fight.enemy_count!=2) {
            label(x,y,size,color,text,true,width);
            return;
        }
        const float limit=width-2*(side+6);
        const float span=std::min(limit,heading->CalcTextSizeA(size*scale,10000,0,text.c_str()).x/scale);
        const float offset=(span+side)/2+6;
        stock(x-offset,y,side,fight.opponents[0]);
        stock(x+offset,y,side,fight.opponents[1]);
        label(x,y,size,color,text,true,limit);
    }
    void glint(float x,float y,float s,ImU32 color) {
        d->AddQuadFilled(pt(x,y-s),pt(x+1.5f,y),pt(x,y+s),pt(x-1.5f,y),color);
        d->AddQuadFilled(pt(x-s*.75f,y),pt(x,y-1.4f),pt(x+s*.75f,y),pt(x,y+1.4f),color);
    }
    // The end faces lean 13.5 degrees. Keep the bounding box fixed, including
    // the bevel, so adjacent controls retain their original hit areas.
    void chip(float x,float y,float w,float h,ImU32 color) {
        const float cut=.24f*h;
        d->AddQuadFilled(pt(x+cut,y),pt(x+w,y),pt(x+w-cut,y+h),pt(x,y+h),color);
    }
    void port_badge(float x,float y,unsigned player) {
        chip(x-27,y-15,54,30,port_color(player));
        label(x,y,21,ink,player?"P2":"P1");
    }
    void chrome_rule(float x,float y,float w) {
        box(x,y,w,3,steel);
        box(x,y,w,2,silver);
        box(x,y,w,1,white);
        d->AddRectFilledMultiColor(pt(x+w*.2f,y),pt(x+w*.42f,y+2),silver,white,white,silver);
    }
    void plate(float x,float y,float w,float h,ImU32 rim=silver,ImU32 face=cobalt) {
        const float cut=.24f*h;
        chip(x,y,w,h,steel);
        chip(x,y,w,h-2,rim);
        line(x+cut,y+1,x+w-1,y+1,white);
        if (w>125) {
            // A bright brushed highlight on the upper bevel.
            const float start=x+cut, span=w-cut;
            d->AddRectFilledMultiColor(pt(start,y),pt(start+span*.35f,y+2),steel,white,white,silver);
            d->AddRectFilledMultiColor(pt(start+span*.35f,y),pt(x+w-1,y+2),white,silver,steel,white);
        }
        // Shade the four corners directly, retaining the draw list's AA fringe.
        const int start=d->VtxBuffer.Size;
        chip(x+3,y+3,w-6,h-7,face);
        for (int i=start;i<d->VtxBuffer.Size;++i) {
            auto& vertex=d->VtxBuffer[i];
            if (vertex.pos.y>pt(x,y+h/2).y)
                vertex.col=(vertex.col&IM_COL32_A_MASK)|(ink&~IM_COL32_A_MASK);
        }
        line(x+cut+4,y+4,x+w-5,y+4,IM_COL32(208,232,255,76));
    }
    // Tall panels have straight sides to preserve room for text and a
    // slanted cap. Short badges use the full parallelogram above.
    void panel(float x,float y,float w,float h,ImU32 rim=silver) {
        box(x,y,w,h,steel);
        d->AddRectFilledMultiColor(pt(x+2,y+2),pt(x+w-2,y+h-3),cobalt,cobalt,ink,ink);
        box(x+2,y+2,w-4,h-5,IM_COL32(7,19,41,132));
        chrome_rule(x,y,w);
        chip(x+4,y+3,w*.34f,4,rim);
        box(x+1,y+h-3,w-2,1,silver);
    }
    void vignette() {
        const auto clear=ink&~IM_COL32_A_MASK, edge=IM_COL32(2,8,24,165);
        const auto w=size.x,h=size.y;
        d->AddRectFilledMultiColor({0,0},{w,h*.36f},edge,edge,clear,clear);
        d->AddRectFilledMultiColor({0,h*.64f},size,clear,clear,edge,edge);
        d->AddRectFilledMultiColor({0,0},{w*.2f,h},edge,clear,clear,edge);
        d->AddRectFilledMultiColor({w*.8f,0},size,clear,edge,edge,clear);
    }
    void backdrop(bool terrace=false) {
        // Fill the entire window first, including 4:3 letterboxing.
        d->AddRectFilled({0,0},size,ink);
        d->PushClipRect(pt(0,0),pt(1280,720),true);
        landscape(terrace);
        // The Rest terrace covers the entire foreground. Leave out the
        // forest and grid below it, including their anti-aliased edges.
        if (terrace) {
            d->PopClipRect();
            vignette();
            return;
        }
        constexpr auto grid=IM_COL32(112,182,255,48);
        for (int i=-10;i<=10;++i) {
            const float t=i ? std::min(1.f,(640.f/std::abs(i)-62)/114) : 1.f;
            line(640+62*i,460,640+(62+114*t)*i,460+260*t,grid);
        }
        for (int i=0;i<9;++i) {
            const float y=460+4*i*i;
            line(0,y,1280,y,grid);
        }
        for (int i:{-3,-1,2,4}) glint(640+i*106,560,5,IM_COL32(182,231,255,164));
        d->PopClipRect();
        vignette();
    }
    // A single triangle fan gives a smooth falloff without stacking
    // translucent discs. Cache only the unit circle, never draw-list state.
    void radial(float x,float y,float rx,float ry,ImU32 center,ImU32 edge) {
        constexpr int segments=40;
        static const auto ring=[] {
            std::array<ImVec2,segments> points{};
            for (int i=0;i<segments;++i) {
                const float a=i*(6.2831853f/segments);
                points[i]={std::cos(a),std::sin(a)};
            }
            return points;
        }();
        const auto uv=ImGui::GetFontTexUvWhitePixel();
        d->PrimReserve(3*segments,segments+1);
        const auto start=d->_VtxCurrentIdx;
        d->PrimWriteVtx(pt(x,y),uv,center);
        auto previous=start+segments;
        for (auto p:ring) {
            d->PrimWriteIdx(start);
            d->PrimWriteIdx(previous);
            previous=d->_VtxCurrentIdx;
            d->PrimWriteIdx(previous);
            d->PrimWriteVtx(pt(x+rx*p.x,y+ry*p.y),uv,edge);
        }
    }
    void glow(float x,float y,float rx,float ry,ImU32 color) {
        radial(x,y,rx,ry,color,color & ~IM_COL32_A_MASK);
    }
    // A compact version also fits the empty space on the Sanctuary rail.
    void sky_light(float x,float y,float r) {
        const auto center=pt(x,y);
        const float shimmer=std::sin(time*.85f);
        if (sky==Sky::meteor) {
            glow(x,y,r*2.3f,r*2.3f,IM_COL32(99,157,255,130));
            for (int i=-1;i<=1;++i) {
                const float size=i ? .55f*r : r;
                const float u=x+i*r*.83f+shimmer*size*.10f, v=y+i*.28f*r;
                tri(u-size*.11f,v-size*.11f,u+size*1.5f,v-size*1.35f,
                    u+size*.11f,v+size*.11f,IM_COL32(97,222,255,197));
                glint(u,v,size*.32f,IM_COL32(210,255,255,255));
            }
        } else if (sky==Sky::eclipse) {
            glow(x,y,r*2.65f,r*2.65f,IM_COL32(255,73,38,138));
            glow(x,y,r*1.45f,r*1.45f,IM_COL32(255,136,67,192));
            d->AddCircleFilled(center,scale*r*1.09f,IM_COL32(255,133,64,255),48);
            d->AddCircleFilled(center,scale*r*1.035f,IM_COL32(255,236,178,255),48);
            d->AddCircleFilled(pt(x+r*.025f,y-r*.025f),scale*r,IM_COL32(18,9,32,255),48);
            glint(x-.8f*r,y+.62f*r,r*(.25f+.065f*shimmer),white);
        } else if (sky==Sky::golden_zenith) {
            // Fan out from the horizon. Alternate narrow shafts and broad
            // bands, fading the tips into blue above the sun.
            for (int i=-7;i<=7;++i) {
                const float dx=(i*1.1f+.24f*shimmer)*r;
                const float w=(i%2 ? .14f : .46f)*r;
                const auto beam=IM_COL32(255,230,132,int(51+19*(i%2?shimmer:-shimmer)));
                const int begin=d->VtxBuffer.Size;
                tri(x,y,x+dx-w,y-7*r,x+dx+w,y-7*r,beam);
                for (int j=begin;j<d->VtxBuffer.Size;++j)
                    if (d->VtxBuffer[j].pos.y<center.y-4*r*scale)
                        d->VtxBuffer[j].col&=~IM_COL32_A_MASK;
            }
            glow(x,y,r*4,r*4,IM_COL32(255,217,84,151));
            d->AddCircleFilled(center,scale*r,IM_COL32(255,249,203,255),48);
            glint(x+r*.68f,y-r*.72f,r*(.32f+.09f*shimmer),white);
        }
    }
    void landscape(bool terrace=false) {
        const bool aurora=sky==Sky::aurora, sunrise=sky==Sky::sunrise;
        const bool eclipse=sky==Sky::eclipse, zenith=sky==Sky::golden_zenith;
        ImU32 top=ink, glow=cobalt;
        if (sky==Sky::meteor) { top=IM_COL32(10,6,39,255); glow=IM_COL32(84,54,154,255); }
        if (aurora) { top=IM_COL32(5,18,36,255); glow=IM_COL32(42,128,137,255); }
        if (sunrise) { top=IM_COL32(23,18,63,255); glow=IM_COL32(216,100,103,255); }
        if (eclipse) { top=IM_COL32(10,6,34,255); glow=IM_COL32(184,34,54,255); }
        if (zenith) { top=IM_COL32(12,45,145,255); glow=IM_COL32(255,188,49,255); }
        if (eclipse || zenith) {
            const auto mid=zenith ? IM_COL32(64,145,223,255) : IM_COL32(73,14,55,255);
            d->AddRectFilledMultiColor(pt(0,0),pt(1280,195),top,top,mid,mid);
            d->AddRectFilledMultiColor(pt(0,195),pt(1280,410),mid,mid,glow,glow);
            box(0,410,1280,110,glow);
            if (zenith) {
                const auto light=IM_COL32(255,245,159,170);
                const auto fade=light & ~IM_COL32_A_MASK;
                d->AddRectFilledMultiColor(pt(0,240),pt(1280,382),fade,fade,light,light);
            }
        } else d->AddRectFilledMultiColor(pt(0,0),pt(1280,520),top,top,glow,glow);
        if (aurora) {
            // Two curtains of light above the tree line, brightest at the edges.
            for (int k=0;k<2;++k) {
                const auto ribbon=[&](float x) {
                    return 203+91*k+72*std::sin(.006f*x+time*.23f+k*1.7f)
                            +26*std::sin(.013f*x-time*.34f);
                };
                for (int x=0;x<1280;x+=5) {
                    const float y=ribbon(x);
                    const float width=1.f-std::sin(.002454f*x)*.78f;
                    const int alpha=int(width*(94+27*std::sin(.15f*x+time*.47f)));
                    const auto light=k?IM_COL32(115,160,255,alpha):IM_COL32(122,255,199,alpha);
                    const auto fade=light & ~IM_COL32_A_MASK;
                    d->AddRectFilledMultiColor(pt(x,y-167),pt(x+5,y),fade,fade,light,light);
                    d->AddRectFilledMultiColor(pt(x,y),pt(x+5,y+22),light,light,fade,fade);
                }
            }
        }
        if (sunrise) {
            // Keep the bright disc clear of the lobby title and both seat cards.
            d->PushClipRect(pt(0,0),pt(1280,720),true);
            const float y=218+3*std::sin(time*.28f);
            for (int i=16;i>0;--i)
                d->AddCircleFilled(pt(129,y),scale*(55+10*i),IM_COL32(255,164,87,11),64);
            d->AddCircle(pt(129,y),scale*71,IM_COL32(255,223,161,85),64,2*scale);
            d->AddCircleFilled(pt(129,y),scale*52,IM_COL32(255,227,162,255),64);
            for (int i=0;i<6;++i) {
                const float shift=19*std::sin(.13f*time+i);
                const float x=i%2 ? 1220+shift : 80+shift;
                const float h=203+i*21, w=98+32*(i%3);
                const auto mist=IM_COL32(255,190,154,100);
                const auto clear=mist & ~IM_COL32_A_MASK;
                d->AddRectFilledMultiColor(pt(x-w,h),pt(x,h+5),clear,mist,mist,clear);
                d->AddRectFilledMultiColor(pt(x,h),pt(x+w,h+5),mist,clear,clear,mist);
            }
            d->PopClipRect();
        }
        struct Star { float x, y, r, sin_i, cos_i; bool glint; };
        struct Pine { float x, h; };
        struct LandscapeCache {
            std::array<Star, 190> stars{};
            std::array<std::array<float, 17>, 3> ridges{};
            std::array<Pine, 108> pines{};
            LandscapeCache() {
                unsigned rng=137;
                auto next_rand=[&]() { rng=rng*1664525+1013904223; return (rng>>8)/16777216.f; };
                for (int i=0;i<190;++i) {
                    const float x=next_rand()*1280, y=next_rand()*470;
                    const bool g=(i%12==0);
                    const float r=g ? 0.f : (.65f+next_rand());
                    stars[i]={x,y,r,std::sin(float(i)),std::cos(float(i)),g};
                }
                for (int i=0;i<3;++i) {
                    ridges[i][0]=330.f;
                    for (int k=0;k<16;++k) {
                        const int x=k*80;
                        ridges[i][k+1]=300+100*next_rand()+90*i+115*std::sin((x+80)*.002455f);
                    }
                }
                for (int i=0;i<108;++i) {
                    const float x=next_rand()*1280;
                    const float h=(45+next_rand()*120)*(.35f+std::abs(x-640)/610);
                    pines[i]={x,h};
                }
            }
        };
        static const LandscapeCache cache;
        const float sin_t=std::sin(time*1.4f), cos_t=std::cos(time*1.4f);
        for (const auto& s : cache.stars) {
            if ((sunrise && s.y>140) || (zenith && !s.glint)) continue;
            const float pulse=.6f+.4f*(sin_t*s.cos_i+cos_t*s.sin_i);
            const int alpha=int(90+130*pulse);
            const auto col=eclipse ? IM_COL32(255,153,91,alpha) : zenith ?
                IM_COL32(255,235,153,alpha) : IM_COL32(252,234,255,alpha);
            if (s.glint) glint(s.x,s.y,3+4*pulse,col);
            else {
                const auto c=pt(s.x,s.y);
                const float r=scale*s.r;
                d->AddRectFilled({c.x-r,c.y-r},{c.x+r,c.y+r},col);
            }
        }
        if (sky==Sky::meteor) {
            sky_light(111,255,41);
            // Fade the trails before reset. Cosmetic time never enters the simulation.
            for (int i=0;i<8;++i) {
                const float t=std::fmod(.31f*time+.381966f*i,1.f);
                const float x=185+i*143-155*t, y=48+(i*79)%173+128*t;
                const auto opacity=std::sin(t*3.14159265f);
                tri(x-2,y-2,x+68,y-56,x+2,y+2,fade_color(accent[0],.65f*opacity));
                glint(x,y,5,fade_color(white,opacity));
            }
        }
        if (eclipse) sky_light(105,268,49);
        if (zenith) sky_light(431,334,43);
        for (int i=0;i<3;++i) {
            const ImU32 ridge[]={IM_COL32(33,68,133,255),IM_COL32(21,46,96,255),IM_COL32(12,29,66,255)};
            const ImU32 pine[]={IM_COL32(33,93,118,255),IM_COL32(24,65,90,255),IM_COL32(23,40,67,255)};
            const ImU32 dawn[]={IM_COL32(162,74,110,255),IM_COL32(100,51,95,255),IM_COL32(59,36,80,255)};
            const ImU32 dusk[]={IM_COL32(101,24,59,255),IM_COL32(58,15,52,255),IM_COL32(29,14,46,255)};
            const ImU32 day[]={IM_COL32(164,127,117,255),IM_COL32(77,86,144,255),IM_COL32(30,52,103,255)};
            const ImU32 col=eclipse?dusk[i]:zenith?day[i]:aurora?pine[i]:sunrise?dawn[i]:ridge[i];
            for (int k=0;k<16;++k) {
                const float x=float(k*80);
                d->AddQuadFilled(pt(x,cache.ridges[i][k]),pt(x+80,cache.ridges[i][k+1]),pt(x+80,720),pt(x,720),col);
            }
        }
        if (terrace) {
            box(0,410,1280,310,ink);
            return;
        }
        for (const auto& p : cache.pines) {
            for (int j=0;j<4;++j) {
                const float y=618-p.h+.21f*j*p.h, w=p.h*(.095f+.023f*j);
                tri(p.x,y,p.x-w,y+p.h*.39f,p.x+w,y+p.h*.39f,ink);
            }
            box(p.x-2,595,4,36,ink);
        }
        d->AddRectFilledMultiColor(pt(0,445),pt(1280,620),ink & ~IM_COL32_A_MASK,ink & ~IM_COL32_A_MASK,ink,ink);
        box(0,616,1280,104,ink);
        for (int i=0;i<3;++i) {
            float x=125+480*i, y=130-29*i;
            line(x,y,x+83,y-32,IM_COL32(220,207,255,55),2);
            glint(x,y,5,white);
        }
    }
    void map(unsigned current) {
        // A constellation connects the two stops. The small heart marks Rest.
        for (int i=0;i<=44;i++) {
            float t=i/44.f, x=332+616*t, y=367-77*std::sin(t*3.14159f);
            d->AddCircleFilled(pt(x,y),scale*2.5f,current==2 ? gold : dim);
        }
        heart(640,288+3*std::sin(time*2));
        label(640,374,21,white,current==1 ? "REST" : "REST COMPLETE");
        for (unsigned i=0;i<route.size();++i) {
            float x=332+616*i;
            bool active=i+1==current, done=i+1<current;
            ImU32 color=active?gold:done?accent[0]:dim;
            if(active) d->AddCircle(pt(x,367),scale*(70+3*std::sin(time*3)),gold,64,scale*2);
            d->AddCircleFilled(pt(x,367),scale*60,ink,64);
            d->AddCircle(pt(x,367),scale*60,color,64,scale*3);
            if(done) {
                line(x-23,366,x-6,382,color,6); line(x-6,382,x+26,349,color,6);
            } else label(x,365,52,color,i?"02":"01");
            label(x,270,22,color,active?"UP NEXT":done?"CLEARED":"FINAL");
            plate(x-192,454,384,112,color);
            label(x,485,34,color,route[i].name);
            const auto pair=route[i].opponents;
            label(x,532,27,white,std::string(names[pair[0]])+"  +  "+names[pair[1]],false,360);
        }
    }
    // Coordinates are the centre of the cap. Height includes the rim.
    enum class Button { A, B, X, Y, Z, L, R, Start };
    float button_width(Button b,float h) const {
        constexpr float ratios[]={1,.82f,1.14f,1.32f,1.38f,1.35f,1.35f,.9f};
        return h*ratios[unsigned(b)];
    }
    void button(Button b,float x,float y,float h) {
        constexpr const char* legends[]={"A","B","X","Y","Z","L","R","START"};
        const float w=button_width(b,h);
        const auto face=b==Button::A ? IM_COL32(63,221,155,255) :
                        b==Button::B ? IM_COL32(252,79,84,255) :
                        b==Button::Z ? IM_COL32(129,101,226,255) : IM_COL32(188,199,214,255);
        const bool round=b==Button::A || b==Button::B || b==Button::Start;
        const bool curved=b==Button::X || b==Button::Y;
        auto cap=[&](float inset,float dy,ImU32 color) {
            const float a=w*.5f-inset*h, cy=y+dy*h;
            if (round) d->AddCircleFilled(pt(x,cy),a*scale,color,32);
            else if (curved) {
                // Tilt the cap around A. The outer edge arches more than the inner edge.
                const float r=h*((b==Button::X?.32f:.35f)-inset);
                auto point=[&](float u,float v) {
                    return pt(x+u,cy+v+u*(b==Button::X?.43f:-.13f));
                };
                d->PathLineTo(point(-a,0));
                d->PathBezierCubicCurveTo(point(-a,-1.18f*r),point(-.4f*a,-1.24f*r),point(.32f*a,-1.1f*r));
                d->PathBezierCubicCurveTo(point(.84f*a,-r),point(a,-.54f*r),point(a,0));
                d->PathBezierCubicCurveTo(point(a,.68f*r),point(.74f*a,r),point(.35f*a,.87f*r));
                d->PathBezierCubicCurveTo(point(-.4f*a,.66f*r),point(-a,1.18f*r),point(-a,0));
                d->PathFillConvex(color);
            } else {
                const float r=h*(.38f-inset);
                box(x-a,cy-r,2*a,2*r,color,b==Button::Z?h*.16f:r);
            }
        };
        cap(0,0,ink);
        cap(.045f,0,IM_COL32(238,243,250,255));
        cap(.08f,.025f,IM_COL32(61,65,93,255));
        cap(.105f,-.012f,face);
        label(x,y-(curved?.05f:0)*h,h*(b==Button::Start?.25f:.56f),
              b==Button::Z?white:ink,legends[unsigned(b)],true,w*.74f);
    }
    float key_width(std::string_view key,float h) const {
        return h*std::max(1.f,.42f*key.size()+.4f);
    }
    void keycap(std::string_view key,float x,float y,float h) {
        const float w=key_width(key,h);
        box(x-w/2,y-h/2,w,h,IM_COL32(147,166,193,255),.19f*h);
        box(x-w/2+.055f*h,y-.44f*h,w-.11f*h,.82f*h,ink,.15f*h);
        line(x-w*.34f,y-h*.46f,x+w*.34f,y-h*.46f,white);
        label(x,y-.025f*h,.62f*h,white,std::string(key),true,w-.24f*h);
    }
    void hint(Button b,std::string_view keyboard,bool pad,float x,float y,std::string_view action) {
        const float w=pad?button_width(b,26):key_width(keyboard,26);
        if (pad) button(b,x,y,26);
        else keycap(keyboard,x,y,26);
        const std::string text(action);
        const float width=std::min(115.f,heading->CalcTextSizeA(18*scale,10000,0,text.c_str()).x/scale);
        label(x+w*.5f+6+width*.5f,y,18,white,text,true,115);
    }

    void settings(const Setup& setup,const RulesSummary& summary,bool cpu,bool pad,bool roster=false,bool review=false,bool launcher=false) {
        if (!roster) {
            // Centre the same sheet on the Grid's empty landscape.
            auto sheet=*this;
            sheet.scale=std::min(size.x/880.f,size.y/490.f);
            sheet.size.y-=310*sheet.scale;
            sheet.label(640,330,33,white,launcher?"Launcher rules":review?"Invite rules":"Run rules");
            sheet.label(640,358,17,gold,"SEED  "+std::to_string(setup.draft.seed));
            sheet.settings(setup,summary,cpu,pad,true,review,launcher);
            return;
        }
        // Follow the stick's actual path. Campaign is the first row on
        // each page, with at most four choices visible at any one time.
        const auto list=setup.layout(cpu);
        const unsigned count=list.count+1;
        unsigned cursor=0;
        for (unsigned i=0;i<list.count;++i)
            if (list.fields[i]==setup.row) cursor=i+1;
        const unsigned first=std::min(cursor>1?cursor-1:0u,count-4);
        const auto focus=review?accent[0]:gold;
        panel(246,376,788,308,focus);
        constexpr const char* pages[]={"Run","Team & Options","Encounter Types"};
        label(378,402,23,white,pages[setup.page],true,218);
        label(558,402,18,dim,std::to_string(cursor+1)+" / "+std::to_string(count));
        for (unsigned i=0;i<3;++i)
            chip(607+23*i,399,21,6,i==setup.page?focus:steel);

        for (unsigned i=0;i<4;++i) {
            const unsigned at=first+i;
            const auto field=at?list.fields[at-1]:unsigned(Setup::preset_row);
            const bool hot=at==cursor, enabled=setup.editable(field);
            const float y=444+47*i, x=hot?271:262;
            if (hot) {
                chip(x,y-21,408,42,focus);
                line(x+12,y-20,x+405,y-20,white,2);
                tri(254,y-9,266,y,254,y+9,focus);
            } else chip(x,y-21,408,42,IM_COL32(29,54,94,255));
            label(x+102,y,21,hot?ink:dim,setup.draft.true_solo() && field==Setup::level_row ? "Scaling" : rule_name(field),true,174);
            label(x+301,y,22,hot?ink:enabled?white:dim,rule_value(setup,field),true,154);
            if (hot && enabled && (!review || field==Setup::encounters_row))
                for (int sign:{-1,1}) tri(x+301+sign*93,y,x+301+sign*85,y-6,x+301+sign*85,y+6,ink);
        }
        if (first) tri(463,414,455,420,471,420,focus);
        if (first+4<count) tri(463,616,455,610,471,610,focus);

        box(691,389,330,230,ink,5);
        label(856,409,17,focus,"WHAT THIS DOES");
        label(856,437,25,white,rule_value(setup,setup.row),true,302);
        // Wrap at word boundaries with the actual body font, including
        // lower resolutions where a fixed character count can clip.
        const auto detail=rules_detail(setup);
        std::vector<std::string> lines;
        for (size_t begin=0;begin<detail.size();) {
            auto end=detail.find(' ',begin);
            const auto word=detail.substr(begin,end-begin);
            const auto joined=lines.empty()?word:lines.back()+" "+word;
            if (lines.empty() || body->CalcTextSizeA(20*scale,10000,0,joined.c_str()).x>302*scale)
                lines.push_back(word);
            else lines.back()=joined;
            if (end==std::string::npos) break;
            begin=end+1;
        }
        const float pitch=std::min(23.f,114.f/std::max(1u,unsigned(lines.size())));
        for (unsigned i=0;i<lines.size();++i)
            label(856,459+pitch*(i+.5f),std::min(20.f,pitch-1),white,lines[i],false,303);
        if (setup.fight) label(856,595,18,gold,"Practice   /   Fight "+std::to_string(setup.fight));
        else {
            const auto& chips=summary.chips;
            const bool rivals=setup.row==Setup::cpu_row || setup.row==Setup::special_row || setup.page==2;
            label(856,595,17,gold,rivals ? chips[4]+"    /    "+chips[5] : chips[2]+"    /    "+chips[3],true,306);
        }
        chrome_rule(258,625,764);
        if (setup.fight) label(640,640,16,gold,summary.matchup,true,736);
        const float y=setup.fight?665:654;
        if (pad) {
            button(Button::L,291,y,26);
            button(Button::R,335,y,26);
        } else {
            keycap("1",291,y,25);
            keycap("2",335,y,25);
        }
        label(422,y,19,white,"Page "+std::to_string(setup.page+1)+" / 3");
        if (review) label(665,y,20,focus,launcher?"Edit in Launcher":"View only",true,279);
        else {
            label(600,y,19,dim,pad?"Stick  Edit":"WASD  Edit");
            hint(Button::A,"F",pad,764,y,"Apply");
        }
        hint(Button::B,"G",pad,911,y,review?"Back":"Cancel");
    }
    void heart(float x,float y) {
        const ImU32 red=IM_COL32(239,45,91,255), light=IM_COL32(255,131,143,255),
            mid=IM_COL32(255,76,108,255), shade=IM_COL32(172,26,80,255);
        glow(x,y,115,115,IM_COL32(255,118,150,116));
        for (int side : {-1,1}) {
            float a=side*29,b=side*56;
            tri(x,y-25,x+a,y-44,x+a,y-9,light);
            tri(x+a,y-44,x+b,y-21,x+a,y-9,mid);
            tri(x,y-25,x+a,y-9,x,y+7,mid);
            tri(x+a,y-9,x+b,y-21,x+b,y+2,red);
            tri(x,y+7,x+a,y-9,x,y+53,red);
            tri(x+a,y-9,x+b,y+2,x,y+53,shade);
        }
        glint(x-28,y-24,14,white);
        glint(x+62,y-44,8,gold);
        glint(x-65,y+33,6,gold);
    }
};
}

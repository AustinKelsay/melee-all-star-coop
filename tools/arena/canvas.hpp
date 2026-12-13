#pragma once
#include "view.hpp"
#include "roster.hpp"
#include "imgui.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <string>

namespace local_play::art {
using namespace campaign;
constexpr ImU32 white=IM_COL32(255,249,240,255), gold=IM_COL32(255,211,115,255),
    dim=IM_COL32(198,199,228,255), ink=IM_COL32(14,15,37,255);
constexpr ImU32 accent[] = {IM_COL32(110,241,238,255),IM_COL32(255,150,184,255)};
inline std::string bonus_line(Challenge goal, bool single=false) {
    const auto text = describe(goal);
    return std::string(text.title)+"    /    "+text.first+" "+text.second+(single ? "" : "     +1 HEART");
}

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
        d->AddText(f,sz*scale,p,color,text.c_str());
    }
    void glint(float x,float y,float s,ImU32 color) {
        tri(x,y-s,x-1.5f,y,x+1.5f,y,color);
        tri(x,y+s,x-1.5f,y,x+1.5f,y,color);
        tri(x-s*.75f,y,x,y-1.4f,x,y+1.4f,color);
        tri(x+s*.75f,y,x,y-1.4f,x,y+1.4f,color);
    }
    void landscape() {
        const bool aurora=sky==Sky::aurora, sunrise=sky==Sky::sunrise;
        ImU32 top=IM_COL32(9,11,34,255), glow=IM_COL32(123,83,158,255);
        if (aurora) { top=IM_COL32(5,18,36,255); glow=IM_COL32(42,128,137,255); }
        if (sunrise) { top=IM_COL32(23,18,63,255); glow=IM_COL32(216,100,103,255); }
        d->AddRectFilled({0,0},size,ink);
        d->AddRectFilledMultiColor(pt(0,0),pt(1280,520),top,top,glow,glow);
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
        unsigned rng=137;
        auto random=[&]() { rng=rng*1664525+1013904223; return (rng>>8)/16777216.f; };
        for (int i=0;i<190;++i) {
            float x=random()*1280, y=random()*470;
            float pulse=.6f+.4f*std::sin(time*1.4f+i);
            auto col=IM_COL32(252,234,255,int(90+130*pulse));
            if (sunrise && y>140) continue;
            if (i%12==0) glint(x,y,3+4*pulse,col);
            else d->AddCircleFilled(pt(x,y),scale*(.65f+random()),col,8);
        }
        for (int i=0;i<3;++i) {
            const ImU32 ridge[]={IM_COL32(91,65,135,255),IM_COL32(56,45,102,255),IM_COL32(33,28,68,255)};
            const ImU32 pine[]={IM_COL32(33,93,118,255),IM_COL32(24,65,90,255),IM_COL32(23,40,67,255)};
            const ImU32 dawn[]={IM_COL32(162,74,110,255),IM_COL32(100,51,95,255),IM_COL32(59,36,80,255)};
            float y=330;
            for (int x=0;x<1280;x+=80) {
                float next=300+100*random()+90*i+115*std::sin((x+80)*.002455f);
                d->AddQuadFilled(pt(x,y),pt(x+80,next),pt(x+80,720),pt(x,720),aurora?pine[i]:sunrise?dawn[i]:ridge[i]);
                y=next;
            }
        }
        for (int i=0;i<108;++i) {
            float x=random()*1280, h=(45+random()*120)*(.35f+std::abs(x-640)/610);
            for (int j=0;j<4;++j) {
                float y=618-h+.21f*j*h,w=h*(.095f+.023f*j);
                tri(x,y,x-w,y+h*.39f,x+w,y+h*.39f,ink);
            }
            box(x-2,595,4,36,ink);
        }
        d->AddRectFilledMultiColor(pt(0,445),pt(1280,620),IM_COL32(14,15,37,0),IM_COL32(14,15,37,0),ink,ink);
        box(0,616,1280,104,ink);
        for (int i=0;i<3;++i) {
            float x=125+480*i, y=130-29*i;
            line(x,y,x+83,y-32,IM_COL32(220,207,255,55),2);
            glint(x,y,5,white);
        }
    }
    void classic_map(const View& v, const std::string& resources) {
        // Each point is a fight. The last star marks the elite pair.
        auto point = [&](unsigned i) {
            const float t = float(i-1)/(v.total-1);
            return ImVec2{133+1014*t,315-37*std::sin(3.14159f*t)};
        };
        for (unsigned i=1;i<=v.total;++i) {
            auto p=point(i);
            if (i<v.total) {
                auto q=point(i+1);
                line(p.x,p.y,q.x,q.y,!v.single && i<v.encounter?gold:IM_COL32(171,156,192,160),2);
            }
        }
        for (unsigned i=1;i<=v.total;++i) {
            auto p=point(i);
            bool here=i==v.encounter;
            auto color=here?gold:!v.single && i<v.encounter?accent[0]:dim;
            d->AddCircleFilled(pt(p.x,p.y),scale*(here?19:10),ink);
            if (here) d->AddCircle(pt(p.x,p.y),scale*(19+2*std::sin(time*4)),gold,32,2*scale);
            if (i==v.total || (v.classic->lineup==Lineup::themed && milestone(i))) glint(p.x,p.y,here?15:11,gold);
            else d->AddCircleFilled(pt(p.x,p.y),scale*(here?10:5),color);
        }
        box(188,366,904,203,IM_COL32(12,14,41,240),20);
        label(640,402,25,gold,std::string(v.upcoming.name)+"    /    CPU LEVEL "+std::to_string(v.upcoming.level));
        const auto pair=v.upcoming.opponents;
        label(640,465,55,white,std::string(names[pair[0]])+"  +  "+names[pair[1]],true,841);
        label(640,531,23,dim,resources,false);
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
            box(x-192,454,384,112,IM_COL32(13,14,39,230),16);
            label(x,485,34,color,route[i].name);
            const auto pair=route[i].opponents;
            label(x,532,27,white,std::string(names[pair[0]])+"  +  "+names[pair[1]],false,360);
        }
    }
    void settings(const Setup& setup, bool cpu, bool pad, bool roster=false, bool review=false) {
        const auto& draft = setup.draft;
        const unsigned first = cpu ? 0 : 2;
        const char* titles[] = {"Partner", "Partner level", setup.fight?"Practice fight":"Run length", "Difficulty",
                                "Stage pool", "CPU style", "Items", "Lineup", "Goals", "Finale"};
        const std::string values[] = {names[setup.partner], std::to_string(setup.level)+" / 9",
            setup.fight ? std::to_string(setup.fight)+" of "+std::to_string(draft.length) :
                          std::to_string(draft.length)+" fights", draft.label(), draft.stage_label(),
            draft.ai_label(), draft.items_label(), draft.lineup_label(), draft.goals_label(), draft.finale_label()};
        const char* details[] = {
            setup.fight ? "Your CPU partner fights alongside you." : "Your teammate fights automatically. You choose the heals.",
            "Your partner keeps this level while opponents get tougher.",
            setup.fight ? "Pick one fight on this route. Apply to see the opponents." : "Short, Standard or Extended. A longer Run starts with more Hearts.",
            setup.fight ? "Sets enemy levels. Retry as often as you like." : "Sets enemy levels and how many times you can continue.",
            draft.stages==StagePool::home ? "Favor home stages when the doubles pool allows it." :
            draft.stages==StagePool::competitive ? "Cycle through all five doubles stages before repeating." :
            "Four doubles stages, then a showdown on Final Destination.",
            draft.ai==AIStyle::competitive ? "20XX controls every CPU from the first fight." :
            draft.ai==AIStyle::vanilla ? "Use the original game AI for every CPU." :
            "Start with the original AI. Switch to 20XX halfway through.",
            draft.items==Items::off ? "No item drops." : draft.items==Items::classic ?
            "All items, at medium frequency." : "Six selected items, at low frequency.",
            draft.lineup==Lineup::themed ? "Every third fight brings a themed duo one level higher, up to level 9." :
            "Shuffle the roster and reserve an elite pair for the finale.",
            setup.fight ? "Practice the selected goals without earning Hearts." : draft.goals==Goals::off ? "Start with your usual Hearts. No fight bonuses." :
            draft.goals==Goals::doubles ? "Earn a Heart for damage, last hits or quick back-to-back KOs." :
            draft.goals==Goals::teamwork ? "Both must survive. Beat the clock or protect your teammate for a Heart." :
            "Earn a Heart for speed, survival or keeping damage low.",
            draft.finale==Finale::boss ? "Both rivals get 2 stocks in the finale. You each get 1." :
            draft.finale==Finale::encore ? "The first rival in the final pair gets a second stock." :
            "One stock each against an elite duo on Final Destination."
        };
        if (roster) {
            // Keep the installed roster and both coins visible. Cover its
            // lower doors only while the host is editing the Classic draft.
            const auto navy=IM_COL32(7,14,30,255);
            const auto yellow=IM_COL32(255,219,55,255);
            const unsigned half=(Setup::rows-first)/2;
            box(246,376,788,308,navy);
            line(247,377,1033,377,IM_COL32(145,165,190,255),2);
            label(438,400,23,gold,review?"INVITE RULES":setup.fight?"PRACTICE RULES":"CLASSIC RULES");
            label(832,400,19,dim,"Seed  "+std::to_string(draft.seed));
            for (unsigned i=first; i<Setup::rows; ++i) {
                const bool focus=i==setup.row;
                const float x=259+386*((i-first)/half);
                const float height=184.f/half;
                const float y=421+height*((i-first)%half+.5f);
                const auto color=focus?ink:white;
                box(x,y-height*.5f+1,375,height-3,focus?yellow:IM_COL32(31,45,68,255),3);
                label(x+81,y,20,focus?ink:dim,titles[i],true,146);
                label(x+261,y,23,color,values[i],true,154);
                if (focus && !review) for (int sign:{-1,1}) {
                    const float tip=x+261+sign*94;
                    tri(tip,y,tip-sign*8,y-7,tip-sign*8,y+7,ink);
                }
            }
            label(640,626,21,white,details[setup.row],false,744);
            const char* hint=review ? (pad?"Up / Down   Browse         B   Back":"W / S   Browse         G   Back") :
                pad?"Up / Down   Select      Left / Right   Change      A   Apply      B   Cancel":
                    "W / S   Select       A / D   Change       F   Apply       G   Cancel";
            label(640,662,20,gold,hint,true,750);
            return;
        }
        label(640,54,21,gold,cpu?"SOLO + CPU":"LOCAL CO-OP");
        label(640,113,65,white,setup.fight?"Fight settings":"Run settings");
        static_assert(std::size(titles)==Setup::rows && std::size(values)==Setup::rows && std::size(details)==Setup::rows);
        for (unsigned i=first; i<Setup::rows; ++i) {
            float y = 180 + 39*(i-first) + first*19.5f;
            const bool focus = i==setup.row;
            box(258,y-18,764,36,focus?accent[0]:IM_COL32(13,15,40,234),10);
            label(442,y,23,focus?ink:dim,titles[i]);
            label(817,y,29,focus?ink:white,values[i],true,275);
            if (focus) for (int side : {-1,1}) {
                float x = 817+side*(161+3*std::sin(time*4));
                tri(x,y-8,x+side*9,y,x,y+8,ink);
            }
        }
        label(640,576,23,gold,details[setup.row],false);
        label(640,650,23,white,pad?"UP / DOWN    SELECT       LEFT / RIGHT    CHANGE       A    APPLY       B    CANCEL":
            "W / S    SELECT       A / D    CHANGE       F    APPLY       G    CANCEL");
        label(640,688,17,dim,"SEED   "+std::to_string(draft.seed));
    }
    void heart(float x,float y) {
        const ImU32 red=IM_COL32(239,45,91,255), light=IM_COL32(255,131,143,255),
            mid=IM_COL32(255,76,108,255), shade=IM_COL32(172,26,80,255);
        for(int i=10;i>0;--i)
            d->AddCircleFilled(pt(x,y),scale*(55+i*6),IM_COL32(255,118,150,8),64);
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

#include "play.hpp"
#include "view.hpp"
#include "imgui.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <string>

namespace local_play {
using namespace campaign;
namespace {
constexpr ImU32 white=IM_COL32(255,249,240,255), gold=IM_COL32(255,211,115,255),
    dim=IM_COL32(198,199,228,255), ink=IM_COL32(14,15,37,255);
constexpr ImU32 accent[] = {IM_COL32(110,241,238,255),IM_COL32(255,150,184,255)};
const char* names[] = {"Captain Falcon","Donkey Kong","Fox","Mr. Game & Watch","Kirby","Bowser",
    "Link","Luigi","Mario","Marth","Mewtwo","Ness","Peach","Pikachu","Ice Climbers","Jigglypuff",
    "Samus","Yoshi","Zelda","Sheik","Falco","Young Link","Dr. Mario","Roy","Pichu","Ganondorf"};

std::string bonus_line(Challenge goal) {
    const auto text = describe(goal);
    return std::string(text.title)+"    /    "+text.first+" "+text.second+"     +1 HEART";
}

struct Canvas {
    ImFont* heading;
    ImFont* body;
    ImDrawList* d = ImGui::GetForegroundDrawList();
    ImVec2 size = ImGui::GetIO().DisplaySize;
    float scale = std::min(size.x/1280.f, size.y/720.f);
    float time = float(ImGui::GetTime());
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
        ImU32 top=IM_COL32(9,11,34,255), glow=IM_COL32(123,83,158,255);
        d->AddRectFilled({0,0},size,ink);
        d->AddRectFilledMultiColor(pt(0,0),pt(1280,520),top,top,glow,glow);
        unsigned rng=137;
        auto random=[&]() { rng=rng*1664525+1013904223; return (rng>>8)/16777216.f; };
        for (int i=0;i<190;++i) {
            float x=random()*1280, y=random()*470;
            float pulse=.6f+.4f*std::sin(time*1.4f+i);
            auto col=IM_COL32(252,234,255,int(90+130*pulse));
            if (i%12==0) glint(x,y,3+4*pulse,col);
            else d->AddCircleFilled(pt(x,y),scale*(.65f+random()),col,8);
        }
        for (int i=0;i<3;++i) {
            const ImU32 ridge[]={IM_COL32(91,65,135,255),IM_COL32(56,45,102,255),IM_COL32(33,28,68,255)};
            float y=330;
            for (int x=0;x<1280;x+=80) {
                float next=300+100*random()+90*i+115*std::sin((x+80)*.002455f);
                d->AddQuadFilled(pt(x,y),pt(x+80,next),pt(x+80,720),pt(x,720),ridge[i]);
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
                line(p.x,p.y,q.x,q.y,i<v.encounter?gold:IM_COL32(171,156,192,160),2);
            }
        }
        for (unsigned i=1;i<=v.total;++i) {
            auto p=point(i);
            bool here=i==v.encounter;
            auto color=here?gold:i<v.encounter?accent[0]:dim;
            d->AddCircleFilled(pt(p.x,p.y),scale*(here?19:10),ink);
            if (here) d->AddCircle(pt(p.x,p.y),scale*(19+2*std::sin(time*4)),gold,32,2*scale);
            if (i==v.total) glint(p.x,p.y,here?15:11,gold);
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
    void settings(const Setup& setup, bool cpu, bool pad) {
        const auto& draft = setup.draft;
        const unsigned first = cpu ? 0 : 2;
        const char* titles[] = {"Partner", "Partner level", "Run length", "Difficulty",
                                "Stage pool", "CPU style", "Items"};
        const std::string values[] = {names[setup.partner], std::to_string(setup.level)+" / 9",
            std::to_string(draft.length)+" fights", draft.label(), draft.stage_label(),
            draft.ai_label(), draft.items_label()};
        const char* details[] = {
            "Your teammate fights automatically. You choose the heals.",
            "Your partner keeps this level while opponents get tougher.",
            "Short, Standard or Extended. A longer Run starts with more Hearts.",
            "Sets enemy levels and how many times you can continue.",
            draft.stages==StagePool::home ? "Favor home stages when the doubles pool allows it." :
            draft.stages==StagePool::competitive ? "Cycle through all five doubles stages before repeating." :
            "Four doubles stages, then a showdown on Final Destination.",
            draft.ai==AIStyle::competitive ? "20XX controls every CPU from the first fight." :
            draft.ai==AIStyle::vanilla ? "Use the original game AI for every CPU." :
            "Start with the original AI. Switch to 20XX halfway through.",
            draft.items==Items::off ? "No item drops." : draft.items==Items::classic ?
            "All items, at medium frequency." : "Six selected items, at low frequency."
        };
        label(640,54,21,gold,cpu?"SOLO + CPU":"LOCAL CO-OP");
        label(640,113,65,white,"Run settings");
        for (unsigned i=first; i<7; ++i) {
            float y = 189 + 55*(i-first) + first*27;
            const bool focus = i==setup.row;
            box(258,y-24,764,49,focus?accent[0]:IM_COL32(13,15,40,234),10);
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

void draw(ImFont* heading, ImFont* body) {
    if (!enabled()) return;
    const auto v=snapshot();
    const auto& menu=v.panel;
    const auto page=menu.screen;
    Canvas c{heading,body};
    if (c.scale<=0) return;
    if (page==Screen::fight) {
        if (v.challenge != Challenge::none) {
            const auto text = describe(v.challenge);
            if (c.size.x >= 1.7f*c.size.y) {
                // Mirror the native link panel in the unused right margin.
                c.box(1093,22,173,156,IM_COL32(13,15,37,235),13);
                c.glint(1121,48,10,gold);
                c.label(1191,48,20,gold,"+1 HEART");
                c.line(1107,72,1252,72,IM_COL32(255,211,115,90));
                c.label(1179,94,21,white,text.title,true,155);
                c.label(1179,126,20,dim,text.first,false,155);
                c.label(1179,150,20,dim,text.second,false,155);
            } else {
                // Keep the timer and the native status line clear.
                const float x = 640 + std::min(414.f,c.size.x/(2*c.scale)-110);
                c.box(x-105,40,210,74,IM_COL32(13,15,37,220),10);
                c.label(x,60,20,gold,std::string(text.title)+"   +1 HEART",true,192);
                c.label(x,81,18,white,text.first,false,192);
                c.label(x,101,18,white,text.second,false,192);
            }
        }
        if (!v.native) return;
        const auto& link = v.link;
        const auto signal = link.desync ? accent[1] : link.waiting >= 6 || !link.ping ? gold : accent[0];
        const auto ping = link.ping ? std::to_string(link.ping)+" ms" : "-- ms";
        const auto rolls = std::to_string(link.rollbacks);
        const auto peak = std::to_string(link.depth)+"f";
        const auto stalls = std::to_string(link.stalls);
        // The default wide window has room to the left of the game.
        // In narrow windows use a single line above the timer instead.
        if (c.size.x >= 1.7f*c.size.y) {
            c.box(14,22,173,190,IM_COL32(13,15,37,235),13);
            c.d->AddCircleFilled(c.pt(39,48),5*c.scale,signal,12);
            c.label(108,48,22,signal,link.status(),true,117);
            c.line(28,72,173,72,IM_COL32(198,199,228,75));
            auto stat = [&](float y, const char* title, const std::string& value) {
                c.label(67,y,19,dim,title,false,88);
                c.label(144,y,20,white,value,true,66);
            };
            stat(94,"Ping",ping);
            stat(125,"Rollbacks",rolls);
            stat(156,"Peak",peak);
            stat(187,"Stalls",stalls);
        } else {
            c.box(317,4,646,31,IM_COL32(8,10,31,218),8);
            c.label(391,19,19,signal,link.status(),true,119);
            c.label(699,19,19,white,ping+"     Rollbacks "+rolls+"     Peak "+peak+"     Stalls "+stalls,false,490);
        }
        return;
    }
    c.landscape();
    const bool rest=page==Screen::rest, lobby=page==Screen::lobby, loading=page==Screen::loading;
    const bool lost=page==Screen::interrupted, success=page==Screen::victory;
    const bool results=success || page==Screen::defeat;
    const bool cpu = solo();
    const bool pair = v.seat >= 0;
    auto remote = [&](int i) { return pair && i!=v.seat; };
    const bool streaming = v.inputs[1].remote;
    const char* mode = pair ? (v.seat ? "GUEST    /    P2" : "HOST    /    P1") :
        v.practice ? "ALL-STAR    /    PRACTICE" :
        streaming ? "ALL-STAR    /    REMOTE CO-OP" : "ALL-STAR    /    LOCAL CO-OP";
    const bool editable = v.classic && !pair && !v.practice && !streaming;
    if (editable && lobby && v.setup.open) {
        c.settings(v.setup, cpu, v.inputs[0].pad);
        return;
    }
    const auto progress = std::to_string(v.encounter)+" / "+std::to_string(v.total);
    const auto resources = std::to_string(v.hearts)+(v.hearts==1?" Heart":" Hearts")+"     /     "+
        (v.continues ? std::to_string(*v.continues)+(*v.continues==1?" continue":" continues") : "Unlimited continues");
    const bool finale = v.classic && v.encounter==v.total;
    const std::string category = v.classic ? std::string(v.classic->label())+"     /     "+
        (cpu ? "SOLO + CPU" : pair ? mode : v.practice?"PRACTICE":"CLASSIC") : mode;
    c.label(640,64,22,gold,category,true,298);
    for (int s : {-1,1}) {
        c.line(640+s*160,64,640+s*250,64,IM_COL32(255,212,139,115));
        c.glint(640+s*260,64,8,gold);
    }
    std::string title=lobby?"The Last Heart":rest?"Take a breather":success?"Team victory":
        lost?(editable?"Fight stopped":"Room interrupted"):loading?("Fight 0"+std::to_string(v.encounter)):"Run over";
    if (v.classic && loading) title = finale ? "Elite showdown" : "Fight "+progress;
    if (v.can_continue) title = "Continue?";
    c.label(640,143,94,IM_COL32(48,29,83,255),title);
    c.label(640,137,94,white,title);
    std::string sub;
    if (lobby) sub=v.practice?"Watch the fights. Make the Heart decision together.":"Two fights. One shared Heart. Pick your fighters.";
    if (rest) sub=menu.ballot>1?"Different votes. Choose again together.":"Fight 1 cleared. Agree on how to use your Heart.";
    if (loading) sub=v.practice && v.encounter==1 ? "Practice    /    Opponents start at 300%" :
        "One stock each    /    Friendly fire on    /    Damage carries over";
    if (rest && menu.ballot==1 && v.objective!=Objective::off)
        sub=v.objective==Objective::active ? "Clean Sweep    /    1 of 2 cleared together. Choose a heal." :
            "Clean Sweep missed. The Run continues. Choose a heal.";
    if (lost) sub=editable?"This fight did not count. Start a new Run with fresh fighters.":
        "The players lost sync or a teammate left. Close the window to start over.";
    if (results) sub=success?"Both fights cleared! Ready up for another run.":"You fell in fight "+std::to_string(v.encounter)+". Ready up to try again.";
    if (results && v.objective!=Objective::off)
        sub=v.objective==Objective::earned ? "Clean Sweep earned! Both players survived both fights." :
            "Clean Sweep missed. Retry together for another shot.";
    if (loading && v.objective==Objective::active)
        sub="Clean Sweep    /    Both players must survive each fight.";
    if (v.classic) {
        if (lobby) sub = std::string(v.practice?"Classic Practice":"Classic")+"    /    "+
            std::to_string(v.total)+" fights    /    "+resources;
        if (loading) sub = finale ? "FINAL    /    "+progress : "Classic    /    Damage carries over";
        if (rest) sub = (v.revote?"Different votes. Choose again.    /    ":"")+progress+
            (v.hearts?" cleared. Who needs the Heart?":" cleared. No Hearts left. Confirm to advance.");
        if (results) {
            if (v.can_continue) sub="Retry fight "+std::to_string(v.encounter)+" at 0% each.    /    "+resources;
            else if (v.objective==Objective::earned) sub="Clean Sweep! Both players survived every fight.";
            else sub=success?"Classic cleared!":"Team down on fight "+progress;
        }
    }
    c.label(640,212,26,(rest && v.revote) || v.objective==Objective::earned ?gold:dim,sub,false);
    if (lost) {
        c.heart(640,349+4*std::sin(c.time*2));
        c.label(640,493,26,dim,"NO CONTEST");
        c.label(640,653,25,accent[0],editable ?
            (v.inputs[0].pad?"A    RETURN TO CHARACTER SELECT":"F    RETURN TO CHARACTER SELECT") :
            "CLOSE THE WINDOW TO RESTART");
        return;
    }
    if (lobby && v.challenge!=Challenge::none)
        c.label(640,246,22,gold,"FIGHT 1     /     "+bonus_line(v.challenge));
    if (rest && v.challenge!=Challenge::none) {
        const auto title = std::string(describe(v.challenge).title);
        c.label(640,481,23,v.rewarded?gold:dim,
            title + (v.rewarded?"     /     +1 HEART EARNED":"     /     Bonus missed"));
    }
    if (rest && v.upcoming.challenge!=Challenge::none)
        c.label(640,481,23,gold,"NEXT     /     "+bonus_line(v.upcoming.challenge));
    if (results) {
        const bool recorded = v.score.rounds == v.attempts;
        for (int i=0;i<2;++i) {
            const float x=i?920:360;
            const auto& stats=v.score.players[i];
            c.box(x-252,254,504,232,IM_COL32(12,14,41,239),18);
            c.box(x-51,252,102,5,accent[i],2);
            c.label(x,300,32,accent[i],std::string(i?"P2    /    ":"P1    /    ")+names[menu.fighter[i]],true,455);
            if (recorded) {
                const auto percent=[](double v) {return std::to_string(std::lround(v))+"%";};
                const std::string numbers[]={std::to_string(stats.kos),percent(stats.dealt),percent(stats.taken)};
                const char* labels[]={"KOs","DEALT","TAKEN"};
                for(int k=0;k<3;k++) {
                    float xx=x+(k-1)*150;
                    c.label(xx,363,46,white,numbers[k],true,142);
                    c.label(xx,401,18,dim,labels[k]);
                }
            } else c.label(x,368,23,dim,"Stats unavailable");
            const bool ready=menu.locked[i];
            if(ready) c.box(x-85,432,170,36,accent[i],9);
            c.label(x,449,21,ready?ink:accent[i],ready?"READY":cpu && i?"CPU":remote(i)?"WAITING":v.inputs[i].pad?"A   /   RETRY":i && !pair?"J   /   RETRY":"F   /   RETRY");
        }
        c.label(640,534,26,gold,std::to_string(success?v.encounter:v.encounter-1)+" / "+std::to_string(v.total)+" WON"+
            (recorded?"      /      "+std::to_string(v.score.team_kos)+" CPU KOs":"")+
            (v.classic?"      /      "+std::to_string(v.hearts)+(v.hearts==1?" HEART LEFT":" HEARTS LEFT"):v.hearts?"      /      HEART SAVED":"      /      HEART USED"));
        c.label(640,580,21,white,cpu ? (v.can_continue?"Confirm to continue with your remaining Hearts.":"Confirm for a fresh Run with the same fighters.") :
            v.can_continue?"Both confirm to use a continue. Your Hearts stay the same.":
            v.classic?"Both confirm to shuffle a fresh Run with the same fighters.":"Both players confirm to retry with the same fighters.",false);
        if (v.classic) c.label(640,618,18,gold,"SEED  "+std::to_string(v.classic->seed)+
            "    /    "+std::to_string(v.earned_hearts)+(v.earned_hearts==1?" HEART EARNED":" HEARTS EARNED")+
            (v.objective==Objective::missed?"    /    CLEAN SWEEP MISSED":""),true);
        if (editable) c.label(640,666,21,accent[0],v.inputs[0].pad?"B    CHARACTER SELECT":"G    CHARACTER SELECT");
        else c.label(640,659,19,dim,"Run totals     /     Last hit earns KO credit     /     Starting damage excluded",false);
        return;
    }
    if (loading) {
        if (v.classic) c.classic_map(v,resources);
        else c.map(v.encounter);
        if (v.challenge!=Challenge::none) {
            c.box(188,583,904,56,IM_COL32(12,14,41,220),16);
            c.glint(222,611,11,gold);
            c.label(640,611,25,gold,bonus_line(v.challenge),true,800);
            c.label(640,674,20,dim,"Preparing the fight...",false);
        } else c.label(640,650,24,white,"Preparing the fight...",false);
        return;
    }
    c.heart(640,341+5*std::sin(c.time*2));
    c.label(640,434,20,white,std::to_string(v.hearts)+(v.hearts==1?" HEART":" HEARTS"));
    const char* options[]={v.hearts?"Save":"Next fight","Heal P1","Heal P2"};
    for(int i=0;i<2;++i) {
        const float x=i?948:332;
        const auto color=accent[i];
        const bool locked=menu.locked[i];
        c.box(x-185,270,370,194,IM_COL32(12,14,41,238),16);
        c.box(x-45,268,90,5,color,2);
        const auto device = v.inputs[i];
        std::string source = device.remote ? (device.pad ? "ONLINE" : "WAITING") : remote(i) ? "PARTNER" : device.port ? "GC PORT " + std::to_string(device.port)
                             : device.pad ? "GAMEPAD" : "KEYBOARD";
        if (cpu && i) source="CPU LV "+std::to_string(v.setup.saved_level);
        std::string seat = i ? "P2" : "P1";
        c.label(x,303,21,color,lobby ? seat+"    /    "+source : seat+"    /    "+names[menu.fighter[i]],true,280);
        if (lobby) {
            c.d->AddCircleFilled(c.pt(x-145,303),7*c.scale,device.active ? gold : IM_COL32(77,75,107,255));
            if (device.active) c.glint(x-145,303,13,white);
        }
        c.label(x,359,rest?67:53,white,rest?std::to_string(v.damage[i])+"%":names[menu.fighter[i]],true,276);
        if (lobby && !(cpu && i) && !remote(i) && !locked && !v.practice) {
            for(int s:{-1,1}) {
                c.line(x+s*149,347,x+s*160,358,color,3);
                c.line(x+s*149,369,x+s*160,358,color,3);
            }
        }
        if (locked) c.box(x-88,403,176,36,color,8);
        std::string status=locked?"READY":"";
        if(rest) status=std::string(locked?"VOTED   /   ":"")+options[unsigned(menu.choice[i])];
        else if(lost || loading) status=lost?"OFFLINE":"LOCKED IN";
        else if(!locked) status=(device.remote && !device.pad) || remote(i)?"WAITING":device.pad?"A   /   READY":i && !pair?"J   /   READY":"F   /   READY";
        if (cpu && i) status=rest?"FOLLOWS P1":"CPU PARTNER";
        c.label(x,420,21,locked?ink:color,status);
    }
    if (rest) {
        for (unsigned j=0;j<3;++j) {
            if (!v.hearts && j) break;
            float x=v.hearts ? 640+(int(j)-1)*280 : 640;
            c.box(x-129,508,258,71,IM_COL32(14,15,38,250),12);
            c.label(x,543,31,white,options[j]);
            for(int i=0;i<(cpu?1:2);++i) if (unsigned(menu.choice[i])==j) {
                float badge=x+(i?98:-98);
                c.box(badge-18,525,36,36,accent[i],9);
                c.label(badge,543,20,ink,i?"P2":"P1");
            }
        }
    } else if (lobby) {
        for (int i=0;i<2;++i) {
            float x=i?948:332;
            if (cpu && i) {
                c.label(x,500,20,gold,"Y    /    CHANGE PARTNER");
                continue;
            }
            auto key=remote(i) ? "-" : v.inputs[i].pad ? "X" : i && !pair ? "L" : "H";
            const bool in=menu.opted[i];
            c.box(x-153,480,306,42,in?accent[i]:ink,12);
            c.label(x,500,20,in?ink:accent[i],std::string(key)+"    /    CLEAN SWEEP   "+(in?"ON":"OFF"));
        }
        c.label(640,554,23,white,menu.challenge()?"Clean Sweep is on. Both players must survive every fight.":
            cpu?"Optional Clean Sweep    /    Finish every fight with your teammate alive.":"Optional challenge    /    Both opt in to finish without losing a teammate.",false);
        if (v.classic) {
            const auto& r=*v.classic;
            c.label(640,590,19,dim,std::string("STAGES   ")+r.stage_label()+"       /       AI   "+r.ai_label()+
                "       /       ITEMS   "+r.items_label());
            if (const auto* best=std::getenv("COOP_BEST"); best && *best)
                c.label(640,29,17,dim,best,false,780);
        } else c.label(640,590,19,dim,v.native?"Connected    /    Move to check your input. Ready is final.":pair?"Private rehearsal on this computer. Ready is final.":v.practice?"Confirm to watch. You control the Heart vote.":"Left or right to pick     /     A to ready     /     B to cancel     /     Move to test your seat",false);
    }
    if (rest && v.classic) {
        auto& f=v.upcoming;
        c.label(640,598,19,gold,std::string(v.encounter+1==v.total?"FINALE":"NEXT")+"    /    "+
            f.name+"    /    "+names[f.opponents[0]]+"  +  "+names[f.opponents[1]]+
            "    /    LV "+std::to_string(f.level),true);
    }
    c.line(68,616,1212,616,IM_COL32(106,103,145,100));
    if (cpu) {
        const bool pad=v.inputs[0].pad;
        c.label(640,650,23,accent[0],rest ? (pad?"STICK    CHOOSE       A    CONFIRM":"A / D    CHOOSE       F    CONFIRM") :
            (pad?"STICK    PICK       Y    SETTINGS       X    CLEAN SWEEP       A    START":"A / D    PICK       Y    SETTINGS       H    CLEAN SWEEP       F    START"));
        return;
    }
    if (editable) {
        for (unsigned i=0; i<2; ++i) {
            const bool pad = v.inputs[i].pad;
            const char* commands = pad ? (rest?"STICK   CHOOSE      A   VOTE":"STICK   PICK      A   READY") :
                i ? (rest?"ARROWS   CHOOSE      J   VOTE":"ARROWS   PICK      J   READY") :
                rest?"A / D   CHOOSE      F   VOTE":"A / D   PICK      F   READY";
            c.label(i?949:331,650,22,accent[i],std::string(i?"P2     ":"P1     ")+commands);
        }
        if (lobby) c.label(640,689,19,dim,"P1    /    Y    RUN SETTINGS BEFORE READY");
        return;
    }
    if (pair && v.inputs[v.seat].pad) {
        c.label(640,650,23,accent[v.seat],rest?"STICK    CHOOSE       A    VOTE":"STICK    CHOOSE       X    CHALLENGE       A    READY");
        return;
    } else if (pair) {
        c.label(640,650,23,accent[v.seat],rest?"A / D    CHOOSE       F    VOTE":"A / D    CHOOSE       H    CHALLENGE       F    READY");
        c.label(640,685,18,dim,v.practice?"Practice fights are automatic. Focus your window to vote.":"WASD  Move     F  Attack     G  Special     H  Jump     R  Shield     T  Grab",false);
        return;
    }
    c.label(331,650,22,accent[0],rest?"P1     A / D    MOVE       F    VOTE":"P1     W A S D    MOVE       F    CONFIRM");
    c.label(949,650,22,accent[1],streaming ? "P2     REMOTE     /     A OR F TO CONFIRM" : rest?"P2     ARROWS    MOVE       J    VOTE":"P2     ARROWS    MOVE       J    CONFIRM");
    if (rest) {
        if (v.classic) return;
        const auto& stop=route.back();
        c.label(640,688,21,gold,std::string("NEXT     /     ")+stop.name+"     /     "+names[stop.opponents[0]]+"  +  "+names[stop.opponents[1]]);
    }
    else {
        c.label(331,685,18,dim,"F  Attack     G  Special     H  Jump     R  Shield     T  Grab",false);
        c.label(949,685,18,dim,streaming ? "Stick or WASD to move     X or H for Clean Sweep" : "J  Attack     K  Special     L  Jump     U  Shield     I  Grab",false);
    }
}
}

#include "select.hpp"
#include "results.hpp"
#include <cassert>
#include <cstdio>

using namespace local_play;
using namespace local_play::art;
using Button=Canvas::Button;

int main() {
    ImGui::CreateContext();
    auto& io=ImGui::GetIO();
    io.IniFilename=nullptr;
    unsigned char* pixels;
    int width,height;
    io.Fonts->GetTexDataAsRGBA32(&pixels,&width,&height);
    for (float screen:{960.f,1280.f}) for (bool pad:{false,true}) {
        io.DisplaySize={screen,720};
        ImGui::NewFrame();
        auto* font=ImGui::GetFont();
        Canvas c{font,font};
        auto check=[&](int first,ImVec2 a,ImVec2 b) {
            const auto& vertices=c.d->VtxBuffer;
            assert(vertices.Size>first);
            for (int i=first;i<vertices.Size;++i) {
                auto p=vertices[i].pos;
                assert(std::isfinite(p.x) && std::isfinite(p.y));
                assert(p.x>=a.x-2 && p.x<=b.x+2 && p.y>=a.y-2 && p.y<=b.y+2);
            }
        };
        for (auto b:{Button::A,Button::B,Button::X,Button::Y,Button::Z,Button::L,Button::R,Button::Start}) {
            const float w=c.button_width(b,32);
            assert(w>20 && w<48);
            auto first=c.d->VtxBuffer.Size;
            c.button(b,640,360,32);
            check(first,c.pt(640-w/2,344),c.pt(640+w/2,376));
            first=c.d->VtxBuffer.Size;
            c.hint(b,"F",pad,640,360,"Confirm");
            check(first,c.pt(620,344),c.pt(782,376));
        }
        ImGui::EndFrame();
        for (bool result:{false,true}) {
            ImGui::NewFrame();
            Canvas prompts{font,font};
            View v;
            v.classic=Classic{7,Difficulty::easy,33811};
            v.inputs[0].pad=pad;
            v.panel.placed[0]=true;
            if (result) {
                v.panel.enter(Screen::victory);
                draw_results(prompts,v,true,1);
            } else draw_team_select(prompts,v,true);
            c.d=prompts.d;
            check(0,{0,0},io.DisplaySize);
            ImGui::EndFrame();
        }
        for (bool native:{false,true}) for (bool review:{false,true}) for (unsigned page:{0,1,2}) {
            ImGui::NewFrame();
            Canvas sheet{font,font};
            View v;
            v.seat=review?1:-1;
            v.inputs[review?1:0].pad=pad;
            v.setup.models=2;
            v.setup.draft={13,Difficulty::normal,42};
            v.setup.open=true;
            v.setup.reviewing=review;
            v.setup.draft=v.setup.defaults();
            v.setup.draft.difficulty=Difficulty::very_hard;
            v.setup.draft.finale=Finale::encore;
            v.classic=v.setup.draft;
            v.setup.page=page;
            v.setup.row=page==0?Setup::cpu_row:page==1?Setup::goals_row:Setup::enrage_row;
            if (native) rules_bar(sheet,v,true);
            const int first=sheet.d->VtxBuffer.Size;
            sheet.settings(v.setup,rules_preview(v.setup),!review,pad,native,review);
            c.d=sheet.d;
            if (native) check(first,sheet.pt(246,376),sheet.pt(1034,684));
            else check(first,{0,0},io.DisplaySize);
            ImGui::EndFrame();
        }
    }
    ImGui::DestroyContext();
    std::puts("PASS button and Rules vertices at 4:3 and 16:9, pad and keyboard");
}

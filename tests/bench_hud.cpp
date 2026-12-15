#include "play.hpp"
#include "cues.hpp"
#include "meadow.hpp"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <numeric>
#include <string>
#include <vector>

using namespace local_play;
using namespace local_play::art;

namespace local_play {
Latest<std::shared_ptr<const View>> frames;
Latest<Link> links;
RenderFrame render_frame() {
    auto frame=frames.read();
    return {frame,links.read(),frame->camera,frame->intro};
}
bool enabled() { return true; }
bool solo() { return false; }
bool team_select() { return true; }
}

void local_play::art::record_label(const std::string&, ImVec2, ImVec2, const ImDrawList&) {}

template<int W, int H>
static bool fake_decode(int id, int, std::vector<uint8_t>* bytes, int* width, int* height) {
    *width = W;
    *height = H;
    bytes->assign(size_t(W * H * 4), uint8_t(id + 17));
    return true;
}

static View base_view() {
    View v;
    v.classic = Classic{13, Difficulty::normal, 33811};
    v.total = 13;
    v.encounter = 4;
    v.cleared = 3;
    v.panel.fighter = {3, 0};
    v.inputs[0].pad = v.inputs[1].pad = true;
    v.damage[0] = 112;
    v.damage[1] = 64;
    v.upcoming = {1, "Dream Land", {14, 15}, 8};
    v.upcoming.captain = true;
    v.upcoming.twist = Twist::enrage;
    v.enraged = true;
    v.enrage_banner = true;
    v.itinerary.fill(v.upcoming);
    v.camera = {5.1446f, 1, 0, 19, 0, 1, -26, 0, 0, -231};
    v.portal.started = true;
    v.portal.holds[0].nearby = Choice::heal_a;
    v.portal.fighters[0] = {80, 11, 1};
    v.portal.fighters[1] = {-40, 11, 1};
    v.score.players[0] = {4, 428, 173};
    v.score.players[1] = {3, 390, 82};
    v.score.rounds = v.attempts = 4;
    v.rivals = RivalStocks{{2, 1}, 3};
    v.challenge = Challenge::sprint;
    v.meter = GoalProgress{true, "Both survived", false};
    v.link = {43, 92, 7, 12, 0, false};
    return v;
}

struct HudResult {
    double mean_us = 0, p95_us = 0, max_us = 0;
    int vtx = 0, idx = 0, cmds = 0;
};

static HudResult bench_screen(const char* name, const View& v, float w, float h, int iters = 250) {
    auto& io = ImGui::GetIO();
    io.DisplaySize = {w, h};
    io.DeltaTime = 1.0f / 60.0f;
    frames.publish(std::make_shared<const View>(v));
    links.publish(v.link);

    for (int i = 0; i < 20; ++i) {
        ImGui::NewFrame();
        draw(ImGui::GetFont(), ImGui::GetFont());
        ImGui::Render();
    }

    std::vector<double> samples;
    samples.reserve(size_t(iters));
    int vtx = 0, idx = 0, cmds = 0;
    for (int i = 0; i < iters; ++i) {
        const auto t0 = std::chrono::steady_clock::now();
        ImGui::NewFrame();
        draw(ImGui::GetFont(), ImGui::GetFont());
        ImGui::Render();
        const auto t1 = std::chrono::steady_clock::now();
        samples.push_back(std::chrono::duration<double, std::micro>(t1 - t0).count());
        if (i == iters - 1) {
            const auto* d = ImGui::GetDrawData();
            vtx = d->TotalVtxCount;
            idx = d->TotalIdxCount;
            for (auto* list : d->CmdLists) cmds += list->CmdBuffer.Size;
        }
    }
    std::sort(samples.begin(), samples.end());
    HudResult r;
    r.mean_us = std::accumulate(samples.begin(), samples.end(), 0.0) / double(samples.size());
    r.p95_us = samples[size_t(0.95 * double(samples.size() - 1))];
    r.max_us = samples.back();
    r.vtx = vtx;
    r.idx = idx;
    r.cmds = cmds;
    std::printf("HUD %-18s %4.0fx%-4.0f  mean=%6.1f  p95=%6.1f  max=%7.1f us | vtx=%5d  idx=%6d  cmds=%3d\n",
                name, w, h, r.mean_us, r.p95_us, r.max_us, r.vtx, r.idx, r.cmds);
    return r;
}

int main() {
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    auto& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.DisplaySize = {1280, 720};
    unsigned char* pixels = nullptr;
    int fw = 0, fh = 0;
    io.Fonts->GetTexDataAsRGBA32(&pixels, &fw, &fh);
    fighters.prepare(fake_decode<24, 24>, fake_decode<136, 188>);

    for (const auto [w, h] : std::vector<std::pair<float, float>>{{1280, 720}, {1920, 1080}}) {
        std::printf("\n=== Overlay CPU & Geometry Benchmark (%.0fx%.0f, 250 frames/screen) ===\n", w, h);
        double total_mean = 0;
        int screens = 0;
        auto run_one = [&](const char* name, const View& v) {
            total_mean += bench_screen(name, v, w, h).mean_us;
            ++screens;
        };

        {
            View v = base_view();
            v.panel.enter(Screen::fight);
            run_one("combat_hud", v);
        }
        {
            View v = base_view();
            v.panel.enter(Screen::lobby);
            v.setup.open = true;
            run_one("rules_sheet", v);
        }
        {
            View v = base_view();
            v.panel.enter(Screen::loading);
            v.walking = false;
            run_one("vs_card", v);
        }
        {
            View v = base_view();
            v.panel.enter(Screen::victory);
            v.classic->finale=Finale::boss;
            Run run(*v.classic);
            run.enable_survival();
            for (unsigned i=1;i<=v.total;++i) {
                run.finish(run.id(),{Player::a,5},{Player::b,8});
                if (i<v.total) for (auto p:{Player::a,Player::b}) run.confirm(run.id(),run.ballot(),p,Choice::save);
            }
            v.encounter=v.cleared=v.attempts=v.score.rounds=v.total;
            v.upcoming=run.upcoming();
            v.awards.emplace(0);
            v.awards->update(run,v.panel.fighter);
            run_one("results_board", v);
        }
        {
            View v = base_view();
            v.panel.enter(Screen::fight);
            v.walking = true;
            v.guide.open = true;
            v.guide.fight = 5;
            run_one("route_map", v);
        }
        {
            View v = base_view();
            v.panel.enter(Screen::fight);
            v.walking = true;
            v.portal.rush = TargetRush{{1, 3}, TargetRush::courses[0]};
            v.portal.rush->broken = 2;
            v.classic->mode=Mode::roguelike;
            v.classic->launch=Launch::party;
            v.classic->friendly_fire=false;
            v.journey.inventory.owned=(1u<<unsigned(Good::glass))|(1u<<unsigned(Good::titan));
            v.journey.inventory.next_tonic=Tonic::giant;
            run_one("sanctuary_walk", v);
        }
        {
            View v = base_view();
            v.panel.enter(Screen::rest);
            for (auto look:{Sky::starlight,Sky::eclipse,Sky::golden_zenith}) {
                v.sky.look=look;
                run_one(v.sky.name(),v);
            }
        }
        {
            View v = base_view();
            v.panel.enter(Screen::lobby);
            run_one("select_grid", v);
        }
        {
            View v = base_view();
            v.panel.enter(Screen::decision);
            v.classic->mode = Mode::roguelike;
            v.journey.pending = Decision::shop;
            v.journey.markets[v.encounter].shop[0] = {Good::bond, 5};
            v.journey.markets[v.encounter].shop[1] = {Good::heart, 2};
            run_one("roguelike_market", v);
        }
        std::printf("AVG across %d screens (%.0fx%.0f): %.1f us/frame\n", screens, w, h, total_mean / double(screens));
    }

    ImGui::DestroyContext();
    return 0;
}

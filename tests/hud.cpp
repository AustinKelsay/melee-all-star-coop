#include "play.hpp"
#include "cues.hpp"
#include "meadow.hpp"
#include "roster_prompt.hpp"
#include "rules_text.hpp"
#include <cassert>
using namespace local_play;
using namespace local_play::art;

namespace local_play {
View frame;
RenderFrame render_frame() {
    return {std::make_shared<const View>(frame),frame.link,frame.camera,frame.intro};
}
bool enabled() { return true; }
static bool solo_run=false;
bool solo() { return solo_run; }
bool team_select() { return !frame.true_solo(); }
}

static std::string labels;
struct LabelBounds { std::string text; ImVec2 pos,end; };
static std::vector<LabelBounds> bounds;
static bool check_spacing=false;
void local_play::art::record_label(const std::string& text,ImVec2 pos,ImVec2 extent,const ImDrawList& list) {
    if (text.empty()) return;
    const auto a=list.GetClipRectMin(), b=list.GetClipRectMax();
    assert(pos.x>=a.x-1 && pos.y>=a.y-1);
    assert(pos.x+extent.x<=b.x+1 && pos.y+extent.y<=b.y+1);
    if (check_spacing) {
        const ImVec2 end{pos.x+extent.x,pos.y+extent.y};
        if (text.find("TEAM POWER")==0) {
            const auto size=ImGui::GetIO().DisplaySize;
            const auto scale=std::min(size.x/1280,size.y/720);
            assert(end.y<size.y/2+(216-360)*scale); // Top of all four portrait plates.
        }
        for (const auto& b:bounds) {
            // Intentional offset shadows on the VS stage, fork and results headlines.
            if (b.text==text && (text==frame.upcoming.name || text=="Team victory" || text=="Victory" ||
                                 text=="Choose your path" || text=="Run over" || text=="Continue?")) continue;
            if (pos.x>=b.end.x || pos.y>=b.end.y || end.x<=b.pos.x || end.y<=b.pos.y) continue;
            std::fprintf(stderr,"Overlapping labels: %s and %s (%.1f,%.1f) (%.1f,%.1f)\n",
                         b.text.c_str(),text.c_str(),b.pos.x,b.pos.y,pos.x,pos.y);
            assert(false);
        }
        bounds.push_back({text,pos,end});
    }
    labels+=text+'\n';
}
static bool has(const std::string& text) { return labels.find(text)!=std::string::npos; }

static View sample(unsigned length=13) {
    View v;
    v.classic=Classic{length,Difficulty::normal,33811};
    v.total=length;
    v.encounter=3;
    v.cleared=2;
    v.panel.fighter={3,0};
    v.inputs[0].pad=v.inputs[1].pad=true;
    v.damage[0]=112;
    v.damage[1]=64;
    v.upcoming={1,"Dream Land",{14,15},8};
    v.upcoming.captain=true;
    v.itinerary.fill(v.upcoming);
    v.camera={5.1446f,1,0,19,0,1,-26,0,0,-231};
    v.portal.started=true;
    v.portal.holds[0].nearby=Choice::heal_a;
    v.portal.fighters[0]={80,11,1};
    v.score.players[0]={4,428,173};
    v.score.players[1]={3,390,82};
    v.score.rounds=v.attempts=4;
    return v;
}

static unsigned draws=0,icon_count=0,face_count=0,reads=0;
template<int W,int H>
static bool decode(int id,int costume,std::vector<uint8_t>* bytes,int* width,int* height) {
    assert(id>=0 && id<26 && costume==0);
    ++reads;
    *width=W;
    *height=H;
    bytes->assign(W*H*4,uint8_t(id));
    return true;
}
static int render(float dt=.016f,bool empty=false) {
    auto& io=ImGui::GetIO();
    io.DeltaTime=dt;
    ImGui::NewFrame();
    labels.clear();
    bounds.clear();
    draw(ImGui::GetFont(),ImGui::GetFont());
    ImGui::Render();
    const auto* data=ImGui::GetDrawData();
    assert(empty ? !data->TotalVtxCount : data->TotalVtxCount>100);
    ++draws;
    icon_count=face_count=0;
    for (auto* list:data->CmdLists) {
        const auto size=io.DisplaySize;
        for (const auto& cmd:list->CmdBuffer) {
            if (auto* tex=cmd.TexRef._TexData; tex && tex!=io.Fonts->TexRef._TexData) {
                assert(tex->RefCount==1 && cmd.ElemCount%6==0);
                if (tex->Width==24 && tex->Height==24) icon_count+=cmd.ElemCount/6;
                else {
                    assert(tex->Width==136 && tex->Height==188);
                    face_count+=cmd.ElemCount/6;
                }
            }
            auto r=cmd.ClipRect;
            assert(r.x>=0 && r.y>=0 && r.x<r.z && r.y<r.w && r.z<=size.x && r.w<=size.y);
            assert(cmd.IdxOffset+cmd.ElemCount<=unsigned(list->IdxBuffer.Size));
            for (unsigned i=0;i<cmd.ElemCount;++i) {
                const auto index=cmd.VtxOffset+list->IdxBuffer[cmd.IdxOffset+i];
                assert(index<unsigned(list->VtxBuffer.Size));
                const auto& vertex=list->VtxBuffer[index];
                const auto p=vertex.pos;
                assert(std::isfinite(p.x) && std::isfinite(p.y));
                assert(std::isfinite(vertex.uv.x) && std::isfinite(vertex.uv.y));
                // Clipped decorations extend beyond the canvas (sun, sweep,
                // field rings). Text and the HUD stay inside the viewport.
                const float bleed=210*std::min(size.x/1280,size.y/720);
                assert(p.x>=-bleed && p.x<=size.x+bleed && p.y>=-bleed && p.y<=size.y+bleed);
            }
        }
    }
    return data->TotalVtxCount;
}

static void feedback() {
    frame=sample();
    render();
    expect_cues({});
    ++frame.panel.fighter[0];
    render();
    expect_cues({room_audio::cursor});
    render();
    expect_cues({});
    frame.panel.enter(Screen::fight);
    frame.walking=true;
    frame.portal.rush=TargetRush{{1,3},TargetRush::courses[0]};
    render();
    frame.portal.rush->broken=2;
    render();
    expect_cues({room_audio::target2,room_audio::target1});
    frame.portal.votes.fill(Choice::heal_a);
    frame.portal.rush->broken=5;
    frame.portal.rush->cleared=true;
    render();
    expect_cues({room_audio::heal,room_audio::target5,room_audio::target4,room_audio::rush_clear});
    render();
    expect_cues({});
}

static bool color_drawn(ImU32 color) {
    for (auto* list:ImGui::GetDrawData()->CmdLists)
        for (auto& vertex:list->VtxBuffer) if (vertex.col==color) return true;
    return false;
}

static void fog(unsigned length,Mode mode) {
    frame=sample(length);
    auto& v=frame;
    v.classic->mode=mode;
    v.panel.enter(Screen::fight);
    v.walking=true;
    const unsigned next=v.encounter+1;
    const unsigned first_hidden=next+v.classic->fog_window();
    v.guide.open=true;
    v.guide.fight=first_hidden-1;
    render();
    assert(has("Dream Land") && icon_count>=2 && !face_count);
    v.guide.fight=first_hidden;
    v.guide.open=false;
    const int rail=render();
    const auto rail_labels=labels;
    v.guide.open=true;
    const int before=render();
    const auto original=labels;
    assert(has("FOG OF WAR") && !icon_count && !face_count);
    for (unsigned n=first_hidden;n<=length;++n) {
        Encounter secret{1,"SECRET STAGE",{3,0},9};
        secret.theme="SECRET THEME";
        secret.twist=Twist::metal;
        secret.challenge=Challenge::sprint;
        v.itinerary[n-1]=v.journey.alternative[n-1]=secret;
    }
    assert(render()==before && original==labels);
    for (unsigned n=first_hidden;n<=length;++n) {
        v.guide.fight=n;
        render();
        assert(!icon_count && !face_count);
        assert(has(hidden_route_title(*v.classic,n,next)));
        assert(!has("SECRET") && !has(names[3]) && !has(names[0]));
    }
    assert(has("FINALE"));
    v.guide.open=false;
    assert(render()==rail && labels==rail_labels);
    assert(!has("SECRET") && !has(names[3]) && !has(names[0]));
}

static void sanctuary() {
    frame=sample();
    auto& v=frame;
    v.panel.enter(Screen::fight);
    v.walking=true;
    v.upcoming.opponents={3,0};
    const auto defeated=trophy_order(v);
    assert(defeated.size()==2 && defeated[0]==14 && defeated[1]==15);
    const int lit=render();
    assert(has("DEFEATED") && icon_count==4 && !face_count);
    assert(has("Dream Land") && labels.find("Dream Land")==labels.rfind("Dream Land"));
    assert(has("NEXT FIGHT") && has("SHARED HEART") && has("or crouch") && has("A\n"));
    assert(color_drawn(IM_COL32(239,45,91,255)));
    v.portal.holds[1].nearby=Choice::heal_a;
    v.inputs[1].pad=false;
    render();
    assert(has("J\n") && has("A\n"));
    v.portal.holds[1]={};
    v.inputs[1].pad=true;
    v.portal.votes={Choice::heal_a,Choice::heal_b};
    render();
    assert(has("RESETS VOTES") && !has("NEXT FIGHT"));
    v.portal.votes.fill(Choice::heal_b);
    v.opening=Carryover{{112,0},0};
    render();
    assert(has("UNDO") && !has("or crouch"));
    v.portal.votes={};
    v.opening.reset();
    v.hearts=0;
    assert(render()<lit && !has("or crouch") && has("TO PORTAL"));
    assert(!color_drawn(IM_COL32(239,45,91,255)));
    v.hearts=1;
    v.upcoming.captain=false;
    v.upcoming.finale=Finale::boss;
    render();
    assert(has("BOSS DUO") && has(names[3]) && has(names[0]));
    v.upcoming.finale=Finale::elite;
    v.upcoming.twist=Twist::giant;
    render();
    assert(has(v.upcoming.twist_label()));
    for (auto course:TargetRush::courses) {
        v.portal.rush=TargetRush{{1,3},course};
        auto& rush=*v.portal.rush;
        rush.frame=100;
        render();
        assert(has("BONUS STAGE") && has("TARGET RUSH!"));
        rush.broken=1;
        rush.start_frame=rush.broken_frame[0]=100;
        rush.frame=940;
        render();
        assert(!has("BONUS STAGE") && has("1 / 5") && has("1.0s"));
        rush.broken=5;
        rush.broken_frame.fill(938);
        rush.cleared=true;
        render();
        assert(has("TARGET RUSH CLEAR!"));
    }
    v.portal.rush->cleared=false;
    v.portal.rush->expired=true;
    v.portal.rush->broken=4;
    v.portal.rush->frame=1010;
    render();
    assert(has("TARGET RUSH ENDED"));
    v.portal.rush.reset();
    for (float tx:{-90.f,52.f}) {
        v.camera.tx=tx;
        render();
        assert(!has("NEXT FIGHT") && has("P1 EXIT"));
    }
    v.camera={};
    render();
    assert(!has("NEXT FIGHT") && !has("or crouch"));
}

static void transitions() {
    frame=sample();
    auto& v=frame;
    v.panel.enter(Screen::loading);
    render();
    assert(icon_count==4 && face_count==4);
    assert(has("VS") && has("CAPTAIN") && has("112%") && has("Dream Land"));
    assert(!has("TEAM POWER"));
    assert(color_drawn(cobalt) && color_drawn(ink));
    const int sweep=render(.07f);
    assert(render(.08f)<sweep);
    v.intro=true;
    render(.016f,true);
    v.intro=false;
    v.panel.enter(Screen::fight);
    v.rivals=RivalStocks{{2,1},3};
    v.challenge=Challenge::sprint;
    v.enrage_banner=true;
    render();
    assert(icon_count==2 && !face_count);
    assert(has("ENRAGED") && !has("VS"));
    const auto loaded=reads;
    v.upcoming.captain=false;
    v.upcoming.opponents={19,18};
    for (auto twist:{Twist::tiny_swarm,Twist::enrage,Twist::none}) {
        v.upcoming.twist=twist;
        v.upcoming.finale=twist==Twist::none ? Finale::boss : Finale::elite;
        v.rivals=RivalStocks::read(v.upcoming,false,1,0);
        render();
        assert(icon_count==2 && !face_count && has("OUT") && loaded==reads);
    }
    v.game_over=true;
    render(.016f,true);
    v.game_over=false;
    v.walking=true;
    v.panel.enter(Screen::loading);
    render();
    assert(has("Sanctuary") && !has("VS"));
    v.revote=true;
    render();
    constexpr auto flash=IM_COL32(255,215,56,209);
    assert(has("VOTES SPLIT") && !color_drawn(flash));
    v.walking=v.revote=false;
    ++v.departures;
    render();
    assert(color_drawn(flash) && has("VS"));
    const int fading=render(.16f);
    assert(render(.07f)<fading);
    v.panel.enter(Screen::defeat);
    v.can_continue=true;
    v.continues=1;
    render();
    assert(icon_count==2 && !face_count);
    assert(has("Continue?") && has("RETRY FIGHT") && has("A\n"));
    assert(color_drawn(port_color(0)) && color_drawn(port_color(1)));
    render(.22f);
    v.panel.enter(Screen::victory);
    v.can_continue=false;
    render();
    assert(has("Team victory"));
    v.review.rows.push_back({1,{14,15},Challenge::sprint,nullptr,1,true,true,1,Choice::heal_a});
    v.recap.open=true;
    v.recap.fight=1;
    render();
    assert(icon_count==2 && !face_count);
    assert(has("RUN RECAP") && has("Heal P1"));
    v.recap.open=false;
    v.panel.enter(Screen::interrupted);
    render();
    assert(has("NO CONTEST"));
}

static void branches() {
    frame=sample();
    auto& v=frame;
    v.panel.enter(Screen::decision);
    v.classic->mode=Mode::adventure;
    v.journey.pending=Decision::fork;
    v.upcoming.path=Path::cache;
    auto& other=v.journey.alternative[v.encounter];
    other=v.upcoming;
    other.path=Path::trial;
    render();
    assert(has("Choose your path") && icon_count==4);
    v.classic->mode=Mode::roguelike;
    render();
    assert(icon_count==4);
    v.journey.pending=Decision::shop;
    auto& market=v.journey.markets[v.encounter];
    market.shop[0]={Good::bond,5};
    market.shop[1]={Good::heart,2};
    market.shop[2]={Good::crest,4};
    render();
    assert(has("Team shop") && has("Shared Heart"));
    v.pack.open=true;
    render();
    assert(has("Team upgrades") && !has("LIVE BUILD"));
}

static void adventure_fork() {
    check_spacing=true;
    for (auto goals:{Goals::classic,Goals::off}) {
        frame=sample(7);
        auto& v=frame;
        v.classic->mode=Mode::adventure;
        v.classic->goals=goals;
        const Run run(*v.classic);
        v.encounter=v.cleared=5;
        v.panel.enter(Screen::decision);
        v.journey=run.journey();
        v.journey.pending=Decision::fork;
        std::copy(run.itinerary().begin(),run.itinerary().end(),v.itinerary.begin());
        v.upcoming=v.itinerary[5];
        const auto gauntlet=v.journey.alternative[5];
        render();
        assert(has("SHRINE") && has("Fully heal both players now") && has("112% to 0%"));
        assert(has("GAUNTLET") && has("DOUBLE STAKES") && has("2-STOCK CAPTAIN"));
        assert(has(offer_text(gauntlet)) && has(goals==Goals::off ? "+3 HEARTS" : "GOAL +1 MORE"));
        v.pack.open=true;
        v.pack.fight=6;
        render();
        assert(has("SHRINE") && has("BOTH AT 0% NOW") && has("GAUNTLET") && has(offer_text(gauntlet)));
        v.pack={};
        v.panel.enter(Screen::rest);
        render();
        assert(has("SHRINE") && has("BOTH AT 0%"));
        v.panel.enter(Screen::fight);
        v.walking=true;
        render();
        assert(has("SHRINE"));
        v.upcoming=gauntlet;
        render();
        assert(has("GAUNTLET") && has(goals==Goals::off ? "+3 HEARTS" : "+2 HEARTS"));
        if (goals!=Goals::off) assert(has("GOAL +1"));
        v.encounter=v.cleared=6;
        v.itinerary[5]=gauntlet;
        v.upcoming=v.itinerary[6];
        v.challenge=gauntlet.challenge;
        v.prize=gauntlet.prize_on_win(false);
        render();
        assert(has(goals==Goals::off ? "Gauntlet cleared" : "Stay Close missed"));
        assert(has(goals==Goals::off ? "+3 HEARTS" : "WIN +2 HEARTS"));
    }
    check_spacing=false;
}

static void sanctuary_skies() {
    check_spacing=true;
    frame=sample();
    frame.panel.enter(Screen::rest);
    std::array<int,Sky::count> vertices{};
    for (int i=0;i<Sky::count;++i) {
        frame.sky.look=Sky::Look(i);
        vertices[i]=render();
        assert(has("SANCTUARY"));
        if (i==Sky::meteor) assert(color_drawn(IM_COL32(210,255,255,255)));
        if (i==Sky::eclipse) assert(color_drawn(IM_COL32(255,236,178,255)));
        if (i==Sky::golden_zenith) assert(color_drawn(IM_COL32(255,249,203,255)));
        for (int j=0;j<i;++j) assert(vertices[i]!=vertices[j]);
    }
    frame.panel.enter(Screen::fight);
    frame.walking=true;
    for (auto look:{Sky::eclipse,Sky::golden_zenith,Sky::meteor}) {
        frame.sky.look=look;
        render();
        assert(has("SHARED HEART"));
        frame.guide.open=true;
        render();
        assert(has("Defeated teams"));
        frame.guide.open=false;
    }
    check_spacing=false;
}

static void trophy_room() {
    check_spacing=true;
    frame=sample();
    auto& v=frame;
    v.gallery.open=true;
    v.awards.emplace(0);
    render();
    assert(has("Sky    /    Starlight") && has("Aurora  ·  Teamwork") && has("Sunrise  ·  First clear"));
    assert(has("Eclipse  ·  Clear Boss Duo") && has("Golden Zenith  ·  Clean Sweep or clear with 5 fighters"));
    v.awards.emplace(511,1u|(1u<<25));
    render();
    assert(has("6 of 9 medals") && has("3 of 3 finales"));
    v.awards.emplace(4095,1u|(1u<<25));
    v.sky.look=Sky::golden_zenith;
    render();
    assert(has("Sky    /    Golden Zenith") && !has("Clear Boss Duo"));
    assert(has("9 of 9 medals") && has("Boss Slayer") && has("CLEAR WALL") && has("2 / 26"));
    v.gallery.wall=true;
    render();
    assert(has("2 / 26 FIGHTERS CLEARED") && has("MEDALS & FINALES"));
    assert(has("Falcon") && has("Ganondorf") && has("Mr. G&W") && icon_count==26);
    v.awards.emplace(511,Awards::all_fighters);
    render();
    assert(has("26 / 26 FIGHTERS CLEARED") && has("WALL COMPLETE") && icon_count==26);
    v.awards.reset();
    v.seat=1;
    v.gallery.owner=1;
    v.inputs[1].pad=false;
    v.game_select=v.roster_visible=true;
    for (bool wall:{false,true}) {
        v.gallery.wall=wall;
        render();
        assert(has("Preview") && !has("WALL COMPLETE") && icon_count==(wall?26u:0u));
        v.awards.emplace(512|1024,4);
        for (auto mode:{Mode::adventure,Mode::roguelike}) {
            v.classic->mode=mode;
            render();
            assert(!has("Preview") && has(wall?"1 / 26 FIGHTERS CLEARED":"2 of 9 medals"));
            if (!wall) assert(has("Trailblazer") && has("Buildcraft") && has("0 of 3 finales"));
        }
        v.awards.reset();
    }
    check_spacing=false;
}

static void result_badges() {
    check_spacing=true;
    frame=sample(7);
    auto& v=frame;
    v.classic->finale=Finale::boss;
    v.classic->goals=Goals::off;
    Run run(*v.classic);
    run.enable_survival();
    for (unsigned i=1;i<=7;++i) {
        run.finish(run.id(),{Player::a,5},{Player::b,10});
        if (i<7) for (auto p:{Player::a,Player::b}) run.confirm(run.id(),run.ballot(),p,Choice::save);
    }
    v.awards.emplace(0);
    v.awards->update(run,v.panel.fighter,false);
    v.panel.enter(Screen::victory);
    v.upcoming=run.upcoming();
    v.encounter=v.cleared=v.total;
    v.hearts=3;
    v.review.continues=1;
    v.attempts=v.score.rounds=8;
    v.score.finale.tries=2;
    v.score.finale.last={{0,0},4};
    for (bool pad:{true,false}) {
        v.inputs[0].pad=v.inputs[1].pad=pad;
        render(.25f);
        assert(has("KO Leader") && has("Damage Engine") && has("P2  Untouchable"));
        assert(has("Heart Saver") && has("Clutch Survivor") && has("NEW CLEAR") && has("First clear"));
        assert(has("NEW CLEAR  ·  Mr. Game & Watch & Captain Falcon"));
        assert(has("NEW MEDALS  ·  First clear + Clean Sweep") && has("NEW FINALE  ·  Boss Duo"));
        for (const auto* name:{"Sunrise","Eclipse","Golden Zenith"})
            assert(has(std::string("NEW SKY  ·  ")+name));
        assert(has("Character select") && has("Run recap") && has("NEW RUN"));
    }
    v.classic->mode=Mode::roguelike;
    v.journey.inventory.owned=(1u<<24)-1;
    v.score.players[0].deaths=17;
    v.score.players[0].taken=123456.75;
    v.panel.locked[1]=true;
    render();
    assert(has("TEAM STATS") && has("DEATHS") && has("123457%") && has("READY"));
    assert(has("24 UPGRADES") && has("4 CURSED") && has("Crimson Pact") && has("Overdrive"));
    assert(has("KO Leader") && has("NEW SKY"));
    v.panel.locked[1]=false;
    v.classic->mode=Mode::classic;
    v.journey.inventory={};
    for (unsigned owned:{2u,2u|Awards::clear_bit(Finale::boss)}) {
        v.awards.emplace(owned);
        v.awards->update(run,v.panel.fighter,false);
        render();
        assert(has("NEW SKY  ·  Golden Zenith") && !has("NEW SKY  ·  Sunrise"));
        assert(has("NEW SKY  ·  Eclipse")==!(owned&Awards::clear_bit(Finale::boss)));
        assert(has("Character select") && has("Run recap"));
    }
    v.awards.reset();
    v.panel.enter(Screen::defeat);
    v.panel.locked[0]=true;
    v.score.players[1].kos=v.score.players[0].kos;
    render();
    assert(has("Run over") && has("Co-MVPs") && has("Damage Engine") && !has("Heart Saver"));
    v.can_continue=true;
    render(.25f);
    assert(has("Continue?") && has("Co-MVPs") && has("RETRY FIGHT"));
    ++v.attempts;
    render();
    assert(has("Stats unavailable") && !has("Co-MVPs") && !has("Untouchable"));
    check_spacing=false;
}

static void sanctuary_strip() {
    check_spacing=true;
    frame=sample(25);
    auto& v=frame;
    v.panel.enter(Screen::fight);
    v.walking=true;
    render();
    assert(!has("RELIC") && !has("ARMED") && !has("TEAM ATTACK") && !has("LAUNCH"));
    v.classic->friendly_fire=false;
    render();
    assert(has("TEAM ATTACK OFF") && !has("LAUNCH"));
    v.classic->launch=Launch::spicy;
    render();
    assert(has("TEAM ATTACK OFF") && has("LAUNCH 1.25x"));
    v.classic->friendly_fire=true;
    v.classic->launch=Launch::party;
    render();
    assert(has("LAUNCH 1.5x") && !has("TEAM ATTACK"));
    v.classic->launch=Launch::standard;
    v.classic->mode=Mode::roguelike;
    auto& bag=v.journey.inventory;
    bag.next_tonic=Tonic::metal;
    render();
    assert(has("METAL TONIC ARMED") && !has("RELIC"));
    bag.next_tonic=Tonic::none;
    bag.owned=1u<<unsigned(Good::glass);
    render();
    assert(has("1 RELIC") && !has("ARMED"));
    bag.owned|=1u<<unsigned(Good::titan);
    bag.next_tonic=Tonic::giant;
    render();
    assert(has("2 RELICS  ·  JUGGERNAUT  ·  GIANT BREW ARMED"));
    for (auto item:upgrades) bag.owned|=1u<<unsigned(item);
    bag.next_tonic=Tonic::none;
    render();
    assert(has("LAST STAND") && has("BLOOD RUSH") && has("GOLDEN AGE"));
    v.hearts=3;
    v.portal.votes.fill(Choice::heal_a);
    v.opening=Carryover{{0,29},2};
    render();
    assert(!has("LAST STAND") && !has("BLOOD RUSH") && has("GOLDEN AGE"));
    v.opening.reset();
    v.portal.votes={};
    v.portal.rush=TargetRush{{1,3},TargetRush::courses[0]};
    bag.next_tonic=Tonic::metal;
    v.classic->friendly_fire=false;
    v.classic->launch=Launch::party;
    v.upcoming.challenge=Challenge::sprint;
    for (unsigned count:{0,3,5}) {
        v.portal.rush->broken=count;
        v.portal.rush->cleared=count==5;
        render();
        assert(has("24 RELICS") && has("JUGGERNAUT") && has("METAL TONIC ARMED"));
        assert(has("TEAM ATTACK OFF") && has("LAUNCH 1.5x") && has("NEXT FIGHT") && has("SHARED HEART"));
        assert(has(v.rush_label()));
    }
    v.guide.open=v.guide.team=true;
    render();
    assert(!has("ARMED") && !has("TEAM ATTACK OFF"));
    check_spacing=false;
}

static void fight_callouts() {
    check_spacing=true;
    frame=sample();
    auto& v=frame;
    v.native=true;
    auto& fight=v.upcoming;
    fight.captain=false;
    fight.challenge=v.challenge=Challenge::sprint;
    auto check=[&](const std::string& caption) {
        v.panel.enter(Screen::loading);
        render();
        v.panel.enter(Screen::fight);
        v.intro=true;
        render(3,true);
        v.intro=false;
        const int baseline=render();
        assert(!has(caption));
        assert(render(.5f)>baseline && has(caption));
        assert(render(1.8f)>baseline && has(caption)); // Fading at 2.3 s.
        assert(render(.7f)==baseline && !has(caption));
    };
    for (auto twist:{Twist::blitz,Twist::hyper,Twist::giant,Twist::metal,Twist::tiny_swarm,
                    Twist::item_scramble,Twist::enrage}) {
        fight.twist=twist;
        if (twist==Twist::tiny_swarm || twist==Twist::enrage) v.rivals=RivalStocks{{2,2},4};
        else v.rivals.reset();
        check(std::string(fight.twist_label())+"  ·  "+
              (twist==Twist::blitz?"START AT +60%":twist==Twist::hyper?"1.35x ATK   /   0.80x DEF":""));
    }
    fight.twist=Twist::none;
    fight.finale=Finale::boss;
    fight.theme="Royal Guard";
    v.rivals=RivalStocks{{2,2},4};
    check("BOSS DUO  ·  2 STOCKS EACH");
    fight.finale=Finale::elite;
    fight.theme=nullptr;
    fight.captain=true;
    check("CAPTAIN  ·  ");
    v.classic->mode=Mode::adventure;
    fight.path=Path::gauntlet;
    v.rivals=RivalStocks{{2,1},3};
    check("DOUBLE STAKES  ·  WIN FOR +2 HEARTS");
    fight.twist=Twist::enrage;
    check(std::string(fight.twist_label())+"  ·  DOUBLE STAKES  ·  WIN FOR +2 HEARTS");
    fight.twist=Twist::none;
    fight.challenge=v.challenge=Challenge::none;
    check("DOUBLE STAKES  ·  WIN FOR +3 HEARTS");
    v.classic->mode=Mode::classic;
    fight.path=Path::plain;
    fight.challenge=v.challenge=Challenge::sprint;
    v.encounter=v.total;
    check("ENCORE FINALE");
    fight.captain=false;
    fight.finale=Finale::boss;
    check("BOSS DUO FINALE");
    fight.finale=Finale::encore;
    check("ENCORE FINALE");
    v.rivals.reset();
    fight.finale=Finale::elite;
    --v.encounter;
    ++v.attempts;
    const int plain=render();
    assert(render(.5f)==plain);
    // Walking and combat share Screen::fight. A new attempt can also
    // arrive without an intervening loading frame on a slow renderer.
    v.walking=true;
    fight.twist=Twist::blitz;
    render(3);
    assert(!has("START AT +60%"));
    v.walking=false;
    render();
    render(.5f);
    assert(has("START AT +60%"));
    render(2);
    assert(!has("START AT +60%"));
    ++v.attempts;
    render();
    render(.5f);
    assert(has("START AT +60%"));
    using T=coop_probe::PartnerTactic;
    fight.twist=Twist::enrage;
    v.enrage_banner=true;
    v.rivals=RivalStocks{{2,1},3};
    for (const auto& [tactic,label]:std::array<std::pair<T,const char*>,4>{{
            {T::Split,"SPLIT LANES"}, {T::Focus,"FOCUS TARGET"},
            {T::Protect,"PROTECT P1"}, {T::Safe,"PLAY SAFE"}}}) {
        v.partner_banner=tactic;
        render();
        assert(has(std::string("PARTNER: ")+label) && has("RIVAL ENRAGED!") && has("PRO SPEEDS UP"));
    }
    v.partner_banner.reset();
    render();
    assert(!has("PARTNER: "));
    v.game_over=true;
    render(.016f,true);
    check_spacing=false;
}

static void browse_rules() {
    check_spacing=true;
    frame=sample();
    frame.panel.enter(Screen::lobby);
    auto& setup=frame.setup;
    setup.models=2;
    setup.bosses=true;
    setup.draft=*frame.classic;
    setup.draft=setup.defaults();
    setup.open=setup.reviewing=frame.from_launcher=true;
    setup.preset=Setup::Preset::bossrush;
    setup.row=Setup::preset_row;
    setup.draft=setup.defaults();
    frame.rules_summary=rules_preview(setup);
    render();
    assert(has("Boss Rush"));
    setup.preset=Setup::Preset::allstar;
    setup.draft=setup.defaults();
    setup.draft.finale=Finale::encore;
    frame.rules_summary=rules_preview(setup);
    for (bool pad:{false,true}) {
        frame.inputs[0].pad=pad;
        frame.game_select=frame.roster_visible=pad;
        for (unsigned page=0;page<3;++page) {
            setup.page=page;
            const auto list=setup.layout(false);
            for (unsigned i=0;i<=list.count;++i) {
                setup.row=i ? list.fields[i-1] : unsigned(Setup::preset_row);
                render();
                assert(has(rule_name(setup.row)) && has(rule_value(setup,setup.row)));
                if (setup.row==Setup::finale_row) assert(has("Encore"));
                if (setup.row==Setup::cpu_row) assert(has("RL Bosses") || has("RL\nBosses"));
                assert(has("Back") && !has("Apply") && has("Edit in Launcher"));
            }
        }
    }
    setup.page=1;
    setup.row=Setup::boss_mode_row;
    for (auto mode:{BossMode::off,BossMode::bosses,BossMode::all}) {
        setup.draft.boss_mode=mode;
        render();
        assert(has(mode==BossMode::off ? "regular" : mode==BossMode::all ? "All Eligible" : "Bosses Only"));
    }
    setup.row=Setup::pro_speed_row;
    for (auto speed:{ProSpeed::standard,ProSpeed::chill,ProSpeed::fast}) {
        setup.draft.pro_speed=speed;
        render();
        assert(has(speed==ProSpeed::chill ? "26f-22f" : speed==ProSpeed::fast ? "20f-18f" : "22f-18f"));
    }
    setup.row=Setup::friendly_fire_row;
    setup.draft.friendly_fire=true;
    render();
    assert(has("Guard") && has("recovering"));
    solo_run=setup.pro_partner=true;
    setup.row=Setup::partner_row;
    render();
    assert(has("Partner Fighter") && has("Split") && has("Focus") && has("Protect") && has("Safe"));
    solo_run=false;
    check_spacing=false;
}

static void event_matches() {
    check_spacing=true;
    frame=sample();
    auto& v=frame;
    v.panel.enter(Screen::lobby);
    auto& setup=v.setup;
    setup.models=2;
    setup.draft=*v.classic;
    setup.draft=setup.defaults();
    setup.draft.stages=StagePool::chaos;
    v.classic=setup.draft;
    setup.open=true;
    v.rules_summary=rules_preview(setup);
    for (bool native:{false,true}) {
        v.game_select=v.roster_visible=native;
        setup.page=0;
        setup.row=Setup::stages_row;
        render();
        assert(has("Classic Chaos") && (has("Final Destination") || has("Final\nDestination")));
        setup.page=1;
        setup.row=Setup::friendly_fire_row;
        setup.draft.friendly_fire=false;
        setup.draft.launch=Launch::party;
        render();
        assert(has("Team Attack") && has("Off") && has("teammates"));
        setup.row=Setup::launch_row;
        render();
        assert(has("Launch Ratio") && has("Launch Party 1.5x") && has("knockback"));
        setup.page=2;
        for (unsigned row=Setup::giant_row;row<=Setup::hyper_row;++row) {
            setup.row=row;
            render();
            assert(has("WHAT THIS DOES") && has(rule_name(row)));
            // Moving down scrolls a single column. Distant options stay out of view.
            if (row==Setup::giant_row) assert(!has("Hyper Brawl"));
            if (row==Setup::hyper_row) assert(!has("Giant Fighters"));
            if (row==Setup::blitz_row) assert(has("60%"));
            if (row==Setup::hyper_row) assert(has("35%"));
        }
    }
    frame=sample();
    v.panel.enter(Screen::loading);
    v.upcoming={14,"Hyrule Temple",{2,20}};
    v.damage[0]=0;
    v.damage[1]=20;
    v.hearts=2;
    v.classic->mode=Mode::roguelike;
    v.journey.inventory.owned=1u<<unsigned(Good::berserk);
    for (auto twist:{Twist::blitz,Twist::hyper}) {
        v.upcoming.twist=twist;
        render();
        assert(has(v.upcoming.twist_label()) && has(v.upcoming.twist_detail()));
        if (twist==Twist::blitz) assert(has("60%") && has("80%") && has("Clutch Fang ON"));
        else assert(has("Clutch Fang OFF"));
    }
    check_spacing=false;
}

static void shop_choices() {
    check_spacing=true;
    frame=sample();
    auto& v=frame;
    v.classic->mode=Mode::roguelike;
    v.panel.enter(Screen::decision,1);
    v.journey.pending=Decision::shop;
    auto& stop=v.journey.markets[v.encounter];
    auto& bag=v.journey.inventory;
    stop.shop={{{Good::berserk,4},{Good::bounty,4},{Good::titan,5}}};
    for (auto item:{Good::leech,Good::purse,Good::wind,Good::glass}) bag.owned|=1u<<unsigned(item);
    bag.coins=bag.earned=5;
    for (bool pad:{false,true}) for (unsigned i=0;i<5;++i) {
        v.inputs[0].pad=v.inputs[1].pad=pad;
        v.panel.selection.fill(i);
        v.panel.locked={true,false};
        render();
        assert(has("Save coins") && has("Reroll Shop") && has("1 COIN"));
        assert(has("Unlocks Last Stand + Blood Rush") && has("Unlocks Golden Age") && has("Unlocks Juggernaut"));
        assert(has(pad?"STICK":"LEFT / RIGHT") && has("CONFIRM"));
    }
    v.panel.locked={};
    bag.coins=0;
    render();
    assert(has("You need 1 coin") && !has("CONFIRM"));
    bag.owned|=1u<<unsigned(Good::crest);
    render();
    assert(has("FREE") && has("CONFIRM"));
    stop.rerolled=true;
    render();
    assert(has("USED THIS STOP") && has("already used") && !has("CONFIRM"));
    v.panel.selection.fill(0);
    v.journey.pending=Decision::event;
    for (auto item:curses) {
        stop.event={Offer{item},Offer{Good::coins}};
        render();
        assert(has("Cursed Altar") && has("CURSED") && has(describe(item).name));
        if (item==Good::blood_oath) assert(has("Unlocks Crimson Pact"));
        if (item==Good::fragile_crown) assert(has("Unlocks High Roller"));
    }
    check_spacing=false;
}

static void combat_gear() {
    check_spacing=true;
    frame=sample(25);
    auto& v=frame;
    v.panel.enter(Screen::loading);
    v.upcoming.twist=Twist::hyper;
    render();
    assert(has("TEAM POWER") && has("1.35x ATK   /   0.80x DEF"));
    assert(!has("TEAM ATTACK") && !has("LAUNCH"));
    v.classic->friendly_fire=false;
    v.classic->launch=Launch::spicy;
    render();
    assert(has("TEAM ATTACK OFF") && has("LAUNCH 1.25x") && has("TEAM POWER"));
    v.upcoming.twist=Twist::none;
    v.classic->launch=Launch::party;
    render();
    assert(has("TEAM ATTACK OFF") && has("LAUNCH 1.5x") && !has("TEAM POWER"));
    v.classic->friendly_fire=true;
    v.classic->launch=Launch::standard;
    render();
    assert(!has("TEAM ATTACK") && !has("LAUNCH") && !has("TEAM POWER"));
    v.classic->mode=Mode::roguelike;
    v.objective=Objective::active;
    v.continues=2;
    v.native=true;
    v.hearts=3;
    v.upcoming.challenge=v.challenge=Challenge::sprint;
    auto& bag=v.journey.inventory;
    for (auto item:upgrades) bag.owned|=1u<<unsigned(item);
    bag.coins=bag.earned=10;
    bag.last_bounty=2;
    bag.last_bell=25;
    assert(upgrade_label(Good::glass,bag).find("JUGGERNAUT")!=std::string::npos);
    assert(upgrade_label(Good::berserk,bag).find("LAST STAND")!=std::string::npos);
    for (auto brew:{Good::giant_brew,Good::metal_brew}) {
        bag.next_tonic=tonic(brew);
        v.panel.enter(Screen::decision);
        v.pack.open=true;
        render();
        for (auto item:upgrades) assert(has(describe(item).name));
        assert(has(describe(brew).name) && has("Juggernaut") && has("Last Stand"));
        const auto summary=team_combat_summary(preview_combat(v));
        assert(has("LIVE BUILD") && has(summary));
        assert(has("Second Serving   /   ACTIVE"));
        assert(has("Blood Rush   /   ACTIVE") && has("Golden Age   /   ACTIVE"));
        assert(has("Juggernaut   /   ACTIVE") && has("Last Stand   /   ACTIVE"));
        v.pack.open=false;
        v.journey.pending=Decision::shop;
        v.journey.markets[v.encounter].shop={{{brew,3},{Good::meal,3},{Good::heart,5}}};
        render();
        assert(has("NEXT FIGHT") && has(describe(brew).name));
        v.journey.pending=Decision::none;
        auto verify=[&] {
            const auto list=active_bonuses(v);
            assert(list.size()==34);
            render();
            for (const auto& b:list) assert(has(b.name));
            assert(has("Juggernaut") && has("Last Stand") && has(describe(brew).name));
            for (const auto item:combat_relics) assert(has(describe(item).name));
        };
        v.panel.enter(Screen::loading);
        for (auto twist:{Twist::hyper,Twist::blitz,Twist::none}) {
            v.upcoming.twist=twist;
            verify();
            assert(face_count==4 && has("TEAM POWER") && has(team_combat_summary(preview_combat(v))));
            assert(has(bonus_line(v,v.upcoming)) && has("ACTIVE BONUSES"));
            if (twist==Twist::none) assert(has(stock_rule(v.upcoming)));
            else assert(has(v.upcoming.twist_detail()));
        }
        v.panel.enter(Screen::fight);
        verify();
        v.walking=true;
        verify();
        v.guide.open=v.guide.team=true;
        const auto effects=active_bonuses(v,false);
        for (int n=-1;n<=int(effects.size());++n) {
            v.guide.bonus_step=n;
            render();
            const auto& b=effects[(int(effects.size())+n)%effects.size()];
            assert(has(b.caption()) && has(b.detail) && has("BONUS "));
        }
        assert(has("LIVE BUILD") && has(summary));
        v.portal.votes.fill(Choice::heal_a);
        v.opening=Carryover{{0,29},2};
        render();
        assert(!has(summary) && has(team_combat_summary(preview_combat(v))));
        v.guide.open=v.guide.team=false;
        verify();
        assert(has("Clutch Fang OFF") && has("Last Stand OFF"));
        v.upcoming.twist=Twist::blitz;
        verify();
        assert(has("Clutch Fang ON") && has("Last Stand ON"));
        v.upcoming.twist=Twist::none;
        v.opening->hearts=1;
        verify();
        assert(has("Clutch Fang ON") && has("Last Stand ON"));
        v.opening.reset();
        v.portal.votes={};
        v.walking=false;
        v.panel.enter(Screen::rest);
        verify();
    }
    check_spacing=false;
}

static void true_solo_frames() {
    solo_run=true;
    check_spacing=true;
    for (unsigned count:{1u,2u,3u}) {
        frame=sample();
        auto& v=frame;
        v.classic->solo_format=count==1 ? SoloFormat::one_v_one : SoloFormat::outnumbered;
        v.portal.solo=v.portal.true_solo=true;
        v.hearts=2;
        v.damage[1]=0;
        auto& f=v.upcoming;
        f.enemy_count=count;
        f.solo_stocks=count==1 ? 3 : 1;
        f.opponents={14,15,0};
        f.challenge=v.challenge=Challenge::sprint;
        v.itinerary.fill(f);
        v.score.players[1]={};
        auto check=[] {
            render();
            if (has("P2") || has("teammate") || has("Co-MVPs") || has("Both survive")) {
                std::fprintf(stderr,"%s",labels.c_str());
                assert(false);
            }
        };
        v.panel.enter(Screen::lobby);
        check();
        assert(has("Select fighter") && icon_count==27);
        v.game_select=v.roster_visible=v.from_launcher=true;
        v.panel.placed={};
        check();
        assert(has("Place coin") && !has("Lv 7"));
        v.panel.placed[0]=true;
        check();
        assert(has("Fight") && has("Change"));
        v.panel.placed[0]=false;
        v.game_select=v.roster_visible=v.from_launcher=false;
        v.setup.open=true;
        v.setup.draft=*v.classic;
        v.setup.row=Setup::level_row;
        v.setup.page=1;
        check();
        assert(has("Scaling") && has(count==1?"Pure 1v1":"Outnumbered"));
        v.setup.page=0;
        v.setup.row=Setup::partner_mode_row;
        check();
        assert(has("Partner") && has("Off"));
        v.setup.open=false;
        v.panel.enter(Screen::loading);
        check();
        assert(has("VS") && has(names[14]) && has(names[15])==(count>1) && has(names[0])==(count>2));
        v.panel.enter(Screen::fight);
        v.rivals=RivalStocks::read(f,false,f.solo_stocks,1,1);
        check();
        // Verify timed True Solo fight-start announcements match real enemy count and stocks.
        if (count==1) {
            f.finale=Finale::boss;
            v.encounter=v.total;
            ++v.attempts;
            render();
            render(.5f);
            assert(has("BOSS FINALE") && has("3 STOCKS") && !has("BOSS DUO"));
            f.finale=Finale::elite;
            v.encounter=3;
        } else if (count==3) {
            f.captain=true;
            ++v.attempts;
            render();
            render(.5f);
            assert(has("CAPTAIN WAVE") && !has("2 STOCKS"));
            f.twist=Twist::tiny_swarm;
            ++v.attempts;
            render();
            render(.5f);
            assert(has("TINY RIVALS") && !has("2 STOCKS EACH"));
            f.twist=Twist::none;
            f.captain=false;
        }
        v.walking=true;
        v.opening=Carryover{{112,0},2};
        check();
        assert(!has("SHARED HEART") && !has("DOUBLES") && has("DEFEATED"));
        assert(trophy_order(v).size()==count);
        assert(icon_count>=count); // Includes all three defeated fighters in Outnumbered.
        v.upcoming.path=Path::summit;
        v.upcoming.challenge=Challenge::none;
        check();
        assert(!has("BOTH AT 0%"));
        v.upcoming.path=Path::plain;
        v.upcoming.challenge=Challenge::sprint;
        v.walking=false;
        v.panel.enter(Screen::rest);
        check();
        assert(has("Heal P1"));
        v.panel.history=true;
        check();
        assert(has("Defeated rivals"));
        v.panel.history=false;
        v.panel.map_fight=v.encounter;
        check();
        v.panel.enter(Screen::victory);
        check();
        assert(has("RUN CARD") && has("DEATHS"));
        v.classic->mode=Mode::roguelike;
        v.journey=Run(*v.classic).journey();
        v.journey.pending=Decision::shop;
        v.panel.enter(Screen::decision);
        check();
        v.pack.open=true;
        check();
        assert(has("Fighting Spirit") && !has("Phoenix Feather") && !has("Rescue Bell"));
    }
    check_spacing=solo_run=false;
}

int main() {
    static_assert(port_color(0)==IM_COL32(238,70,75,255));
    static_assert(port_color(1)==IM_COL32(57,132,255,255));
    // Exactly one renderer owns menu feedback. GX consumes each cue once.
    for(int page:{LH_MAIN,LH_RULES,LH_SELECT}) {
        room_objects::page=page;
        for(int key:{1,2,3}) {
            menu_sound(key);
            assert(room_objects::cue.exchange(0)==key);
            expect_cues({});
        }
    }
    room_objects::page=LH_OFF;
    menu_sound(2);
    expect_cues({room_audio::confirm});
    ImGui::CreateContext();
    auto& io=ImGui::GetIO();
    io.IniFilename=nullptr;
    unsigned char* pixels;
    int w,h;
    io.Fonts->GetTexDataAsRGBA32(&pixels,&w,&h);
    io.DisplaySize={960,720};
    frame=sample();
    frame.panel.enter(Screen::loading);
    render();
    assert(!icon_count && !face_count && has("VS") && has(names[3]));
    fighters.prepare(decode<24,24>,decode<136,188>);
    feedback();
    for (auto size:{ImVec2{1280,720},ImVec2{1920,1080},ImVec2{960,720},ImVec2{640,480},
                    ImVec2{896,504},ImVec2{1152,648}}) {
        io.DisplaySize=size;
        true_solo_frames();
        browse_rules();
        shop_choices();
        combat_gear();
        result_badges();
        fight_callouts();
        sanctuary_strip();
        adventure_fork();
        sanctuary_skies();
        trophy_room();
    }
    for (auto size:{ImVec2{960,720},ImVec2{1280,720},ImVec2{896,504},ImVec2{1152,648}}) {
        io.DisplaySize=size;
        transitions();
        sanctuary();
        branches();
        event_matches();
        for (auto length:{7,13,25})
            for (auto mode:{Mode::classic,Mode::adventure,Mode::roguelike}) fog(length,mode);
        frame=sample();
        frame.panel.enter(Screen::rest);
        frame.panel.history=true;
        render();
        assert(icon_count==frame.encounter*2+2);
        frame.panel.enter(Screen::lobby);
        render();
        assert(icon_count==28);
        frame.gallery.open=true;
        render();
        assert(has("Trophy Room"));
        frame.gallery.open=false;
        frame.game_select=frame.roster_visible=true;
        render();
        frame.from_launcher=true;
        render();
        assert(has("Info") && !has("Rules"));
        frame.setup.open=true;
        render();
        assert(has("Launcher rules") && has("Edit in Launcher"));
        frame.setup.open=frame.game_select=frame.roster_visible=frame.from_launcher=false;
        // Verify Active Bonuses HUD in combat, Sanctuary, and VS card.
        frame=sample();
        frame.classic->mode=Mode::roguelike;
        frame.objective=Objective::active;
        frame.continues=2;
        frame.journey.inventory.coins=5;
        frame.journey.inventory.owned|=(1u<<unsigned(Good::charm))|(1u<<unsigned(Good::bell));
        frame.panel.enter(Screen::loading);
        render();
        assert(has("ACTIVE BONUSES") && has("Coin Charm") && has("Rescue Bell"));
        frame.panel.enter(Screen::fight);
        frame.walking=true;
        render();
        if (size.x>=1.7f*size.y) assert(has("ACTIVE BONUSES") && has("Coin Charm") && has("Rescue Bell"));
        else assert(has("BONUSES") && has("Coin Charm") && has("Rescue Bell"));
        frame.walking=false;
        render();
        if (size.x>=1.7f*size.y) assert(has("BONUSES") && has("Coin Charm") && has("Rescue Bell"));
    }
    // Catch duplicate panels even when the old fallback itself still works.
    frame=sample();
    frame.panel.enter(Screen::lobby);
    frame.game_select=frame.roster_visible=true;
    room_objects::page=LH_SELECT;
    render(.016f,true);
    room_objects::page=LH_OFF;
    render();
    frame.panel.enter(Screen::loading);
    room_objects::page=LH_LOAD;
    render(.016f,true);
    frame.panel.enter(Screen::fight);
    room_objects::page=LH_FIGHT;
    render(.016f,true);
    frame.panel.enter(Screen::victory);
    frame.recap.open=true;
    room_objects::page=LH_RECAP;
    render(.016f,true);
    room_objects::page=LH_OFF;
    ImGui::DestroyContext();
    std::printf("PASS %u headless overlay frames across six resolutions\n",draws);
    return 0;
}

#include "run.hpp"
#include "field_preview.hpp"
#include <cassert>
#include <set>
#include <iostream>
using namespace campaign;

static void advance(Run& run) {
    run.finish(run.id(), {Player::a,2}, {Player::b,5});
    if (run.phase()==Phase::rest)
        for (auto p:{Player::a,Player::b}) run.confirm(run.id(),run.ballot(),p,Choice::save);
}

int main() {
    using local_play::art::FieldPreview;
    using local_play::art::stat_percent;
    assert(stat_percent(52.68)=="52.7%" && stat_percent(0)=="0%");
    assert(stat_percent(81.98)=="82%" && stat_percent(340.05)=="340.1%");
    const Run example(Classic::parse("7-easy-1-curated-competitive-off-themed"));
    using local_play::art::cpu_level;
    // After the team takes a harder path, the applied level must
    // still be first. No reader should need to infer a range for two CPUs.
    for (const auto* mode:{"adventure","roguelike"}) {
        Run route(Classic::parse(std::string("7-easy-33811-curated-competitive-off-shuffle-classic-elite-")+mode));
        route.finish(route.id(),{Player::a,43},{Player::b,45});
        assert(route.decision()==Decision::fork);
        assert(cpu_level(route.upcoming())=="LV 1");
        for (auto player:{Player::a,Player::b}) route.choose(route.id(),route.ballot(),player,1);
        assert(route.upcoming().level==2);
        assert(cpu_level(route.upcoming())=="LV 2 (was 1)");
    }
    assert(cpu_level(example.itinerary()[2])=="LV 3 (was 2)");
    assert(cpu_level(example.upcoming())=="LV 1");
    const FieldPreview both(example.itinerary()[2],false);
    assert(both.feature=="Across Time" && std::string_view(both.bonus.title)=="Quick Clear");
    assert(both.bonus.first=="Win within 45s" && both.bonus.second=="incl. countdown");
    assert(both.opponent[0]=="Link" && both.opponent[1]=="Young Link");
    const FieldPreview normal(example.upcoming(),false);
    assert(normal.feature.empty() && !*normal.bonus.title);
    const FieldPreview elite(example.itinerary().back(),true);
    assert(elite.feature=="ELITE FINALE" && !*elite.bonus.title);
    const Run encore(Classic::parse("7-hard-33811-curated-competitive-off-themed-teamwork-encore"));
    assert(cpu_level(encore.itinerary()[5])=="LV 9 (was 8)");
    assert(cpu_level(encore.itinerary()[6])=="LV 9");
    const FieldPreview last(encore.itinerary().back(),true);
    assert(last.feature=="ENCORE" && last.opponent[0]=="Peach   x2" && last.opponent[1]=="Marth");

    const Run boss(Classic::parse("7-hard-33811-curated-competitive-off-themed-teamwork-boss"));
    const FieldPreview both_bosses(boss.itinerary().back(),true);
    assert(both_bosses.feature=="BOSS DUO");
    assert(both_bosses.opponent[0]=="Peach   x2" && both_bosses.opponent[1]=="Marth   x2");
    using local_play::art::rematch_line;
    const auto retry=rematch_line(boss.itinerary().back(),7,7);
    for (auto text:{"BOSS DUO","Peach   x2","Marth   x2"})
        assert(retry.find(text)!=std::string::npos);
    const auto milestone=rematch_line(example.itinerary()[2],3,7);
    for (auto text:{"Fight 3","Across Time","Link + Young Link","Battlefield","LV 3"})
        assert(milestone.find(text)!=std::string::npos);
    const auto finale=rematch_line(encore.itinerary().back(),7,7);
    assert(finale.find("ENCORE")!=std::string::npos && finale.find("Peach   x2 + Marth")!=std::string::npos);
    const auto parsed=Classic::parse("7-easy-33811-curated-competitive-off-themed");
    assert(parsed.lineup==Lineup::themed && Classic::parse("7-easy-33811").lineup==Lineup::shuffle);
    for (auto difficulty:{Difficulty::easy,Difficulty::normal,Difficulty::hard,Difficulty::very_hard})
    for (auto length:{7u,13u,25u}) for (unsigned sample=0;sample<=256;++sample) {
        const unsigned seed=sample==256 ? 0xffffffffu : sample;
        Classic settings{length,difficulty,seed};
        Run original(settings);
        settings.lineup=Lineup::themed;
        Run a(settings), b(settings);
        std::set<unsigned> roster;
        std::set<std::string_view> themes;
        for (unsigned fight=1;fight<=length;++fight) {
            if (fight==14) {
                assert(roster.size()==26);
                roster.clear();
            }
            const auto f=a.upcoming(), base=original.upcoming();
            assert(!base.theme && f.stage==base.stage && f.challenge==base.challenge);
            assert(f.opponents==b.upcoming().opponents);
            for (auto id:f.opponents) assert(id<26 && roster.insert(id).second);
            if (fight%3==0) {
                assert(f.theme && std::string_view(f.theme)==b.upcoming().theme);
                assert(themes.insert(f.theme).second);
                assert(f.level==std::min(9,base.level+1));
                const auto suffix=f.level>base.level ? " (was "+std::to_string(base.level)+")" : "";
                assert(cpu_level(f)=="LV "+std::to_string(f.level)+suffix);
                if (fight==3 && difficulty!=Difficulty::very_hard) {
                    a.finish(a.id(),{Player::a,{}},{Player::b,{}});
                    a.resume();
                    assert(a.upcoming().opponents==f.opponents && a.upcoming().level==f.level &&
                           a.upcoming().theme==f.theme);
                }
            } else assert(!f.theme && f.level==base.level);
            if (fight==length) assert(f.opponents==base.opponents && f.stage==32);
            advance(a);
            advance(b);
            advance(original);
        }
        assert(themes.size()==length/3);
        assert(roster.size()==(length==25 ? 24u : 2*length));
        a.restart();
        assert(a.classic()->lineup==Lineup::themed);
    }
    std::puts("Themed teams, milestone levels, retries and normal finales passed");
}

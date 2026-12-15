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

static void captains() {
    const auto spec="7-easy-33811-curated-competitive-off-captains-doubles-boss";
    auto c=Classic::parse(spec);
    assert(c.settings()==spec && std::string_view(c.lineup_label())=="Captains");
    for (unsigned length:{7,13,25}) for (unsigned seed:{0u,33811u,0xffffffffu})
    for (auto mode:{Mode::classic,Mode::adventure,Mode::roguelike}) {
        c.length=length;
        c.seed=seed;
        c.mode=mode;
        auto named=c, plain=c;
        named.lineup=Lineup::themed;
        plain.lineup=Lineup::shuffle;
        Run run(c), themed(named), normal(plain);
        for (unsigned n=1;n<=length;++n) {
            const auto& f=run.itinerary()[n-1];
            const auto& t=themed.itinerary()[n-1];
            assert(f.opponents==t.opponents && f.stage==t.stage && f.challenge==t.challenge);
            assert(f.level==normal.itinerary()[n-1].level);
            assert(f.finale==t.finale && !f.boosted);
            assert(bool(f.theme)==milestone(n));
            for (unsigned i=0;i<2;++i) {
                assert(f.stocks(f.opponents[i])==(n==length || (milestone(n) && !i) ? 2u : 1u));
                if (milestone(n) && run.journey().fork(n)) {
                    const auto& alt=run.journey().alternative[n-1];
                    assert(alt.stocks(alt.opponents[i])==(i ? 1u : 2u));
                }
            }
        }
    }
    auto practice=Run::single_fight(Classic::parse(spec),3);
    const auto captain=practice.upcoming();
    using namespace local_play::art;
    const FieldPreview card(captain,false);
    assert(card.feature.find("CAPTAIN")!=std::string::npos);
    auto with_goal=captain;
    with_goal.challenge=Challenge::full_credit;
    assert(FieldPreview(with_goal,false).bonus.second=="for both final KOs");
    // A named captain, a live stock counter and a goal can coexist.
    assert(rival_layout(with_goal,false,48).x+238<1041);
    assert(rival_layout(with_goal,true,48).y>218);
    assert(rival_layout(captain,true,48).y>=22);
    assert(card.feature.find("Balloon Club")!=std::string::npos);
    assert(card.opponent[0]=="Kirby   x2" && card.opponent[1]=="Jigglypuff");
    assert(stock_rule(captain).find("Kirby has 2 stocks")!=std::string::npos);
    assert(rematch_line(captain,3,7).find("CAPTAIN")!=std::string::npos);
    practice.finish(practice.id(),{Player::a,{}},{Player::b,{}});
    practice.restart();
    assert(practice.number()==3 && practice.upcoming().opponents==captain.opponents);
    assert(practice.upcoming().stocks(captain.opponents[0])==2);
}

int main() {
    captains();
    using local_play::art::FieldPreview;
    using local_play::art::stat_percent;
    assert(stat_percent(52.68)=="52.7%" && stat_percent(0)=="0%");
    assert(stat_percent(81.98)=="82%" && stat_percent(340.05)=="340.1%");
    const Run example(Classic::parse("7-easy-1-curated-competitive-off-themed"));
    using local_play::art::cpu_level;
    {
        const auto extra=Classic::parse("7-easy-112-curated-adaptive+-off");
        const auto base=Classic::parse("7-easy-112-curated-adaptive-off");
        const Run enhanced(extra), regular(base);
        const auto& f=enhanced.upcoming();
        assert(f.opponents==regular.upcoming().opponents && f.stage==31);
        assert(f.pilot_count()==2 && regular.upcoming().pilot_count()==0);
        assert(f.pilot(7)->character==17 && f.pilot(7)->controller==6);
        assert(f.pilot(19)->character==7 && f.pilot(19)->controller==7);
        assert(cpu_level(f)=="PRO 22f" && !f.pilot(0));
        assert(local_play::art::rival_pair(f)=="Pro Luigi  +  Pro Sheik");
        using local_play::art::history_rivals;
        assert(history_rivals(regular.upcoming())=="Luigi  +  Sheik");
        assert(history_rivals(f)=="Pro Luigi  +  Pro Sheik");
        auto falcon=f;
        falcon.opponents={0,7};
        assert(!pilot_for(0) && falcon.pilot(0)->character==2 && falcon.pilot(0)->controller==5);
        assert(cpu_level(falcon)=="PRO 25/22f");
        falcon.opponents={1,0};
        assert(cpu_level(falcon)=="LV 1 + PRO 25f");
        falcon.ai=AIStyle::pro_plus;
        assert(falcon.reaction()==21);
        auto captain=f;
        captain.captain=true;
        assert(history_rivals(captain)=="Pro Luigi  x2  +  Pro Sheik");
        captain.ai=base.ai;
        assert(history_rivals(captain)=="Luigi  x2  +  Sheik");
        const auto fixed=Classic::parse("7-easy-112-curated-pro+-off");
        assert(Classic::parse(extra.settings()).ai==extra.ai && fixed.ai!=extra.ai);
        assert(Run(fixed).upcoming().reaction()==18);
        for (auto mode:{Mode::classic,Mode::adventure,Mode::roguelike}) {
            auto options=extra;
            options.mode=mode;
            auto original=options;
            original.ai=base.ai;
            const Run large(options),small(original);
            for (unsigned i=0;i<7;++i) {
                const auto& a=large.itinerary()[i];
                const auto& b=small.itinerary()[i];
                assert(a.opponents==b.opponents && a.stage==b.stage && a.level==b.level);
                for (auto p:a.opponents) assert(bool(a.pilot(p))==bool(b.pilot(p)||p==7||p==19||p==0));
            }
        }
    }
    {
        Run pro(Classic::parse("7-easy-33811-curated-pro-off-shuffle-classic-boss"));
        const auto& first=pro.itinerary().front();
        const auto& last=pro.itinerary().back();
        const FieldPreview opening(first,false), boss(last,true);
        assert(opening.opponent[0]=="Pro Fox" && opening.opponent[1]=="Pro Falco");
        assert(cpu_level(first)=="PRO 18f" && cpu_level(pro.itinerary()[1])=="LV 1");
        assert(cpu_level(last)=="LV 6 + PRO 18f");
        assert(local_play::art::history_rivals(last)=="Peach  +  Pro Marth");
        assert(boss.opponent[0]=="Peach   x2" && boss.opponent[1]=="Pro Marth   x2");
        assert(!first.pilot(9) && first.pilot(20)->controller==0);
    }
    {
        const auto spec=Classic::parse("7-easy-33811-curated-adaptive-off-shuffle-classic-boss");
        Run route(spec);
        assert(cpu_level(route.upcoming())=="PRO 22f");
        assert(cpu_level(route.itinerary()[1])=="LV 1");
        auto retry=Run::single_fight(spec,7);
        assert(cpu_level(retry.upcoming())=="LV 6 + PRO 20f");
        retry.finish(retry.id(),{Player::a,{}},{Player::b,{}});
        retry.restart();
        assert(retry.upcoming().reaction()==20 && retry.upcoming().pilot_level()==7);
        assert(retry.upcoming().stocks(9)==2 && retry.upcoming().stocks(12)==2);
    }
    // A single vote or a split cannot change actors or their reaction.
    // Choosing the other side changes both the policy and its timing.
    for (const auto* mode:{"adventure","roguelike"}) {
        Run route(Classic::parse(std::string("7-normal-21-curated-adaptive-off-shuffle-classic-elite-")+mode));
        route.finish(route.id(),{Player::a,43},{Player::b,45});
        assert(route.decision()==Decision::fork);
        const auto slower=route.upcoming();
        assert(slower.pilot(2) && cpu_level(slower)=="LV 4 + PRO 21f");
        for (auto player:{Player::a,Player::b}) {
            route.choose(route.id(),route.ballot(),player,player==Player::a);
            assert(route.upcoming().opponents==slower.opponents && route.upcoming().reaction()==21);
        }
        for (auto player:{Player::a,Player::b}) route.choose(route.id(),route.ballot(),player,1);
        assert(route.upcoming().pilot(17) && cpu_level(route.upcoming())=="LV 5 + PRO 20f");
        assert(route.journey().alternative[1].opponents==slower.opponents);
    }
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

#ifdef NDEBUG
#undef NDEBUG
#endif
#include "run.hpp"
#include <cassert>
#include <set>
#include <iostream>
using namespace campaign;
using P = Player;

void win(Run& r) {
    r.finish(r.id(), {P::b, 81}, {P::a, 37});
}
void lose(Run& r) {
    r.finish(r.id(), {P::a, {}}, {P::b, {}});
}
void agree(Run& r, Choice choice) {
    for (auto p : {P::b, P::a})
        r.confirm(r.id(), r.ballot(), p, choice);
}

void routes(unsigned count, unsigned seed) {
    Classic options{count, Difficulty::normal, seed};
    Run a(options), b(options);
    assert(a.size() == count && a.hearts() == (count == 7 ? 2u : count == 13 ? 3u : 5u));
    a.enable_survival();
    std::set<unsigned> seen;
    unsigned stage = 0, level = 0;
    for (unsigned n = 1; n <= count; ++n) {
        assert(a.phase() == Phase::fight && a.number() == n && a.upcoming_number() == n);
        const auto& f = a.upcoming();
        assert(f.stage != stage && f.level >= level && f.level <= 9);
        assert(f.opponents == b.upcoming().opponents && f.stage == b.upcoming().stage);
        for (auto cpu : f.enemies()) {
            assert(cpu < 26 && seen.insert(cpu).second);
        }
        if (n == 13 && count == 25)
            seen.clear();
        stage = f.stage;
        level = f.level;
        win(a);
        win(b);
        if (n < count) {
            assert(a.phase() == Phase::rest && a.upcoming_number() == n + 1);
            agree(a, Choice::save);
            agree(b, Choice::save);
        }
    }
    assert(stage == 32 && level == 9 && a.phase() == Phase::victory);
    assert(a.objective() == Objective::earned);
    a.restart();
    assert(a.phase() == Phase::fight && a.number() == 1 && a.id().run == 2);
    assert(a.objective() == Objective::active && a.damage(P::b) == 0);
}

void hearts() {
    Run r({13, Difficulty::normal, 4});  // The timed goal misses without a clock.
    for (unsigned i = 0; i < 3; ++i) {
        win(r);
        const auto ballot = r.ballot();
        r.confirm(r.id(), ballot, P::a, Choice::save);
        r.confirm(r.id(), ballot, P::b, Choice::heal_b);
        assert(r.ballot() == ballot + 1 && r.hearts() == 3 - i);
        r.confirm(r.id(), ballot, P::a, Choice::save);
        agree(r, Choice::heal_a);
        assert(r.damage(P::a) == 0 && r.damage(P::b) == 81 && r.hearts() == 2 - i);
    }
    win(r);
    agree(r, Choice::heal_b);
    assert(r.hearts() == 0 && r.phase() == Phase::rest);
    agree(r, Choice::save);
    assert(r.number() == 5 && r.damage(P::b) == 81);
}

void continues() {
    for (auto d : {Difficulty::easy, Difficulty::normal, Difficulty::hard, Difficulty::very_hard}) {
        Run r({7, d, 19});
        r.enable_survival();
        win(r);
        agree(r, Choice::heal_b);
        auto fight = r.upcoming();
        const unsigned credits = d == Difficulty::easy     ? 12
                                 : d == Difficulty::normal ? 2
                                 : d == Difficulty::hard   ? 1
                                                           : 0;
        for (unsigned i = 0; i < credits; ++i) {
            auto stale = r.id();
            lose(r);
            assert(r.can_continue());
            r.resume();
            r.finish(stale, {P::a, 12}, {P::b, 31});
            assert(r.phase() == Phase::fight && !r.can_continue() && r.number() == 2);
            assert(r.hearts() == 1 && r.damage(P::a) == 0 && r.damage(P::b) == 0);
            assert(r.upcoming().stage == fight.stage && r.upcoming().opponents == fight.opponents);
            assert(r.objective() == Objective::missed);
        }
        if (d != Difficulty::easy) {
            lose(r);
            r.resume();
            assert(!r.can_continue() && r.phase() == Phase::defeat);
        }
        r.restart();
        assert(r.classic()->seed == 20 && r.number() == 1 && r.hearts() == 2);
    }
}

void pools(unsigned count, unsigned seed) {
    Classic options{count, Difficulty::normal, seed};
    Run original(options);
    options.stages = StagePool::competitive;
    Run competitive(options), peer(options);
    options.stages = StagePool::home;
    Run home(options);
    std::set<unsigned> bag;
    unsigned previous_home = 0, previous_competitive = 0, home_fights = 0;
    bool unique = false;
    for (unsigned i = 0; i < count; ++i) {
        const auto& regular = original.upcoming();
        const auto& themed = home.upcoming();
        const auto& match = competitive.upcoming();
        assert(match.stage == peer.upcoming().stage && match.stage != previous_competitive);
        assert(themed.stage != previous_home);
        for (const auto* f : {&match, &themed}) {
            assert(f->opponents == regular.opponents && f->level == regular.level &&
                   f->challenge == regular.challenge);
            assert(f->stage == 3 || f->stage == 8 || f->stage == 28 || f->stage == 31 || f->stage == 32);
        }
        if (i + 1 == count) {
            assert(match.stage == 32 && themed.stage == 32);
        } else {
            if (i % 5 == 0) bag.clear();
            assert(bag.insert(match.stage).second);
            assert(themed.stage != 32);
            for (auto cpu : themed.enemies()) {
                const unsigned expected = cpu == 4 ? 28 : cpu == 17 ? 8 :
                    (cpu == 10 || cpu == 13 || cpu == 15 || cpu == 24) ? 3 : 0;
                if (expected && expected != previous_home) {
                    assert(themed.stage == expected);
                    ++home_fights;
                    break;
                }
            }
            unique |= themed.stage != regular.stage;
        }
        previous_home = themed.stage;
        previous_competitive = match.stage;
        for (Run* run : {&original, &home, &competitive, &peer}) {
            win(*run);
            if (i + 1 < count) agree(*run, Choice::save);
        }
    }
    if (count >= 13) assert(home_fights > 0);
    if (seed == 42 && count == 13) assert(unique);
    home.restart();
    assert(home.classic()->stages == StagePool::home);
}

void rules() {
    // Reselect starts another room from the currently applied rules.
    const std::string rules = "25-veryhard-4294967295-home-progressive-curated-themed-doubles-boss";
    assert(Classic::parse(rules).settings()==rules);
    auto original = Classic::parse("7-easy-42");
    assert(original.settings()=="7-easy-42-curated-competitive-off-shuffle-classic-elite");
    assert(original.stages == StagePool::curated && original.ai == AIStyle::competitive &&
           original.items == Items::off);
    auto home = Classic::parse("7-easy-42-home");
    assert(home.stages == StagePool::home && home.ai == original.ai && home.items == original.items);
    assert(std::string(home.stage_label()) == "Home mix");
    auto vanilla = Classic::parse("25-veryhard-4294967295-competitive-vanilla");
    assert(vanilla.stages == StagePool::competitive && vanilla.ai == AIStyle::vanilla &&
           vanilla.items == Items::off);
    Run custom(Classic::parse("13-normal-42-curated-progressive-classic"));
    assert(std::string(custom.classic()->ai_label()) == "Progressive");
    assert(std::string(custom.classic()->items_label()) == "Classic");
    auto curated = Classic::parse("7-hard-0-home-competitive-curated");
    assert(curated.items == Items::curated);
    custom.restart();
    assert(custom.classic()->seed == 43 && custom.classic()->ai == AIStyle::progressive &&
           custom.classic()->items == Items::classic);
}

static void director() {
    const std::string base="13-normal-42-curated-adaptive+-scrambles-captains-classic-boss-";
    for (auto mode:{"classic","adventure","roguelike"})
        for (auto option:{"mixed","occasional:7","frequent:b","mixed:10","frequent:1f"}) {
            const auto spec=base+mode+"-"+option;
            assert(Classic::parse(spec).settings()==spec);
        }
    for (auto option:{"classic","classic-off","classic-mixed:0","classic-mixed:80","classic-mixed:",
                      "classic-mixed:z","classic-mixed:7-extra","other-mixed"}) {
        try { Classic::parse(base+option); assert(false); } catch (const std::invalid_argument&) {}
    }
    for (auto mode:{"classic","adventure","roguelike"})
    for (auto special:{"off","mixed","frequent:7f"}) {
        const auto prefix=base+mode+"-"+special+"-";
        constexpr struct { const char* token; bool friendly; Launch launch; } cases[]={
            {"ff0",false,Launch::standard}, {"kb125",true,Launch::spicy}, {"ff0:kb125",false,Launch::spicy},
            {"kb150",true,Launch::party}, {"ff0:kb150",false,Launch::party}
        };
        for (auto [token,friendly,launch]:cases) {
            const auto c=Classic::parse(prefix+token);
            assert(c.settings()==prefix+token);
            assert(c.friendly_fire==friendly && c.launch==launch);
            Run run(c);
            run.restart();
            assert(run.classic()->launch==c.launch && run.classic()->friendly_fire==c.friendly_fire);
        }
    }
    for (auto suffix:{"off-","off-ff1","off-kb100","off-kb125:ff0","off-ff0:ff0","off:7-ff0",
                      "mixed-ff0:","mixed-ff0-kb150","off-KB150","off-ff0:kb200","mixed:f-ff0"}) {
        try { Classic::parse(base+"classic-"+suffix); assert(false); } catch (const std::invalid_argument&) {}
    }
    auto invalid=Classic::parse("7-easy-42");
    invalid.launch=Launch(3);
    try { invalid.settings(); assert(false); } catch (const std::invalid_argument&) {}
    try { Run run(invalid); assert(false); } catch (const std::invalid_argument&) {}
    constexpr unsigned counts[][3]={{0,0,0},{1,3,6},{2,5,10},{3,7,13}};
    for (auto length:{7u,13u,25u})
    for (auto lineup:{Lineup::shuffle,Lineup::themed,Lineup::captains})
    for (auto freq:{SpecialFreq::off,SpecialFreq::occasional,SpecialFreq::mixed,SpecialFreq::frequent})
    for (unsigned seed=0;seed<64;++seed) {
        Classic config{length,Difficulty::normal,seed};
        config.lineup=lineup;
        config.items=Items::scrambles;
        config.ai=AIStyle::adaptive_plus;
        const Run clean(config);
        config.special=freq;
        const Run plan(config), peer(Classic::parse(config.settings()));
        unsigned count=0, seen=0;
        Twist last=Twist::none;
        for (unsigned i=0;i<length;++i) {
            const auto& f=plan.itinerary()[i];
            const auto& g=clean.itinerary()[i];
            const auto& replay=peer.itinerary()[i];
            assert(f.opponents==g.opponents && f.stage==g.stage && f.challenge==g.challenge && f.level==g.level);
            assert(g.twist==Twist::none && !g.item_theme);
            assert(f.twist==replay.twist && f.item_theme==replay.item_theme);
            if (f.twist==Twist::none) continue;
            assert(i && i+2<length && !f.captain);
            assert(freq==SpecialFreq::frequent || plan.itinerary()[i-1].twist==Twist::none);
            assert(!f.pilot_count() && *f.twist_label() && *f.twist_detail());
            assert(f.twist==Twist::item_scramble ? f.item_theme>=1 && f.item_theme<=3 : !f.item_theme);
            const unsigned bit=twist_bit(f.twist);
            assert(!(seen & bit) && last!=f.twist);
            last=f.twist;
            seen |= bit;
            if (++count%4==0) { assert(seen==15); seen=0; }
        }
        auto expected=counts[unsigned(freq)][length==7?0:length==13?1:2];
        if (freq==SpecialFreq::mixed && lineup==Lineup::captains) expected=length/3;
        assert(count==expected);
    }
    auto cfg=Classic::parse(base+"classic-frequent:8");
    cfg.items=Items::off;
    for (auto mode:{Mode::classic,Mode::adventure,Mode::roguelike}) {
        cfg.mode=mode;
        const Run dry(cfg);
        for (const auto& f:dry.itinerary()) assert(f.twist==Twist::none);
        auto masked=cfg;
        masked.twist_mask=5;
        const Run plan(masked);
        std::set<Twist> types;
        for (unsigned i=0;i<plan.size();++i) {
            const auto& f=plan.itinerary()[i];
            if (f.twist!=Twist::none) types.insert(f.twist);
            if (plan.journey().fork(i+1)) {
                const auto& alt=plan.journey().alternative[i];
                assert(alt.twist==f.twist && (!alt.captain || alt.twist==Twist::none));
            }
        }
        assert((types==std::set<Twist>{Twist::giant,Twist::tiny_swarm}));
    }
}

static void variety_and_enrage() {
    const std::string base="13-normal-42-variety-dynamic+-scrambles-captains-classic-boss-classic-mixed";
    assert(Classic::parse(base).twist_mask==15);
    constexpr char hex[]="0123456789abcdef";
    for (unsigned i=1;i<=127;++i) {
        auto spec=base+":";
        if (i>=16) spec+=hex[i/16];
        spec+=hex[i%16];
        auto c=Classic::parse(spec);
        assert(c.twist_mask==i && c.settings()==(i==15 ? base : spec));
    }
    for (auto token:{":00",":01",":1F",":ff",":80",":100",":1g",":1:"}) {
        try { Classic::parse(base+token); assert(false); } catch (const std::invalid_argument&) {}
    }
    for (unsigned invalid:{0,128,255}) {
        auto c=Classic::parse(base);
        c.twist_mask=invalid;
        try { c.settings(); assert(false); } catch (const std::invalid_argument&) {}
        try { Run run(c); assert(false); } catch (const std::invalid_argument&) {}
    }
    unsigned enrages=0,captains=0,duos=0;
    const std::set<unsigned> arenas{3,8,28,29,30,31};
    for (unsigned length:{7,13,25})
    for (auto mode:{Mode::classic,Mode::adventure,Mode::roguelike})
    for (unsigned seed=0;seed<64;++seed) {
        auto c=Classic::parse(base+":1f");
        c.length=length;
        c.seed=seed;
        c.mode=mode;
        if (seed%2) c.twist_mask=twist_bit(Twist::enrage);
        const Run run(c), peer(Classic::parse(c.settings()));
        auto legacy=c;
        legacy.stages=StagePool::curated;
        const Run curated(legacy);
        std::set<unsigned> seen;
        for (unsigned i=0;i<length;++i) {
            const auto& f=run.itinerary()[i];
            assert(f.stage==peer.itinerary()[i].stage && f.twist==peer.itinerary()[i].twist);
            assert(f.opponents==curated.itinerary()[i].opponents && f.twist==curated.itinerary()[i].twist);
            if (i) assert(f.stage!=run.itinerary()[i-1].stage);
            if (i+1==length) assert(f.stage==32);
            else {
                if (i%6==0) seen.clear();
                assert(arenas.count(f.stage) && seen.insert(f.stage).second);
            }
            const auto& alt=run.journey().alternative[i];
            if (alt.stage) {
                assert(alt.opponents==curated.journey().alternative[i].opponents);
                assert(arenas.count(alt.stage) && alt.stage!=f.stage);
                assert(alt.stage!=run.itinerary()[i-1].stage && alt.stage!=run.itinerary()[i+1].stage);
                assert(alt.twist==f.twist && alt.ai==peer.journey().alternative[i].ai);
            }
            if (f.twist==Twist::none) continue;
            assert(i && i+2<length && run.itinerary()[i-1].twist==Twist::none);
            if (f.twist==Twist::enrage) {
                assert(f.pilot_count() && f.extra_delay()==4 && !f.item_theme);
                assert(!alt.stage || (alt.pilot_count() && alt.extra_delay()==4));
                assert(std::string_view(f.twist_label())=="ENRAGE");
                ++enrages;
                captains+=f.captain;
                duos+=f.pilot_count()==2;
            } else assert(!(seed%2) && !f.pilot_count() && !f.captain);
        }
        for (auto style:{AIStyle::vanilla,AIStyle::competitive,AIStyle::progressive}) {
            c.ai=style;
            c.twist_mask=twist_bit(Twist::enrage);
            const Run dry(c);
            for (const auto& f:dry.itinerary()) assert(f.twist==Twist::none);
        }
    }
    assert(enrages && captains && duos);
}

static void chaos_and_twists() {
    static_assert(legacy_twists==0xf && all_twists==0x7f);
    static_assert(twist_bit(Twist::blitz)==0x20 && twist_bit(Twist::hyper)==0x40);
    const std::set<unsigned> chaos{4,5,6,7,9,10,12,13,14,17};
    const std::set<unsigned> standard{3,8,28,29,30,31,32};
    for (unsigned stage=0;stage<=33;++stage) {
        Encounter fight{stage,"",{2,20}};
        fight.ai=AIStyle::pro;
        for (auto t:{Twist::none,Twist::enrage,Twist::blitz,Twist::hyper}) {
            fight.twist=t;
            assert(fight.pilot_count()==2*standard.count(stage));
        }
    }
    for (unsigned length:{7,13,25})
    for (auto mode:{Mode::classic,Mode::adventure,Mode::roguelike})
    for (unsigned seed=0;seed<32;++seed) {
        auto c=Classic::parse("25-hard-42-chaos-pro+-scrambles-captains-classic-boss-classic-frequent:7f");
        assert(std::string_view(c.stage_label())=="Classic Chaos");
        c.length=length;
        c.mode=mode;
        c.seed=seed;
        const Run run(c), peer(Classic::parse(c.settings()));
        c.stages=StagePool::variety;
        const Run variety(c);
        std::set<unsigned> seen;
        unsigned twists=0;
        for (unsigned i=0;i<length;++i) {
            const auto& f=run.itinerary()[i];
            const auto& alt=run.journey().alternative[i];
            assert(f.stage==peer.itinerary()[i].stage && f.twist==peer.itinerary()[i].twist);
            assert(f.opponents==variety.itinerary()[i].opponents);
            assert(f.twist!=Twist::enrage);
            if (i+1==length) {
                assert(f.stage==32 && f.supports_pro() && f.twist==Twist::none);
                continue;
            }
            if (i%10==0) seen.clear();
            assert(chaos.count(f.stage) && seen.insert(f.stage).second && !f.pilot_count());
            if (i) assert(f.stage!=run.itinerary()[i-1].stage);
            if (alt.stage) {
                assert(chaos.count(alt.stage) && !alt.pilot_count() && alt.twist==f.twist);
                assert(alt.stage==peer.journey().alternative[i].stage);
                assert(alt.opponents==variety.journey().alternative[i].opponents);
                assert(alt.stage!=f.stage && alt.stage!=run.itinerary()[i-1].stage &&
                       alt.stage!=run.itinerary()[i+1].stage);
            }
            twists|=twist_bit(f.twist);
        }
        if (length==25) assert(twists==0x6f);
    }
}

static void solo_credit() {
    std::set<unsigned> full,close;
    const Finish p1{P::a,35}, absent{P::b,{}};
    for (unsigned seed=0;seed<100;++seed) {
        Classic c{7,Difficulty::easy,seed};
        c.solo_format=SoloFormat::outnumbered;
        for (unsigned fight:{1u,3u,6u}) {
            const auto r=Run::single_fight(c,fight);
            const unsigned n=r.upcoming().enemy_count;
            Credit credit{1,{n,0},n,600};
            if (r.challenge()==Challenge::full_credit) {
                full.insert(n);
                assert(r.meets_goal(p1,absent,900,credit));
                --credit.kos[0];
                assert(!r.meets_goal(p1,absent,900,credit));
            } else if (r.challenge()==Challenge::close) {
                close.insert(n);
                assert(r.meets_goal(p1,absent,900,credit));
                ++credit.gap;
                assert(!r.meets_goal(p1,absent,900,credit));
            }
        }
    }
    assert(full==std::set<unsigned>({1,2,3}) && close==std::set<unsigned>({2,3}));
}

int main() {
    solo_credit();
    for (unsigned n:{7u,13u,25u}) for (auto fmt:{SoloFormat::one_v_one,SoloFormat::outnumbered}) {
        Classic c{n,Difficulty::normal,42};
        assert(c.settings()==std::to_string(n)+"-normal-42-curated-competitive-off-shuffle-classic-elite");
        c.solo_format=fmt;
        Run r(Classic::parse(c.settings()));
        assert(r.true_solo());
        for (unsigned i=0;i<n;++i) {
            auto f=r.itinerary()[i];
            unsigned count=fmt==SoloFormat::one_v_one ? 1 : i<n/3 ? 1 : i>=n-n/3 ? 3 : 2;
            assert(f.enemy_count==count);
            if (count==1) assert(f.stocks(f.opponents[0])==1u+(milestone(i+1)||i+1==n));
            if (count==3) assert(f.opponents[2]!=f.opponents[0] && f.opponents[2]!=f.opponents[1]);
            auto g=f.challenge;
            assert(g==Challenge::none || g==Challenge::quick || g==Challenge::light || g==Challenge::sprint ||
                   g==Challenge::guard_a || g==Challenge::full_credit || (count>1 && g==Challenge::close));
        }
        c.goals=Goals::off;
        Run quiet(c);
        for (unsigned i=0;i<n;++i)
            assert(r.itinerary()[i].opponents==quiet.itinerary()[i].opponents);
        c.mode=Mode::bossrush;
        c.ai=AIStyle::pro;
        Run rush(c);
        for (unsigned i=0;i<n;++i) {
            const auto& f=rush.itinerary()[i];
            assert(f.stocks(f.opponents[0])==(f.enemy_count>1 ? 1u : i+1==n ? 3u : 2u));
            for (auto id:f.enemies()) if (id!=f.opponents[0]) assert(f.stocks(id)==1);
        }
        r.enable_survival();
        r.finish(r.id(),{P::a,{}},{P::b,50});
        assert(r.phase()==Phase::defeat && r.objective()==Objective::missed);
    }
    for (unsigned length:{7,13,25}) for (unsigned seed=0;seed<64;++seed) {
        auto c=Classic::parse("7-hard-42-competitive-dynamic+-off-captains-classic-boss-bossrush-off-std-all-standard");
        c.length=length;
        c.seed=seed;
        assert(unsigned(c.mode)==3 && std::string_view(c.mode_label())=="Boss Rush");
        Run a(c),b(Classic::parse(c.settings()));
        std::set<std::array<std::uint8_t,3>> teams;
        for (unsigned n=1;n<=length;++n) {
            const auto& f=a.upcoming();
            const bool duo=milestone(n) || n==length;
            assert(teams.insert(f.opponents).second);
            assert(!a.journey().fork(n) && f.opponents==b.itinerary()[n-1].opponents);
            assert(f.pilot_count() && f.level>=7 && f.level<=9 && (n!=length || f.level==9));
            assert(f.stocks(f.opponents[0])==2 && f.stocks(f.opponents[1])==1u+duo);
            assert(duo ? f.finale==Finale::boss : f.captain);
            win(a);
            assert(a.decision()==Decision::none);
            if (n<length) agree(a,Choice::save);
        }
        assert(a.phase()==Phase::victory);
    }
    for (auto mode:{BossMode::bosses,BossMode::off,BossMode::all})
    for (auto speed:{ProSpeed::standard,ProSpeed::fast,ProSpeed::chill}) {
        Classic c{7,Difficulty::normal,42};
        c.boss_mode=mode;
        c.pro_speed=speed;
        for (bool ff:{true,false}) {
            c.friendly_fire=ff;
            auto parsed=Classic::parse(c.settings());
            assert(parsed.boss_mode==mode && parsed.pro_speed==speed && parsed.friendly_fire==ff);
            Run run(parsed);
            assert(run.upcoming().boss_mode==mode && run.upcoming().pro_speed==speed);
        }
    }
    chaos_and_twists();
    variety_and_enrage();
    director();
    rules();
    Run demo(Classic::parse("13-hard-33811"));
    assert(demo.upcoming().stage == 28 && demo.upcoming().level == 5);
    assert(demo.upcoming().opponents[0] == 2 && demo.upcoming().opponents[1] == 20);
    win(demo);
    agree(demo, static_cast<Choice>(3));
    assert(demo.phase() == Phase::rest && demo.hearts() == 4);
    for (auto bad : {"7-unknown-4", "13-normal", "8-hard-0", "25-easy-4294967296", "7-hard--1",
                     "7-easy-0-", "7-easy-1-fountain", "7-easy-0-home-", "7-easy-1-home-unfair",
                     "7-easy-4-home-vanilla-", "7-easy-1-home-vanilla-all", "7-easy-1-home-vanilla-off-extra"}) {
        try {
            Run invalid(Classic::parse(bad));
            assert(false);
        } catch (const std::invalid_argument&) {
        }
    }
    continues();
    hearts();
    for (unsigned n : {7, 13, 25})
        for (unsigned seed = 0; seed < 128; ++seed) {
            routes(n, seed);
            pools(n, seed);
        }
    std::cout << "Classic route tests passed\n";
}

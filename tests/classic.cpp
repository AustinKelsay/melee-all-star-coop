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
        for (auto cpu : f.opponents) {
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
            for (auto cpu : themed.opponents) {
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

int main() {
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

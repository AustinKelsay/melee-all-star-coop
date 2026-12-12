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

int main() {
    Run demo(Classic::parse("13-hard-33811"));
    assert(demo.upcoming().stage == 28 && demo.upcoming().level == 5);
    assert(demo.upcoming().opponents[0] == 2 && demo.upcoming().opponents[1] == 20);
    win(demo);
    agree(demo, static_cast<Choice>(3));
    assert(demo.phase() == Phase::rest && demo.hearts() == 4);
    for (auto bad : {"7-unknown-4", "13-normal", "8-hard-0", "25-easy-4294967296", "7-hard--1"}) {
        try {
            Run invalid(Classic::parse(bad));
            assert(false);
        } catch (const std::invalid_argument&) {
        }
    }
    continues();
    hearts();
    for (unsigned n : {7, 13, 25})
        for (unsigned seed = 0; seed < 128; ++seed)
            routes(n, seed);
    std::cout << "Classic route tests passed\n";
}

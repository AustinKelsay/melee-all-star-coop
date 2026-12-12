#ifdef NDEBUG
#undef NDEBUG
#endif
#include "run.hpp"
#include <cassert>
#include <set>
#include <iostream>
using namespace campaign;
using C = Challenge;
using P = Player;

void vote(Run& r, Choice choice = Choice::save) {
    for (auto p : {P::a, P::b})
        r.confirm(r.id(), r.ballot(), p, choice);
}

void schedules() {
    std::set<C> found;
    std::set<unsigned> first;
    for (unsigned length : {7, 13, 25})
        for (unsigned seed = 0; seed < 128; ++seed) {
            Run r({length, Difficulty::normal, seed}), peer({length, Difficulty::normal, seed});
            unsigned offered = 0;
            std::set<C> deck;
            C previous = C::none;
            for (unsigned n = 1; n <= length; ++n) {
                const auto goal = r.challenge();
                assert(goal == peer.challenge() && goal == r.upcoming().challenge);
                if (goal != C::none) {
                    assert(n < length && previous == C::none);
                    if (!offered)
                        first.insert(n);
                    found.insert(goal);
                    if (offered % 4 == 0)
                        deck.clear();
                    assert(deck.insert(goal == C::guard_b ? C::guard_a : goal).second);
                    ++offered;
                }
                if (n % 3 == 0)
                    assert(offered == n / 3);
                previous = goal;
                for (auto run : {&r, &peer}) {
                    run->finish(run->id(), {P::a, 0}, {P::b, 0}, 300);
                    assert(run->challenge() == goal && run->earned_hearts() == offered);
                    if (n < length)
                        vote(*run);
                }
            }
            assert(r.phase() == Phase::victory && r.earned_hearts() == length / 3);
        }
    assert(found.size() == 5 && first.size() == 3);
    Run short_run;
    assert(short_run.challenge() == C::none);
}
void awards() {
    Run r(Classic::parse("13-normal-33811"));
    assert(r.challenge() == C::together && !r.rewarded());
    r.enable_survival();
    auto id = r.id();
    r.finish(id, {P::a, 5}, {P::b, 8}, 364);
    assert(r.phase() == Phase::rest && r.rewarded() && r.hearts() == 4 && r.earned_hearts() == 1);
    r.finish(id, {P::a, 5}, {P::b, 8}, 364);
    r.confirm(id, 1, P::a, Choice::save);
    r.confirm(id, 1, P::b, Choice::heal_a);
    assert(r.revote() && r.hearts() == 4 && r.earned_hearts() == 1);
    vote(r, Choice::heal_a);
    assert(r.hearts() == 3 && r.damage(P::a) == 0 && r.damage(P::b) == 8 && !r.rewarded());
    r.finish(id, {P::a, 0}, {P::b, 0}, 120);
    assert(r.phase() == Phase::fight && r.hearts() == 3);
    r.restart();
    assert(r.earned_hearts() == 0 && r.hearts() == 3 && !r.rewarded());
}

void boundaries() {
    Run r({13, Difficulty::normal, 42});
    r.finish(r.id(), {P::b, 85}, {P::a, 120}, 400);
    assert(r.upcoming().challenge == C::guard_a);
    vote(r);
    assert(r.goal_progress({P::b, {}}, {P::a, 145}, 999).detail=="P1 +25% / +25%");
    assert(!r.goal_progress({P::b, 0}, {P::a, 146}, 999).on_target);
    assert(r.meets_goal({P::b, {}}, {P::a, 145}, 999));
    assert(!r.meets_goal({P::b, 0}, {P::a, 146}, 999));
    r.finish(r.id(), {P::a, {}}, {P::b, 0}, 999);
    assert(!r.rewarded() && r.damage(P::a) == 100 && r.phase() == Phase::rest);
    Run guard({7, Difficulty::easy, 15});
    assert(guard.challenge() == C::guard_b);
    assert(guard.goal_progress({P::b, 25},{P::a, {}},1).on_target);
    assert(guard.meets_goal({P::b, 25}, {P::a, {}}, 999));
    assert(!guard.meets_goal({P::a, 0}, {P::b, 26}, 999));
    Run light({7, Difficulty::easy, 2});
    assert(light.challenge() == C::light);
    assert(light.goal_progress({P::b, 55},{P::a, 5},500).detail=="Team +60% / +60%");
    assert(!light.goal_progress({P::a, 6},{P::b, 55},500).on_target);
    assert(light.meets_goal({P::a, 5}, {P::b, 55}, 500));
    assert(!light.meets_goal({P::a, 6}, {P::b, 55}, 500));
    assert(!light.meets_goal({P::b, {}}, {P::a, 0}, 500));
    Run quick({7, Difficulty::normal, 18});
    assert(quick.challenge() == C::quick);
    assert(quick.goal_progress({P::b, {}},{P::a, 20},2699).detail=="1s left");
    assert(quick.goal_progress({P::b, {}},{P::a, 20},2700).on_target);
    assert(!quick.goal_progress({P::b, {}},{P::a, 20},2701).on_target);
    assert(!quick.meets_goal({P::b, 0}, {P::a, 0}, 2701));
    assert(!quick.meets_goal({P::b, 0}, {P::a, 0}, 0));
    auto stale = quick.id();
    quick.enable_survival();
    quick.finish(stale, {P::a, {}}, {P::b, {}}, 150);
    assert(quick.can_continue() && !quick.rewarded() && !quick.earned_hearts());
    quick.resume();
    assert(quick.challenge() == C::quick && quick.hearts() == 2);
    quick.finish(stale, {P::a, 0}, {P::b, 0}, 150);
    assert(quick.hearts() == 2 && !quick.rewarded());
    quick.finish(quick.id(), {P::b, {}}, {P::a, 160}, 2700);
    assert(quick.rewarded() && quick.hearts() == 3 && quick.objective() == Objective::missed);
    assert(quick.damage(P::b) == 100);
}

void last_heart() {
    Run r({7, Difficulty::easy, 7});
    for (int i = 0; i < 2; ++i) {
        r.finish(r.id(), {P::a, 115}, {P::b, 60}, 600);
        vote(r, Choice::heal_a);
    }
    assert(!r.hearts() && r.challenge() == C::together);
    r.finish(r.id(), {P::a, 115}, {P::b, 60}, 600);
    assert(r.hearts() == 1 && r.rewarded());
    vote(r, Choice::heal_b);
    assert(!r.hearts() && !r.damage(P::b));
}
int main() {
    schedules();
    awards();
    boundaries();
    last_heart();
    std::cout << "Challenge schedules and rewards passed\n";
}

#include "rules.hpp"
#include "awards.hpp"
#include <cassert>

using namespace campaign;

int main() {
    const auto boss = Classic::parse("7-easy-33811-curated-vanilla-curated-themed-teamwork-boss");
    Run fight = Run::single_fight(boss, 7);
    assert(fight.single() && fight.number()==7 && fight.size()==7);
    assert(!fight.cleared() && !fight.hearts() && !fight.goals_met());
    assert(!competitive(fight) && !fight.can_continue());
    const auto opponents = fight.upcoming().opponents;
    assert(fight.upcoming().level==6 && fight.upcoming().stage==32);
    for (auto rival : fight.upcoming().enemies()) assert(fight.upcoming().stocks(rival)==2);
    fight.enable_survival();
    assert(fight.objective()==Objective::off);
    const auto stale = fight.id();
    fight.finish(stale, {Player::a,{}}, {Player::b,{}});
    assert(fight.phase()==Phase::defeat && !fight.can_continue());
    fight.restart();
    assert(fight.id().run==stale.run+1 && fight.id().encounter==1);
    assert(fight.number()==7 && fight.classic()->seed==boss.seed && fight.review().rows.empty());
    fight.finish(stale, {Player::a,0}, {Player::b,0});
    assert(fight.phase()==Phase::fight);
    fight.finish(fight.id(), {Player::a,10}, {Player::b,{}});
    assert(fight.phase()==Phase::victory && fight.cleared()==1 && fight.defeated(0)==opponents);
    assert(Awards(0).update(fight)==0);
    fight.restart();
    assert(fight.upcoming().opponents==opponents && !fight.cleared() && !fight.damage(Player::a));
    for (unsigned n : {0u,8u}) {
        try { Run::single_fight(boss,n); assert(false); }
        catch (const std::out_of_range&) {}
    }

    auto doubles = Classic::parse("13-normal-33811-curated-progressive-off-themed-doubles-encore");
    for (unsigned length : {7u,13u,25u}) {
        doubles.length = length;
        const Run full(doubles);
        for (unsigned n=1; n<=length; ++n) {
            auto one=Run::single_fight(doubles,n);
            const auto& expected=full.itinerary().at(n-1);
            const auto& actual=one.upcoming();
            assert(actual.opponents==expected.opponents && actual.stage==expected.stage);
            assert(actual.challenge==expected.challenge && actual.theme==expected.theme);
            assert(actual.level==expected.level && actual.finale==expected.finale);
            assert(competitive(one)==(n>length/2));
            one.finish(one.id(),{Player::a,13},{Player::b,7},300);
            assert(one.phase()==Phase::victory && one.cleared()==1 && !one.carryover(Choice::save));
            assert(one.review().rows.size()==1 && one.review().rows[0].number==n);
            assert(!one.hearts() && !one.goals_met() && !one.rewarded());
            one.restart();
            assert(one.number()==n && one.single() && one.damage(Player::b)==0);
        }
    }
    auto goal=Run::single_fight(boss,1);
    for (unsigned frames : {3600u,3601u}) {
        goal.finish(goal.id(),{Player::a,13},{Player::b,10},frames);
        assert(goal.goals_played()==1 && !goal.goals_met() && !goal.hearts());
        assert(goal.review().rows[0].bonus==(frames==3600));
        assert(!goal.goal_result().empty() && !goal.rewarded() && !Awards(0).update(goal));
        goal.restart();
    }
}

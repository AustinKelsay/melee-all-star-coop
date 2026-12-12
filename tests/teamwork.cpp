#include "run.hpp"
#include <cassert>
#include <set>
#include <string>
using namespace campaign;

static void vote(Run& game, Choice second=Choice::save) {
    game.confirm(game.id(),game.ballot(),Player::a,Choice::save);
    game.confirm(game.id(),game.ballot(),Player::b,second);
}

int main() {
    using C = Challenge;
    const auto config=Classic::parse("13-normal-33811-curated-competitive-off-shuffle-teamwork");
    assert(config.goals==Goals::teamwork);
    Run run(config);
    assert(run.challenge()==C::sprint);
    const Finish a{Player::a,40}, b{Player::b,10}, lost{Player::b,{}};
    assert(!run.meets_goal(a,b,0) && !run.meets_goal(a,b,3601));
    assert(run.meets_goal(b,a,3600) && !run.meets_goal(a,lost,600));
    const auto old=run.id();
    run.finish(old,{Player::a,{}},lost,60);
    assert(run.phase()==Phase::defeat && !run.goals_played() && run.goal_result().empty());
    run.resume();
    run.finish(old,a,b,600);
    assert(run.phase()==Phase::fight && !run.goals_played());
    run.finish(run.id(),a,b,3599);
    assert(run.goal_result()=="60s / 60s" && run.rewarded() && run.goals_played()==1);
    run.finish(run.id(),a,b,3900);
    vote(run,Choice::heal_b);
    assert(run.revote() && run.earned_hearts()==1 && run.goals_played()==1);
    vote(run);
    assert(run.goal_result().empty() && run.hearts()==4);
    std::set<C> seen{C::sprint};
    auto settings=config;
    settings.goals=Goals::off;
    Run off(settings);
    settings.goals=Goals::classic;
    Run classic(settings);
    for (int i=1;i<=13;++i) {
        assert(off.challenge()==C::none);
        assert(off.upcoming().opponents==classic.upcoming().opponents);
        if (i>1) {
            assert(run.upcoming().opponents==classic.upcoming().opponents);
            const auto goal=run.challenge();
            assert((goal==C::none)==(classic.challenge()==C::none));
            if (goal!=C::none) assert(seen.insert(goal).second);
            if (goal==C::cover) {
                assert(run.meets_goal({Player::a,120},{Player::b,20},800));
                assert(!run.meets_goal({Player::b,21},{Player::a,51},800));
            }
            if (goal==C::tandem) {
                assert(run.meets_goal({Player::a,80},{Player::b,50},800));
                assert(!run.meets_goal({Player::b,51},a,800));
            }
            if (goal!=C::none) assert(!run.meets_goal(a,lost,600));
            run.finish(run.id(),a,b,600);
            vote(run);
        }
        for (auto r:{&classic,&off}) {
            r->finish(r->id(),a,b,600);
            vote(*r);
        }
    }
    assert(seen.size()==4 && run.goals_played()==4 && run.earned_hearts()==4 && !off.goals_played());
    run.restart();
    assert(!run.goals_played() && run.classic()->goals==Goals::teamwork);
    Run miss(config);
    miss.finish(miss.id(),a,b,3601);
    assert(!miss.rewarded() && miss.goals_played()==1 && miss.goal_result()=="61s / 60s");
    Run ko(config);
    ko.finish(ko.id(),a,lost,2000);
    assert(!ko.rewarded() && ko.goal_result()=="P2 KO");
}

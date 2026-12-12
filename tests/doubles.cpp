#include "run.hpp"
#include <cassert>
#include <set>
using namespace campaign;
using C=Challenge;
using P=Player;

int main() {
    auto config=Classic::parse("13-normal-33811-home-progressive-curated-themed-doubles-encore");
    Run run(config);
    assert(config.goals==Goals::doubles);
    const Finish a{P::a,42}, b{P::b,10}, lost{P::b,{}};
    const Credit both{3,{1,1},2,600};
    assert(run.challenge()==C::one_two);
    assert(!run.meets_goal(a,b,900));
    assert(run.meets_goal(b,a,900,both));
    assert(run.meets_goal(a,lost,900,Credit{0,{0,0},2,600}));
    assert(!run.meets_goal(a,b,900,Credit{3,{1,1},2,601}));
    assert(!run.meets_goal(a,b,900,Credit{3,{1,0},1,120}));
    assert(run.goal_progress(a,b,900,Credit{1,{1,0},1,120}).detail=="8s left");
    assert(run.goal_progress(a,b,900,Credit{1,{1,0},1,601}).detail=="Time up");
    assert(run.goal_progress(a,b,900,Credit{}).pending);
    const auto old=run.id();
    run.finish(old,{P::a,{}},lost,900,both);
    assert(run.can_continue() && !run.goals_played() && !run.rewarded());
    run.resume();
    run.finish(old,a,b,900,both);
    assert(run.phase()==Phase::fight && run.hearts()==3);
    for (unsigned n=1;n<=13;++n) {
        const auto goal=run.challenge();
        if (n==5) {
            assert(goal==C::split_kos);
            assert(run.goal_progress(a,b,900,Credit{1,{1,0},1,5}).pending);
            assert(!run.goal_progress(a,b,900,Credit{1,{0,0},1,5}).pending);
            assert(run.meets_goal(lost,a,900,both));
            assert(!run.meets_goal(a,b,900,Credit{3,{2,0},2,80}));
        }
        if (n==7) {
            assert(goal==C::tag_team);
            assert(!run.meets_goal(a,b,900,Credit{1,{1,1},2,50}));
            assert(run.goal_progress(b,a,900,Credit{1,{1,0},1,20}).detail=="P2 needs a hit");
            assert(run.goal_progress(lost,a,900,Credit{1,{1,0},1,20}).detail=="P2 no hit");
            assert(run.meets_goal(a,lost,900,Credit{3,{0,0},2,610}));
        }
        if (n==10) {
            assert(goal==C::full_credit);
            assert(run.goal_progress(a,b,900,Credit{2,{0,1},1,40}).pending);
            assert(run.meets_goal(a,b,900,Credit{1,{2,0},2,610}));
            assert(!run.meets_goal(b,a,900,Credit{3,{1,0},2,610}));
        }
        run.finish(run.id(),b,a,900,both);
        if (n==13) break;
        assert((goal!=C::none)==run.rewarded());
        if (goal!=C::none) assert(!run.goal_result().empty());
        if (n==1) {
            assert(run.goal_result()=="10s / 10s" && run.hearts()==4);
            run.confirm(run.id(),run.ballot(),P::a,Choice::heal_a);
            run.confirm(run.id(),run.ballot(),P::b,Choice::save);
            assert(run.revote() && run.hearts()==4);
        }
        for (auto player:{P::a,P::b}) run.confirm(run.id(),run.ballot(),player,Choice::save);
    }
    assert(run.earned_hearts()==4 && run.goals_played()==4);
    for (auto length:{7u,13u,25u}) for (unsigned seed=0;seed<128;seed++) {
        config.length=length;
        config.seed=seed;
        config.goals=Goals::classic;
        Run reference(config);
        config.goals=Goals::doubles;
        Run other(config);
        std::set<C> deck;
        for (unsigned i=0;i<length;i++) {
            const auto& x=reference.itinerary()[i];
            const auto& y=other.itinerary()[i];
            assert(x.stage==y.stage && x.opponents==y.opponents && x.level==y.level);
            assert((x.challenge==C::none)==(y.challenge==C::none));
            if (y.challenge!=C::none) {
                if (deck.size()==4) deck.clear();
                assert(deck.insert(y.challenge).second);
            }
        }
    }
}

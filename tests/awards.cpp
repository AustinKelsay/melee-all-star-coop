#include "awards.hpp"
#include <cassert>
using namespace campaign;
int main() {
    auto config=Classic::parse("7-easy-33811-curated-competitive-off-shuffle-teamwork");
    Run run(config);
    Awards awards(0);
    assert(!awards.update(run));
    auto win=[&]{ run.finish(run.id(),{Player::a,5},{Player::b,8},120); };
    win();
    assert(awards.update(run)==1 && awards.fresh()==1);
    assert(!awards.update(run) && awards.fresh()==1);
    const auto split=run.ballot();
    run.confirm(run.id(),split,Player::a,Choice::save);
    run.confirm(run.id(),split,Player::b,Choice::heal_b);
    assert(!awards.update(run) && !awards.fresh());
    Awards relaunch(1);
    Run again(config);
    again.finish(again.id(),{Player::a,5},{Player::b,8},120);
    assert(!relaunch.update(again) && !relaunch.fresh());
    for (unsigned i=1;i<7;++i) {
        for (auto p : {Player::a,Player::b}) run.confirm(run.id(),run.ballot(),p,run.hearts()?Choice::heal_a:Choice::save);
        assert(!awards.update(run) && !awards.fresh());
        if (i==1) {
            run.finish(run.id(),{Player::a,{}},{Player::b,{}});
            assert(!awards.update(run));
            run.resume();
            assert(!awards.update(run));
        }
        win();
        if (i!=6) assert(!awards.update(run));
    }
    assert(run.phase()==Phase::victory && !run.hearts());
    assert(awards.update(run)==(2|4|8));
    assert(!awards.update(run));
    run.restart();
    assert(!awards.update(run) && !awards.fresh());
    run.enable_survival();
    for (unsigned i=1;i<=7;++i) {
        win();
        if (i==7) break;
        for (auto p : {Player::a,Player::b}) run.confirm(run.id(),run.ballot(),p,Choice::save);
    }
    assert(awards.update(run)==16 && awards.earned()==31);
    config.goals=Goals::doubles;
    Run partners(config);
    Awards restored(31);
    auto vote=[&]{
        for (auto p:{Player::a,Player::b}) partners.confirm(partners.id(),partners.ballot(),p,Choice::save);
        assert(!restored.update(partners) && !restored.fresh());
    };
    for (unsigned n=1;n<=5;++n) {
        if (n==5) {
            partners.finish(partners.id(),{Player::a,{}},{Player::b,{}});
            assert(!restored.update(partners) && partners.earned_hearts()==1);
            partners.resume();
            assert(!restored.update(partners));
        }
        partners.finish(partners.id(),{Player::a,5},{Player::b,8},120,Credit{3,{1,1},2,45});
        assert(restored.update(partners)==(n==5 ? 32u : 0u));
        if (n<5) vote();
    }
    assert(restored.earned()==63 && restored.fresh()==32);
    assert(!restored.update(partners) && restored.fresh()==32);
    assert(!Awards(63).update(partners));
    partners.confirm(partners.id(),partners.ballot(),Player::a,Choice::heal_a);
    partners.confirm(partners.id(),partners.ballot(),Player::b,Choice::save);
    assert(partners.revote() && !restored.update(partners) && !restored.fresh());
    vote();

    Run staged=Run::finale_rehearsal(config);
    staged.finish(staged.id(),{Player::a,5},{Player::b,8});
    assert(!Awards(0).update(staged));
}

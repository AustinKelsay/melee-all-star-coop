#include "awards.hpp"
#include <cassert>
using namespace campaign;
int main() {
    assert(Awards::parse_clears("0x2000001")==33554433);
    assert(Awards::parse_clears("00019")==19);
    assert(Awards::parse_clears("0X3FFFFFF")==Awards::all_fighters);
    assert(!Awards::parse_clears("-1") && !Awards::parse_clears("2junk"));
    assert(!Awards::parse_clears(nullptr) && !Awards::parse_clears("4294967296"));
    assert(Awards(0,~0u).fighter_clears==Awards::all_fighters);
    auto config=Classic::parse("7-easy-33811-curated-competitive-off-shuffle-teamwork");
    // Goals and path rewards can both be paid in a branching campaign.
    // Neither should appear in the permanent Classic collection.
    for (auto mode:{Mode::adventure,Mode::roguelike}) {
        auto branch=config;
        branch.mode=mode;
        Run journey(branch);
        Awards classic_only(0);
        journey.finish(journey.id(),{Player::a,0},{Player::b,0},120);
        assert(journey.rewarded());
        assert(!classic_only.update(journey) && !classic_only.earned());
    }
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
    assert(awards.update(run,{0,20},true)==(2|4|8|64));
    assert(awards.fighter_clears==1 && awards.new_fighters()==1);
    assert(awards.run_medals()==(1|2|4|8)); // Includes Teamwork from the first Rest.
    assert(awards.new_finale() && awards.cleared(Finale::elite) && !awards.cleared(Finale::encore));
    assert(!awards.update(run) && awards.new_fighters()==1);
    run.restart();
    assert(!awards.update(run) && !awards.fresh());
    assert(!awards.new_fighters() && !awards.run_medals());
    run.enable_survival();
    for (unsigned i=1;i<=7;++i) {
        win();
        if (i==7) break;
        for (auto p : {Player::a,Player::b}) run.confirm(run.id(),run.ballot(),p,Choice::save);
    }
    assert(awards.update(run,{2,25},false)==16 && awards.earned()==31);
    assert(awards.fighter_clears==(1|4|(1u<<25)));
    assert(!awards.update(run,{3,4},false) && awards.fighter_clears==(1|4|(1u<<25)));
    assert(awards.new_fighters()==(4|(1u<<25)) && awards.run_medals()==16);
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
            assert(!restored.update(partners) && partners.goals_met()==1);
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

    for (auto ending:{Finale::elite,Finale::encore,Finale::boss}) {
        config.finale=ending;
        config.goals=Goals::off;
        Run test(config);
        Awards collection(63);
        for (unsigned i=1;i<7;++i) {
            test.finish(test.id(),{Player::a,5},{Player::b,0});
            assert(!collection.update(test) && !collection.cleared(ending));
            for (auto p:{Player::a,Player::b}) test.confirm(test.id(),test.ballot(),p,Choice::save);
        }
        test.finish(test.id(),{Player::a,{}},{Player::b,{}});
        assert(!collection.update(test) && !collection.cleared(ending));
        test.resume();
        test.finish(test.id(),{Player::a,12},{Player::b,{}});
        const auto flag=64u<<unsigned(ending);
        assert(collection.update(test)==flag && collection.new_finale());
        assert(collection.earned()==63 && collection.cleared(ending));
        assert(!collection.update(test));
        Awards reloaded(63|flag,1);
        assert(!reloaded.update(test,{9,9},false) && !reloaded.new_finale() && reloaded.cleared(ending));
        assert(reloaded.fighter_clears==(1|512) && reloaded.new_fighters()==512);
        Awards partial(63|flag,512);
        assert(!partial.update(test,{9,2}) && partial.new_fighters()==4 && !partial.run_medals());
        Awards repeat(63|flag,512|4);
        assert(!repeat.update(test,{9,2}) && !repeat.new_fighters());
        for (auto other:{Finale::elite,Finale::encore,Finale::boss})
            assert(reloaded.cleared(other)==(other==ending));
    }

    Run staged=Run::finale_rehearsal(config);
    staged.finish(staged.id(),{Player::a,5},{Player::b,8});
    Awards preview(0);
    assert(!preview.update(staged,{2,20},false) && !preview.fighter_clears);
    auto single=Run::single_fight(config,7);
    single.finish(single.id(),{Player::a,5},{Player::b,8});
    assert(!preview.update(single,{2,20},false) && !preview.fighter_clears);
}

#include "awards.hpp"
#include <cassert>
using namespace campaign;
int main() {
    {
        Classic c{7,Difficulty::easy,42};
        c.solo_format=SoloFormat::one_v_one;
        Run run(c);
        run.enable_survival();
        while (run.phase()==Phase::fight) {
            run.finish(run.id(),{Player::a,1},{Player::b,{}});
            if (run.phase()==Phase::rest) run.confirm(run.id(),run.ballot(),Player::a,Choice::save);
        }
        Awards solo(0);
        solo.update(run,{2,20});
        assert(run.objective()==Objective::earned && solo.new_fighters()==(1u<<2));
    }
    assert(Awards::parse_clears("0x2000001")==33554433);
    assert(Awards::parse_clears("00019")==19);
    assert(Awards::parse_clears("0X3FFFFFF")==Awards::all_fighters);
    assert(!Awards::parse_clears("-1") && !Awards::parse_clears("2junk"));
    assert(!Awards::parse_clears(nullptr) && !Awards::parse_clears("4294967296"));
    assert(Awards(0,~0u).fighter_clears==Awards::all_fighters);
    auto config=Classic::parse("7-easy-33811-curated-competitive-off-shuffle-teamwork");
    {
        auto branch=config;
        branch.length=13;
        branch.mode=Mode::adventure;
        Run summit(branch);
        for (unsigned n=1;n<=7;++n) {
            summit.finish(summit.id(),{Player::a,10},{Player::b,20},120);
            if (summit.decision()==Decision::fork)
                for (auto p:{Player::a,Player::b}) summit.choose(summit.id(),summit.ballot(),p,1);
            for (auto p:{Player::a,Player::b}) summit.confirm(summit.id(),summit.ballot(),p,Choice::save);
        }
        assert(summit.upcoming().path==Path::summit);
        const auto before=summit.hearts();
        summit.finish(summit.id(),{Player::a,30},{Player::b,40},120);
        assert(summit.goal_earned() && summit.hearts()==before);
        assert(summit.review().rows.back().prize.recovery && !summit.review().rows.back().prize.hearts);
        assert(!summit.damage(Player::a) && !summit.damage(Player::b));
        assert(Awards(0).update(summit)==1);
    }
    for (auto mode:{Mode::adventure,Mode::roguelike,Mode::bossrush}) {
        auto branch=config;
        branch.mode=mode;
        if (mode==Mode::bossrush) branch.finale=Finale::boss;
        Run goal(branch);
        goal.finish(goal.id(),{Player::a,0},{Player::b,0},120);
        assert(goal.goal_earned() && Awards(0).update(goal)==1);
        branch.goals=Goals::off;
        Run journey(branch);
        Awards collection(0);
        const unsigned medal=mode==Mode::adventure ? 512 : mode==Mode::roguelike ? 1024 : 2048;
        for (unsigned n=1;n<=7;++n) {
            journey.finish(journey.id(),{Player::a,0},{Player::b,0},120);
            if (n==7) break;
            // Adventure pays path rewards with goals off. These aren't Teamwork.
            assert(!collection.update(journey));
            while (journey.decision()!=Decision::none) {
                const auto pick=journey.initial_selection();
                for (auto p:{Player::a,Player::b}) journey.choose(journey.id(),journey.ballot(),p,pick);
            }
            for (auto p:{Player::a,Player::b}) journey.confirm(journey.id(),journey.ballot(),p,Choice::save);
        }
        const unsigned earned=medal|2|(journey.hearts()?0:8);
        assert(collection.update(journey,{2,20})==(earned|Awards::clear_bit(branch.finale)));
        assert(collection.run_medals()==earned && collection.new_finale());
        assert(collection.fighter_clears==(4|(1u<<20)));
        Awards restored(511);
        assert(restored.update(journey)==medal && !restored.new_finale());
        assert(restored.before_update().earned()==63 && restored.earned()==(63|medal));
        assert(!Awards(4095).update(journey));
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

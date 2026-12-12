#include "panel.hpp"
#include <cassert>
#include <iostream>
using namespace campaign;

int main() {
    Run run({25,Difficulty::easy,33811});
    assert(run.cleared() == 0);
    auto hidden = [&](unsigned index) {
        try { run.defeated(index); }
        catch (const std::out_of_range&) { return true; }
        return false;
    };
    assert(hidden(0));
    for (unsigned i=0; i<25; ++i) {
        const auto pair = run.upcoming().opponents;
        if (i==3) {
            run.finish(run.id(),{Player::a,{}},{Player::b,{}});
            assert(run.cleared()==3);
            run.resume();
        }
        const auto id=run.id();
        run.finish(id,{Player::a,39},{Player::b,{}});
        run.finish(id,{Player::b,0},{Player::a,0});
        assert(run.cleared()==i+1 && run.defeated(i)==pair && hidden(i+1));
        if (i==24) break;
        assert(run.damage(Player::b)==100);
        run.confirm(id,run.ballot(),Player::b,Choice::save);
        run.confirm(id,run.ballot(),Player::a,Choice::heal_b);
        assert(run.revote() && run.cleared()==i+1);
        for (auto p : {Player::a,Player::b}) run.confirm(id,run.ballot(),p,Choice::save);
        assert(run.cleared()==i+1);
    }
    assert(run.phase()==Phase::victory);
    run.restart();
    assert(run.cleared()==0);

    Panel p;
    p.enter(Screen::rest,1);
    Pads keys{};
    keys[0].up=true;
    p.update(keys,true,true);
    assert(!p.history);  // No accidental roster while holding up after combat.
    p.update({},true,true);
    keys[1].confirm=keys[1].right=true;
    p.update(keys,true,true);
    assert(p.history && !p.locked[1] && p.choice[1]==Choice::save);
    keys[0]={};
    p.update(keys,true,true);
    assert(!p.history && !p.locked[1] && p.choice[1]==Choice::save);
    p.update({},true,true);
    p.update(keys,true,true);
    assert(p.locked[1] && p.choice[1]==Choice::heal_a);
    p.enter(Screen::rest,2);
    p.update({},true,true);
    keys={};
    keys[1].up=true;
    p.update(keys,true,true);
    assert(p.history);
    p.enter(Screen::fight);
    assert(!p.history);

    Panel solo;
    solo.enter(Screen::rest,1);
    solo.update_solo({},false,true);
    Buttons b{};
    b.up=b.confirm=true;
    solo.update_solo(b,false,true);
    assert(solo.history && !solo.both());
    solo.update_solo({},false,true);
    b.up=false;
    b.left=true;
    solo.update_solo(b,false,true);
    assert(solo.both() && solo.choice[0]==Choice::save && solo.choice[1]==Choice::save);
    std::puts("Sanctuary history, retries and zero Hearts passed");
}

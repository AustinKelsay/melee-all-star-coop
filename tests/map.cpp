#include "pair.hpp"
#include <cassert>
#include <iostream>
using namespace campaign;

static void check(unsigned length, unsigned who) {
    Classic config{length,Difficulty::normal,33811};
    config.lineup=Lineup::themed;
    config.finale=Finale::encore;
    Run run(config);
    const unsigned window=length==7?1:length==13?2:3;
    assert(run.fog_window()==window && !run.fight_visible(0) && !run.fight_visible(length+1));
    auto check_fog=[&](unsigned next) {
        for (unsigned i=1;i<=length;++i) assert(run.fight_visible(i)==(i<next+window));
    };
    Panel p;
    Pads held{};
    auto& pad=held[who];
    pad.goal=pad.confirm=true;
    for (unsigned n=1; n<=length; ++n) {
        check_fog(n);
        const auto& plan=run.itinerary();
        assert(plan.size()==length && plan.back().finale==Finale::encore);
        assert(plan[2].theme && plan[0].challenge!=Challenge::none);
        assert(&run.upcoming()==&plan[n-1]);
        if (n==3) {
            run.finish(run.id(),{Player::a,{}},{Player::b,{}});
            run.resume();
            assert(run.upcoming().theme==plan[2].theme);
        }
        run.finish(run.id(),{Player::a,13},{Player::b,8});
        if (n==length) break;
        check_fog(n+1);
        p.enter(Screen::rest,run.ballot());
        p.update(held,true,&run); // still held from combat
        assert(!p.map_fight && !p.locked[who]);
        p.update({},true,&run);
        const auto message=describe(p,who,run.id().run,true);
        p.update(held,true,&run);
        assert(p.map_fight==n+1 && p.map_owner==who && !p.history);
        auto tap = [&](bool Buttons::*button) {
            pad.*button=true;
            p.update(held,true,&run);
            pad.*button=false;
            p.update(held,true,&run);
        };
        tap(&Buttons::left);
        assert(p.map_fight==n && plan[n-1].opponents==run.defeated(n-1));
        tap(&Buttons::down);
        assert(p.map_fight==length);
        tap(&Buttons::right);
        assert(p.map_fight==1);
        pad.confirm=false;
        p.update(held,true,&run);
        for (unsigned i=3;i<length;i+=3) {
            tap(&Buttons::confirm);
            assert(p.map_fight==i && plan[i-1].theme);
        }
        tap(&Buttons::confirm);
        assert(p.map_fight==3 && !p.locked[who]);
        tap(&Buttons::up);
        assert(p.map_fight==n+1 && !p.history);
        pad.confirm=true;
        assert(describe(p,who,run.id().run,true)==message);
        pad.goal=false;
        pad.right=true;
        p.update(held,true,&run);
        p.update(held,true,&run);
        assert(!p.map_fight && !p.locked[who] && p.choice[who]==Choice::save);
        pad.right=false;
        pad.goal=true;
        p.update(held,true,&run);
        assert(p.map_fight==n+1);
        run.confirm(run.id(),run.ballot(),Player::a,Choice::heal_a);
        run.confirm(run.id(),run.ballot(),Player::b,Choice::save);
        p.enter(Screen::rest,run.ballot());
        p.update(held,true,&run);
        assert(run.revote() && !p.map_fight && !p.locked[who]);
        p.update({},true,&run);
        if (!who) {
            p.update_solo(pad,false,&run);
            assert(p.map_fight==n+1 && !p.both());
            p.update_solo({},false,&run);
        }
        for (auto player:{Player::a,Player::b}) run.confirm(run.id(),run.ballot(),player,Choice::save);
        p.enter(Screen::fight);
        assert(!p.map_fight);
    }
}

int main() {
    for (auto length:{7u,13u,25u})
        for (unsigned player:{0u,1u}) check(length,player);
    std::puts("Route browsing, held input, split votes, Solo and continues passed");
}

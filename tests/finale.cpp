#include "run.hpp"
#include <cassert>
using namespace campaign;

int main() {
    auto config=Classic::parse("7-hard-33811-curated-competitive-off-shuffle-classic-encore");
    assert(config.finale==Finale::encore);
    const auto boss=Classic::parse("7-hard-33811-curated-competitive-off-shuffle-classic-boss");
    assert(boss.finale==Finale::boss);
    for (unsigned length:{7u,13u,25u}) {
        config.length=length;
        config.finale=Finale::elite;
        Run standard(config);
        config.finale=Finale::encore;
        Run encore(config);
        auto bosses=config;
        bosses.finale=Finale::boss;
        Run duo(bosses);
        auto rehearsal=Run::finale_rehearsal(config);
        assert(rehearsal.number()==length && rehearsal.upcoming().finale==Finale::encore &&
               !rehearsal.cleared() && !rehearsal.earned_hearts() && rehearsal.id().encounter==1);
        const auto rivals = rehearsal.upcoming().opponents;
        rehearsal.finish(rehearsal.id(),{Player::a,{}},{Player::b,{}});
        assert(!rehearsal.cleared());
        rehearsal.resume();
        rehearsal.finish(rehearsal.id(),{Player::a,10},{Player::b,0});
        assert(rehearsal.cleared()==1 && rehearsal.defeated(0)==rivals);
        for (unsigned i=1; i<=length; ++i) {
            const auto f=encore.upcoming(), usual=standard.upcoming();
            const auto pair=duo.upcoming();
            assert(usual.finale==Finale::elite && (f.finale==Finale::encore)==(i==length));
            assert(pair.opponents==usual.opponents && pair.level==usual.level && pair.stage==usual.stage &&
                   pair.challenge==usual.challenge && pair.theme==usual.theme);
            assert(pair.finale==(i==length ? Finale::boss : Finale::elite));
            for (auto rival:pair.opponents) assert(pair.stocks(rival)==(i==length ? 2 : 1));
            assert(f.opponents==usual.opponents && f.level==usual.level &&
                   f.stage==usual.stage && f.challenge==usual.challenge);
            assert(f.stocks(f.opponents[0])==(i==length ? 2 : 1));
            assert(f.stocks(f.opponents[1])==1);
            if (i==length) {
                duo.finish(duo.id(),{Player::a,{}},{Player::b,{}});
                assert(duo.can_continue());
                duo.resume();
                assert(!duo.damage(Player::a) && !duo.damage(Player::b) && duo.upcoming().finale==Finale::boss);
                assert(f.stage==32 && f.challenge==Challenge::none);
                encore.finish(encore.id(),{Player::a,{}},{Player::b,{}});
                assert(encore.can_continue());
                encore.resume();
                assert(encore.upcoming().finale==Finale::encore && encore.upcoming().opponents==f.opponents);
                assert(encore.damage(Player::a)==0 && encore.damage(Player::b)==0);
            }
            for (Run* r:{&standard,&encore,&duo}) {
                r->finish(r->id(),{Player::a,17},{Player::b,38});
                if (i<length) {
                    assert((r->upcoming().finale==Finale::encore)==(r==&encore && i+1==length));
                    for (auto p:{Player::a,Player::b})
                        r->confirm(r->id(),r->ballot(),p,Choice::save);
                }
            }
        }
        assert(encore.phase()==Phase::victory && encore.cleared()==length);
        assert(duo.phase()==Phase::victory && duo.cleared()==length);
        assert(duo.earned_hearts()==standard.earned_hearts());
        duo.restart();
        assert(duo.classic()->finale==Finale::boss && duo.upcoming().finale==Finale::elite);
        encore.restart();
        assert(encore.classic()->finale==Finale::encore && encore.upcoming().finale==Finale::elite);
    }
}

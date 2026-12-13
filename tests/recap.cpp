#include "run.hpp"
#include "treatment.hpp"
#include <cassert>
using namespace campaign;
using P=Player;
static std::string_view heart(const Review::Fight& row) {
    return local_play::art::recap_heart(row);
}
static void first_ko() {
    // Guard P2 can pay a Heart even if Clean Sweep ends.
    Run run({7,Difficulty::easy,15});
    const auto& loss=run.review().sweep_loss;
    run.enable_survival();
    const auto old=run.id();
    run.finish(old,{P::b,25},{P::a,{}},180);
    assert(run.rewarded() && run.objective()==Objective::missed);
    assert(loss && loss->fight==1 && loss->player==P::a);
    for (auto p:{P::a,P::b}) run.confirm(old,run.ballot(),p,Choice::heal_a);
    run.finish(run.id(),{P::a,1},{P::b,{}},120);
    assert(loss->fight==1 && loss->player==P::a);
    run.restart();
    assert(!loss && run.objective()==Objective::active);
    run.finish(old,{P::a,{}},{P::b,1});
    assert(!loss);
    run.finish(run.id(),{P::a,3},{P::b,4});
    for (auto p:{P::a,P::b}) run.confirm(run.id(),run.ballot(),p,Choice::save);
    run.finish(run.id(),{P::b,{}},{P::a,{}});
    assert(loss && loss->fight==2 && !loss->player);
    run.resume();
    run.finish(run.id(),{P::a,15},{P::b,5},120);
    assert(loss->fight==2 && !loss->player && run.objective()==Objective::missed);
}

static void empty_supply() {
    Classic c{7,Difficulty::easy,33811};
    c.goals=Goals::off;
    Run run(c);
    for (auto choice:{Choice::heal_a,Choice::heal_b,Choice::save}) {
        run.finish(run.id(),{P::a,36},{P::b,94});
        for (auto p:{P::a,P::b}) run.confirm(run.id(),run.ballot(),p,choice);
    }
    const auto& book=run.review();
    assert(!run.hearts() && book.spent==2);
    assert(heart(book.rows[0])=="Heal P1" && heart(book.rows[1])=="Heal P2");
    assert(heart(book.rows[2])=="No Hearts");
    run.finish(run.id(),{P::a,{}},{P::b,{}});
    assert(heart(book.rows.back())=="-");
    run.resume();
    run.finish(run.id(),{P::a,45},{P::b,61});
    for (auto p:{P::a,P::b}) run.confirm(run.id(),run.ballot(),p,Choice::save);
    assert(heart(book.rows.back())=="No Hearts" && book.rows.back().attempts==2);
    run.restart();
    assert(book.rows.empty() && run.hearts()==2);
    run.finish(run.id(),{P::a,48},{P::b,70});
    for (auto p:{P::a,P::b}) run.confirm(run.id(),run.ballot(),p,Choice::save);
    assert(heart(book.rows.back())=="Saved");
    auto single=Run::single_fight(c,4);
    single.finish(single.id(),{P::a,45},{P::b,61});
    assert(heart(single.review().rows.back())=="-");
}

int main() {
    empty_supply();
    first_ko();
    for (unsigned length : {7,25}) for (unsigned retry : {2,3}) {
        Run r(Classic::parse(std::to_string(length)+"-easy-33811-home-progressive-curated-themed-teamwork-encore"));
        const auto& book=r.review();
        assert(book.rows.empty());
        for (unsigned n=1;n<=length;++n) {
            const auto pair=r.upcoming().opponents;
            const auto theme=r.upcoming().theme;
            if (n==retry) {
                assert(bool(theme)==(n==3));
                auto old=r.id();
                r.finish(old,{P::a,{}},{P::b,{}});
                assert(!book.rows.back().won && book.rows.size()==n && !book.continues);
                assert(book.rows.back().theme==theme);
                r.resume();
                r.finish(old,{P::a,1},{P::b,2});
                assert(book.rows.back().attempts==1 && book.continues==1);
            }
            const auto id=r.id();
            r.finish(id,{P::a,10},{P::b,n%2?std::optional<unsigned>(5):std::nullopt},110);
            r.finish(id,{P::a,10},{P::b,5},110);
            const auto& row=book.rows.back();
            assert(book.rows.size()==n && row.number==n && row.won && row.pair==pair);
            assert(row.attempts==1u+(n==retry) && row.theme==theme);
            if (n==length) {
                assert(heart(row)=="-");
                break;
            }
            assert(row.bonus==r.rewarded());
            const auto ballot=r.ballot();
            r.confirm(id,ballot,P::a,Choice::heal_a);
            r.confirm(id,ballot,P::b,Choice::save);
            assert(heart(row)=="-"); // Split, nothing confirmed yet.
            const auto offered=r.hearts();
            auto pick=n<=2 ? Choice::heal_b : Choice::save;
            for (auto p : {P::a,P::b}) r.confirm(id,r.ballot(),p,pick);
            assert(row.heal==pick && row.hearts_offered==offered);
            assert(heart(row)==(n<=2?"Heal P2":"Saved"));
        }
        assert(r.phase()==Phase::victory && book.rows.size()==length);
        assert(book.spent==2 && book.continues==1 && !book.sweep_loss);
        unsigned hits=0,misses=0;
        for (auto& row:book.rows) if (row.goal!=Challenge::none) row.bonus ? ++hits : ++misses;
        assert(hits==r.earned_hearts() && misses==r.goals_played()-hits);
        r.restart();
        assert(book.rows.empty() && !book.spent && !book.continues);
    }
    auto partial=Run::finale_rehearsal(Classic::parse("7-hard-1"));
    partial.finish(partial.id(),{P::a,{}},{P::b,{}});
    assert(partial.review().rows.size()==1 && partial.review().rows.front().number==7);
}

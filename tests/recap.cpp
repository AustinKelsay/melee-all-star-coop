#include "run.hpp"
#include <cassert>
using namespace campaign;
using P=Player;
int main() {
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
            if (n==length) break;
            assert(row.bonus==r.rewarded());
            const auto ballot=r.ballot();
            r.confirm(id,ballot,P::a,Choice::heal_a);
            r.confirm(id,ballot,P::b,Choice::save);
            assert(row.heal==Choice::save);
            auto pick=n<=2 ? Choice::heal_b : Choice::save;
            for (auto p : {P::a,P::b}) r.confirm(id,r.ballot(),p,pick);
            assert(row.heal==pick);
        }
        assert(r.phase()==Phase::victory && book.rows.size()==length);
        assert(book.spent==2 && book.continues==1);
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

#include "run.hpp"
#include <cassert>
#include <set>
#include <iostream>
using namespace campaign;

static void advance(Run& run) {
    run.finish(run.id(), {Player::a,2}, {Player::b,5});
    if (run.phase()==Phase::rest)
        for (auto p:{Player::a,Player::b}) run.confirm(run.id(),run.ballot(),p,Choice::save);
}

int main() {
    const auto parsed=Classic::parse("7-easy-33811-curated-competitive-off-themed");
    assert(parsed.lineup==Lineup::themed && Classic::parse("7-easy-33811").lineup==Lineup::shuffle);
    for (auto length:{7u,13u,25u}) for (unsigned seed=0;seed<256;++seed) {
        Classic settings{length,Difficulty(seed%3),seed};
        Run original(settings);
        settings.lineup=Lineup::themed;
        Run a(settings), b(settings);
        std::set<unsigned> roster;
        std::set<std::string_view> themes;
        for (unsigned fight=1;fight<=length;++fight) {
            if (fight==14) roster.clear();
            const auto f=a.upcoming(), base=original.upcoming();
            assert(!base.theme && f.stage==base.stage && f.challenge==base.challenge);
            assert(f.opponents==b.upcoming().opponents);
            for (auto id:f.opponents) assert(id<26 && roster.insert(id).second);
            if (fight%3==0) {
                assert(f.theme && std::string_view(f.theme)==b.upcoming().theme);
                assert(themes.insert(f.theme).second);
                assert(f.level==std::min(9,base.level+1));
                if (fight==3) {
                    a.finish(a.id(),{Player::a,{}},{Player::b,{}});
                    a.resume();
                    assert(a.upcoming().opponents==f.opponents && a.upcoming().level==f.level &&
                           a.upcoming().theme==f.theme);
                }
            } else assert(!f.theme && f.level==base.level);
            if (fight==length) assert(f.opponents==base.opponents && f.stage==32);
            advance(a);
            advance(b);
            advance(original);
        }
        assert(themes.size()==length/3);
        a.restart();
        assert(a.classic()->lineup==Lineup::themed);
    }
    std::puts("Themed teams, milestone levels, retries and normal finales passed");
}

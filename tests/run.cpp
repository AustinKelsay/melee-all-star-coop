#ifdef NDEBUG
#undef NDEBUG
#endif

#include "run.hpp"

#include <cassert>
#include <iostream>

using namespace campaign;
using P = Player;

void save_heart() {
    Run run;
    assert(run.phase() == Phase::fight && run.id().encounter == 1);
    assert(run.damage(P::a) == 0 && run.damage(P::b) == 0);
    assert(run.hearts() == 1);

    assert(run.upcoming().stage == 28 && run.upcoming().opponents[0] == 2);
    const auto first = run.id();
    run.finish(first, {P::a, 37}, {P::b, 81});
    assert(run.phase() == Phase::rest);
    assert(run.upcoming().stage == 8 && run.upcoming().opponents[1] == 7);
    run.confirm(first, 1, P::a, Choice::save);
    assert(run.phase() == Phase::rest);
    run.confirm(first, 1, P::b, Choice::save);
    assert(run.phase() == Phase::fight && run.id().encounter == 2);
    assert(run.damage(P::a) == 37 && run.damage(P::b) == 81);
    assert(run.hearts() == 1);
}

void heal_by_identity() {
    for (auto choice : {Choice::heal_a, Choice::heal_b}) {
        Run run;
        auto first = run.id();
        run.finish(first, {P::b, 81}, {P::a, 37});
        assert(run.damage(P::a) == 37 && run.damage(P::b) == 81);
        run.confirm(first, 1, P::b, choice);
        assert(run.hearts() == 1);
        run.confirm(first, 1, P::a, choice);
        assert(run.hearts() == 0);
        assert(run.damage(P::a) == (choice == Choice::heal_a ? 0 : 37));
        assert(run.damage(P::b) == (choice == Choice::heal_b ? 0 : 81));
    }
}

void resolve_stock_results() {
    Run run;
    run.finish(run.id(), {P::a, std::nullopt}, {P::b, 81});
    run.confirm(run.id(), 1, P::a, Choice::save);
    run.confirm(run.id(), 1, P::b, Choice::save);
    assert(run.damage(P::a) == 100 && run.damage(P::b) == 81);
    run.finish(run.id(), {P::b, std::nullopt}, {P::a, 64});
    assert(run.phase() == Phase::victory);

    Run loss;
    loss.finish(loss.id(), {P::a, std::nullopt}, {P::b, std::nullopt});
    assert(loss.phase() == Phase::defeat && loss.id().encounter == 1);
}

void disagree_then_revote() {
    Run run;
    const auto first = run.id();
    run.finish(first, {P::a, 37}, {P::b, 81});
    run.confirm(first, 1, P::a, Choice::heal_b);
    run.confirm(first, 1, P::a, Choice::heal_b);
    run.confirm(first, 1, P::b, Choice::save);
    assert(run.phase() == Phase::rest && run.hearts() == 1 && run.ballot() == 2);
    run.confirm(first, 2, P::b, Choice::heal_b);
    run.confirm(first, 1, P::a, Choice::heal_b);
    assert(run.phase() == Phase::rest);
    run.confirm(first, 2, P::a, Choice::heal_b);
    assert(run.phase() == Phase::fight && run.hearts() == 0);

    run.confirm(first, 2, P::a, Choice::heal_b);
    run.confirm(first, 2, P::b, Choice::heal_b);
    run.finish(first, {P::a, 37}, {P::b, 81});
    assert(run.phase() == Phase::fight && run.id().encounter == 2);
    assert(run.damage(P::b) == 0 && run.hearts() == 0);
    run.finish(run.id(), {P::a, std::nullopt}, {P::b, std::nullopt});
    assert(run.phase() == Phase::defeat);
}

void restart_after_disconnect() {
    Run run;
    auto old = run.id();
    run.finish(old, {P::a, 37}, {P::b, 81});
    run.confirm(old, 1, P::a, Choice::heal_b);
    run.disconnect(old);
    assert(run.phase() == Phase::interrupted);
    run.confirm(old, 1, P::b, Choice::heal_b);
    assert(run.phase() == Phase::interrupted);
    run.restart();
    auto fresh = run.id();
    assert(fresh.run != old.run && fresh.encounter == 1);
    assert(run.damage(P::a) == 0 && run.damage(P::b) == 0 && run.hearts() == 1);
    run.finish(old, {P::a, 37}, {P::b, 81});
    assert(run.phase() == Phase::fight);
    run.finish(fresh, {P::a, 11}, {P::b, 99});
    run.disconnect(old);
    run.confirm(old, 1, P::a, Choice::heal_b);
    run.confirm(fresh, 1, P::b, Choice::heal_b);
    assert(run.phase() == Phase::rest && run.hearts() == 1);
    run.confirm(fresh, 1, P::a, Choice::heal_b);
    assert(run.damage(P::a) == 11 && run.damage(P::b) == 0);
}

void reject_duplicate_identity() {
    Run run;
    run.finish(run.id(), {P::a, 27}, {P::a, 63});
    assert(run.phase() == Phase::interrupted);
}

void challenge() {
    Run run;
    assert(run.objective() == Objective::off);
    run.enable_survival();
    assert(run.objective() == Objective::active);
    for (bool both : {false,true}) {
        auto id = run.id();
        run.finish(id, {P::a, both ? std::optional<unsigned>(0) : std::nullopt}, {P::b, 32});
        run.finish(id, {P::a, std::nullopt}, {P::b, 9});
        assert(run.objective() == (both ? Objective::active : Objective::missed));
        assert(run.hearts() == 1 && run.damage(P::a) == (both ? 0 : 100));
        run.confirm(id,1,P::a,Choice::save);
        run.confirm(id,1,P::b,Choice::save);
        run.finish(run.id(), {P::a, 33}, {P::b, 14});
        assert(run.phase() == Phase::victory);
        assert(run.objective() == (both ? Objective::earned : Objective::missed));
        run.restart();
        assert(run.objective() == Objective::active);
    }
    run.disconnect(run.id());
    assert(run.objective() != Objective::earned);
}

int main() {
    challenge();
    save_heart();
    heal_by_identity();
    resolve_stock_results();
    disagree_then_revote();
    restart_after_disconnect();
    reject_duplicate_identity();
    std::cout << "Campaign tests passed\n";
}

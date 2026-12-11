#include "run.hpp"

namespace campaign {

static bool same(EncounterId a, EncounterId b) {
    return a.run == b.run && a.encounter == b.encounter;
}

void Run::finish(EncounterId id, Finish first, Finish second) {
    if (phase_ != Phase::fight || !same(id, id_)) return;
    if (first.player == second.player) {
        phase_ = Phase::interrupted;
        return;
    }
    if (objective_ == Objective::active && (!first.damage || !second.damage))
        objective_ = Objective::missed;
    if (!first.damage && !second.damage) {
        phase_ = Phase::defeat;
        return;
    }
    if (id_.encounter == route.size()) {
        if (objective_ == Objective::active) objective_ = Objective::earned;
        phase_ = Phase::victory;
        return;
    }
    constexpr unsigned return_damage = 100;  // Provisional playtest rule.
    for (auto result : {first, second}) {
        damage_.at(static_cast<unsigned>(result.player)) = result.damage.value_or(return_damage);
    }
    phase_ = Phase::rest;
}

void Run::confirm(EncounterId id, unsigned ballot, Player player, Choice choice) {
    if (phase_ != Phase::rest || !same(id, id_) || ballot != ballot_) return;
    auto& vote = votes_.at(static_cast<unsigned>(player));
    if (vote) return;
    vote = choice;
    if (!votes_[0] || !votes_[1]) return;

    // A mismatch starts a new ballot so delayed confirmations cannot break a tie.
    if (votes_[0] != votes_[1]) {
        votes_ = {};
        ++ballot_;
        return;
    }
    if (choice != Choice::save) {
        damage_[choice == Choice::heal_a ? 0 : 1] = 0;
        --hearts_;
    }
    ++id_.encounter;
    phase_ = Phase::fight;
}

void Run::disconnect(EncounterId id) {
    if (same(id, id_) && (phase_ == Phase::fight || phase_ == Phase::rest))
        phase_ = Phase::interrupted;
}

void Run::restart() {
    const auto next = id_.run + 1;
    const bool survival = objective_ != Objective::off;
    *this = Run{};
    if (survival) enable_survival();
    id_.run = next;
}

}  // namespace campaign

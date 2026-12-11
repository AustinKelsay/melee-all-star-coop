#pragma once

#include <array>
#include <cstdint>
#include <optional>

namespace campaign {

enum class Player { a, b };
enum class Objective { off, active, missed, earned };
enum class Phase { fight, rest, victory, defeat, interrupted };
enum class Choice { save, heal_a, heal_b };

struct Encounter {
    unsigned stage;
    const char* name;
    std::array<std::uint8_t, 2> opponents;
};

inline constexpr std::array<Encounter, 2> route{{
    {28, "Dream Land", {2, 20}},
    {8, "Yoshi's Story", {9, 7}},
}};

struct EncounterId {
    std::uint64_t run;
    unsigned encounter;
};

struct Finish {
    Player player;  // Stable across port changes.
    std::optional<unsigned> damage;  // No value means knocked out.
};

class Run {
public:
    EncounterId id() const { return id_; }
    Phase phase() const { return phase_; }
    unsigned upcoming_number() const { return id_.encounter + (phase_ == Phase::rest); }
    const Encounter& upcoming() const { return route.at(upcoming_number() - 1); }
    Objective objective() const { return objective_; }
    void enable_survival() {
        if (objective_ == Objective::off && phase_ == Phase::fight && id_.encounter == 1)
            objective_ = Objective::active;
    }
    unsigned hearts() const { return hearts_; }
    unsigned damage(Player p) const { return damage_.at(static_cast<unsigned>(p)); }
    unsigned ballot() const { return ballot_; }

    // Only submit confirmed stock results, never predicted frames.
    void finish(EncounterId, Finish, Finish);
    void confirm(EncounterId, unsigned ballot, Player, Choice);
    void disconnect(EncounterId);
    void restart();

private:
    EncounterId id_{1, 1};
    Phase phase_ = Phase::fight;
    Objective objective_ = Objective::off;
    unsigned hearts_ = 1;
    std::array<unsigned, 2> damage_{};
    unsigned ballot_ = 1;
    std::array<std::optional<Choice>, 2> votes_{};
};

}  // namespace campaign

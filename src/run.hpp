#pragma once

#include <array>
#include <cstdint>
#include <optional>

namespace campaign {

enum class Player { a, b };
enum class Phase { fight, rest, victory, defeat, interrupted };
enum class Choice { save, heal_a, heal_b };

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
    unsigned hearts_ = 1;
    std::array<unsigned, 2> damage_{};
    unsigned ballot_ = 1;
    std::array<std::optional<Choice>, 2> votes_{};
};

}  // namespace campaign

#include "run.hpp"
#include <numeric>
#include <charconv>
#include <random>
#include <stdexcept>
#include <utility>

namespace campaign {

namespace {
constexpr unsigned guard_limit = 25, team_limit = 60, quick_seconds = 45;

// std::shuffle can produce different permutations with MSVC and libstdc++.
// Use the same defined sequence of mt19937 draws and swaps on both peers.
template <class T, std::size_t N> void shuffle(std::array<T, N>& values, std::mt19937& random) {
    for (unsigned i = N; i > 1; --i)
        std::swap(values[i - 1], values[random() % i]);
}

// A separate stream keeps the existing stage and opponent sequence intact.
// Draw one card for each trio before the finale. Leave at least one fight
// between offers, even where two trios meet.
void deal_challenges(std::vector<Encounter>& stops, std::uint32_t seed) {
    std::mt19937 random(seed);
    std::array<Challenge, 4> deck{Challenge::together, Challenge::guard_a, Challenge::light,
                                  Challenge::quick};
    Challenge last = Challenge::none;
    for (unsigned group = 0; group < stops.size() / 3; ++group) {
        const auto card = group % deck.size();
        if (!card) {
            shuffle(deck, random);
            if (deck.front() == last)
                std::swap(deck.front(), deck[1]);
        }
        last = deck[card];
        const auto start = 3 * group;
        const bool gap = start && stops[start - 1].challenge != Challenge::none;
        const auto index = start + (gap ? 1 + random() % 2 : random() % 3);
        stops[index].challenge = last == Challenge::guard_a && random() % 2 ? Challenge::guard_b : last;
    }
}

std::vector<Encounter> build_route(Classic config) {
    const auto count = config.length;
    if (count != 7 && count != 13 && count != 25)
        throw std::invalid_argument("Invalid Classic length");
    std::mt19937 random(config.seed);
    std::array<std::uint8_t, 6> elite{2, 20, 9, 19, 12, 0};
    shuffle(elite, random);
    std::array<std::uint8_t, 26> roster{};
    std::iota(roster.begin(), roster.end(), 0);
    // Draw without replacement. Reserve the last pair of the last deck.
    std::vector<Encounter> stops;
    constexpr Encounter stages[] = {{3, "Pokemon Stadium", {}},
                                    {8, "Yoshi's Story", {}},
                                    {28, "Dream Land", {}},
                                    {31, "Battlefield", {}}};
    constexpr unsigned first[] = {1, 3, 5, 7}, last[] = {6, 9, 9, 9};
    const auto d = static_cast<unsigned>(config.difficulty);
    if (d >= 4)
        throw std::invalid_argument("Invalid Classic difficulty");
    for (unsigned i = 0; i < count; ++i) {
        if (i % 13 == 0) {
            shuffle(roster, random);
            if (count - i <= 13) {
                unsigned next = 24;
                for (auto fighter : elite) {
                    for (auto& entry : roster)
                        if (entry == fighter) {
                            std::swap(entry, roster[next++]);
                            break;
                        }
                    if (next == 26)
                        break;
                }
            }
        }
        const bool final = i + 1 == count;
        unsigned pick = random() % 4;
        if (i && stages[pick].stage == stops.back().stage)
            pick = (pick + 1 + random() % 3) % 4;
        Encounter fight = final ? Encounter{32, "Final Destination", {}} : stages[pick];
        const unsigned slot = final ? 24 : (i % 13) * 2;
        fight.opponents = {roster[slot], roster[slot + 1]};
        fight.level = std::uint8_t(first[d] + (last[d] - first[d]) * i / (count - 1));
        stops.push_back(fight);
    }
    deal_challenges(stops, config.seed);
    return stops;
}
} // namespace

Classic Classic::parse(std::string_view settings) {
    auto take = [&]() {
        auto pos = settings.find('-');
        if (pos == settings.npos)
            throw std::invalid_argument("Missing Classic setting");
        auto part = settings.substr(0, pos);
        settings.remove_prefix(pos + 1);
        return part;
    };
    auto number = [](std::string_view value) {
        std::uint32_t result = 0;
        auto end = value.data() + value.size();
        auto parsed = std::from_chars(value.data(), end, result);
        if (parsed.ec != std::errc{} || parsed.ptr != end)
            throw std::invalid_argument("Invalid Classic number");
        return result;
    };
    auto length = number(take());
    auto mode = take();
    auto difficulty = mode == "easy"       ? Difficulty::easy
                      : mode == "normal"   ? Difficulty::normal
                      : mode == "hard"     ? Difficulty::hard
                      : mode == "veryhard" ? Difficulty::very_hard
                                           : throw std::invalid_argument("Invalid Classic difficulty");
    return {length, difficulty, number(settings)};
}

const char* Classic::label() const {
    constexpr const char* names[] = {"Easy", "Normal", "Hard", "Very Hard"};
    return names[unsigned(difficulty)];
}

Run::Run(Classic config)
    : classic_(config), stops_(build_route(config)),
      continues_(config.difficulty == Difficulty::easy
                     ? std::nullopt
                     : std::optional<unsigned>(config.difficulty == Difficulty::normal ? 2
                                               : config.difficulty == Difficulty::hard ? 1
                                                                                       : 0)),
      hearts_(config.length == 7    ? 2
              : config.length == 13 ? 3
                                    : 5) {}

static bool same(EncounterId a, EncounterId b) {
    return a.run == b.run && a.encounter == b.encounter;
}

ChallengeText describe(Challenge c) {
    switch (c) {
    case Challenge::together:
        return {"Stand Together", "Both players", "must survive"};
    case Challenge::guard_a:
        return {"Guard P1", "P1 survives", "with +" + std::to_string(guard_limit) + "% max"};
    case Challenge::guard_b:
        return {"Guard P2", "P2 survives", "with +" + std::to_string(guard_limit) + "% max"};
    case Challenge::light:
        return {"Light Feet", "Both survive", "with +" + std::to_string(team_limit) + "% total max"};
    case Challenge::quick:
        return {"Quick Clear", "Win within " + std::to_string(quick_seconds) + "s", "incl. countdown"};
    default:
        return {"", "", ""};
    }
}

bool Run::meets_goal(Finish a, Finish b, unsigned frames) const {
    if (phase_ != Phase::fight || (!a.damage && !b.damage) || a.player == b.player)
        return false;
    if (a.player == Player::b)
        std::swap(a, b);
    const auto gained = [&](Finish f) {
        const auto start = damage(f.player);
        return f.damage && *f.damage > start ? *f.damage - start : 0u;
    };
    switch (challenge()) {
    case Challenge::together:
        return a.damage && b.damage;
    case Challenge::guard_a:
        return a.damage && gained(a) <= guard_limit;
    case Challenge::guard_b:
        return b.damage && gained(b) <= guard_limit;
    case Challenge::light:
        return a.damage && b.damage && gained(a) + gained(b) <= team_limit;
    case Challenge::quick:
        return frames && frames <= quick_seconds * 60;
    default:
        return false;
    }
}

void Run::finish(EncounterId id, Finish first, Finish second, unsigned frames) {
    if (phase_ != Phase::fight || !same(id, id_))
        return;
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
    if (number_ == size()) {
        if (objective_ == Objective::active)
            objective_ = Objective::earned;
        phase_ = Phase::victory;
        return;
    }
    // Check the real survivors before filling in a KO with revival damage.
    rewarded_ = meets_goal(first, second, frames);
    if (rewarded_) {
        ++hearts_;
        ++earned_hearts_;
    }
    constexpr unsigned return_damage = 100; // Provisional playtest rule.
    for (auto result : {first, second}) {
        damage_.at(static_cast<unsigned>(result.player)) = result.damage.value_or(return_damage);
    }
    phase_ = Phase::rest;
}

void Run::confirm(EncounterId id, unsigned ballot, Player player, Choice choice) {
    if (phase_ != Phase::rest || !same(id, id_) || ballot != ballot_)
        return;
    if (choice != Choice::save && (!hearts_ || (choice != Choice::heal_a && choice != Choice::heal_b)))
        return;
    auto& vote = votes_.at(static_cast<unsigned>(player));
    if (vote)
        return;
    vote = choice;
    if (!votes_[0] || !votes_[1])
        return;

    // A mismatch starts a new ballot so delayed confirmations cannot break a tie.
    if (votes_[0] != votes_[1]) {
        revote_ = true;
        votes_ = {};
        ++ballot_;
        return;
    }
    if (choice != Choice::save) {
        damage_[choice == Choice::heal_a ? 0 : 1] = 0;
        --hearts_;
    }
    ++id_.encounter;
    ++number_;
    rewarded_ = false;
    revote_ = false;
    votes_ = {};
    ++ballot_;
    phase_ = Phase::fight;
}

void Run::resume() {
    if (!can_continue())
        return;
    if (continues_)
        --*continues_;
    damage_ = {};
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
    if (classic_) {
        auto config = *classic_;
        ++config.seed;
        *this = Run(config);
    } else
        *this = Run{};
    if (survival)
        enable_survival();
    id_.run = next;
}

} // namespace campaign

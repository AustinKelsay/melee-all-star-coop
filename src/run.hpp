#pragma once

#include "market.hpp"
#include <array>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <vector>
#include <string>
#include <string_view>

namespace campaign {

enum class Player { a, b };
enum class Objective { off, active, missed, earned };
enum class Phase { fight, rest, victory, defeat, interrupted };
enum class Choice { save, heal_a, heal_b };

enum class Challenge : std::uint8_t { none, together, guard_a, guard_b, light, quick, sprint, cover, tandem,
                                     one_two, split_kos, tag_team, full_credit, close };
struct ChallengeText {
    const char* title;
    std::string first, second;
};
ChallengeText describe(Challenge, bool captain=false, bool solo=false);
struct GoalProgress {
    bool on_target = false;
    std::string detail;
    bool pending = false;
};

enum class Mode { classic=0, adventure=1, roguelike=2, bossrush=3 };
constexpr bool branching(Mode mode) { return mode==Mode::adventure || mode==Mode::roguelike; }
enum class Decision { none, fork, shop, event };
// Adventure paths stay on their encounters when the itinerary swaps sides.
// A captain in the lineup changes stocks only. The Captain and Gauntlet paths also pay.
enum class Path : std::uint8_t { plain, spring, trial, cache, captain, summit, shrine, gauntlet, refuge };
// P1 takes a tied heal, as shown before either seat votes.
inline constexpr unsigned refuge_seat(unsigned a,unsigned b) { return b>a ? 1u : 0u; }
inline constexpr const char* path_title(Path path) {
    switch (path) {
    case Path::spring:  return "SPRING";
    case Path::trial:   return "TRIAL";
    case Path::cache:   return "CACHE";
    case Path::captain: return "CAPTAIN";
    case Path::summit:  return "SUMMIT";
    case Path::refuge: return "REFUGE";
    case Path::shrine:  return "SHRINE";
    case Path::gauntlet: return "GAUNTLET";
    default:            return "";
    }
}
inline constexpr unsigned captain_hearts(Path path) {
    return path==Path::gauntlet ? 2u : path==Path::captain ? 1u : 0u;
}
struct Prize {
    unsigned hearts=0;
    bool recovery=false;
    bool any() const { return hearts || recovery; }
};
enum class Difficulty { easy, normal, hard, very_hard };
enum class StagePool { curated, competitive, home, variety, chaos };
enum class AIStyle { competitive, vanilla, progressive, pro, adaptive, pro_plus, adaptive_plus, dynamic, dynamic_plus };

// Campaign fighters use the menu IDs. Each policy also has its own
// controller ID and a distinct fighter ID in post-frame observations.
struct Pilot { unsigned fighter, character; int controller; };
inline constexpr std::array<Pilot,4> pilots{{
    {2,1,3}, {20,22,0}, {9,18,1}, {17,14,4},
}};
inline constexpr Pilot sheik_pilot{19,7,7};
inline constexpr std::array<Pilot,3> extra_pilots{{
    {7,17,6}, sheik_pilot, {0,2,5},
}};
constexpr bool transformed_sheik(unsigned controller, unsigned kind) {
    constexpr unsigned zelda_kind=19; // post-frame ID, not a menu ID
    return controller==unsigned(sheik_pilot.controller) && kind==zelda_kind;
}
constexpr const Pilot* pilot_for(unsigned fighter, bool plus=false) {
    for (const auto& p:pilots) if (p.fighter==fighter) return &p;
    if (plus)
        for (const auto& p:extra_pilots) if (p.fighter==fighter) return &p;
    return nullptr;
}
constexpr bool dynamic(AIStyle style) {
    return style==AIStyle::dynamic || style==AIStyle::dynamic_plus;
}
constexpr bool expanded(AIStyle style) {
    return style==AIStyle::pro_plus || style==AIStyle::adaptive_plus || style==AIStyle::dynamic_plus;
}
constexpr bool trained(AIStyle style) {
    return style==AIStyle::pro || style==AIStyle::adaptive || expanded(style) || style==AIStyle::dynamic;
}
constexpr bool adaptive(AIStyle style) {
    return style==AIStyle::adaptive || style==AIStyle::adaptive_plus || dynamic(style);
}
// Native observation delays in the pinned catalog. Adaptive adds opponent history only.
constexpr unsigned policy_delay(unsigned fighter) { return fighter==0 ? 21 : 18; }
enum class Items { off, classic, curated, scrambles };
enum class Launch : std::uint8_t { standard, spicy, party };
enum class SpecialFreq : std::uint8_t { off, occasional, mixed, frequent };
enum class Twist : std::uint8_t { none, giant, metal, tiny_swarm, item_scramble, enrage, blitz, hyper };
constexpr std::uint8_t twist_bit(Twist type) {
    return type==Twist::none ? 0 : 1u << (unsigned(type)-1);
}
// The omitted mask is part of the original invite and route contract.
constexpr std::uint8_t legacy_twists=0xf;
constexpr std::uint8_t all_twists=legacy_twists | twist_bit(Twist::enrage) |
                                  twist_bit(Twist::blitz) | twist_bit(Twist::hyper);
constexpr unsigned blitz_damage=60;
constexpr unsigned opening_damage(Twist twist, unsigned carryover) {
    return carryover + (twist==Twist::blitz ? blitz_damage : 0);
}
inline unsigned team_opening(const Inventory& bag,Twist twist,unsigned carryover) {
    return opening_damage(twist,carryover)+bag.opening_penalty();
}
inline bool both_below(const Inventory& bag,Twist twist,std::array<unsigned,2> damage,unsigned limit) {
    return team_opening(bag,twist,std::max(damage[0],damage[1]))<limit;
}
inline bool clutch_active(const Inventory& bag,unsigned hearts,Twist twist,std::array<unsigned,2> damage) {
    return bag.has(Good::berserk) && (hearts<=1 || !both_below(bag,twist,damage,80));
}
enum class BossMode { bosses, off, all };
enum class ProSpeed { standard, chill, fast };
enum class Finale { elite, encore, boss };
const char* finale_name(Finale);
enum class Goals { classic, teamwork, off, doubles };
enum class Lineup { shuffle, themed, captains };
constexpr bool milestone(unsigned fight) { return fight > 0 && fight%3 == 0; }

enum class SoloFormat : std::uint8_t { doubles, one_v_one, outnumbered };

struct Classic {
    unsigned length;
    Difficulty difficulty;
    std::uint32_t seed;
    StagePool stages = StagePool::curated;
    AIStyle ai = AIStyle::competitive;
    Items items = Items::off;
    Lineup lineup = Lineup::shuffle;
    Goals goals = Goals::classic;
    Finale finale = Finale::elite;
    Mode mode = Mode::classic;
    SpecialFreq special = SpecialFreq::off;
    std::uint8_t twist_mask = legacy_twists;
    bool friendly_fire = true;
    Launch launch = Launch::standard;
    BossMode boss_mode = BossMode::bosses;
    ProSpeed pro_speed = ProSpeed::standard;
    SoloFormat solo_format = SoloFormat::doubles;
    bool true_solo() const { return solo_format!=SoloFormat::doubles; }
    unsigned ai_rules() const { return unsigned(boss_mode)+3*unsigned(pro_speed); }
    // Zero preserves the original spec and decision packet.
    unsigned modifiers() const { return (unsigned(launch)<<1) | !friendly_fire; }
    unsigned fog_window() const { return length==25 ? 3 : length==13 ? 2 : 1; }
    bool fight_visible(unsigned fight, unsigned next) const {
        return fight && fight<=length && fight<next+fog_window();
    }
    const char* mode_label() const;
    static Classic parse(std::string_view settings);
    std::string settings() const;
    const char* label() const;
    const char* stage_label() const;
    const char* ai_label() const;
    const char* items_label() const;
    const char* goals_label() const;
    const char* finale_label() const;
    const char* lineup_label() const;
};

struct Encounter {
    unsigned stage;
    const char* name;
    std::array<std::uint8_t, 3> opponents;
    std::uint8_t level = 5;
    Challenge challenge = Challenge::none;
    const char* theme = nullptr;
    Finale finale = Finale::elite;
    bool boosted = false;
    bool captain = false;
    Path path = Path::plain;
    unsigned bounty = 0;
    Prize prize_on_win(bool met) const {
        const bool clears=met || challenge==Challenge::none;
        switch (path) {
        case Path::trial:   return {unsigned(clears)};
        case Path::captain:
        case Path::gauntlet: return {captain_hearts(path)+unsigned(clears)};
        case Path::summit:  return {0,clears};
        default:            return {unsigned(met && challenge!=Challenge::none)};
        }
    }
    AIStyle ai = AIStyle::competitive;
    Twist twist = Twist::none;
    std::uint8_t item_theme = 0;
    BossMode boss_mode = BossMode::bosses;
    ProSpeed pro_speed = ProSpeed::standard;
    std::uint8_t enemy_count=2;
    std::uint8_t solo_stocks=0;
    struct Roster {
        const std::uint8_t *first, *last;
        auto begin() const { return first; }
        auto end() const { return last; }
    };
    Roster enemies() const { return {opponents.data(),opponents.data()+enemy_count}; }
    bool enemy_port(unsigned p) const {
        return p==2 || (p==3 && enemy_count>=2) || (p==1 && enemy_count==3);
    }
    const char* twist_label() const;
    const char* twist_detail() const;
    // Both rival and partner policies need familiar recovery geometry.
    bool supports_pro() const {
        return stage==3 || stage==8 || (stage>=28 && stage<=32);
    }
    const Pilot* pilot(unsigned fighter) const {
        if (!supports_pro()) return nullptr;
        if (twist!=Twist::none && twist!=Twist::enrage && twist!=Twist::blitz && twist!=Twist::hyper)
            return nullptr;
        return trained(ai) && (fighter==opponents[0] || (enemy_count>=2 && fighter==opponents[1])) ? pilot_for(fighter,expanded(ai)) : nullptr;
    }
    unsigned pilot_count() const { return !!pilot(opponents[0]) + (enemy_count>=2 && pilot(opponents[1])); }
    // Five small steps keep the trained policy close to its original delay.
    // The stock five-frame steps can leave it idling or missing recovery.
    unsigned pilot_level() const { return twist==Twist::enrage ? 5 : adaptive(ai) ? 5+(level-1)/2 : 9; }
    unsigned extra_delay(bool enraged=false) const {
        const unsigned steps=enraged ? 0 : 9-pilot_level();
        if (pro_speed==ProSpeed::fast) return (steps+1)/2;
        return steps+(pro_speed==ProSpeed::chill ? 4 : 0);
    }
    unsigned reaction(unsigned fighter) const { return policy_delay(fighter)+extra_delay(); }
    unsigned reaction() const { return reaction(pilot(opponents[0]) ? opponents[0] : opponents[1]); }
    std::string reaction_text(bool enraged=false) const {
        const auto frames=[&](unsigned id){ return policy_delay(id)+extra_delay(enraged); };
        const auto [a,b,third]=opponents;
        auto text=std::to_string(frames(pilot(a) ? a : b));
        if (pilot_count()==2 && frames(a)!=frames(b)) text+="/"+std::to_string(frames(b));
        return text+"f";
    }
    bool extra_stocks() const { return solo_stocks ? solo_stocks>1 : captain || finale!=Finale::elite || twist==Twist::tiny_swarm; }
    // In doubles the two enemy slots may arrive in either order.
    unsigned stocks(std::uint8_t opponent) const {
        if (solo_stocks) return opponent==opponents[0] ? solo_stocks : 1;
        return twist==Twist::tiny_swarm || finale==Finale::boss || ((captain || finale==Finale::encore) && opponent==opponents[0]) ? 2 : 1;
    }
};

inline constexpr std::array<Encounter, 2> route{{
    {28, "Dream Land", {2, 20}},
    {8, "Yoshi's Story", {9, 7}},
}};

// Index by fight number minus one. The primary itinerary retains the
// chosen fight, so the Sanctuary, setup and recap always see the same team.
struct Journey {
    static constexpr unsigned spring=20;
    Decision pending=Decision::none;
    Inventory inventory;
    std::array<Market,25> markets{};
    std::array<Encounter,25> alternative{};
    std::array<std::uint8_t,25> choice{}; // 0 undecided, 1 left, 2 right
    bool fork(unsigned number) const {
        return number && number<=alternative.size() && alternative[number-1].stage!=0;
    }
};

struct EncounterId {
    std::uint64_t run;
    unsigned encounter;
};

// Per-fight last-hit credit in player order. Only each rival's last stock
// counts for Doubles goals. Gap starts at the first final elimination.
struct Credit {
    unsigned hits=0; // bit 0 for P1, bit 1 for P2
    std::array<unsigned,2> kos{};
    unsigned outs=0, gap=0;
};

struct Finish {
    Player player;  // Stable across port changes.
    std::optional<unsigned> damage;  // No value means knocked out.
};

struct Review {
    struct GoalStatus { const char* report; const char* label; };
    struct Fight {
        unsigned number;
        std::array<std::uint8_t,3> pair;
        Challenge goal;
        const char* theme=nullptr;
        unsigned attempts=0;
        bool won=false, bonus=false;
        // Empty until a confirmed Rest exit. Zero means no Heart was available.
        std::optional<unsigned> hearts_offered{};
        Choice heal=Choice::save;
        std::string detail{};
        Prize prize{};
        GoalStatus status(bool can_continue) const {
            if (goal==Challenge::none) return {"","-"};
            if (!won) return can_continue ? GoalStatus{"open","OPEN"} : GoalStatus{"unfinished","UNFINISHED"};
            return bonus ? GoalStatus{"earned","MET"} : GoalStatus{"missed","MISSED"};
        }
    };
    struct SweepLoss {
        unsigned fight;
        std::optional<Player> player; // Empty when the team wiped.
    };
    std::optional<SweepLoss> sweep_loss;
    std::vector<Fight> rows;
    unsigned spent=0, continues=0;
    unsigned pages() const { return unsigned((rows.size()+6)/7); }
};

struct Carryover {
    std::array<unsigned,2> damage;
    unsigned hearts;
};

class Run {
public:
    Run() = default;
    explicit Run(Classic);
    // A real local matchup. Keep the original route for level and AI selection.
    static Run single_fight(Classic config, unsigned fight) {
        if (config.mode!=Mode::classic) throw std::invalid_argument("Single fights require Classic");
        Run run(config);
        if (!fight || fight > run.size()) throw std::out_of_range("Invalid practice fight");
        run.number_ = fight;
        run.skipped_ = fight - 1;
        run.single_ = true;
        run.hearts_ = 0;
        run.continues_ = 0;
        return run;
    }
    bool true_solo() const { return classic_ && classic_->true_solo(); }
    bool single() const { return single_; }
    // Isolated rehearsal only. No preceding wins, votes or rewards.
    static Run finale_rehearsal(Classic config) {
        Run run(config);
        run.number_ = run.size();
        run.skipped_ = run.size()-1;
        return run;
    }
    const std::vector<Encounter>& itinerary() const { return stops_; }
    unsigned size() const { return unsigned(stops_.size()); }
    unsigned number() const { return number_; }
    const Review& review() const { return review_; }
    unsigned cleared() const { return cleared_; }
    std::array<std::uint8_t,3> defeated(unsigned index) const {
        if (index >= cleared_) throw std::out_of_range("Fight has not been won");
        return stops_.at(skipped_+index).opponents;
    }
    const std::optional<Classic>& classic() const { return classic_; }
    EncounterId id() const { return id_; }
    Phase phase() const { return phase_; }
    unsigned upcoming_number() const { return number_ + (phase_ == Phase::rest); }
    unsigned fog_window() const { return classic_ ? classic_->fog_window() : size(); }
    bool fight_visible(unsigned fight) const {
        return classic_ ? classic_->fight_visible(fight,upcoming_number()) : fight && fight<=size();
    }
    const Encounter& upcoming() const { return stops_.at(upcoming_number() - 1); }
    // At Rest, challenge() refers to the completed fight, upcoming() to the next.
    Challenge challenge() const { return stops_.at(number_ - 1).challenge; }
    GoalProgress goal_progress(Finish, Finish, unsigned frames, std::optional<Credit> credit={}) const;
    bool meets_goal(Finish, Finish, unsigned frames, std::optional<Credit> credit={}) const;
    unsigned goals_played() const { return goals_played_; }
    const std::string& goal_result() const {
        static const std::string empty;
        return phase_==Phase::rest || (single_ && phase_==Phase::victory) ? review_.rows.back().detail : empty;
    }
    // v10 records goal credit. Summit pays recovery, and path prizes can
    // pay Hearts even with goals disabled.
    bool goal_earned() const { return phase_==Phase::rest && review_.rows.back().bonus; }
    bool rewarded() const { return phase_==Phase::rest && review_.rows.back().prize.any(); }
    unsigned goals_met() const { return goals_met_; }
    Objective objective() const { return objective_; }
    void enable_survival() {
        if (!single_ && objective_ == Objective::off && phase_ == Phase::fight && id_.encounter == 1)
            objective_ = Objective::active;
    }
    unsigned hearts() const { return hearts_; }
    std::optional<unsigned> target_rush_slot() const;
    bool award_target_rush(EncounterId visit);
    unsigned damage(Player p) const { return damage_.at(static_cast<unsigned>(p)); }
    std::optional<Carryover> carryover(Choice) const;
    unsigned ballot() const { return ballot_; }
    Mode mode() const { return classic_ ? classic_->mode : Mode::classic; }
    const Journey& journey() const { return journey_; }
    Decision decision() const { return phase_==Phase::rest ? journey_.pending : Decision::none; }
    unsigned options() const {
        return decision()==Decision::none ? 0 : decision()==Decision::shop ? Market::reroll+1 : 2;
    }
    unsigned initial_selection() const {
        return decision()==Decision::shop ? journey_.inventory.first_purchase(journey_.markets[number_]) : 0u;
    }
    bool can_choose(unsigned option) const {
        if (option>=options()) return false;
        if (decision()==Decision::fork) return true;
        const auto& market=journey_.markets[number_];
        return decision()==Decision::shop ? journey_.inventory.can_choose(market,option)
                                          : journey_.inventory.affordable(market.event[option]);
    }
    void choose(EncounterId, unsigned ballot, Player, unsigned option);

    // Only submit confirmed stock results, never predicted frames.
    void finish(EncounterId, Finish, Finish, unsigned frames = 0, std::optional<Credit> credit={});
    void confirm(EncounterId, unsigned ballot, Player, Choice);
    void disconnect(EncounterId);
    void restart();
    // An empty budget is unlimited on Easy.
    std::optional<unsigned> continues() const { return continues_; }
    bool can_continue() const {
        return phase_ == Phase::defeat && (!continues_ || *continues_ > 0);
    }
    void resume();
    bool revote() const { return revote_; }

private:
    std::optional<Classic> classic_;
    std::vector<Encounter> stops_{route.begin(),route.end()};
    // Each attempt has a distinct report ID, even when replaying a stop.
    Review review_;
    EncounterId id_{1, 1};
    unsigned number_ = 1, cleared_ = 0, skipped_ = 0;
    std::optional<unsigned> continues_ = 0;
    bool single_ = false;
    bool revote_ = false;
    Phase phase_ = Phase::fight;
    Objective objective_ = Objective::off;
    GoalProgress evaluate(Finish, Finish, unsigned frames, std::optional<Credit>, bool live=false) const;
    unsigned goals_played_ = 0;
    unsigned goals_met_ = 0;
    unsigned hearts_ = 1;
    EncounterId rush_paid_{};
    std::array<unsigned, 2> damage_{};
    unsigned ballot_ = 1;
    Journey journey_;
    std::array<std::optional<unsigned>, 2> votes_{};
    bool can_use_bond() const;
    bool agree(EncounterId, unsigned ballot, Player, unsigned value);
};

}  // namespace campaign

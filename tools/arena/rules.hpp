#pragma once

#include "run.hpp"
#include <cmath>
#include <cstring>
#include <string>

namespace campaign {

// One controller style covers all ordinary CPUs. Model seats supply their own pads.
inline bool competitive(const Run& run) {
    if (!run.classic()) return true;
    const auto style = run.upcoming().ai;
    return trained(style) || style == AIStyle::competitive ||
           (style == AIStyle::progressive && run.number() > run.size() / 2);
}

// StartMeleeRules and PlayerInitData are in console byte order. The Item
// Switch leaves bits above the last common ItemKind set, even with items off.
constexpr uint64_t reserved_items = 0xfffffff800000000ull;
constexpr uint64_t containers = 0xfull;
inline void item_rules(std::vector<uint8_t>& block, uint8_t frequency, uint64_t mask) {
    block.at(0x0b) = frequency;
    for (unsigned i=0;i<8;++i)
        block.at(0x20+i) = uint8_t(mask >> (56-8*i));
}

inline void write_float(std::vector<uint8_t>& block, unsigned offset, float value) {
    uint32_t bits;
    static_assert(sizeof(value)==sizeof(bits));
    std::memcpy(&bits,&value,sizeof(bits));
    for (unsigned i=0;i<4;++i) block.at(offset+i)=uint8_t(bits >> (24-8*i));
}

inline void player_stats(std::vector<uint8_t>& block, unsigned base, uint8_t size,
                         float attack, float defense, float scale) {
    block.at(base+0x0b)=size;
    write_float(block,base+0x18,attack);
    write_float(block,base+0x1c,defense);
    write_float(block,base+0x20,scale);
}

// Upstream slippi_online.cpp writes the global damage ratio at 0x30.
// 0x2c controls camera shake. Leave each fighter's defense independent.
inline void match_rules(std::vector<uint8_t>& block, bool friendly_fire, Launch launch) {
    if (friendly_fire) block.at(0x01) |= 1u;
    else block.at(0x01) &= ~1u;
    constexpr float ratios[]={1.f,1.25f,1.5f};
    write_float(block,0x30,ratios[unsigned(launch)]);
}

// The host reuses one static block, including when loading the Sanctuary.
inline void reset_rules(std::vector<uint8_t>& block) {
    match_rules(block,true,Launch::standard);
    item_rules(block,0xff,reserved_items | containers);
    for (unsigned port=0;port<4;++port) {
        const auto base=0x60+0x24*port;
        block.at(base+0x0c) &= ~0x20;
        player_stats(block,base,0,1.f,1.f,1.f);
    }
}

// Normalize engine percentages once, before either live goals or the
// confirmed result gate. A missing percentage is still a knockout.
inline Finish campaign_finish(Twist twist, Player player, std::optional<unsigned> damage,
                              const Inventory& bag={}) {
    if (damage) damage=after_heal(*damage,team_opening(bag,twist,0));
    return {player,damage};
}

constexpr float hyper_attack=1.35f, hyper_defense=.80f;

struct TeamCombat {
    float attack=1.f, defense=1.f, scale=1.f;
    std::uint8_t size=0;
    bool metal=false, clutch=false, shield=false, momentum=false, anchor=false;
};

inline bool team_combat_modified(const TeamCombat& tc) {
    return tc.attack!=1.f || tc.defense!=1.f || tc.size || tc.metal;
}

// Round only the final player_stats values. Keep the decimal point and
// trailing zero independent of the host's numeric locale.
inline std::string team_combat_summary(const TeamCombat& tc) {
    if (!team_combat_modified(tc)) return {};
    std::string text;
    auto add=[&](const std::string& part) {
        if (!text.empty()) text+="   /   ";
        text+=part;
    };
    auto multiplier=[](float value) {
        const auto n=std::lround(double(value)*100);
        return std::to_string(n/100)+"."+(n%100<10?"0":"")+std::to_string(n%100)+"x";
    };
    if (tc.attack!=1.f) add(multiplier(tc.attack)+" ATK");
    if (tc.defense!=1.f) add(multiplier(tc.defense)+" DEF");
    if (tc.size) add("GIANT");
    if (tc.metal) add("METAL");
    return text;
}

// Only opening resources count. Live damage and predicted KOs cannot
// change a multiplier after the peers agree on the setup block.
inline TeamCombat team_combat(const Inventory& bag,unsigned hearts,std::array<unsigned,2> damage,
                              Twist twist=Twist::none,bool solo=false) {
    if (solo) damage[1]=0;
    TeamCombat tc;
    if (bag.has(Good::spark)) tc.attack*=1.15f;
    if (bag.has(Good::glass)) {
        tc.attack*=1.30f;
        if (bag.juggernaut()) tc.attack*=1.10f;
        else tc.defense*=.87f;
    }
    if (bag.has(Good::titan)) tc.defense*=1.25f;
    tc.shield=bag.has(Good::aegis) && both_below(bag,twist,damage,80);
    if (tc.shield) tc.defense*=1.18f;
    tc.clutch=clutch_active(bag,hearts,twist,damage);
    if (tc.clutch) {
        tc.attack*=1.25f;
        if (bag.last_stand()) tc.defense*=1.15f;
        if (bag.blood_rush()) tc.attack*=1.15f;
    }
    tc.momentum=bag.has(Good::momentum) && both_below(bag,twist,damage,50);
    if (tc.momentum) {
        tc.attack*=1.10f;
        if (bag.overdrive()) tc.attack*=1.15f;
    }
    tc.anchor=bag.has(Good::anchor) && hearts<=1;
    if (tc.anchor) {
        tc.defense*=1.20f;
        if (bag.unbreakable()) { tc.defense*=1.15f; tc.attack*=1.10f; }
    }
    if (bag.has(Good::blood_oath)) tc.attack*=1.35f;
    if (bag.has(Good::fragile_crown)) {
        tc.attack*=1.20f;
        tc.defense*=bag.high_roller() ? .90f : .80f;
        if (bag.high_roller() && bag.coins>=golden_threshold) tc.attack*=1.15f;
    }
    if (bag.has(Good::soul_tax)) tc.defense*=1.25f;
    if (bag.golden_attack()) tc.attack*=1.10f;
    if (bag.next_tonic==Tonic::giant) {
        tc.size=2;
        tc.scale=1.45f;
        tc.attack*=1.20f;
    }
    tc.metal=bag.next_tonic==Tonic::metal;
    if (twist==Twist::hyper) {
        tc.attack*=hyper_attack;
        tc.defense*=hyper_defense;
    }
    return tc;
}

// Called after reset_rules and port assignment, before setup hashing.
inline void apply_rules(const Run& run, std::vector<uint8_t>& block) {
    if (!run.classic() || run.phase()!=Phase::fight) return;
    match_rules(block,run.classic()->friendly_fire,run.classic()->launch);
    const auto& fight=run.upcoming();
    if (run.mode()==Mode::roguelike || fight.twist==Twist::hyper) {
        const auto tc=team_combat(run.journey().inventory,run.hearts(),
                                  {run.damage(Player::a),run.damage(Player::b)},fight.twist,run.true_solo());
        for (unsigned port=0;port<(run.true_solo()?1u:2u);++port) {
            const auto base=0x60+0x24*port;
            player_stats(block,base,tc.size,tc.attack,tc.defense,tc.scale);
            if (tc.metal) block.at(base+0x0c) |= 0x20;
        }
    }
    for (unsigned port:{1u,2u,3u}) {
        if (!fight.enemy_port(port)) continue;
        const auto base=0x60+0x24*port;
        if (fight.twist==Twist::giant && (run.true_solo() || block.at(base)==fight.opponents[0]))
            player_stats(block,base,2,1.5f,1.f,1.8f);
        else if (fight.twist==Twist::tiny_swarm)
            player_stats(block,base,1,1.f,.5f,.35f);
        else if (fight.twist==Twist::hyper)
            player_stats(block,base,0,hyper_attack,hyper_defense,1.f);
        else if (fight.twist==Twist::metal)
            block.at(base+0x0c) |= 0x20;
    }

    // ItemKind in doldecomp/melee 039c4bf4, src/melee/it/forward.h.
    constexpr uint64_t curated_mask = reserved_items | containers |
        (1ull << 7)  | (1ull << 13) | (1ull << 14) | // Mr. Saturn, Parasol, Green Shell
        (1ull << 17) | (1ull << 20) | (1ull << 31);  // Freezie, Flipper, Bunny Hood
    if (fight.twist==Twist::item_scramble) {
        constexpr uint64_t themes[]={
            containers | (1ull<<34),                 // Poke Ball
            containers | (1ull<<6) | (1ull<<19),     // Bob-omb, Motion-Sensor Bomb
            (1ull<<0) | (1ull<<7) | (1ull<<8) |      // Capsule, Mr. Saturn, Heart
            (1ull<<9) | (1ull<<10) | (1ull<<18) | (1ull<<31), // Tomato, Star, Food, Bunny Hood
        };
        item_rules(block,3,reserved_items | themes[fight.item_theme-1]);
    } else if (run.classic()->items==Items::curated) item_rules(block,1,curated_mask);
    else if (run.classic()->items==Items::classic) item_rules(block,2,~uint64_t{0});
}

} // namespace campaign

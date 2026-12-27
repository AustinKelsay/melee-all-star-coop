#pragma once
#include "setup.hpp"
#include "roster.hpp"

namespace local_play {
inline constexpr const char* preset_names[]={"All-Star","Doubles","Adventure","Roguelike","Boss Rush"};
static_assert(std::size(preset_names)==std::size(campaign::Setup::preset_ids));
inline const char* rule_name(unsigned field) {
    constexpr const char* labels[]={"Partner Fighter","Partner Strength","Run Length","Difficulty","Stages","Rival AI",
        "Items","Enemy Lineup","Bonus Heart Goals","Finale","Play Mode","Matchup","Campaign","Special Fights",
        "Encounter Types","Giant Fighters","Metal Rivals","Tiny Swarms","Item Scrambles","Enrage",
        "High-% Blitz","Hyper Brawl","Team Attack","Launch Ratio","RL Bosses","Pro Speed","Partner"};
    static_assert(std::size(labels)==campaign::Setup::partner_mode_row+1);
    return labels[field];
}
inline std::string rule_value(const campaign::Setup& setup,unsigned field) {
    using namespace campaign;
    const auto& c=setup.draft;
    constexpr const char* stages[]={"Four-Stage Mix","Competitive","Home Stages","Classic Variety","Classic Chaos"};
    constexpr const char* items[]={"Off","All Items","Light Items","Scrambles Only"};
    constexpr const char* lineup[]={"Standard","Themed Duos","Captains & Themed"};
    constexpr const char* goals[]={"Mixed","Teamwork","Off","Doubles"};
    constexpr const char* launch[]={"Standard 1.0x","Spicy 1.25x","Launch Party 1.5x"};
    constexpr const char* frequency[]={"Off","Occasional","Mixed","Frequent"};
    switch (field) {
    case Setup::preset_row: return preset_names[unsigned(setup.preset)];
    case Setup::partner_mode_row: return c.true_solo() ? "Off" : setup.pro_partner ? "Pro" : "CPU";
    case Setup::partner_row: return names[setup.partner];
    case Setup::level_row: return c.true_solo() ? (c.solo_format==SoloFormat::one_v_one?"Pure 1v1":"Outnumbered") : setup.pro_partner ? "Pro" : "Level "+std::to_string(setup.level);
    case Setup::length_row: return std::to_string(c.length)+" fights";
    case Setup::difficulty_row: return c.label();
    case Setup::stages_row: return stages[unsigned(c.stages)];
    case Setup::cpu_row:
        if (dynamic(c.ai)) return "Dynamic Pro";
        if (adaptive(c.ai)) return "Scaling Pro";
        if (trained(c.ai)) return "Full-Speed Pro";
        return c.ai==AIStyle::vanilla ? "Original" : c.ai==AIStyle::competitive ? "20XX Competitive" : "Original to 20XX";
    case Setup::items_row: return items[unsigned(c.items)];
    case Setup::lineup_row: return lineup[unsigned(c.lineup)];
    case Setup::goals_row: return c.true_solo() && c.goals!=Goals::off ? "Solo" : goals[unsigned(c.goals)];
    case Setup::finale_row: return c.finale_label();
    case Setup::friendly_fire_row: return c.friendly_fire ? "On" : "Off";
    case Setup::boss_mode_row: return c.boss_mode==BossMode::off ? "Off" : c.boss_mode==BossMode::all ? "All Eligible" : "Bosses Only";
    case Setup::pro_speed_row: return c.pro_speed==ProSpeed::chill ? "Chill" : c.pro_speed==ProSpeed::fast ? "Fast" : "Standard";
    case Setup::launch_row: return launch[unsigned(c.launch)];
    case Setup::special_row: return frequency[unsigned(c.special)];
    case Setup::encounters_row: return std::to_string(setup.enabled())+" enabled";
    case Setup::mode_row: return setup.fight ? "Single Fight" : "Full Run";
    case Setup::fight_row: return std::to_string(setup.fight)+" of "+std::to_string(c.length);
    default:
        if (field==Setup::enrage_row && c.stages==StagePool::chaos) return "Unavailable";
        if (!setup.eligible(field)) return field==Setup::scramble_row ? "Needs Items" : "Needs Pro AI";
        return (c.twist_mask & Setup::bit(field)) ? "On" : "Off";
    }
}
inline std::string rules_detail(const campaign::Setup& setup) {
    using namespace campaign;
    const auto& draft=setup.draft;
    if (setup.row==Setup::partner_mode_row)
        return draft.true_solo() ? "Switch to CPU for doubles. Pick a fighter and level in Team & Options." :
                                   "Choose your teammate and level in Team & Options. Switch to Off to fight alone.";
    if (draft.true_solo()) switch (setup.row) {
    case Setup::level_row: return "Pure 1v1 keeps one rival. Outnumbered builds from one to three rivals.";
    case Setup::preset_row: return "Choose a campaign. Damage carries over until you spend a Heart or earn a heal.";
    case Setup::goals_row: return "Enable solo challenges to earn extra rewards.";
    case Setup::mode_row: if (setup.reviewing && !setup.fight) return "Retry a lost fight by spending a continue."; break;
    case Setup::stages_row: if (draft.stages==StagePool::chaos) return "Ten stages with hazards. Rivals use CPU control until Final Destination."; break;
    case Setup::lineup_row: return "Choose the roster order and milestone fights.";
    case Setup::finale_row: return draft.solo_format==SoloFormat::outnumbered ?
        "Face three rivals with one stock each." : "Elite has two stocks. Encore and Boss have three.";
    case Setup::giant_row: return "All rivals grow larger and hit harder.";
    case Setup::metal_row: return "Metal rivals are harder to launch.";
    case Setup::boss_mode_row: if (!setup.bosses) return "Install RL Bosses Core in Setup."; break;
    case Setup::tiny_row: return "Smaller rivals take more knockback.";
    case Setup::friendly_fire_row: return "Allow rivals to damage one another.";
    default: break;
    }
    switch (setup.row) {
    case Setup::preset_row:
        if (setup.fight) return "Practice one matchup. Retry for free or go back to pick a different fighter.";
        if (setup.reviewing) {
            if (draft.mode==Mode::bossrush) return "Every fight has a Captain or a Boss Duo.";
            if (draft.mode==Mode::adventure) return "Take a safe reward or risk a harder fight for a bigger payoff.";
            if (draft.mode==Mode::roguelike) return "Spend shared coins at shops or take a free gift. Upgrades last until the run ends.";
            return "Beat each team in order. Damage carries over. Spend a Heart to heal one teammate between fights.";
        }
        if (setup.customized()) return "Your rules are customized. Changing modes resets the rules.";
        switch (setup.preset) {
        case Setup::Preset::allstar: return "Face special fights and a Boss Duo with two stocks each.";
        case Setup::Preset::doubles: return "Play straight team fights on competitive stages without items.";
        case Setup::Preset::adventure: return "Choose safe paths or risk tougher fights for Hearts.";
        case Setup::Preset::bossrush: return "Face Captains and a Boss Duo every third fight and in the finale.";
        case Setup::Preset::roguelike: return "Buy upgrades or take free gifts. Your build lasts one Run.";
        }
        break;
    case Setup::friendly_fire_row:
        return draft.friendly_fire ? "Hits hurt teammates. Friendly-Fire Guard helps Pros avoid hitting nearby or recovering allies." :
            "Hits pass through teammates on both teams. Friendly-Fire Guard is off.";
    case Setup::boss_mode_row:
        if (draft.boss_mode==BossMode::off) return "Pro rivals keep their regular models in every fight.";
        if (!setup.bosses) return "Install RL Bosses Core in Setup. Both players need it online.";
        return draft.boss_mode==BossMode::all ? "Any Pro rival can use a matching RL model." :
            "Only trained Captains, finalists and enraged rivals can use a matching RL model.";
    case Setup::pro_speed_row: {
        const auto range=draft.pro_speed==ProSpeed::chill ? "26f-22f" :
            draft.pro_speed==ProSpeed::fast ? "20f-18f" : "22f-18f";
        return std::string("Pro rival delay: ")+range+". Full-Speed uses the faster end. Some models add 3 frames.";
    }
    case Setup::launch_row: return "Higher knockback sends everyone farther. Both teams can score KOs earlier.";
    case Setup::special_row:
        if (!setup.enabled()) return "Enable an available encounter type first. No special fights can appear.";
        return draft.special==SpecialFreq::off ? "Only regular fights appear. Your encounter choices are saved." :
            "Set how often special fights appear. The route and eligible rivals limit the total.";
    case Setup::encounters_row: return "Go to page 3 to choose which special fights can appear.";
    case Setup::giant_row: return setup.eligible(setup.row) ? "The first rival grows much larger and hits harder." :
        "Boss Rush only allows Enrage for special fights.";
    case Setup::metal_row: return setup.eligible(setup.row) ? "Both rivals turn to metal. Their extra weight makes them harder to launch." :
        "Boss Rush only allows Enrage for special fights.";
    case Setup::tiny_row: return setup.eligible(setup.row) ? "Fight two tiny rivals with two stocks each." :
        "Boss Rush only allows Enrage for special fights.";
    case Setup::scramble_row: return setup.eligible(setup.row) ? "A rush of themed items drops during this fight." :
        draft.mode==Mode::bossrush ? "Boss Rush only allows Enrage for special fights." :
        "Items are off. Choose Scrambles Only, Light Items or All Items on page 1.";
    case Setup::blitz_row: return setup.eligible(setup.row) ? "Everyone starts 60% higher. The extra damage never counts toward goals or carryover." :
        "Boss Rush only allows Enrage for special fights.";
    case Setup::hyper_row: return setup.eligible(setup.row) ? "Everyone hits 35% harder and is easier to launch." :
        "Boss Rush only allows Enrage for special fights.";
    case Setup::enrage_row:
        if (draft.stages==StagePool::chaos) return "Chaos stages use CPU rivals. Enrage needs a Pro before the finale.";
        return setup.eligible(setup.row) ? "Trained rivals react faster after their team loses a stock." :
        "Enrage needs trained rivals. Choose a Pro style under Rival AI on page 1.";
    case Setup::cpu_row:
        if (trained(draft.ai)) {
            std::string text=dynamic(draft.ai) ? "Rivals progress from Original to 20XX and trained opponents." :
                adaptive(draft.ai) ? "Trained rivals react faster as their level rises." :
                "Trained rivals always react at full speed. Others use 20XX.";
            if (setup.bosses && draft.boss_mode!=BossMode::off) return text+" See RL Bosses on page 2.";
            return text+(expanded(draft.ai) ? " Plus adds Luigi, Sheik and Captain Falcon." :
                " Trained fighters include Fox, Falco, Marth and Yoshi.");
        }
        break;
    default: break;
    }
    if (setup.row==Setup::mode_row && setup.reviewing && !setup.fight)
        return "Play the entire route together. A team loss costs a continue if you retry.";
    if (setup.row==Setup::mode_row && draft.mode!=Mode::classic)
        return "Single Fight is available in All-Star and Doubles. This campaign needs a full run.";
    if (setup.row==Setup::mode_row)
        return setup.fight ? "Play one fight with unlimited retries and no career credit." :
                             "Start at fight 1. All campaigns earn career credit.";
    if (setup.row==Setup::fight_row)
        return "Choose a matchup. Retries reset carryover to 0%.";
    if (setup.fight && setup.row==Setup::finale_row && setup.fight!=draft.length)
        return "This rule only affects fight "+std::to_string(draft.length)+", the finale.";
    if (setup.row<=Setup::level_row && setup.pro_partner && draft.stages==StagePool::chaos)
        return "Your partner uses CPU level "+std::to_string(setup.level)+" until Final Destination, then switches to Pro.";
    if (setup.row==Setup::partner_row && setup.models && !setup.pro_partner)
        return "Choose your CPU teammate. Partner Strength sets their level or Pro availability.";
    if (setup.row<=Setup::level_row && setup.models) {
        if (setup.pro_partner) {
            if (setup.row==Setup::level_row)
                return "Your partner reacts in "+std::to_string(policy_delay(setup.partner))+" frames. Rival AI changes rivals only.";
            return "Tap the D-pad after Go. Left: Split. Right: Focus. Up: Protect. Down: Safe.";
        }
        if (setup.can_train(setup.partner))
            return "Go past level 9 to play alongside a trained Pro partner.";
        if (setup.plus()) return "Pro partners available for Fox, Falco, Marth, Yoshi, Luigi, Sheik and Captain Falcon.";
        return "Choose Fox, Falco, Marth or Yoshi to unlock a Pro partner.";
    }
    if (setup.row==Setup::cpu_row && setup.pro_partner && !trained(draft.ai)) {
        const auto style=draft.ai==AIStyle::competitive ? "Rivals use 20XX." :
                         draft.ai==AIStyle::vanilla ? "Rivals use the original AI." :
                         "Rivals switch to 20XX halfway through.";
        return std::string(style)+" Your Pro partner stays at "+std::to_string(policy_delay(setup.partner))+" frames.";
    }
    if (draft.mode==Mode::bossrush && (setup.row==Setup::lineup_row || setup.row==Setup::finale_row))
        return "Boss Rush always has Captains and two-stock Boss Duos.";
    if (setup.row==Setup::lineup_row && draft.lineup==Lineup::captains)
        return "Every third fight, the first rival on a named team gets 2 stocks.";
    if (branching(draft.mode)) {
        const bool adventure=draft.mode==Mode::adventure;
        switch (setup.row) {
        case Setup::length_row: return adventure ? "Risk a Trial, Captain, Gauntlet or Summit, or take the safe path." :
                                  "Choose a shop or event. A star on the map marks a rare Forge.";
        case Setup::difficulty_row: return adventure ? "Sets levels and continues. Right path foes are 1 level higher." :
                                  "Sets levels and continues. Event foes are 1 level higher.";
        case Setup::stages_row:
            if (draft.stages==StagePool::competitive)
                return "Five doubles stages. Your path can repeat a stage early.";
            break;
        case Setup::lineup_row:
            if (draft.lineup==Lineup::themed)
                return adventure ? "Themed duo every third fight. Left path caps at level 8." :
                                   "Themed duo every third fight. Shop path caps at level 8.";
            break;
        case Setup::goals_row:
            if (draft.goals==Goals::off)
                return adventure ? "No extra goals. A win earns the full path reward." :
                                   "No fight goals. Shops and events can still offer Hearts.";
            if (adventure) return "Meet the goal for a Heart or full team recovery at the Summit.";
            return "Meet the goal for 1 Heart and "+std::to_string(goal_coins)+" coins.";
        }
    }
    const char* details[] = {
        setup.fight ? "Choose your CPU teammate." : "Choose your teammate. You control healing.",
        setup.fight ? "Set your teammate's CPU level." : "Your partner stays at this level throughout the Run.",
        setup.fight ? "Choose a route with 7, 13 or 25 fights. Only your matchup is played." : "Longer Runs start with more Hearts.",
        setup.fight ? "Sets enemy levels. Retry as often as you like." : "Sets enemy levels and shared continues.",
        draft.stages==StagePool::chaos ? "Ten stages with hazards. Rivals and Solo partners use CPU control until Final Destination." :
        draft.stages==StagePool::variety ? "Six stages including Yoshi's Island 64 and Kongo Jungle 64, then Final Destination." :
        draft.stages==StagePool::home ? "Favor home stages when the doubles pool allows it." :
        draft.stages==StagePool::competitive ? "Cycle through all five doubles stages before repeating." :
        "Four doubles stages, then a showdown on Final Destination.",
        draft.ai==AIStyle::competitive ? "20XX controls every rival from the first fight." :
        draft.ai==AIStyle::vanilla ? "Use the original game AI for every rival." :
        "Start with the original AI. Switch to 20XX halfway through.",
        draft.items==Items::scrambles ? "Themed drops during Item Scrambles only." :
        draft.items==Items::off ? "No item drops." : draft.items==Items::classic ?
        "All items, at medium frequency." : "Six selected items, at low frequency.",
        draft.lineup==Lineup::themed ? "Every third fight brings a themed duo one level higher, up to level 9." :
        "Mix up the roster and reserve an elite pair for the finale.",
        setup.fight ? "Practice the selected goals without earning Hearts." : draft.goals==Goals::off ? "Start with your usual Hearts. No fight bonuses." :
        draft.goals==Goals::doubles ? "Earn a Heart for damage, last hits or quick back-to-back KOs." :
        draft.goals==Goals::teamwork ? "Meet the goal and keep both teammates alive for a Heart." :
        "Earn a Heart for speed, survival or keeping damage low.",
        draft.finale==Finale::boss ? "Both rivals get 2 stocks in the finale. You each get 1." :
        draft.finale==Finale::encore ? "The first rival in the final pair gets a second stock." :
        "One stock each against an elite duo on Final Destination."
    };
    static_assert(std::size(details)==Setup::mode_row);
    return details[setup.row];
}
}

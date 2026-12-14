#pragma once
#include "setup.hpp"

namespace local_play {
inline std::string rules_detail(const campaign::Setup& setup) {
    using namespace campaign;
    const auto& draft=setup.draft;
    if (setup.row==Setup::mode_row)
        return setup.fight ? "Play one fight with unlimited retries and no career credit." :
                             "Start at fight 1, heal between fights and save your results.";
    if (setup.row==Setup::fight_row)
        return "Choose a matchup. Each retry starts at 0%.";
    if (setup.fight && setup.row==Setup::finale_row && setup.fight!=draft.length)
        return "This rule only affects fight "+std::to_string(draft.length)+", the finale.";
    if (setup.row<=Setup::level_row && setup.models) {
        if (setup.pro_partner) {
            if (setup.row==Setup::level_row)
                return "Your partner reacts in "+std::to_string(policy_delay)+" frames. CPU style changes rivals only.";
            return setup.plus() ? "Choose a Pro partner from six fighters, including Luigi and Sheik." :
                                  "Choose Fox, Falco, Marth or Yoshi as your Pro partner.";
        }
        if (setup.can_train(setup.partner))
            return "Go past level 9 to play alongside a trained Pro partner.";
        if (setup.plus()) return "Pro partners available for Fox, Falco, Marth, Yoshi, Luigi and Sheik.";
        return "Choose Fox, Falco, Marth or Yoshi to unlock a Pro partner.";
    }
    if (setup.row==Setup::cpu_row && setup.pro_partner && !trained(draft.ai)) {
        const auto style=draft.ai==AIStyle::competitive ? "Rivals use 20XX." :
                         draft.ai==AIStyle::vanilla ? "Rivals use the original AI." :
                         "Rivals switch to 20XX halfway through.";
        return std::string(style)+" Your Pro partner stays at "+std::to_string(policy_delay)+"f.";
    }
    if (setup.row==Setup::lineup_row && draft.lineup==Lineup::captains)
        return "Every third fight, the first rival on a named team gets 2 stocks.";
    if (draft.mode!=Mode::classic) {
        const bool adventure=draft.mode==Mode::adventure;
        switch (setup.row) {
        case Setup::length_row: return adventure ? "Choose a safe path or risk a Trial, Captain or Summit." :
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
        draft.stages==StagePool::variety ? "Six stages including Yoshi's Island 64 and Kongo Jungle 64, then Final Destination." :
        draft.stages==StagePool::home ? "Favor home stages when the doubles pool allows it." :
        draft.stages==StagePool::competitive ? "Cycle through all five doubles stages before repeating." :
        "Four doubles stages, then a showdown on Final Destination.",
        dynamic(draft.ai) ? "Original CPUs give way to 20XX. Selected Pro rivals scale from 22 to 18 frames." :
        draft.ai==AIStyle::adaptive_plus ? "Adds Luigi and Sheik to Adaptive. Pro rivals speed up from 22 to 18 frames." :
        draft.ai==AIStyle::pro_plus ? "Adds Luigi and Sheik to Pro. All six react in 18 frames. Others use 20XX." :
        draft.ai==AIStyle::adaptive ? "Pro rivals react faster at higher levels (22 to 18 frames). Others use 20XX." :
        draft.ai==AIStyle::pro ? "Pro Fox, Falco, Marth and Yoshi react in 18 frames. Others use 20XX." :
        draft.ai==AIStyle::competitive ? "20XX controls every CPU from the first fight." :
        draft.ai==AIStyle::vanilla ? "Use the original game AI for every CPU." :
        "Start with the original AI. Switch to 20XX halfway through.",
        draft.items==Items::scrambles ? "Themed drops during Item Scrambles only." :
        draft.items==Items::off ? "No item drops." : draft.items==Items::classic ?
        "All items, at medium frequency." : "Six selected items, at low frequency.",
        draft.lineup==Lineup::themed ? "Every third fight brings a themed duo one level higher, up to level 9." :
        "Shuffle the roster and reserve an elite pair for the finale.",
        setup.fight ? "Practice the selected goals without earning Hearts." : draft.goals==Goals::off ? "Start with your usual Hearts. No fight bonuses." :
        draft.goals==Goals::doubles ? "Earn a Heart for damage, last hits or quick back-to-back KOs." :
        draft.goals==Goals::teamwork ? "Both must survive. Beat the clock or protect your teammate for a Heart." :
        "Earn a Heart for speed, survival or keeping damage low.",
        draft.finale==Finale::boss ? "Both rivals get 2 stocks in the finale. You each get 1." :
        draft.finale==Finale::encore ? "The first rival in the final pair gets a second stock." :
        "One stock each against an elite duo on Final Destination."
    };
    static_assert(std::size(details)==Setup::rows);
    return details[setup.row];
}
}

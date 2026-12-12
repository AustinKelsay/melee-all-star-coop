#include "run.hpp"
#include "roster.hpp"

#include <charconv>
#include <iostream>
#include <stdexcept>
#include <string_view>

using namespace campaign;
using Text = std::string_view;

static Finish finish(Player player, Text text) {
    if (text == "out") return {player, std::nullopt};
    unsigned damage;
    const auto end = text.data() + text.size();
    auto [pos, error] = std::from_chars(text.data(), end, damage);
    if (error != std::errc{} || pos != end || damage > 999)
        throw std::invalid_argument("Damage must be 0–999 or out.");
    return {player, damage};
}

static Choice choice(Text text) {
    if (text == "save") return Choice::save;
    if (text == "heal-a") return Choice::heal_a;
    if (text == "heal-b") return Choice::heal_b;
    throw std::invalid_argument("Unknown Rest choice.");
}

static void show(const Run& run) {
    if (run.phase() == Phase::rest) std::cout << "Rest";
    else std::cout << "Encounter " << run.id().encounter;
    std::cout << " | A " << run.damage(Player::a) << "% | B " << run.damage(Player::b)
              << "% | Hearts " << run.hearts() << '\n';
}

int main(int argc, char** argv) try {
    const bool route_preview = argc == 3 && Text(argv[1]) == "--route";
    if (route_preview || (argc == 3 && Text(argv[1]) == "--challenges")) {
        const auto settings = Classic::parse(argv[2]);
        Run preview(settings);
        std::cout << "Classic " << settings.label() << " | " << settings.length
                  << " fights | Seed " << settings.seed
                  << (settings.goals == Goals::off ? " | No bonus Hearts\n" : " | +1 shared Heart per goal\n")
                  << "Stages " << settings.stage_label() << " | AI " << settings.ai_label()
                  << " | Items " << settings.items_label() << " | Lineup " << settings.lineup_label()
                  << " | Goals " << settings.goals_label() << " | Finale " << settings.finale_label() << '\n';
        while (preview.phase() == Phase::fight) {
            if (route_preview || preview.challenge() != Challenge::none) {
                std::cout << "Fight " << preview.number() << " | " << preview.upcoming().name;
                if (route_preview) {
                    const auto& fight = preview.upcoming();
                    std::cout << " | CPU level " << unsigned(fight.level);
                    if (fight.finale==Finale::boss) std::cout << " | Boss Duo | Both rivals have 2 stocks";
                    if (fight.finale==Finale::encore) std::cout << " | Encore | " << names[fight.opponents[0]] << " has 2 stocks";
                    if (fight.theme) std::cout << " | Themed duo " << fight.theme;
                    std::cout << " | " << names[fight.opponents[0]] << " + " << names[fight.opponents[1]];
                }
                if (preview.challenge() != Challenge::none) {
                    const auto text = describe(preview.challenge());
                    std::cout << " | " << text.title << " | " << text.first << ' ' << text.second;
                }
                std::cout << '\n';
            }
            // Rehearse a clean win and save at every Rest to walk the real route.
            preview.finish(preview.id(), {Player::a,0}, {Player::b,0}, 300);
            if (preview.phase() == Phase::rest)
                for (Player p : {Player::a,Player::b})
                    preview.confirm(preview.id(),preview.ballot(),p,Choice::save);
        }
        return 0;
    }
    if (argc != 1 && argc != 3 && argc != 6)
        throw std::invalid_argument("Expected two results and a choice, or out out.");
    Text a = argc == 1 ? "37" : argv[1];
    Text b = argc == 1 ? "81" : argv[2];
    if ((a == "out" && b == "out") != (argc == 3))
        throw std::invalid_argument("Only out out ends the Run in the first fight.");

    Run run;
    show(run);
    run.finish(run.id(), finish(Player::a, a), finish(Player::b, b));
    if (run.phase() == Phase::rest) {
        show(run);
        Text pick = argc == 1 ? "heal-b" : argv[3];
        auto vote = choice(pick);
        std::cout << "Both confirm " << pick << '\n';
        for (Player p : {Player::a, Player::b})
            run.confirm(run.id(), run.ballot(), p, vote);
        show(run);
        run.finish(run.id(), finish(Player::a, argc == 1 ? "out" : argv[4]),
                   finish(Player::b, argc == 1 ? "64" : argv[5]));
    }
    std::cout << (run.phase() == Phase::victory ? "Victory" : "Defeat") << '\n';
} catch (const std::invalid_argument& error) {
    std::cerr << error.what() << "\nUsage: " << argv[0]
              << " A B save|heal-a|heal-b A B\n       " << argv[0] << " out out\n       " << argv[0] << " --challenges 13-normal-42\n       " << argv[0] << " --route 7-easy-42-home-vanilla-off\n";
    return 2;
}

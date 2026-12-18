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

static void show_fight(unsigned number, const Encounter& fight, bool route_preview,
                       Mode mode, const char* label="Fight") {
    const bool classic = mode == Mode::classic;
    std::cout << label << ' ' << number << " | ";
    if (!classic) std::cout << "Stage " << fight.stage << ' ';
    std::cout << fight.name;
    if (!classic && fight.path!=Path::plain) std::cout << " | " << path_title(fight.path);
    if (fight.twist!=Twist::none) std::cout << " | " << fight.twist_label() << " | " << fight.twist_detail();
    if (route_preview || !classic || fight.captain) {
        const auto n=fight.pilot_count();
        if (n<2) std::cout << " | CPU level " << unsigned(fight.level);
        if (n) std::cout << (n==2?" | ":" + ") << "Pro " << fight.reaction_text();
        if (fight.finale==Finale::boss) std::cout << " | Boss Duo | Both rivals have 2 stocks";
        if (fight.finale==Finale::encore)
            std::cout << " | Encore | " << names[fight.opponents[0]] << " has 2 stocks";
        if (fight.captain) std::cout << " | Captain " << names[fight.opponents[0]] << " x2";
        if (fight.bounty) std::cout << " | Bounty +" << fight.bounty << " coins on a confirmed win";
        if (fight.theme) std::cout << " | Themed duo " << fight.theme;
        for (unsigned i=0; i<2; ++i) {
            const auto rival=fight.opponents[i];
            std::cout << (i?" + ":" | ") << (fight.pilot(rival)?"Pro ":"") << names[rival];
        }
        if (!classic) std::cout << " | Goal ";
    }
    if (fight.challenge == Challenge::none) {
        if (!classic) std::cout << "None";
    } else {
        const auto text = describe(fight.challenge,fight.extra_stocks());
        if (classic) std::cout << " | " << text.title << " | ";
        else std::cout << text.title << " / ";
        std::cout << text.first << ' ' << text.second;
    }
    std::cout << '\n';
}

static void show_adventure_path(const Encounter& fight) {
    const auto prize=fight.prize_on_win(true);
    const auto win=fight.prize_on_win(false);
    const bool goal=fight.challenge!=Challenge::none;
    std::cout << "Path " << path_title(fight.path) << " | ";
    if (fight.path==Path::spring) std::cout << "Heal both by up to " << Journey::spring << "% at the fork";
    else if (fight.path==Path::refuge) std::cout << "Heal the fighter with higher damage to 0% now (P1 on ties)";
    else if (fight.path==Path::shrine) std::cout << "Both players at 0% now";
    else if (fight.path==Path::cache) std::cout << "+1 Heart now";
    else if (prize.recovery)
        std::cout << "Both players return to 0% damage for " << (goal?"meeting its goal":"a win") << " | No Hearts";
    else {
        const auto count=win.hearts ? win.hearts : prize.hearts;
        std::cout << '+' << count << (count==1?" Heart":" Hearts") << " for "
                  << (win.hearts ? "a win" : "meeting its goal");
        if (win.hearts && win.hearts<prize.hearts)
            std::cout << " | +" << prize.hearts-win.hearts << " more for the goal";
    }
    std::cout << '\n';
}

static unsigned preview_option(Decision decision) {
    switch (decision) {
    case Decision::fork: return 0;
    case Decision::shop: return Market::save;
    case Decision::event: return 0;
    case Decision::none: break;
    }
    throw std::invalid_argument("No preview choice for the pending decision.");
}

static void show_market(const Market& market) {
    auto show_offer=[](const char* section, unsigned number, Offer offer) {
        const auto text=describe(offer.item);
        std::cout << section << ' ' << number << " | " << text.name << " | "
                  << offer.price << " coins | " << text.first << ' ' << text.second << '\n';
    };
    std::cout << "Left branch | Shop\n";
    for (unsigned i=0;i<market.shop.size();++i) show_offer("Shop offer",i+1,market.shop[i]);
    std::cout << "Right branch | Event | " << market.event_name() << '\n';
    for (unsigned i=0;i<2;++i) show_offer("Event option",i+1,market.event[i]);
}

static void settle_preview(Run& run) {
    while (run.phase() == Phase::rest) {
        while (run.decision() != Decision::none) {
            const auto decision = run.decision();
            const auto ballot = run.ballot();
            const auto option = preview_option(decision);
            if (option >= run.options() || !run.can_choose(option))
                throw std::invalid_argument("The pending preview decision has no default option.");
            const auto id = run.id();
            const auto stock = run.hearts();
            run.choose(id, ballot, Player::a, option);
            run.choose(id, ballot, Player::b, option);
            if (run.decision() == decision && run.ballot() == ballot)
                throw std::invalid_argument("The preview decision did not advance.");
            if (decision==Decision::fork && run.mode()==Mode::adventure) {
                std::cout << "Preview choice | " << path_title(run.upcoming().path) << " | Hearts " << stock;
                if (run.hearts()!=stock) std::cout << " to " << run.hearts();
                std::cout << '\n';
            } else if (decision==Decision::fork) std::cout << "Preview choice | Left branch (Shop)\n";
            else if (decision == Decision::shop) std::cout << "Preview choice | Shop option 4: Save coins\n";
            else if (decision == Decision::event) std::cout << "Preview choice | First event option\n";
        }
        const auto before = run.ballot();
        const auto id = run.id();
        run.confirm(id, before, Player::a, Choice::save);
        run.confirm(id, before, Player::b, Choice::save);
        if (run.phase() == Phase::rest && run.decision() == Decision::none && run.ballot() == before)
            throw std::invalid_argument("The preview Rest confirmation did not advance.");
    }
}

int main(int argc, char** argv) try {
    const bool route_preview = argc == 3 && Text(argv[1]) == "--route";
    if (route_preview || (argc == 3 && Text(argv[1]) == "--challenges")) {
        const auto settings = Classic::parse(argv[2]);
        Run preview(settings);
        std::cout << settings.mode_label() << ' ' << settings.label() << " | " << settings.length
                  << " fights | Seed " << settings.seed
                  << (settings.goals == Goals::off
                          ? settings.mode == Mode::adventure
                                ? " | Goals off | Wins earn the full path reward\n"
                                : settings.mode == Mode::roguelike ? " | Goals off | Hearts available at stops\n"
                                                                  : " | No bonus Hearts\n"
                          : settings.mode==Mode::adventure ? " | Adventure rewards depend on the chosen path\n"
                                                           : " | +1 shared Heart per goal\n")
                  << "Stages " << settings.stage_label() << " | AI " << settings.ai_label()
                  << " | Items " << settings.items_label() << " | Lineup " << settings.lineup_label()
                  << " | Goals " << settings.goals_label() << " | Finale " << settings.finale_label() << '\n';
        if (settings.mode==Mode::roguelike) {
            std::cout << "Income | +" << opener_coins << " coins for the opener | +"
                      << win_coins << " per later Rest";
            if (settings.goals!=Goals::off) std::cout << " | +" << goal_coins << " per earned goal";
            std::cout << '\n';
        }
        while (preview.phase() == Phase::fight) {
            if (route_preview || preview.challenge() != Challenge::none)
                show_fight(preview.number(), preview.upcoming(), route_preview, settings.mode);
            // Rehearse a clean win and save at every Rest to walk the real route.
            preview.finish(preview.id(), {Player::a,0}, {Player::b,0}, 300, Credit{3,{1,1},2,30});
            if (preview.phase() == Phase::rest) {
                if (settings.mode==Mode::roguelike)
                    std::cout << "After fight " << preview.number() << " | Coins "
                              << preview.journey().inventory.coins << '\n';
                if (preview.decision() == Decision::fork) {
                    const auto fight_number = preview.upcoming_number();
                    const auto& left = preview.upcoming();
                    const auto& right = preview.journey().alternative.at(fight_number-1);
                    std::cout << "Fork | Left branch\n";
                    show_fight(fight_number, left, route_preview, settings.mode, "Left option");
                    if (settings.mode==Mode::adventure) show_adventure_path(left);
                    std::cout << "Fork | Right branch\n";
                    show_fight(fight_number, right, route_preview, settings.mode, "Right option");
                    if (settings.mode==Mode::adventure) show_adventure_path(right);
                    if (settings.mode == Mode::roguelike)
                        show_market(preview.journey().markets.at(fight_number-1));
                }
                settle_preview(preview);
            }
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

#include "run.hpp"
#include <iterator>
#include <numeric>
#include <algorithm>
#include <charconv>
#include <random>
#include <stdexcept>
#include <utility>

namespace campaign {

namespace {
struct Option {
    std::string_view token;
    const char* label;
};
constexpr Option modes[] = {{"classic","Classic"}, {"adventure","Adventure"}, {"roguelike","Roguelike"}, {"bossrush","Boss Rush"}};
constexpr Option difficulties[] = {{"easy", "Easy"}, {"normal", "Normal"}, {"hard", "Hard"},
                                   {"veryhard", "Very Hard"}};
constexpr Option stage_pools[] = {{"curated", "Curated"}, {"competitive", "Competitive"}, {"home", "Home mix"}, {"variety", "Classic Variety"}, {"chaos", "Classic Chaos"}};
constexpr Option ai_styles[] = {{"competitive", "Competitive"}, {"vanilla", "Vanilla"}, {"progressive", "Progressive"}, {"pro", "Pro"}, {"adaptive", "Adaptive"}, {"pro+", "Pro+"}, {"adaptive+", "Adaptive+"}, {"dynamic", "Dynamic"}, {"dynamic+", "Dynamic+"}};
constexpr Option finales[] = {{"elite", "Elite"}, {"encore", "Encore"}, {"boss", "Boss Duo"}};
constexpr Option goal_sets[] = {{"classic", "Classic"}, {"teamwork", "Teamwork"}, {"off", "Off"}, {"doubles", "Doubles"}};
constexpr Option lineups[] = {{"shuffle", "Shuffle"}, {"themed", "Themed"}, {"captains", "Captains"}};
constexpr Option item_sets[] = {{"off", "Off"}, {"classic", "Classic"}, {"curated", "Curated"}, {"scrambles","Scrambles Only"}};
constexpr Option frequencies[] = {{"off","Off"}, {"occasional","Occasional"}, {"mixed","Mixed"}, {"frequent","Frequent"}};
constexpr Option boss_modes[]={{"bosses","Bosses"},{"off","Off"},{"all","All Pro fights"}};
constexpr Option pro_speeds[]={{"standard","Standard"},{"chill","Chill"},{"fast","Fast"}};
// Indexed by Classic::modifiers(). Field 12 is never empty.
constexpr std::string_view modifier_tokens[]={"","ff0","kb125","ff0:kb125","kb150","ff0:kb150"};
constexpr std::string_view masks="0123456789abcdef";

bool valid_mask(const Classic& c) {
    return c.twist_mask<=all_twists && (c.twist_mask || c.special==SpecialFreq::off);
}

template<class T, std::size_t N>
T parse_option(std::string_view token, const Option (&choices)[N]) {
    for (unsigned i = 0; i < N; ++i)
        if (token == choices[i].token)
            return static_cast<T>(i);
    throw std::invalid_argument("Invalid Classic option");
}

constexpr unsigned pair_seconds = 10;
constexpr unsigned guard_limit = 25, team_limit = 60, quick_seconds = 45;
constexpr unsigned sprint_seconds = 60, cover_limit = 10, tandem_limit = 40, close_limit = 15;

// std::shuffle can produce different permutations with MSVC and libstdc++.
// Use the same defined sequence of mt19937 draws and swaps on both peers.
template <class T, std::size_t N> void shuffle(std::array<T, N>& values, std::mt19937& random) {
    for (unsigned i = N; i > 1; --i)
        std::swap(values[i - 1], values[random() % i]);
}

// A separate stream keeps the existing stage and opponent sequence intact.
// Draw one card for each trio before the finale. Leave at least one fight
// between offers, even where two trios meet.
void deal_challenges(std::vector<Encounter>& stops, Classic config) {
    if (config.goals == Goals::off) return;
    std::mt19937 random(config.seed);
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
        // Deal before translating so all goal sets keep the same bonus fights.
        auto goal = last == Challenge::guard_a && random() % 2 ? Challenge::guard_b : last;
        const bool doubles=config.goals==Goals::doubles;
        if (doubles || config.goals==Goals::teamwork) {
            switch (goal) {
            case Challenge::together: goal = doubles ? Challenge::one_two : Challenge::sprint; break;
            case Challenge::guard_a:
            case Challenge::guard_b: goal = doubles ? Challenge::split_kos : Challenge::cover; break;
            case Challenge::light: goal = doubles ? Challenge::tag_team : Challenge::tandem; break;
            case Challenge::quick: goal = doubles ? Challenge::full_credit : Challenge::together; break;
            default: throw std::logic_error("Unknown Classic goal");
            }
        }
        stops[index].challenge = goal;
    }
}

// The pinned random doubles draw uses these five stages. Keep Final
// Destination last so the original four-way draw stays seed compatible.
constexpr std::array<Encounter, 5> stages{{
    {3, "Pokemon Stadium", {}},
    {8, "Yoshi's Story", {}},
    {28, "Dream Land", {}},
    {31, "Battlefield", {}},
    {32, "Final Destination", {}},
}};

// Explicit Arena picks use lobby::stage_ok and exclude Fountain in doubles.
// Draw each non-final arena once per six, saving FD for the finale.
constexpr std::array<Encounter,6> variety{{
    stages[0], stages[1], stages[2], stages[3],
    {29, "Yoshi's Island 64", {}}, {30, "Kongo Jungle 64", {}},
}};

constexpr std::array<Encounter,10> chaos{{
    {7, "Corneria", {}}, {14, "Hyrule Temple", {}}, {6, "Brinstar", {}},
    {10, "Mute City", {}}, {9, "Onett", {}}, {17, "Green Greens", {}},
    {4, "Peach's Castle", {}}, {5, "Kongo Jungle", {}}, {12, "Jungle Japes", {}},
    {13, "Great Bay", {}},
}};

const Encounter* home_stage(unsigned fighter) {
    switch (fighter) {
    case 10: case 13: case 15: case 24: return &stages[0];  // Pokemon
    case 17: return &stages[1];                              // Yoshi
    case 4: return &stages[2];                               // Kirby
    default: return nullptr;
    }
}

// Apply the pool after dealing the roster. Stage rules must never consume
// random numbers that would change the second roster in an Extended Run.
void choose_stages(std::vector<Encounter>& stops, Classic config) {
    if (config.stages == StagePool::curated) return;
    std::mt19937 random(config.seed);
    auto draw_pool=[&](auto bag) {
        for (unsigned i=0;i+1<stops.size();++i) {
            const auto slot=i%bag.size();
            if (!slot) {
                shuffle(bag,random);
                if (i && bag.front().stage==stops[i-1].stage) std::swap(bag[0],bag[1]);
            }
            stops[i].stage=bag[slot].stage;
            stops[i].name=bag[slot].name;
        }
    };
    if (config.stages==StagePool::variety) return draw_pool(variety);
    if (config.stages==StagePool::chaos) return draw_pool(chaos);

    auto bag = stages;
    unsigned previous = 0;
    for (unsigned i = 0; i + 1 < stops.size(); ++i) {
        auto& fight = stops[i];
        if (config.stages == StagePool::competitive) {
            const auto slot = i % bag.size();
            if (!slot) shuffle(bag, random);
            // Swap within the bag at a refill boundary or before the finale.
            // Lengths 7, 13 and 25 always leave a spare card at that point.
            auto pick = slot;
            while (bag.at(pick).stage == previous ||
                   (i + 2 == stops.size() && bag[pick].stage == stages.back().stage))
                ++pick;
            std::swap(bag[slot], bag[pick]);
            fight.stage = bag[slot].stage;
            fight.name = bag[slot].name;
        } else {
            // Only some fighters have a home in the doubles list. Prefer
            // the first such opponent, then keep the curated draw if possible.
            const Encounter* home = nullptr;
            for (auto fighter : fight.enemies()) {
                auto* candidate = home_stage(fighter);
                if (candidate && candidate->stage != previous) {
                    home = candidate;
                    break;
                }
            }
            if (!home && fight.stage == previous)
                home = previous == stages[3].stage ? &stages[2] : &stages[3];
            if (home) {
                fight.stage = home->stage;
                fight.name = home->name;
            }
        }
        previous = fight.stage;
    }
}

struct Theme {
    const char* name;
    std::array<std::uint8_t,2> pair;
};

// Ten disjoint teams leave at least eight available even when the two
// reserved finalists each rule out a different pair. Never change the raw
// shuffled deck, which also seeds the second half of an Extended Run.
using ThemeDeck = std::array<Theme,10>;
constexpr ThemeDeck themes{{
    {"Star Pilots", {2,20}}, {"Bros. Reunion", {8,7}}, {"Across Time", {6,21}},
    {"Royal Blades", {9,23}}, {"Double Voltage", {13,24}}, {"Secret Identity", {18,19}},
    {"Heavyweights", {1,5}}, {"Balloon Club", {4,15}}, {"Charge Shots", {16,10}},
    {"House Call", {12,22}},
}};

using Deck = std::array<std::uint8_t,26>;
void place_teams(Deck& dealt, unsigned start, unsigned length,
                 ThemeDeck& order, unsigned& used,
                 std::array<const char*,13>& labels) {
    labels = {};
    const bool final_deck = length-start <= 13;
    for (unsigned index=start; index<start+13 && index+1<length; ++index) {
        if (!milestone(index+1)) continue;
        auto allowed = [&](const Theme& theme) {
            for (auto id : theme.pair)
                if (final_deck && (id==dealt[24] || id==dealt[25])) return false;
            return true;
        };
        auto next=std::find_if(order.begin()+used,order.end(),allowed);
        if (next==order.end()) throw std::logic_error("No available themed team");
        std::iter_swap(order.begin()+used,next);
        const auto& team=order[used++];
        const auto slot=index-start;
        labels[slot]=team.name;
        for (unsigned j=0;j<2;++j)
            std::swap(dealt[2*slot+j], *std::find(dealt.begin(),dealt.end(),team.pair[j]));
    }
}

// Each pair has a core policy seat. Draw the nine possible duos without
// replacement and rotate the four trained leaders through distinct partners.
std::vector<Encounter> boss_route(Classic config) {
    std::mt19937 rng(config.seed ^ 0xb057a11u);
    std::array<Theme,9> duos{{
        themes[0], themes[3], {"Royal Guard",{17,19}}, {"Fast Track",{2,0}},
        {"High Flight",{20,4}}, {"Green Team",{17,7}}, {"Sword Clash",{9,6}},
        {"Fire Power",{2,8}}, {"Heavy Hitters",{20,1}}
    }};
    auto leaders=pilots;
    Deck partners{};
    std::iota(partners.begin(),partners.end(),0);
    shuffle(duos,rng);
    shuffle(leaders,rng);
    shuffle(partners,rng);
    std::vector<Encounter> stops;
    unsigned boss=0, captain=0, partner=0;
    for (unsigned n=1;n<=config.length;++n) {
        const bool final=n==config.length;
        unsigned stage=rng()%4;
        if (!stops.empty() && stops.back().stage==stages[stage].stage) stage=(stage+1)%4;
        auto fight=final ? stages.back() : stages[stage];
        if (milestone(n) || final) {
            const auto& team=duos.at(boss++);
            fight.opponents={team.pair[0],team.pair[1]};
            fight.theme=team.name;
            fight.finale=Finale::boss;
        } else {
            const auto leader=leaders[captain++%leaders.size()].fighter;
            // Reserve every named pair for a Duo. Even the longest route
            // uses only 16 of 22 partners, with at most three excluded per leader.
            const auto available=[&](unsigned id) {
                return !pilot_for(id) && std::none_of(duos.begin(),duos.end(),[&](const Theme& duo) {
                    return duo.pair[0]==leader && duo.pair[1]==id;
                });
            };
            auto next=std::find_if(partners.begin()+partner,partners.end(),available);
            std::iter_swap(partners.begin()+partner,next);
            fight.opponents={std::uint8_t(leader),partners[partner++]};
            fight.captain=true;
        }
        fight.level=std::min(9u,6u+unsigned(config.difficulty)+(n-1)*6/config.length);
        stops.push_back(fight);
    }
    choose_stages(stops,config);
    deal_challenges(stops,config);
    return stops;
}

std::vector<Encounter> build_route(Classic config) {
    if (unsigned(config.solo_format)>2) throw std::invalid_argument("Invalid Solo format");
    const auto count = config.length;
    if (count != 7 && count != 13 && count != 25)
        throw std::invalid_argument("Invalid Classic length");
    std::mt19937 random(config.seed);
    std::array<std::uint8_t, 6> elite{2, 20, 9, 19, 12, 0};
    shuffle(elite, random);
    Deck roster{}, dealt{};
    std::array<const char*,13> labels{};
    auto order=themes;
    unsigned used=0;
    if (config.lineup!=Lineup::shuffle) {
        std::mt19937 selection(config.seed ^ 0x47a1c33du);
        shuffle(order,selection);
    }
    std::iota(roster.begin(), roster.end(), 0);
    // Draw without replacement. Reserve the last pair of the last deck.
    std::vector<Encounter> stops;
    constexpr unsigned first[] = {1, 3, 5, 7}, last[] = {6, 9, 9, 9};
    const auto d = static_cast<unsigned>(config.difficulty);
    if (d >= std::size(difficulties) || unsigned(config.stages) >= std::size(stage_pools) ||
        unsigned(config.ai) >= std::size(ai_styles) || unsigned(config.items) >= std::size(item_sets) ||
        unsigned(config.lineup) >= std::size(lineups) || unsigned(config.goals) >= std::size(goal_sets) ||
        unsigned(config.finale) >= std::size(finales) || unsigned(config.mode)>=std::size(modes) ||
        unsigned(config.special)>=std::size(frequencies) || !valid_mask(config) ||
        unsigned(config.boss_mode)>=std::size(boss_modes) || unsigned(config.pro_speed)>=std::size(pro_speeds) ||
        config.modifiers()>=std::size(modifier_tokens))
        throw std::invalid_argument("Invalid Classic option");
    if (config.mode==Mode::bossrush) return boss_route(config);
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
            dealt=roster;
            if (config.lineup!=Lineup::shuffle)
                place_teams(dealt,i,count,order,used,labels);
        }
        const bool final = i + 1 == count;
        unsigned pick = random() % 4;
        if (i && stages[pick].stage == stops.back().stage)
            pick = (pick + 1 + random() % 3) % 4;
        Encounter fight = final ? stages.back() : stages[pick];
        const unsigned slot = final ? 24 : (i % 13) * 2;
        fight.opponents = {dealt[slot], dealt[slot + 1]};
        fight.theme = labels[i%13];
        if (final) fight.finale = config.finale;
        fight.level = std::uint8_t(first[d] + (last[d] - first[d]) * i / (count - 1));
        fight.captain = fight.theme && config.lineup==Lineup::captains;
        fight.boosted = fight.theme && !fight.captain && fight.level<9;
        if (fight.boosted) ++fight.level;
        stops.push_back(fight);
    }
    choose_stages(stops, config);
    deal_challenges(stops, config);
    return stops;
}
unsigned price_of(Good item) {
    switch (item) {
    case Good::tea: case Good::purse: case Good::wind: case Good::spark:
    case Good::giant_brew: case Good::metal_brew: case Good::meal: return 3;
    case Good::bond: case Good::spirit: case Good::seed: case Good::titan: case Good::heart: return 5;
    default: return 4;
    }
}

// Each three-shop group gets two different relics and one tonic. Pair the
// tonic with a premium relic at the first or second stop so the opener's
// three coins always buy something. Leave the other choices on the old draw.
void deal_combat(Journey& map,const Classic& config) {
    std::mt19937 rng(config.seed^0x4e751320u);
    auto deck=combat_relics;
    bool giant=rng()%2;
    for (unsigned start=1;start<config.length;start+=6) {
        const auto draw=(start/6*2)%deck.size();
        if (!draw) shuffle(deck,rng);
        auto premium=deck[draw],other=deck[draw+1];
        if (premium==Good::spark) std::swap(premium,other);
        const unsigned pair=rng()%2;
        const unsigned single=rng()%2 ? 2 : 1-pair;
        auto& shop=map.markets[start+2*pair].shop;
        const auto brew=giant ? Good::giant_brew : Good::metal_brew;
        shop[0]={brew,price_of(brew)};
        shop[1]={premium,price_of(premium)};
        giant=!giant;
        auto& second=map.markets[start+2*single].shop;
        second[other==Good::spark ? 0 : 1]={other,price_of(other)};
    }
}

// Separate draws keep purchases and goal settings from rerolling a fight.
void deal_markets(Journey& map,const Classic& config) {
    std::mt19937 rng(config.seed^0xa89c7251u);
    std::mt19937 extra(config.seed^0x9d7316a2u);
    auto deck=featured_relics;
    std::array<Good,3> cheaper{Good::tea,Good::purse,Good::wind};
    std::array<Good,3> dearer{Good::bond,Good::spirit,Good::seed};
    std::array<Good,3> events{Good::meal,Good::heart,Good::wind};
    for (unsigned i=1; i<config.length; i+=2) {
        const auto slot=(i/2)%3;
        if (!slot) {
            shuffle(cheaper,rng);
            shuffle(dearer,rng);
            events={Good::meal,Good::heart,cheaper[rng()%3]};
            shuffle(events,rng);
        }
        auto& stop=map.markets[i];
        stop.shop[0]={cheaper[slot],price_of(cheaper[slot])};
        stop.shop[1]={dearer[slot],price_of(dearer[slot])};
        const auto third=(i/2)%deck.size();
        if (!third) shuffle(deck,extra);
        auto item=deck[third];
        if (i+2==config.length && (item==Good::crest || item==Good::bounty))
            item=extra()%2 ? Good::aegis : Good::leech;
        stop.shop[2]={item,price_of(item)};
        stop.event[0]={events[slot],0};
        stop.event[1]={Good::coins,0};
        // Do not sell interest that cannot repay its cost, a seed that
        // cannot bloom, or coin income after the final shop.
        if (stop.shop[0].item==Good::purse && i+2+stop.shop[0].price>=config.length)
            stop.shop[0].item=Good::meal;
        if (stop.shop[1].item==Good::seed && i+seed_interval>=config.length)
            stop.shop[1].item=Good::heart;
        if (i+2==config.length) {
            if (stop.event[0].item==Good::purse) stop.event[0].item=Good::meal;
            stop.final_event();
        }
    }
    deal_combat(map,config);
    if (config.true_solo()) for (auto& m:map.markets) for (auto& offer:m.shop) {
        if (offer.item==Good::bond) offer={Good::heart,price_of(Good::heart)};
        if (offer.item==Good::bounty && config.goals==Goals::off) offer={Good::leech,price_of(Good::leech)};
    }
    // Free tonics just before fight eight. A rare Forge takes precedence.
    if (config.length>=13) {
        auto& gifts=map.markets[7].event;
        gifts[0]={Good::giant_brew,0};
        gifts[1]={Good::metal_brew,0};
    }
    // Half the routes get one Forge, uniformly among nonfinal stops.
    // This independent roll cannot move a regular shop or change a fight.
    const auto eligible=config.length/2-1;
    const auto index=std::mt19937(config.seed^0x5a17c4f1u)()%(2*eligible);
    if (index<eligible) {
        auto& gifts=map.markets[2*index+1].event;
        gifts[0]={Good::charm,0};
        gifts[1]={config.true_solo() ? Good::wind : Good::bell,0};
    }
    // One new shop relic and one unique curse per six fights. Keep the
    // Star Forge and Armory intact, and never offer cash after the last shop.
    auto fresh=new_relics;
    if (config.true_solo()) fresh.back()=Good::aegis;
    auto dark=curses;
    shuffle(fresh,extra);
    shuffle(dark,extra);
    for (unsigned start=1;start<config.length;start+=6) {
        const auto group=start/6;
        const auto shop=map.markets[start+2].shop[2].item==Good::bounty ? start+4 : start+2;
        map.markets[shop].shop[2]={fresh[group],price_of(fresh[group])};
        auto slot=start+2*(extra()%2);
        if (map.markets[slot].forge() || map.markets[slot].armory()) slot=start+(slot==start?2:0);
        if (map.markets[slot].forge() || map.markets[slot].armory()) slot=start+4;
        auto& altar=map.markets[slot];
        altar.event={Offer{dark[group]},Offer{slot+2==config.length ? Good::meal : Good::coins}};
        for (unsigned i=start;i<=start+4;i+=2) {
            auto& m=map.markets[i];
            if (m.altar() || m.forge() || m.armory() || i+2==config.length) continue;
            if (extra()%2) {
                m.event[0]={fresh[(group+1)%fresh.size()]};
                if (i>1) m.event[1]={fresh[(group+2)%fresh.size()]};
            }
        }
    }
}

// Isolate the redraw by stop so split ballots and earlier rerolls cannot
// change this stream. Forge gifts never enter the shop pool.
void reroll_shop(Market& market,const Inventory& bag,const Classic& config,unsigned n,bool can_use_bond) {
    std::mt19937 rng(config.seed^0x713d6c5bu^n);
    std::array deck{Good::tea,Good::purse,Good::wind,Good::bond,Good::spirit,Good::seed,
                    Good::spark,Good::glass,Good::titan,Good::berserk,
                    Good::leech,Good::bounty,Good::aegis,Good::crest,
                    Good::momentum,Good::anchor,Good::scavenger,Good::phoenix,
                    Good::meal,Good::heart,Good::giant_brew,Good::metal_brew};
    shuffle(deck,rng);
    const auto old=market.shop;
    unsigned count=0;
    // Prefer three entirely new items. Even a full pack can still draw
    // from four supplies, reusing an old supply only as a last resort.
    for (bool repeat:{false,true}) for (auto item:deck) {
        if (config.true_solo() && (item==Good::bond || item==Good::phoenix ||
            (item==Good::bounty && config.goals==Goals::off))) continue;
        if (bag.has(item)) continue;
        const auto price=bag.shop_price(price_of(item));
        if ((item==Good::purse && n+2+price>=config.length) ||
            (item==Good::seed && n+seed_interval>=config.length) ||
            (item==Good::bond && !can_use_bond) ||
            ((item==Good::crest || item==Good::bounty) && n+2==config.length)) continue;
        const bool seen=std::any_of(old.begin(),old.end(),[&](Offer o){return o.item==item;});
        if (seen!=repeat) continue;
        market.shop[count++]={item,price};
        if (count==market.shop.size()) return;
    }
}

// Deal in route order, separately from the named teams reserved first.
// At most five cards per deck. Try another order if a fixed fight either
// side of a fork or the previous deck would repeat that objective.
void deal_trials(Journey& map,const std::vector<Encounter>& stops,const Classic& config) {
    using C=Challenge;
    if (config.goals==Goals::off) return;
    std::mt19937 goals(config.seed ^ 0x9620c143u);
    auto family=[](C c){ return c==C::guard_b ? C::guard_a : c; };
    C previous=C::none;
    const bool doubles=config.goals==Goals::doubles;
    const unsigned count=doubles ? 4 : 5;
    for (unsigned first=1;first<stops.size();first+=2*count) {
        const auto guard=(config.seed+first/(2*count))%2 ? C::guard_b : C::guard_a;
        std::array<C,5> deck{C::together,C::quick,C::close,guard,C::light};
        if (config.goals==Goals::teamwork) deck={C::together,C::sprint,C::close,C::cover,C::tandem};
        if (doubles) deck={C::one_two,C::tag_team,C::full_credit,C::split_kos};
        for (unsigned i=0;i+1<count;++i)
            std::swap(deck[i],deck[i+goals()%(count-i)]);
        const auto take=std::min(count,unsigned(stops.size()-first)/2);
        std::array<unsigned,5> order{0,1,2,3,4};
        auto distinct=[&] {
            if (family(deck[order[0]])==previous) return false;
            for (unsigned i=0;i<take;++i) {
                const auto pos=first+2*i;
                const auto goal=family(deck[order[i]]);
                if (goal==family(stops[pos-1].challenge) || goal==family(stops[pos+1].challenge))
                    return false;
            }
            return true;
        };
        while (!distinct())
            if (!std::next_permutation(order.begin(),order.begin()+count))
                throw std::logic_error("No distinct Trial order");
        for (unsigned i=0;i<take;++i)
            map.alternative[first+2*i].challenge=deck[order[i]];
        previous=family(deck[order[take-1]]);
    }
}

// Forks rejoin at the following odd fight. Use a separate stream so
// changing the number of choices can never change Classic or the finale.
Journey build_journey(std::vector<Encounter>& stops, const Classic& config) {
    Journey map;
    if (!branching(config.mode)) return map;
    if (config.mode==Mode::roguelike) deal_markets(map,config);
    std::mt19937 random(config.seed ^ 0x52c3d8a1u);
    auto teams=themes;
    Deck fighters{};
    std::iota(fighters.begin(),fighters.end(),0);
    // Reserve the less flexible named teams first. Otherwise a lone
    // alternate can break up the only unused team on a short route.
    std::vector<unsigned> forks;
    for (bool named:{true,false})
        for (unsigned i=1; i+1<stops.size(); i+=2)
            if (bool(stops[i].theme)==named) forks.push_back(i);
    for (auto i:forks) {
        auto& low=stops[i];
        auto& high=map.alternative[i];
        const auto& last=stops[i-1];
        const auto& next=stops[i+1];
        // Prefer fighters absent from the route. If everyone is booked,
        // spread their appearances across the longest possible interval.
        // The draw is fixed up front, even for a path the players decline.
        std::array<unsigned,26> gap;
        gap.fill(26);
        for (unsigned j=0;j<stops.size();++j) {
            const auto distance=i>j?i-j:j-i;
            for (const auto& fight:{stops[j],map.alternative[j]}) {
                if (!fight.stage) continue;
                for (auto id:fight.enemies()) gap[id]=std::min(gap[id],distance);
            }
        }
        for (auto id:stops.back().enemies()) gap[id]=0;
        std::array<std::uint8_t,2> pair{};
        const char* label=nullptr;
        if (low.theme) {
            shuffle(teams,random);
            // These ten teams are disjoint. At most eight fighters are
            // reserved by the fork, its immediate neighbors and the finale.
            unsigned best=0;
            for (const auto& team:teams) {
                const auto near=std::min(gap[team.pair[0]],gap[team.pair[1]]);
                if (near<=best) continue;
                best=near;
                pair=team.pair;
                label=team.name;
            }
        } else {
            shuffle(fighters,random);
            std::stable_sort(fighters.begin(),fighters.end(),[&](auto a,auto b){return gap[a]>gap[b];});
            pair={fighters[0],fighters[1]};
        }
        auto allowed=[&](const Encounter& arena) {
            return arena.stage!=low.stage && arena.stage!=last.stage && arena.stage!=next.stage &&
                   (config.stages==StagePool::competitive || arena.stage!=32);
        };
        // Keep the original four swaps in the fork stream so the larger
        // pool cannot reroll later opponents. Draw its arena separately.
        auto arenas=stages;
        shuffle(arenas,random);
        auto alternate=[&](auto options) {
            std::mt19937 draw(config.seed ^ 0x81a242b7u ^ i);
            shuffle(options,draw);
            return *std::find_if(options.begin(),options.end(),allowed);
        };
        if (config.stages==StagePool::variety) high=alternate(variety);
        else if (config.stages==StagePool::chaos) high=alternate(chaos);
        else high=*std::find_if(arenas.begin(),arenas.end(),allowed);
        if (config.stages==StagePool::home) {
            for (auto id:pair) if (auto* home=home_stage(id); home && allowed(*home)) {
                high=*home;
                break;
            }
        }
        high.opponents={pair[0],pair[1]};
        high.theme=label;
        high.captain=low.captain;
        if (low.level==9) { low.level=8; low.boosted=false; }
        high.level=low.level+1;
        high.boosted=true;
        if (config.mode==Mode::adventure) {
            low.challenge=Challenge::none;
            switch ((i+1)%8) {
            case 2: low.path=Path::spring; high.path=Path::trial; break;
            case 4: low.path=Path::cache; high.path=Path::captain; high.captain=true; break;
            case 6: low.path=Path::shrine; high.path=Path::gauntlet; high.captain=true; break;
            case 0: low.path=Path::refuge; high.path=Path::summit; break;
            }
        } else if (config.mode==Mode::roguelike && (i+1)%6==4 && i+2<stops.size()) {
            high.captain=true;
            high.bounty=bounty_coins;
        }
    }
    deal_trials(map,stops,config);
    return map;
}

// Resolve the style once, after branch level adjustments. The fixed draws
// are independent of stage, goal and twist RNG. A Captain, milestone or finale always
// uses a trained policy where available. Other fights ramp up with level.
void deal_ai(std::vector<Encounter>& stops, Journey& journey, const Classic& config) {
    std::mt19937 random(config.seed ^ 0x14be6d93u);
    for (unsigned i=0;i<stops.size();++i) {
        const auto cpu=random()%100, pro=random()%100;
        for (auto* f:{&stops[i],&journey.alternative[i]}) {
            f->ai=config.ai;
            f->boss_mode=config.boss_mode;
            f->pro_speed=config.pro_speed;
            if (!dynamic(config.ai) || !f->stage) continue;
            if (f->captain || milestone(i+1) || i+1==stops.size()) continue;
            if (!i || f->level<=3 || cpu>=25u*(f->level-3))
                f->ai=AIStyle::vanilla;
            else if (pro>=10u*f->level)
                f->ai=AIStyle::competitive;
        }
    }
}

// Both paths share the same twist. Only Enrage can coexist with a
// Captain, and both branches must have a trained seat before it is dealt.
void deal_twists(std::vector<Encounter>& stops, Journey& journey, const Classic& config) {
    if (config.special==SpecialFreq::off) return;
    std::vector<Twist> bag;
    for (auto type:{Twist::giant,Twist::metal,Twist::tiny_swarm,Twist::item_scramble,Twist::blitz,Twist::hyper}) {
        if (type==Twist::item_scramble && config.items==Items::off) continue;
        if (config.twist_mask & twist_bit(type)) bag.push_back(type);
    }
    const bool enrage=trained(config.ai) && (config.twist_mask & twist_bit(Twist::enrage));
    if (bag.empty() && !enrage) return;
    std::mt19937 random(config.seed ^ 0x3c614abdu);
    constexpr unsigned targets[][3]={{0,0,0},{1,3,6},{2,5,10},{3,7,13}};
    const auto length=config.length;
    const auto target=targets[unsigned(config.special)][length==7?0:length==13?1:2];

    // capacity[i] is the most separated fights that fit from i onward.
    // Randomly skip a candidate only when the suffix can still fit the goal.
    std::array<unsigned,25> capacity{};
    auto can_enrage=[&](unsigned i) {
        // Keep the original seeded twist draws when Falcon joins the Plus roster.
        // He can still enrage alongside any previously eligible trained rival.
        auto eligible=[](const Encounter& f) {
            if (f.enemy_count==1 && !f.extra_stocks()) return false;
            for (auto id:f.enemies()) if ((f.solo_stocks || id!=0) && f.pilot(id)) return true;
            return false;
        };
        return enrage && eligible(stops[i]) &&
               (!journey.fork(i+1) || eligible(journey.alternative[i]));
    };
    auto regular=[&](unsigned i) {
        return config.mode!=Mode::bossrush && !bag.empty() && !stops[i].captain && !journey.alternative[i].captain;
    };
    auto eligible=[&](unsigned i){ return regular(i) || can_enrage(i); };
    for (unsigned i=length-3;i>0;--i)
        capacity[i]=eligible(i) ? 1+capacity[i+2] : capacity[i+1];
    std::array<bool,25> selected{};
    unsigned count=0;
    const auto spaced=std::min(target,capacity[1]);
    for (unsigned i=1;count<spaced && i+2<length;++i) {
        if (!eligible(i) || selected[i-1]) continue;
        if (capacity[i+1]>=spaced-count && random()%(length-2-i)>=spaced-count) continue;
        selected[i]=true;
        ++count;
    }
    if (config.special==SpecialFreq::frequent && count<target) {
        std::vector<unsigned> remaining;
        for (unsigned i=1;i+2<length;++i)
            if (eligible(i) && !selected[i]) remaining.push_back(i);
        while (count<target && !remaining.empty()) {
            std::swap(remaining.back(),remaining[random()%remaining.size()]);
            selected[remaining.back()]=true;
            remaining.pop_back();
            ++count;
        }
    }

    unsigned card=0;
    bool dealt_enrage=false;
    Twist previous=Twist::none;
    for (unsigned i=1;i+2<length;++i) {
        if (!selected[i]) continue;
        auto& fight=stops[i];
        // Take the first compatible seat in each deck. A Captain slot
        // can only take this card. Never consume a regular card for it.
        if (!regular(i) || (can_enrage(i) && !dealt_enrage && previous!=Twist::enrage)) {
            fight.twist=Twist::enrage;
            dealt_enrage=true;
        } else {
            if (!card) {
                for (auto n=bag.size();n>1;--n) std::swap(bag[n-1],bag[random()%n]);
                if (bag.size()>1 && bag.front()==previous) std::swap(bag[0],bag[1]);
            }
            fight.twist=bag[card];
            card=(card+1)%bag.size();
            if (!card) dealt_enrage=false;
        }
        previous=fight.twist;
        if (fight.twist==Twist::item_scramble) fight.item_theme=1+random()%3;
        if (journey.fork(i+1)) {
            auto& alt=journey.alternative[i];
            alt.twist=fight.twist;
            alt.item_theme=fight.item_theme;
        }
    }
}
} // namespace

Classic Classic::parse(std::string_view settings) {
    // Optional trailing fields preserve the original length-difficulty-seed format.
    const auto original=settings;
    std::array<std::string_view, 15> fields{};
    unsigned count = 0;
    for (;;) {
        if (count == fields.size())
            throw std::invalid_argument("Extra Classic settings");
        auto pos = settings.find('-');
        fields[count++] = settings.substr(0, pos);
        if (pos == settings.npos)
            break;
        settings.remove_prefix(pos + 1);
    }
    if (count < 3 || count==13 || (fields[0] != "7" && fields[0] != "13" && fields[0] != "25"))
        throw std::invalid_argument("Invalid Classic settings");
    auto number = [](std::string_view value) {
        std::uint32_t result = 0;
        auto end = value.data() + value.size();
        auto parsed = std::from_chars(value.data(), end, result);
        if (value.size() > 10 || parsed.ec != std::errc{} || parsed.ptr != end)
            throw std::invalid_argument("Invalid Classic number");
        return result;
    };
    Classic config{number(fields[0]), parse_option<Difficulty>(fields[1], difficulties), number(fields[2])};
    if (count > 3) config.stages = parse_option<StagePool>(fields[3], stage_pools);
    if (count > 4) config.ai = parse_option<AIStyle>(fields[4], ai_styles);
    if (count > 5) config.items = parse_option<Items>(fields[5], item_sets);
    if (count > 6) config.lineup = parse_option<Lineup>(fields[6], lineups);
    if (count > 7) config.goals = parse_option<Goals>(fields[7], goal_sets);
    if (count > 8) config.finale = parse_option<Finale>(fields[8], finales);
    if (count>9) {
        config.mode=parse_option<Mode>(fields[9],modes);
        if (count==10 && config.mode==Mode::classic) throw std::invalid_argument("Extra Classic settings");
    }
    if (count>=11 && !(count>=12 && fields[10]=="off")) {
        const auto token=fields[10];
        const auto colon=token.find(':');
        config.special=parse_option<SpecialFreq>(token.substr(0,colon),frequencies);
        if (config.special==SpecialFreq::off) throw std::invalid_argument("Redundant special setting");
        if (colon!=token.npos) {
            const auto digits=token.substr(colon+1);
            if (digits.empty() || digits.size()>2 || digits.front()=='0' ||
                digits.find_first_not_of(masks)!=digits.npos)
                throw std::invalid_argument("Invalid twist mask");
            const auto mask=masks.find(digits.back()) + (digits.size()==2 ? 16*masks.find(digits.front()) : 0);
            if (mask>all_twists) throw std::invalid_argument("Invalid twist mask");
            config.twist_mask=std::uint8_t(mask);
        }
    }
    if (count==15) {
        if (fields[14]=="1v1") config.solo_format=SoloFormat::one_v_one;
        else if (fields[14]=="outnumbered") config.solo_format=SoloFormat::outnumbered;
        else throw std::invalid_argument("Invalid Solo format");
    }
    if (count>=14) {
        config.boss_mode=parse_option<BossMode>(fields[12],boss_modes);
        config.pro_speed=parse_option<ProSpeed>(fields[13],pro_speeds);
    }
    if (count>=12 && fields[11]!="std") {
        const auto end=std::end(modifier_tokens);
        const auto token=std::find(modifier_tokens+1,end,fields[11]);
        if (token==end) throw std::invalid_argument("Invalid Classic modifiers");
        const auto bits=unsigned(token-modifier_tokens);
        config.friendly_fire=!(bits&1);
        config.launch=Launch(bits>>1);
    }
    if (count>=12) {
        if (config.settings()!=original) throw std::invalid_argument("Noncanonical Classic settings");
    }
    return config;
}

std::string Classic::settings() const {
    if (!valid_mask(*this)) throw std::invalid_argument("Invalid twist mask");
    std::string spec=std::to_string(length)+"-";
    spec+=difficulties[unsigned(difficulty)].token;
    spec+="-"+std::to_string(seed);
    for (auto token : {stage_pools[unsigned(stages)].token, ai_styles[unsigned(ai)].token,
                       item_sets[unsigned(items)].token, lineups[unsigned(lineup)].token,
                       goal_sets[unsigned(goals)].token, finales[unsigned(finale)].token}) {
        spec+='-';
        spec+=token;
    }
    const auto bits=modifiers();
    if (unsigned(boss_mode)>=std::size(boss_modes) || unsigned(pro_speed)>=std::size(pro_speeds))
        throw std::invalid_argument("Invalid Classic AI controls");
    if (bits>=std::size(modifier_tokens)) throw std::invalid_argument("Invalid Classic modifiers");
    if (mode!=Mode::classic || special!=SpecialFreq::off || bits || ai_rules() || true_solo()) {
        spec+='-';
        spec+=modes[unsigned(mode)].token;
    }
    if (special!=SpecialFreq::off || bits || ai_rules() || true_solo()) {
        spec+='-';
        spec+=frequencies[unsigned(special)].token;
        if (special!=SpecialFreq::off && twist_mask!=legacy_twists) {
            spec+=':';
            if (twist_mask>=16) spec+=masks.at(twist_mask/16);
            spec+=masks.at(twist_mask%16);
        }
    }
    if (bits || ai_rules() || true_solo()) {
        spec+='-';
        spec+=bits ? modifier_tokens[bits] : "std";
    }
    if (ai_rules() || true_solo()) {
        spec+='-';
        spec+=boss_modes[unsigned(boss_mode)].token;
        spec+='-';
        spec+=pro_speeds[unsigned(pro_speed)].token;
    }
    if (unsigned(solo_format)>2) throw std::invalid_argument("Invalid Solo format");
    if (true_solo()) spec+=solo_format==SoloFormat::one_v_one ? "-1v1" : "-outnumbered";
    return spec;
}

const char* Classic::mode_label() const { return modes[unsigned(mode)].label; }
const char* Classic::label() const { return difficulties[unsigned(difficulty)].label; }
const char* Classic::stage_label() const { return stage_pools[unsigned(stages)].label; }
const char* Classic::ai_label() const { return ai_styles[unsigned(ai)].label; }
const char* finale_name(Finale finale) { return finales[unsigned(finale)].label; }
const char* Classic::finale_label() const { return true_solo() && finale==Finale::boss ? "Boss" : finale_name(finale); }
const char* Classic::goals_label() const { return true_solo() && goals!=Goals::off ? "Solo" : goal_sets[unsigned(goals)].label; }
const char* Classic::lineup_label() const { return lineups[unsigned(lineup)].label; }
const char* Classic::items_label() const { return item_sets[unsigned(items)].label; }

const char* Encounter::twist_label() const {
    switch (twist) {
    case Twist::blitz: return "HIGH-% BLITZ";
    case Twist::hyper: return "HYPER BRAWL";
    case Twist::enrage: return "ENRAGE";
    case Twist::giant: return "GIANT";
    case Twist::metal: return "METAL";
    case Twist::tiny_swarm: return "TINY SWARM";
    case Twist::item_scramble: return "ITEM SCRAMBLE";
    default: return "";
    }
}

const char* Encounter::twist_detail() const {
    if (solo_stocks) switch (twist) {
    case Twist::giant: return "Giant rivals hit harder";
    case Twist::metal: return "Heavy metal rivals";
    case Twist::tiny_swarm: return "Tiny rivals launch more easily";
    default: break;
    }
    switch (twist) {
    case Twist::blitz: return "Everyone starts +60% higher; carryover stays fair";
    case Twist::hyper: return "All fighters hit 35% harder and launch faster";
    case Twist::enrage: return "Pro speeds up after a rival loses a stock";
    case Twist::giant: return "The first rival is huge and hits harder";
    case Twist::metal: return "Both rivals are heavy metal fighters";
    case Twist::tiny_swarm: return "Two tiny rivals with 2 stocks each";
    case Twist::item_scramble:
        return item_theme==1 ? "Poke Ball Frenzy" : item_theme==2 ? "Bob-omb Scramble" : "Party Capsules";
    default: return "";
    }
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
                                    : 5) {
    // Even a hand-written spec must credit the finale the team actually faced.
    if (config.mode==Mode::bossrush) {
        classic_->lineup=Lineup::captains;
        classic_->finale=Finale::boss;
    }
    journey_=build_journey(stops_,config);
    deal_ai(stops_,journey_,config);
    // Keep the doubles draw intact. Scale each branch before checking Enrage eligibility.
    if (true_solo()) {
        std::mt19937 rng(config.seed^0x51a41u), goals(config.seed^0x51a42u);
        for (unsigned i=0;i<size();++i) for (auto* f:{&stops_[i],&journey_.alternative[i]}) {
            if (!f->stage) continue;
            f->enemy_count=config.solo_format==SoloFormat::one_v_one || i<size()/3 ? 1 :
                           i>=size()-size()/3 ? 3 : 2;
            if (f->enemy_count==3) {
                auto& ids=f->opponents;
                do ids[2]=rng()%26; while (ids[2]==ids[0] || ids[2]==ids[1]);
            }
            if (f->enemy_count==1) {
                f->theme=nullptr;
                const bool final=i+1==size();
                f->solo_stocks=final && f->finale!=Finale::elite ? 3 :
                    final || f->captain || milestone(i+1) || config.mode==Mode::bossrush ? 2 : 1;
            } else {
                // A third active threat replaces extra stocks, including Boss Rush.
                f->solo_stocks=f->enemy_count==2 && f->captain && config.mode!=Mode::bossrush ? 2 : 1;
            }
            if (f->challenge!=Challenge::none) {
                constexpr Challenge deck[]={Challenge::guard_a,Challenge::light,Challenge::quick,
                                            Challenge::sprint,Challenge::full_credit,Challenge::close};
                f->challenge=deck[goals()%(f->enemy_count==1 ? 5 : 6)];
            }
        }
    }
    deal_twists(stops_,journey_,config);
}

static bool same(EncounterId a, EncounterId b) {
    return a.run == b.run && a.encounter == b.encounter;
}

ChallengeText describe(Challenge c, bool captain, bool solo) {
    if (solo) switch (c) {
    case Challenge::full_credit: return {"Full Credit","Earn every final KO","yourself"};
    case Challenge::sprint: return {"Sprint","Win within "+std::to_string(sprint_seconds)+"s","incl. countdown"};
    case Challenge::light: return {"Light Feet","Win with at most","+"+std::to_string(team_limit)+"% damage"};
    case Challenge::close: return {"Stay Close","All final KOs within",std::to_string(pair_seconds)+"s"};
    default: break;
    }
    switch (c) {
    case Challenge::one_two:
        return {"One-Two", "Both CPUs out", std::to_string(pair_seconds)+"s apart or less"};
    case Challenge::split_kos:
        return {"Split KOs", "Each teammate", captain ? "gets a final KO" : "scores one KO"};
    case Challenge::tag_team:
        return {"Tag Team", "Both deal damage", "to the CPUs"};
    case Challenge::full_credit:
        return {"Full Credit", "Team gets credit", captain ? "for both final KOs" : "for both KOs"};
    case Challenge::sprint:
        return {"Fast Friends", "Win within " + std::to_string(sprint_seconds) + "s", "with both alive"};
    case Challenge::cover:
        return {"Cover Me", "Both survive,", "one +" + std::to_string(cover_limit) + "% max"};
    case Challenge::close:
        return {"Stay Close", "Both survive, damage", "gains within "+std::to_string(close_limit)+"%"};
    case Challenge::tandem:
        return {"Double Guard", "Both survive,", "each +" + std::to_string(tandem_limit) + "% max"};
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

bool Run::meets_goal(Finish a, Finish b, unsigned frames, std::optional<Credit> credit) const {
    return evaluate(a,b,frames,credit).on_target;
}

GoalProgress Run::goal_progress(Finish a, Finish b, unsigned frames, std::optional<Credit> credit) const {
    return evaluate(a,b,frames,credit,true);
}

GoalProgress Run::evaluate(Finish a, Finish b, unsigned frames, std::optional<Credit> credit, bool live) const {
    if (phase_ != Phase::fight || (!a.damage && !b.damage) || a.player == b.player ||
        challenge() == Challenge::none)
        return {};
    if (a.player == Player::b) std::swap(a, b);
    const auto gained = [&](Finish f) {
        const auto start = damage(f.player);
        return f.damage && *f.damage > start ? *f.damage - start : 0u;
    };
    const auto timed = [frames,live](unsigned seconds) -> GoalProgress {
        if (!frames) return {false, "Time unavailable"};
        const auto elapsed = frames/60 + (frames%60 != 0);
        if (live) {
            if (elapsed > seconds) return {false, "Time up"};
            return {true, std::to_string(seconds-frames/60)+"s left"};
        }
        return {elapsed <= seconds, std::to_string(elapsed)+"s / "+std::to_string(seconds)+"s"};
    };
    const auto limit = [](const char* label, unsigned value, unsigned max) -> GoalProgress {
        return {value <= max, std::string(label)+" +"+std::to_string(value)+"% / +"+std::to_string(max)+"%"};
    };
    const auto goal = challenge();
    if (true_solo()) {
        if (!a.damage) return {false,"P1 KO"};
        if (goal==Challenge::light) return limit("P1",gained(a),team_limit);
        if (goal==Challenge::full_credit || goal==Challenge::close) {
            const unsigned count=upcoming().enemy_count;
            if (!credit || (!live && credit->outs!=count)) return {false,"No KO data",live};
            const auto& c=*credit;
            if (goal==Challenge::full_credit)
                return {c.kos[0]==count,std::to_string(c.kos[0])+" / "+std::to_string(count)+" KOs",
                        live && c.outs<count && c.kos[0]==c.outs};
            const bool within=c.gap<=pair_seconds*60;
            return {within && c.outs==count,std::to_string((c.gap+59)/60)+"s / "+std::to_string(pair_seconds)+"s",
                    live && within && c.outs<count};
        }
    } else if (classic_ && classic_->goals==Goals::doubles) {
        if (!credit || (!live && credit->outs!=2))
            return {false,live ? "Waiting" : "No KO data",live};
        const auto& c=*credit;
        switch (goal) {
        case Challenge::one_two: {
            if (!c.outs) return {false,"0 / 2 out",live};
            if (c.outs==1) {
                if (c.gap>pair_seconds*60) return {false,"Time up"};
                return {true,std::to_string(pair_seconds-c.gap/60)+"s left"};
            }
            const auto seconds=c.gap/60+(c.gap%60!=0);
            return {seconds<=pair_seconds,std::to_string(seconds)+"s / "+std::to_string(pair_seconds)+"s"};
        }
        case Challenge::tag_team: {
            if (c.hits==3) return {true,"Both hit"};
            const bool pending=live && c.outs<2 && (a.damage || (c.hits&1)) && (b.damage || (c.hits&2));
            if (!c.hits) return {false,pending ? "Both need a hit" : "0 / 2 hit",pending};
            return {false,std::string(c.hits==1 ? "P2" : "P1")+(pending ? " needs a hit" : " no hit"),pending};
        }
        case Challenge::split_kos:
            return {c.kos[0]==1 && c.kos[1]==1,
                    "P1 "+std::to_string(c.kos[0])+"  /  P2 "+std::to_string(c.kos[1]),
                    live && c.outs<2 && c.kos[0]+c.kos[1]==c.outs};
        case Challenge::full_credit: {
            const auto total=c.kos[0]+c.kos[1];
            return {total==2,std::to_string(total)+" / 2 KOs",live && c.outs<2 && total==c.outs};
        }
        default: return {};
        }
    }
    if (goal == Challenge::quick) return timed(quick_seconds);
    if (!a.damage && goal != Challenge::guard_b) return {false,"P1 KO"};
    if (!true_solo() && !b.damage && goal != Challenge::guard_a) return {false,"P2 KO"};
    switch (goal) {
    case Challenge::together: return {true,live ? "Both in play" : "Both survived"};
    case Challenge::sprint: return timed(sprint_seconds);
    case Challenge::guard_a: return limit("P1", gained(a), guard_limit);
    case Challenge::guard_b: return limit("P2", gained(b), guard_limit);
    case Challenge::light: return limit("Team", gained(a)+gained(b), team_limit);
    case Challenge::close: {
        const auto x=gained(a),y=gained(b);
        const auto gap=std::max(x,y)-std::min(x,y);
        return {gap<=close_limit,"Gap "+std::to_string(gap)+"% / "+std::to_string(close_limit)+"%",
                live && gap>close_limit};
    }
    case Challenge::cover:
    case Challenge::tandem: {
        const auto p1=gained(a), p2=gained(b);
        const bool cover=goal==Challenge::cover;
        const auto value=cover ? std::min(p1,p2) : std::max(p1,p2);
        return limit(p1==p2 ? "Both" : value==p1 ? "P1" : "P2",value,cover ? cover_limit : tandem_limit);
    }
    default: return {};
    }
}

bool Run::can_use_bond() const {
    return number_+2!=size() || hearts_ || stops_[number_].challenge!=Challenge::none ||
           journey_.inventory.blooms_next_rest();
}

void Run::finish(EncounterId id, Finish first, Finish second, unsigned frames, std::optional<Credit> credit) {
    if (phase_ != Phase::fight || !same(id, id_))
        return;
    if (first.player == second.player) {
        phase_ = Phase::interrupted;
        return;
    }
    if (true_solo()) {
        if (first.player==Player::b) std::swap(first,second);
        second.damage.reset();
    }
    if (review_.rows.empty() || review_.rows.back().number!=number_)
        review_.rows.push_back({number_,upcoming().opponents,challenge(),upcoming().theme});
    auto& row=review_.rows.back();
    ++row.attempts;
    if (objective_ == Objective::active && (!first.damage || (!true_solo() && !second.damage))) {
        objective_ = Objective::missed;
        Review::SweepLoss loss{number_,std::nullopt};
        if (first.damage || second.damage)
            loss.player = first.damage ? second.player : first.player;
        review_.sweep_loss = loss;
    }
    if (!first.damage && !second.damage) {
        phase_ = Phase::defeat;
        return;
    }
    auto& bag=journey_.inventory;
    bag.next_tonic=Tonic::none;
    // Snapshot Clutch before a goal or Seed replenishes the opening Hearts.
    const bool rush=bag.blood_rush() && clutch_active(bag,hearts_,upcoming().twist,damage_);
    const bool boss=upcoming().captain || upcoming().finale==Finale::boss || number_==size();
    const bool together=first.damage && second.damage;
    const unsigned phoenix=!together && bag.has(Good::phoenix) ? 20 : 0;
    const auto fang=bag.has(Good::leech) ? fang_heal+
        (boss ? boss_heal : 0u)+(rush ? rush_heal : 0u)+(bag.crimson_pact()?10u:0u) : 0u;
    const auto solo_heal=true_solo() ? bag.solo_heal(*first.damage) : 0u;
    row.won=true;
    ++cleared_;
    if (number_ == size()) {
        // The finale has no Rest, but these effects pay on every win.
        bag.deposit(bag.win_income(number_,false,0,boss,true));
        if (true_solo()) {
            const auto charm=bag.has(Good::charm) ? reserve_heal(bag.coins) : 0u;
            const auto tea=bag.has(Good::tea) ? tea_heal : 0u;
            damage_[0]=after_heal(*first.damage,bag.passive(fang+solo_heal+tea+charm));
        }
        else if (fang || phoenix) for (auto result:{first,second})
            if (result.damage) damage_[unsigned(result.player)]=after_heal(*result.damage,bag.passive(fang)+phoenix);
        if (objective_ == Objective::active)
            objective_ = Objective::earned;
        phase_ = Phase::victory;
        return;
    }
    // Check the real survivors before filling in a KO with revival damage.
    const auto verdict = evaluate(first, second, frames, credit);
    if (challenge() != Challenge::none) ++goals_played_;
    row.detail = verdict.detail;
    row.bonus = verdict.on_target;
    if (single_) {
        // Report the goal verdict without paying a Heart or entering Rest.
        phase_ = Phase::victory;
        return;
    }
    if (row.bonus) ++goals_met_;
    row.prize=upcoming().prize_on_win(row.bonus);
    hearts_+=row.prize.hearts;
    if (mode()==Mode::roguelike) {
        // Enough for the first item even with goals off. On later forks,
        // saving and the free event can fund a more expensive upgrade.
        bag.collect(number_,row.bonus,upcoming().bounty,together,boss);
        if (bag.grew_heart) ++hearts_;

        // The last shop precedes one more Rest. Only the shop-side
        // goal or an already planted Seed could still fund Shared Heart.
        if (!can_use_bond()) {
            auto& item=journey_.markets[number_].shop[1].item;
            if (item==Good::bond) item=Good::heart;
        }
    }
    // Evaluate goals on the confirmed result before applying recovery.
    const auto return_damage=after_heal(bag.revive_at(),bag.last_bell);
    const auto passive=fang+bag.last_charm+(bag.has(Good::tea)?tea_heal:0u)+(together ? bag.team_heal() : 0u);
    const auto heal=bag.passive(passive+solo_heal)+bag.last_bell+phoenix;
    for (auto result:{first,second}) {
        if (true_solo() && result.player==Player::b) continue;
        auto& next=damage_.at(static_cast<unsigned>(result.player));
        next=result.damage ? after_heal(*result.damage,heal) : return_damage;
    }
    // Summit recovery includes a fallen partner without changing the
    // actual survivors used for goals, Clean Sweep or the scoreboard.
    if (row.prize.recovery) damage_={};
    if (journey_.fork(number_+1)) journey_.pending=Decision::fork;
    phase_ = Phase::rest;
}

// Use route numbers for scheduling, attempt IDs for payment. A split vote
// reloads the field but retains the same encounter and any earned Heart.
std::optional<unsigned> Run::target_rush_slot() const {
    if (phase_!=Phase::rest || decision()!=Decision::none || !classic_ || single_ ||
        classic_->goals==Goals::off || same(rush_paid_,id_)) return {};
    switch (size()) {
    case 7:  if (number_==3) return 0; break;
    case 13: if (number_==4 || number_==9) return number_/5; break;
    case 25: if (number_%6==4) return number_/6; break;
    }
    return {};
}

bool Run::award_target_rush(EncounterId visit) {
    if (!same(visit,id_) || !target_rush_slot()) return false;
    rush_paid_=visit;
    ++hearts_;
    return true;
}

std::optional<Carryover> Run::carryover(Choice choice) const {
    if (phase_ != Phase::rest || decision()!=Decision::none) return {};
    if (true_solo() && choice==Choice::heal_b) return {};
    Carryover result{damage_,hearts_};
    if (choice == Choice::save) return result;
    if (!hearts_ || (choice != Choice::heal_a && choice != Choice::heal_b)) return {};
    const unsigned target=choice==Choice::heal_a ? 0 : 1;
    result.damage[target]=0;
    if (journey_.inventory.has(Good::bond)) {
        auto& other=result.damage[1-target];
        other=after_heal(other,bond_heal);
    }
    --result.hearts;
    return result;
}

// Share one monotonic ballot across the fork, any stop and the Heart
// decision. A late confirmation from any earlier screen cannot advance it.
bool Run::agree(EncounterId id, unsigned ballot, Player player, unsigned value) {
    if (phase_!=Phase::rest || !same(id,id_) || ballot!=ballot_ || unsigned(player)>=2) return false;
    if (true_solo()) {
        if (player!=Player::a) return false;
        ++ballot_;
        return true;
    }
    auto& vote=votes_[unsigned(player)];
    if (vote) return false;
    vote=value;
    if (!votes_[0] || !votes_[1]) return false;
    revote_=votes_[0]!=votes_[1];
    votes_={};
    ++ballot_;
    return !revote_;
}

void Run::choose(EncounterId id, unsigned ballot, Player player, unsigned option) {
    if (!can_choose(option) || !agree(id,ballot,player,option)) return;
    if (decision()==Decision::fork) {
        journey_.choice[number_]=std::uint8_t(option+1);
        if (option) std::swap(stops_[number_],journey_.alternative[number_]);
        if (stops_[number_].path==Path::spring)
            for (auto& n:damage_) n=after_heal(n,Journey::spring);
        if (stops_[number_].path==Path::cache) ++hearts_;
        if (stops_[number_].path==Path::shrine) damage_={};
        if (stops_[number_].path==Path::refuge)
            damage_[refuge_seat(damage_[0],damage_[1])]=0;
        journey_.pending=mode()==Mode::roguelike ? (option ? Decision::event : Decision::shop)
                                                : Decision::none;
        return;
    }
    auto& shop=journey_.markets[number_];
    auto& bag=journey_.inventory;
    if (option==Market::reroll) {
        bag.coins-=bag.reroll_cost();
        shop.rerolled=true;
        reroll_shop(shop,bag,*classic_,number_,can_use_bond());
        return;
    }
    const auto offer=shop.offer(decision()==Decision::shop,option);
    shop.receipt=option+1;
    bag.coins-=offer.price;
    if (upgrade(offer.item)) {
        bag.owned |= 1u<<unsigned(offer.item);
        if (offer.item==Good::greed_pact) bag.deposit(6);
        if (offer.item==Good::soul_tax) hearts_+=2;
        // Future duplicates become useful supplies. Already-visited stops
        // and the offer being settled stay intact for the route history.
        for (unsigned i=number_+2;i<size();i+=2) {
            auto& future=journey_.markets[i];
            // Apply each discount once. Existing offers may already be discounted.
            if (offer.item==Good::crest || offer.item==Good::greed_pact)
                for (auto& o:future.shop) if (o.price>1) --o.price;
            if (future.shop[0].item==offer.item) future.shop[0].item=Good::meal;
            if (future.shop[1].item==offer.item) future.shop[1].item=Good::heart;
            if (future.shop[2].item==offer.item) {
                const auto brew=future.shop[0].item==Good::giant_brew ? Good::metal_brew : Good::giant_brew;
                future.shop[2]={brew,bag.shop_price(price_of(brew))};
            }
            if (future.event[0].item==offer.item) future.event[0].item=Good::meal;
            if (future.event[1].item==offer.item) {
                future.event[1].item=future.forge() && true_solo() ?
                    (!bag.has(Good::anchor) ? Good::anchor : Good::heart) : Good::coins;
            }
            if (i+2==size()) future.final_event();
        }
    } else if (const auto brew=tonic(offer.item); brew!=Tonic::none) bag.next_tonic=brew;
    else if (offer.item==Good::heart) ++hearts_;
    else if (offer.item==Good::coins) bag.deposit(event_coins);
    else if (offer.item==Good::meal)
        for (auto& n:damage_) n=after_heal(n,meal_heal);
    journey_.pending=Decision::none;
}

void Run::confirm(EncounterId id, unsigned ballot, Player player, Choice choice) {
    const auto opening=carryover(choice);
    if (!opening || !agree(id,ballot,player,unsigned(choice))) return;
    auto& row=review_.rows.back();
    row.hearts_offered=hearts_;
    row.heal=choice;
    if (choice != Choice::save) {
        damage_ = opening->damage;
        hearts_ = opening->hearts;
        ++review_.spent;
    }
    ++id_.encounter;
    ++number_;
    phase_ = Phase::fight;
}

void Run::resume() {
    if (!can_continue())
        return;
    ++review_.continues;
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
    if (single_) {
        *this = single_fight(*classic_, number_);
    } else if (classic_) {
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

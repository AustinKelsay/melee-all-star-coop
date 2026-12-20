#include "pair.hpp"
#include "portal.hpp"
#include "rest_hud.hpp"
#include "recovery.hpp"
#include <cassert>
#include <iostream>
#include <set>
using namespace campaign;

static Classic config(unsigned seed=33811,unsigned length=7) {
    return {length,Difficulty::easy,seed,StagePool::curated,AIStyle::vanilla,
            Items::curated,Lineup::themed,Goals::teamwork,Finale::boss,Mode::roguelike};
}
static void vote(Run& r,unsigned i) {
    auto id=r.id(); auto ballot=r.ballot();
    for (auto p:{Player::b,Player::a}) r.choose(id,ballot,p,i);
}
static void portal(Run& r,Choice pick=Choice::save) {
    auto id=r.id(); auto ballot=r.ballot();
    for (auto p:{Player::a,Player::b}) r.confirm(id,ballot,p,pick);
}
static void clear(Run& r, std::optional<unsigned> a=90, std::optional<unsigned> b=63) {
    r.finish(r.id(),{Player::a,a},{Player::b,b},600,Credit{3,{1,1},2,120});
}
static void input(Run& r) {
    Panel p;
    p.enter(Screen::decision,r.ballot(),r.initial_selection());
    assert(!p.selection[0] && !p.selection[1]);
    p.update_solo({},true,&r);
    p.update_solo({false,true,true},true,&r);
    assert(!p.both() && p.selection[0]==1); // unaffordable, no lock
    p.update_solo({},true,&r);
    p.update_solo({false,true,true},true,&r);
    assert(!p.both() && p.selection[1]==2);
    p.update_solo({},true,&r);
    p.update_solo({false,true,true},true,&r);
    assert(p.both() && p.selection[1]==Market::save);
}

static void meal_previews() {
    using local_play::art::stop_detail;
    using local_play::art::recovery_summary;
    assert(recovery_summary(0,0,meal_heal)=="Both players at 0%. No healing.");
    assert(recovery_summary(0,35,meal_heal)=="P1   FULL   0%       P2   35% to 5%");
    assert(recovery_summary(41,100,Journey::spring)=="P1   41% to 21%       P2   100% to 80%");
    using local_play::art::meal_hint;
    assert(meal_hint(true,9,80)=="Free meal     P1   9% to 0%       P2   80% to 50%");
    assert(meal_hint(false,9,80)=="Meal     P1   9% to 0%       P2   80% to 50%");
    assert(meal_hint(true,0,0)=="Free meal     Both players at 0%. No healing.");
    const auto full=stop_detail(Good::meal,0,0);
    assert(full.first=="Both players at 0%" && full.second=="No healing");
    const auto one=stop_detail(Good::meal,0,35);
    assert(one.first=="P1   FULL   0%" && one.second=="P2   35% to 5%");
    const auto both=stop_detail(Good::meal,12,80);
    assert(both.first=="P1   12% to 0%" && both.second=="P2   80% to 50%");
    assert(stop_detail(Good::meal,30,0).first=="P1   30% to 0%");
    assert(stop_detail(Good::heart,8,9).second==describe(Good::heart).second);

    // On this seed fight six has an identical meal on both roads. Check
    // that preview and agreement have the same result, including at 0%.
    auto cfg=config();
    cfg.goals=Goals::off;
    Run route(cfg);
    for (int i=1;i<5;++i) {
        clear(route,0,0);
        if (route.decision()==Decision::fork) {
            vote(route,0);
            vote(route,Market::save);
        }
        portal(route);
    }
    for (auto road:{0u,1u}) for (auto a:{0u,1u,30u,80u}) for (auto b:{0u,12u,35u,100u}) {
        Run r=route;
        clear(r,a,b);
        vote(r,road);
        const auto& market=r.journey().markets[5];
        const auto offer=market.offer(!road,0);
        assert(offer.item==Good::meal && offer.price==(road?0u:3u));
        const auto coins=r.journey().inventory.coins;
        const auto text=stop_detail(offer.item,r.damage(Player::a),r.damage(Player::b));
        assert(!market.receipt && r.can_choose(0));
        vote(r,0);
        assert(market.receipt==1 && r.journey().inventory.coins==coins-offer.price);
        const auto matches=[](const std::string& line,unsigned before,unsigned after) {
            auto shown=std::to_string(after)+"%";
            return after==(before>30 ? before-30 : 0u) &&
                   line.compare(line.size()-shown.size(),shown.size(),shown)==0;
        };
        if (a || b) {
            assert(matches(text.first,a,r.damage(Player::a)));
            assert(matches(text.second,b,r.damage(Player::b)));
        } else assert(!r.damage(Player::a) && !r.damage(Player::b) && text.second=="No healing");
    }
}

static void save_focus(const Run& r) {
    const auto open=[&](Panel& p) { p.enter(Screen::decision,r.ballot(),r.initial_selection()); };
    Panel p;
    open(p);
    const std::array<unsigned,2> save{Market::save,Market::save};
    assert(p.selection==save && !p.locked[0] && !p.locked[1]);
    Buttons a;
    a.confirm=true;
    p.update({a,a},false,&r);
    assert(!p.locked[0] && !p.locked[1]); // held over from the fork
    p.update({},false,&r);
    auto solo=p;
    solo.update_solo(a,false,&r);
    assert(solo.both() && solo.selection==save);

    // Inspect a blocked card and the available reroll, then return to Save.
    Buttons left=a,right=a;
    left.left=right.right=true;
    right.confirm=false;
    p.update({left,right},false,&r);
    open(p); // same ballot, keep the current cursors
    assert(p.selection[0]==2 && p.selection[1]==4 && !p.locked[0] && !p.locked[1]);
    p.update({},false,&r);
    right.confirm=true;
    p.update({right,left},false,&r);
    assert(p.both() && p.selection==save);
}

static void market() {
    auto cfg=config();
    cfg.goals=Goals::off;
    Run r(cfg);
    clear(r);
    const auto& j=r.journey();
    const auto& bag=j.inventory;
    const auto& stall=j.markets[1];
    assert(bag.coins==3 && !bag.owned && bag.earned==3);
    const auto original=r.ballot();
    vote(r,0);
    assert(r.decision()==Decision::shop && r.options()==5);
    auto stale=r;
    auto stale_id=stale.id();
    stale.choose(stale_id,original,Player::a,0);
    stale.choose(stale_id,original,Player::b,0);
    assert(stale.decision()==Decision::shop && stale.ballot()==original+1);
    const auto fresh=stale.ballot();
    stale.choose(stale_id,fresh,Player::a,0);
    stale.choose(stale_id,fresh,Player::a,Market::save); // Cannot change a locked vote.
    stale.choose(stale_id,fresh,Player::b,0);
    assert(stale.decision()==Decision::none && stale.journey().markets[1].receipt==1);
    stale.choose(stale_id,fresh,Player::b,0);
    assert(stale.journey().inventory.coins==0 && stale.journey().markets[1].receipt==1);
    assert(r.can_choose(0) && !r.can_choose(1) && !r.can_choose(2) && r.can_choose(Market::save));
    assert(stall.shop[0].price==3 && stall.shop[1].price==5);
    input(r);
    vote(r,1); // cannot borrow
    vote(r,5);
    portal(r,Choice::heal_b);
    assert(r.ballot()==original+1 && !r.carryover(Choice::save));
    r.choose(r.id(),r.ballot(),Player::a,0);
    r.choose(r.id(),r.ballot(),Player::b,Market::save);
    assert(r.revote() && bag.coins==3 && !bag.owned && !stall.receipt);
    const auto at=r.ballot();
    auto skipped=r;
    vote(skipped,Market::save);
    assert(skipped.decision()==Decision::none && skipped.journey().inventory.coins==3);
    assert(!skipped.journey().inventory.owned && skipped.journey().markets[1].receipt==4);
    vote(r,0);
    assert(!bag.coins && bag.has(stall.shop[0].item) && stall.receipt==1);
    assert(r.decision()==Decision::none && r.ballot()==at+1 && !r.revote());
    auto owned=bag.owned;
    for (auto p:{Player::a,Player::b}) r.choose(r.id(),at,p,0);
    assert(bag.owned==owned && !bag.coins);
    portal(r);
    const auto pair=r.upcoming().opponents;
    clear(r,{},{});
    assert(r.phase()==Phase::defeat && !bag.coins);
    r.resume();
    assert(bag.owned==owned && r.upcoming().opponents==pair && !bag.coins);
    clear(r);
    portal(r);
    clear(r);
    assert(r.decision()==Decision::fork);
    vote(r,0);
    // Two ordinary wins after buying Tea leave two coins. The free
    // alternative or passing the earlier shop now has real value.
    assert(bag.coins==2 && !r.can_choose(0) && !r.can_choose(1) && !r.can_choose(2) && r.can_choose(Market::save));
    save_focus(r);
    vote(r,Market::save);
    portal(r); clear(r); portal(r); clear(r);
    vote(r,0);
    assert(bag.coins==4 && j.markets[5].shop[1].item==Good::berserk);
    assert(r.can_choose(0) && r.can_choose(1));
    vote(r,Market::save);
    r.disconnect(r.id());
    r.restart();
    assert(!bag.coins && !bag.earned && !bag.owned && !stall.receipt);
}

// The final choice on seed 3 has Shared Heart and no possible goal.
// Seed 5 can still earn a Heart on the shop path if goals are enabled.
static Run last_fork(bool spend=true,bool plant=false,bool goal=false) {
    auto cfg=Classic::parse("7-easy-3-curated-competitive-off-shuffle-off-elite-roguelike");
    if (goal) { cfg.seed=5; cfg.goals=Goals::classic; }
    Run r(cfg);
    for (unsigned fight=1;fight<=5;++fight) {
        assert(r.journey().markets[5].shop[1].item==Good::bond);
        clear(r);
        if (fight==5) break;
        if (r.decision()==Decision::fork) {
            // Take the free coins to cover both upgrades in the Seed case.
            if (plant && fight==1) { vote(r,1); vote(r,1); }
            else { vote(r,0); vote(r,plant?1:Market::save); }
        }
        portal(r,spend && r.hearts()?Choice::heal_a:Choice::save);
    }
    assert(r.decision()==Decision::fork && r.upcoming_number()==6);
    assert(bool(r.hearts())==!spend);
    return r;
}

static void last_shop() {
    auto a=last_fork(), b=last_fork();
    const auto& stall=a.journey().markets[5];
    assert(stall.shop[1].item==Good::heart && stall.shop[1].price==5);
    assert(stall.shop[0].item==Good::wind && stall.shop[0].price==3);
    assert(stall.event[0].item==Good::meal && stall.event[1].item==Good::heart);
    assert(a.journey().inventory.coins==7 && !stall.receipt);
    const auto rivals=a.upcoming().opponents;
    auto gift=a;
    vote(gift,1); vote(gift,1);
    assert(gift.hearts()==1 && gift.journey().inventory.coins==7);
    assert(gift.upcoming().opponents==a.journey().alternative[5].opponents);

    DecisionExchange left,right;
    auto exchange=[&](int first,int second) {
        Packet x,y;
        auto send_left=[&](const Packet& p) { x=p; return true; };
        auto send_right=[&](const Packet& p) { y=p; return true; };
        assert(left.tick(a,0,first,send_left) && right.receive(x,b));
        assert(right.tick(b,1,second,send_right) && left.receive(y,a));
        assert(left.tick(a,0,-1,send_left));
        assert(left.receive(y,a) && right.receive(x,b)); // delayed duplicates
        assert(a.ballot()==b.ballot() && a.decision()==b.decision());
    };
    exchange(0,0);
    exchange(1,Market::save);
    assert(a.revote() && !stall.receipt && !a.hearts() && a.journey().inventory.coins==7);
    exchange(1,1);
    for (auto* r:{&a,&b}) {
        const auto& j=r->journey();
        assert(r->hearts()==1 && j.inventory.coins==2 && !j.inventory.owned);
        assert(j.markets[1].receipt==4 && j.markets[3].receipt==4 && j.markets[5].receipt==2);
        assert(!r->review().rows.back().hearts_offered);
        portal(*r);
        assert(r->review().rows.back().hearts_offered==1); // Bought the last shop's Spare Heart.
        clear(*r,{},{});
        r->resume();
        assert(r->upcoming().opponents==rivals && r->hearts()==1 && j.inventory.coins==2);
        clear(*r);
        portal(*r,Choice::heal_a);
        assert(r->number()==7 && !r->hearts() && !r->damage(Player::a) && r->damage(Player::b)==63);
        clear(*r);
        assert(r->phase()==Phase::victory);
        r->restart();
        assert(!j.markets[5].receipt && !j.inventory.earned && r->classic()->seed==4);
    }
    // Keep the original upgrade when a Heart can still reach the team.
    auto saved=last_fork(false);
    assert(saved.journey().markets[5].shop[1].item==Good::bond);
    for (bool goal:{false,true}) {
        auto r=last_fork(true,!goal,goal);
        const auto& j=r.journey();
        assert((r.upcoming().challenge==Challenge::guard_a)==goal);
        assert(goal || (j.inventory.has(Good::seed) && j.inventory.seed_wins==2));
        assert(j.markets[5].shop[1].item==Good::bond);
        vote(r,0); vote(r,1);
        assert(j.inventory.has(Good::bond));
        portal(r); clear(r,0,63);
        assert(r.hearts()==1 && j.inventory.grew_heart==!goal && r.rewarded()==goal);
        assert(r.carryover(Choice::heal_a)->damage[1]==28);
        assert(r.review().rows.at(4).hearts_offered==0);
        portal(r,Choice::heal_a);
        assert(r.review().rows.at(5).hearts_offered==1); // Goal or Heart Seed.
    }
}

static void save_for_later() {
    auto cfg=config();
    cfg.goals=Goals::off;
    Run r(cfg);
    const auto& bag=r.journey().inventory;
    clear(r);
    vote(r,0);
    vote(r,Market::save);
    portal(r); clear(r); portal(r); clear(r);
    vote(r,0);
    assert(r.can_choose(1) && bag.coins==5);
    const auto cost=r.journey().markets[3].shop[1].price;
    const auto price=bag.coins;
    vote(r,1);
    assert(bag.coins==price-cost && bag.owned && !bag.coins);
}

static void armory() {
    auto c=config(33811,13);
    Run r(c);
    for (unsigned n=1;n<8;n++) {
        clear(r);
        if (r.decision()==Decision::fork) {
            if (n==7) break;
            vote(r,0);
            vote(r,Market::save);
        }
        portal(r);
    }
    const auto& stop=r.journey().markets[7];
    assert(std::string_view(stop.event_name())=="Armory");
    const auto coins=r.journey().inventory.coins;
    vote(r,1);
    auto other=r;
    vote(r,0);
    vote(other,1);
    assert(r.journey().inventory.next_tonic==Tonic::giant);
    assert(other.journey().inventory.next_tonic==Tonic::metal);
    for (auto* team:{&r,&other}) {
        assert(team->journey().inventory.coins==coins);
        portal(*team);
        clear(*team);
        assert(team->journey().inventory.next_tonic==Tonic::none);
    }
}

static void event() {
    armory();
    std::set<Good> goods;
    for(unsigned seed=0;seed<120;++seed) {
        Run r(config(seed));
        clear(r);
        vote(r,1);
        assert(r.decision()==Decision::event && r.options()==2);
        const auto coins=r.journey().inventory.coins;
        const auto hearts=r.hearts();
        const auto& e=r.journey().markets[1];
        const auto item=e.event[0].item;
        goods.insert(item);
        auto other=r;
        vote(other,1);
        if (e.forge()) {
            assert(other.journey().inventory.coins==coins && other.journey().inventory.has(Good::bell));
        } else assert(other.journey().inventory.coins==coins+4 && other.hearts()==hearts);
        vote(r,0);
        assert(r.decision()==Decision::none && e.receipt==1);
        if (item==Good::meal) {
            assert(r.damage(Player::a)==60 && r.damage(Player::b)==33);
        } else if (item==Good::heart) {
            assert(r.hearts()==hearts+1);
        } else assert(r.journey().inventory.has(item));
    }
    assert(goods.count(Good::meal) && goods.count(Good::heart) && goods.size()>2);
}

static void route_economy() {
    for (unsigned seed=0;seed<120;++seed)
        for (unsigned length:{7,13,25}) {
            auto c=config(seed,length);
            c.goals=Goals(seed%4);
            Run r(c);
            auto& j=r.journey();
            const auto& bag=j.inventory;
            for(unsigned n=1;n<=length;++n) {
                const auto before=bag.coins;
                const auto bounty=r.upcoming().bounty;
                const auto boss=r.upcoming().captain;
                clear(r);
                if(n==length) break;
                assert(bag.coins==before+bag.win_income(n,r.rewarded(),bounty,boss));
                assert(!j.fork(n+1) || r.decision()==Decision::fork);
                if (r.decision()==Decision::fork) {
                    const auto& stop=j.markets[n];
                    std::set<Good> goods;
                    for (auto o:stop.shop) assert(o.price && !bag.has(o.item) && goods.insert(o.item).second);
                    assert(stop.event[0].item!=stop.event[1].item);
                    for(auto o:{stop.shop[0],stop.shop[1],stop.event[0],stop.event[1]}) {
                        assert(!bag.has(o.item));
                        if (o.item==Good::seed) assert(n+3<length);
                        if (o.item==Good::purse) assert(n+2+o.price<length);
                        if (o.item==Good::coins) assert(n+2<length);
                    }
                    vote(r,(seed+n/2)%2);
                    const auto decision=r.decision();
                    assert(decision==Decision::shop || decision==Decision::event);
                    if (decision==Decision::shop && seed%3==0 && r.can_choose(Market::reroll)) {
                        const auto before_roll=bag.coins;
                        vote(r,Market::reroll);
                        assert(stop.rerolled && !r.can_choose(Market::reroll));
                        assert(bag.coins==before_roll-bag.reroll_cost());
                        goods.clear();
                        for (auto o:stop.shop) {
                            assert(o.price && !bag.has(o.item) && goods.insert(o.item).second);
                            assert(o.item!=Good::charm && o.item!=Good::bell);
                        }
                    }
                    const auto wanted=seed%(decision==Decision::shop ? 4 : 2);
                    const auto index=r.can_choose(wanted) ? wanted : r.initial_selection();
                    const auto item=stop.offer(decision==Decision::shop,index);
                    const auto balance=bag.coins;
                    vote(r,index);
                    assert(r.decision()==Decision::none && stop.receipt==index+1);
                    assert(bag.coins==balance-item.price+(item.item==Good::coins?4:item.item==Good::greed_pact?6:0));
                    if(upgrade(item.item)) assert(bag.has(item.item));
                }
                portal(r);
                assert(r.phase()==Phase::fight);
            }
            assert(r.phase()==Phase::victory && r.upcoming().finale==Finale::boss);
            r.restart();
            assert(!bag.coins && !bag.owned && !bag.seed_wins && !bag.earned);
        }
}

static void bond_and_undo() {
    Run r(config(33811));
    auto& j=r.journey();
    // Fast Friends on this route. The extra coins unlock the second item.
    clear(r);
    assert(r.rewarded() && j.inventory.coins==5);
    vote(r,0);
    assert(j.markets[1].shop[1].item==Good::bond && r.can_choose(1));
    vote(r,1);
    assert(j.inventory.coins==0 && j.inventory.has(Good::bond));
    const auto hearts=r.hearts();
    assert(r.carryover(Choice::heal_a)->damage==(std::array<unsigned,2>{0,28}));
    assert(r.carryover(Choice::heal_b)->damage==(std::array<unsigned,2>{55,0}));
    Portal room;
    coop_probe::RestHud hud;
    room.votes={Choice::heal_a,Choice::heal_a};
    room.pickup_frame=room.vote_frame=2;
    hud.record(room,r,2);
    assert(hud.damage(2,Player::b)==63);
    room.vote_frame=38;
    hud.record(room,r,38);
    assert(hud.damage(38,Player::b)==28 && hud.damage(38,Player::a)==0);
    room.votes={};
    room.pickup_frame=-1;
    hud.record(room,r,39);
    assert(hud.damage(38,Player::b)==28 && hud.damage(39,Player::b)==63 && r.hearts()==hearts);
    portal(r,Choice::heal_b);
    assert(r.hearts()==hearts-1 && r.damage(Player::a)==55 && !r.damage(Player::b));
}

// Acquire actual generated offers through the same ballots players use.
static Run acquire(Good item, unsigned length=7) {
    for (unsigned seed=0;seed<3000;++seed) {
        Run r(config(seed,length));
        clear(r,0,0);
        vote(r,0);
        const auto& market=r.journey().markets[1];
        for (unsigned i=0;i<market.shop.size();++i) if (market.shop[i].item==item && r.can_choose(i)) {
            vote(r,i);
            assert(r.journey().inventory.has(item));
            return r;
        }
    }
    throw std::logic_error("No affordable opening offer for upgrade");
}

static void passive_effects() {
    for (auto item : common_upgrades) {
        auto r=acquire(item);
        portal(r);
        const auto coins=r.journey().inventory.coins;
        const auto earned=r.journey().inventory.earned;
        const auto hearts=r.hearts();
        const auto id=r.id();
        clear(r,90,63);
        const auto& bag=r.journey().inventory;
        const unsigned heal=item==Good::tea?tea_heal:item==Good::spirit?spirit_heal:0;
        assert(r.damage(Player::a)==90-heal && r.damage(Player::b)==63-heal);
        assert(bag.coins==coins+win_coins+(r.rewarded()?goal_coins:0)+(item==Good::purse));
        assert(bag.earned==earned+bag.last_income);
        assert(r.hearts()==hearts+unsigned(r.rewarded()));
        assert(bag.seed_wins==unsigned(item==Good::seed) && !bag.grew_heart);
        // Repeated confirmed result cannot grant a second recovery, income or seed tick.
        const auto settled=bag.coins;
        r.finish(id,{Player::a,90},{Player::b,63},600);
        assert(bag.coins==settled && r.damage(Player::a)==90-heal);
        portal(r);
        const auto before_loss=bag.coins;
        const auto before_seed=bag.seed_wins;
        const auto before_hearts=r.hearts();
        const auto lost_id=r.id();
        clear(r,{},{});
        assert(r.phase()==Phase::defeat && bag.coins==before_loss && bag.seed_wins==before_seed);
        assert(r.hearts()==before_hearts);
        r.resume();
        r.finish(lost_id,{Player::a,0},{Player::b,0},600);
        assert(r.phase()==Phase::fight && bag.coins==before_loss);
        clear(r,5,{});
        assert(r.damage(Player::a)==(item==Good::tea?0u:5u));
        assert(r.damage(Player::b)==(item==Good::wind?revival:100u));
        assert(bag.coins==before_loss+win_coins+(r.rewarded()?goal_coins:0)+(item==Good::purse));
        assert(bag.seed_wins==before_seed+unsigned(item==Good::seed));
    }
}

static void stacked_recovery() {
    for (unsigned seed=0;seed<3000;++seed) {
        Run r(config(seed,13));
        clear(r,0,0);
        vote(r,0);
        const auto first=r.journey().markets[1].shop;
        unsigned tea=first[0].item==Good::tea?0:first[1].item==Good::tea?1:3;
        if (tea>=2 || !r.can_choose(tea)) continue;
        vote(r,tea);
        portal(r);
        clear(r,0,0); portal(r);
        clear(r,0,0);
        vote(r,1); vote(r,1);  // Take the event's coins for a later shop.
        portal(r); clear(r,0,0); portal(r);
        clear(r,0,0); vote(r,0);
        const auto second=r.journey().markets[5].shop;
        unsigned spirit=second[0].item==Good::spirit?0:second[1].item==Good::spirit?1:3;
        if (spirit>=2 || !r.can_choose(spirit)) continue;
        vote(r,spirit); portal(r);
        clear(r,90,20);
        assert(r.damage(Player::a)==55 && r.damage(Player::b)==0);
        portal(r);
        clear(r,90,{});
        assert(r.damage(Player::a)==80 && r.damage(Player::b)==100);
        return;
    }
    throw std::logic_error("No Tea plus Team Spirit offer sequence");
}

static void seed_blooms() {
    for (unsigned length:{7u,13u,25u}) {
        auto r=acquire(Good::seed,length);
        const unsigned rounds=length==7 ? seed_interval : 2*seed_interval;
        for (unsigned win=1;win<=rounds;++win) {
            portal(r);
            const auto hearts=r.hearts();
            clear(r,0,0);
            const auto& bag=r.journey().inventory;
            const bool bloom=win%seed_interval==0;
            assert(bag.grew_heart==bloom);
            assert(bag.seed_wins==win%seed_interval);
            assert(r.hearts()==hearts+unsigned(r.rewarded())+unsigned(bloom));
            if (r.decision()==Decision::fork) { vote(r,0); vote(r,Market::save); }
        }
    }
}

static void goals_use_pre_recovery_damage() {
    for (unsigned seed=0;seed<3000;++seed) {
        auto c=config(seed);
        c.goals=Goals::classic;
        Run r(c);
        clear(r,0,0);
        vote(r,0);
        const auto offers=r.journey().markets[1].shop;
        unsigned tea=offers[0].item==Good::tea?0:offers[1].item==Good::tea?1:3;
        if (tea>=2 || !r.can_choose(tea)) continue;
        vote(r,tea);
        portal(r);
        if (r.challenge()!=Challenge::guard_a) continue;
        assert(!r.meets_goal({Player::a,30},{Player::b,0},600));
        clear(r,30,0);
        assert(!r.rewarded() && r.damage(Player::a)==20);
        return;
    }
    throw std::logic_error("No Tea and Guard P1 combination");
}

// A peer can lock the shop while this seat still shows the route fork.
// Keep this future vote separate, compare its full evidence and require
// a fresh local command before charging the team.
static void early_purchase() {
    Run a(config()), b(config());
    DecisionExchange left,right;
    Packet p,q;
    auto send_left=[&](const Packet& x) {p=x; return true;};
    auto send_right=[&](const Packet& x) {q=x; return true;};
    clear(a); clear(b);
    assert(left.tick(a,0,0,send_left));
    assert(right.receive(p,b) && right.tick(b,1,0,send_right));
    assert(b.decision()==Decision::shop && a.decision()==Decision::fork);
    assert(left.receive(q,a));
    assert(right.tick(b,1,1,send_right));
    assert(q.size()<128 && left.receive(q,a));
    assert(left.tick(a,0,-1,send_left) && a.decision()==Decision::shop);
    const auto before=a.journey().inventory.coins;
    assert(left.tick(a,0,-1,send_left) && a.journey().inventory.coins==before);
    const auto early=q;
    // Every field after the routing header must match, including prices
    // and the public balance. A mismatch never spends or equips anything.
    for (unsigned i=20;i<early.size();++i) {
        auto bad=early;
        bad[i]^=1;
        auto copy=a;
        DecisionExchange exchange;
        assert(exchange.receive(bad,copy));
        assert(!exchange.tick(copy,0,1,send_left));
        assert(copy.journey().inventory.coins==before && !copy.journey().inventory.owned);
        assert(!copy.journey().markets[1].receipt && copy.ballot()==a.ballot());
    }
    assert(left.tick(a,0,1,send_left));
    assert(right.receive(p,b) && right.tick(b,1,-1,send_right));
    for (auto* run:{&a,&b}) {
        assert(run->decision()==Decision::none && run->journey().markets[1].receipt==2);
        assert(!run->journey().inventory.coins && run->journey().inventory.has(Good::bond));
    }
}

// At the Forge the partners can disagree on a gift, then choose together.
// A Bell sets bit seven. It must survive the next cross-client comparison.
static void forge_exchange() {
    Run a(config(1)), b(config(1));
    DecisionExchange left,right;
    Packet p,q;
    auto send_left=[&](const Packet& x) {p=x; return true;};
    auto send_right=[&](const Packet& x) {q=x; return true;};
    for (auto* r:{&a,&b}) {
        clear(*r); vote(*r,1);
        assert(r->decision()==Decision::event && r->journey().markets[1].forge());
    }
    const auto coins=a.journey().inventory.coins;
    assert(left.tick(a,0,0,send_left) && right.tick(b,1,1,send_right));
    assert(left.receive(q,a) && right.receive(p,b));
    assert(left.tick(a,0,-1,send_left) && right.tick(b,1,-1,send_right));
    const auto stale=p;
    for (auto* r:{&a,&b}) {
        assert(r->revote() && r->decision()==Decision::event);
        assert(!r->journey().markets[1].receipt && !r->journey().inventory.owned);
        assert(r->journey().inventory.coins==coins);
    }
    assert(right.receive(stale,b) && right.tick(b,1,1,send_right));
    assert(b.decision()==Decision::event && left.receive(q,a));
    assert(left.tick(a,0,1,send_left));
    assert(right.receive(p,b) && right.tick(b,1,-1,send_right));
    assert(left.receive(q,a) && right.receive(p,b));
    for (auto* r:{&a,&b}) {
        assert(!r->revote() && r->decision()==Decision::none);
        assert(r->journey().markets[1].receipt==2 && r->journey().inventory.owned==128);
        assert(r->journey().inventory.coins==coins);
        portal(*r); clear(*r); portal(*r); clear(*r);
        assert(r->decision()==Decision::fork);
    }
    assert(left.tick(a,0,0,send_left));
    for (unsigned i=20;i<p.size();++i) {
        auto bad=p;
        bad[i]^=128;
        auto copy=b;
        DecisionExchange exchange;
        assert(exchange.receive(bad,copy) && !exchange.tick(copy,1,0,send_right));
        assert(copy.journey().inventory.owned==128 && copy.decision()==Decision::fork);
    }
    assert(right.receive(p,b) && right.tick(b,1,0,send_right));
    assert(left.receive(q,a) && left.tick(a,0,-1,send_left));
    assert(a.decision()==Decision::shop && b.decision()==Decision::shop);
}

// Take the generated Forge on the right at fight four. No state is injected.
static Run forge_route(Good item) {
    auto c=config(33811); c.goals=Goals::off;
    Run r(c);
    clear(r,90,90);
    vote(r,0); vote(r,Market::save); portal(r);
    clear(r,90,90); portal(r);
    clear(r,90,90);
    const auto& market=r.journey().markets[3];
    assert(market.forge() && market.event[0].item==Good::charm &&
           market.event[1].item==Good::bell);
    assert(!market.event[0].price && !market.event[1].price);
    vote(r,1);
    assert(r.decision()==Decision::event && r.upcoming().bounty==2 && r.upcoming().captain);
    assert(r.upcoming().stocks(r.upcoming().opponents[0])==2 &&
           r.upcoming().stocks(r.upcoming().opponents[1])==1);
    vote(r,item==Good::charm?0:1);
    assert(r.journey().inventory.has(item) && market.receipt==(item==Good::charm?1u:2u));
    portal(r);
    return r;
}

// Search real generated offers for a common upgrade, then take a Forge.
static Run forge_with(Good common, Good forged, Goals goals=Goals::teamwork,
                      bool guard=false, bool require_goal=false) {
    for (unsigned seed=0;seed<3000;++seed) {
        auto c=config(seed,13); c.goals=goals;
        Run r(c);
        clear(r,0,0); vote(r,0);
        const auto& shop=r.journey().markets[1].shop;
        unsigned choice=shop[0].item==common?0:shop[1].item==common?1:3;
        if (choice>=2 || !r.can_choose(choice)) continue;
        vote(r,choice); portal(r);
        for (unsigned n=2;n<12;++n) {
            clear(r,0,0);
            if (r.decision()==Decision::fork) {
                const auto& market=r.journey().markets[n];
                if (market.forge()) {
                    vote(r,1); vote(r,forged==Good::charm?0:1); portal(r);
                    if ((!guard || r.challenge()==Challenge::guard_a) &&
                        (!require_goal || r.meets_goal({Player::a,90},{Player::b,90},600))) return r;
                    break;
                }
                vote(r,0); vote(r,Market::save);
            }
            portal(r);
        }
    }
    throw std::logic_error("No common upgrade plus Forge offer sequence");
}

static void forged_stacks() {
    for (auto common:{Good::tea,Good::spirit}) {
        auto r=forge_with(common,Good::charm,Goals::teamwork,false,true);
        const bool goal=r.meets_goal({Player::a,90},{Player::b,90},600);
        const auto before=r.journey().inventory.coins;
        const auto bounty=r.upcoming().bounty;
        clear(r,90,90);
        const auto income=win_coins+bounty+(goal?goal_coins:0);
        const auto healing=5*std::min(before+income,4u)+(common==Good::tea?tea_heal:spirit_heal);
        assert(r.journey().inventory.last_income==income && r.journey().inventory.coins==before+income);
        assert(r.damage(Player::a)==90-healing && r.damage(Player::b)==90-healing);
    }
    for (auto common:{Good::tea,Good::wind}) {
        auto r=forge_with(common,Good::bell);
        clear(r,90,{});
        assert(r.damage(Player::a)==(common==Good::tea?55u:65u));
        assert(r.damage(Player::b)==(common==Good::wind?35u:75u));
    }
    auto guard=forge_with(Good::tea,Good::charm,Goals::classic,true);
    assert(!guard.meets_goal({Player::a,30},{Player::b,0},600));
    clear(guard,30,0);
    assert(!guard.rewarded()); // Healing cannot retroactively satisfy the goal.
}

static void charm_low_balance() {
    for (unsigned seed=0;seed<3000;++seed) {
        auto c=config(seed); c.goals=Goals::off;
        Run r(c);
        clear(r,0,0);
        if (!r.journey().markets[1].forge()) continue;
        vote(r,1); vote(r,0); portal(r);
        clear(r,0,0); portal(r); clear(r,0,0);
        vote(r,0);
        const auto& shop=r.journey().markets[3];
        if (shop.shop[1].price!=5 || !r.can_choose(1)) continue;
        vote(r,1);
        assert(r.journey().inventory.coins==0);
        portal(r);
        clear(r,90,90);
        assert(r.journey().inventory.last_income==1 && r.journey().inventory.coins==1);
        assert(r.journey().inventory.last_charm==5 && r.damage(Player::a)==85 && r.damage(Player::b)==85);
        return;
    }
    throw std::logic_error("No early Forge with affordable second shop upgrade");
}

static void forge_and_bounty() {
    auto normal=forge_route(Good::charm);
    clear(normal,90,90);
    assert(normal.journey().inventory.last_income==3 && normal.damage(Player::a)==70);
    portal(normal);
    clear(normal,90,90);
    assert(normal.journey().inventory.last_income==1 && normal.damage(Player::a)==70);
    for (auto item:{Good::charm,Good::bell}) {
        auto r=forge_route(item);
        const auto& bag=r.journey().inventory;
        const auto initial=bag.coins;
        const auto fight=r.upcoming();
        const auto lost=r.id();
        clear(r,{},{});
        assert(r.phase()==Phase::defeat && bag.coins==initial);
        r.finish(lost,{Player::a,90},{Player::b,90},600);
        assert(r.phase()==Phase::defeat && bag.coins==initial);
        r.resume();
        assert(r.upcoming().opponents==fight.opponents && r.upcoming().bounty==2 && r.upcoming().captain);
        const auto retry=r.id();
        clear(r,90,{});
        assert(bag.last_income==3 && bag.coins==initial+3);
        assert(r.damage(Player::a)==(item==Good::charm?70u:65u));
        assert(r.damage(Player::b)==(item==Good::charm?100u:75u));
        const auto settled=bag.coins;
        r.finish(retry,{Player::a,90},{Player::b,{}},600);
        assert(bag.coins==settled && r.damage(Player::a)==(item==Good::charm?70u:65u));
        r.disconnect(r.id()); r.restart();
        assert(!bag.owned && !bag.coins && !bag.earned);
    }
    // Across seeds and route lengths Forge appears at most once and never
    // at the final fork; it does not replace either shop offer.
    for (unsigned seed=0;seed<120;++seed) for (unsigned length:{7u,13u,25u}) {
        Run r(config(seed,length));
        unsigned seen=0;
        for (unsigned n=2;n<length;n+=2) {
            const auto& m=r.journey().markets[n-1];
            const auto& right=r.journey().alternative[n-1];
            assert(right.bounty==(n%6==4 ? 2u : 0u));
            assert(right.captain==(n%6==4));
            if (!m.forge()) continue;
            ++seen;
            assert(n+1<length && m.event[0].item==Good::charm && m.event[1].item==Good::bell);
            assert(!m.event[0].price && !m.event[1].price);
            assert(m.shop[0].item!=Good::charm && m.shop[0].item!=Good::bell);
            assert(m.shop[1].item!=Good::charm && m.shop[1].item!=Good::bell);
        }
        assert(seen<=1);
    }
}

static void combat_markets() {
    static_assert(unsigned(Good::bell)==7 && unsigned(Good::spark)==8 && unsigned(Good::berserk)==11);
    for (unsigned length:{7u,13u,25u}) for (unsigned seed=0;seed<120;++seed) {
        Run r(config(seed,length));
        std::set<Good> relics,brews;
        for (unsigned start=1;start<length;start+=6) {
            std::set<Good> group;
            unsigned tonics=0;
            for (unsigned n=start;n<start+6;n+=2) {
                const auto& stock=r.journey().markets[n].shop;
                assert(stock[0].price==3 && stock[1].price>3);
                assert(stock[2].item>=Good::leech && upgrade(stock[2].item) && stock[2].price==4);
                for (auto [item,price]:stock) {
                    if (tonic(item)!=Tonic::none) {
                        assert(price==3 && n<=start+2 && !upgrade(item));
                        brews.insert(item);
                        ++tonics;
                    }
                    if (item>=Good::spark && item<=Good::berserk) {
                        assert(price==(item==Good::spark?3u:item==Good::titan?5u:4u));
                        group.insert(item);
                        relics.insert(item);
                    }
                }
                if (n==start+2) assert(!group.empty());
            }
            assert(group.size()==2 && tonics==1);
            if (start%12==7) {
                assert(relics.size()==4 && brews.size()==2);
                relics.clear();
                brews.clear();
            }
        }
    }
    for (auto item:{Good::giant_brew,Good::metal_brew}) {
        bool bought=false;
        for (unsigned seed=0;seed<120 && !bought;++seed) {
            auto cfg=config(seed);
            cfg.goals=Goals::off;
            Run r(cfg);
            const auto& bag=r.journey().inventory;
            if (r.journey().markets[1].shop[0].item!=item) continue;
            clear(r);
            vote(r,0); vote(r,0);
            assert(!bag.owned && !bag.coins && bag.next_tonic==tonic(item));
            auto wallet=bag;
            wallet.deposit(3);
            assert(!wallet.affordable({item,3}) && wallet.affordable({Good::pass,0}));
            portal(r);
            auto lost=r.id();
            clear(r,{},{});
            assert(r.can_continue() && bag.next_tonic==tonic(item));
            r.resume();
            r.finish(lost,{Player::a,0},{Player::b,0});
            assert(r.phase()==Phase::fight && bag.next_tonic==tonic(item));
            clear(r,0,{});
            assert(bag.next_tonic==Tonic::none && bag.coins==1);
            bought=true;
        }
        assert(bought);
    }
}

// A tonic is normally consumed before another ballot. Inject a stale tonic
// on the wire, as well as dissent on each new high bit, before agreeing.
static void combat_evidence() {
    auto cfg=config(1,25);
    cfg.special=SpecialFreq::frequent;
    for (auto mode:{Mode::adventure,Mode::roguelike}) {
        auto rules=cfg;
        rules.mode=mode;
        rules.friendly_fire=false;
        rules.launch=Launch::party;
        Run host(rules);
        clear(host);
        DecisionExchange sender;
        Packet packet;
        assert(sender.tick(host,0,0,[&](const Packet& p) { packet=p; return true; }));
        assert(packet.size()==(mode==Mode::roguelike?118u:98u) && packet.size()<128);
        for (auto change:{0,1,2,3}) {
            auto remote=rules;
            if (change==1) remote.friendly_fire=true;
            if (change==2) remote.launch=Launch::spicy;
            if (change==3) { remote.friendly_fire=true; remote.launch=Launch::standard; }
            Run guest(remote);
            clear(guest);
            DecisionExchange peer;
            assert(peer.receive(packet,guest));
            assert(peer.tick(guest,1,0,[](const Packet&) { return true; })==(change==0));
        }
    }
    Run special(cfg);
    clear(special);
    DecisionExchange exchange;
    assert(exchange.tick(special,0,0,[](const Packet& p) {
        assert(p.size()==117 && p.size()<128);
        return true;
    }));
    for (auto group:{combat_relics,featured_relics}) for (auto item:group) {
        auto a=acquire(item,25);
        portal(a); clear(a); portal(a); clear(a);
        assert(a.decision()==Decision::fork);
        auto b=a;
        DecisionExchange left,right;
        Packet p,q;
        auto send_left=[&](const Packet& x) {p=x; return true;};
        auto send_right=[&](const Packet& x) {q=x; return true;};
        assert(left.tick(a,0,0,send_left));
        constexpr unsigned owned=73,brew=77; // No special fight settings.
        assert(p.size()==115 && p[owned]==0 && p[owned+1]==(1u<<(unsigned(item)-8)));
        assert(p[brew]==unsigned(Tonic::none));
        for (auto t:{Tonic::none,Tonic::giant,Tonic::metal}) {
            auto bad=p;
            if (t==Tonic::none) bad[owned+1]=0;
            else bad[brew]=unsigned(t);
            DecisionExchange peer;
            assert(peer.receive(bad,b) && !peer.tick(b,1,0,send_right));
            assert(b.decision()==Decision::fork && b.journey().inventory.has(item));
        }
        assert(right.receive(p,b) && right.tick(b,1,0,send_right));
        assert(left.receive(q,a) && left.tick(a,0,-1,send_left));
        assert(a.decision()==Decision::shop && b.decision()==Decision::shop);
        assert(a.journey().inventory.owned==b.journey().inventory.owned);
        for (unsigned n=3;n<a.size();n+=2) {
            const auto& m=a.journey().markets[n];
            for (auto o:m.shop) assert(o.item!=item);
            for (auto o:m.event) assert(o.item!=item);
        }
    }
}

static void new_upgrades() {
    static_assert(unsigned(Good::leech)==12 && unsigned(Good::bounty)==13 &&
                  unsigned(Good::aegis)==14 && unsigned(Good::crest)==15);
    for (unsigned i=0;i<upgrades.size();++i) assert(unsigned(upgrades[i])==i);
    // Fight 3 is a Captain. The Fang heals survivors only, even on a KO.
    auto cfg=config(127,13);
    cfg.lineup=Lineup::captains;
    Run r(cfg);
    clear(r,0,0); vote(r,0); vote(r,2); portal(r);
    assert(r.journey().inventory.has(Good::leech));
    clear(r,90,{});
    assert(r.damage(Player::a)==75 && r.damage(Player::b)==100);
    portal(r);
    assert(r.upcoming().captain);
    clear(r,90,10);
    assert(r.damage(Player::a)==65 && !r.damage(Player::b));
    vote(r,0); vote(r,Market::save); portal(r);
    clear(r,0,0); portal(r);
    auto safe=r;
    for (auto* branch:{&r,&safe}) {
        const bool clutch=branch==&r;
        clear(*branch,clutch?95:94,0);
        vote(*branch,0); vote(*branch,1); portal(*branch);
        assert(branch->journey().inventory.blood_rush() && branch->upcoming().captain);
        assert(branch->damage(Player::a)==(clutch?80u:79u) && branch->hearts()>1);
        clear(*branch,90,{});
        assert(branch->damage(Player::a)==(clutch?55u:65u) && branch->damage(Player::b)==100);
        portal(*branch);
        clear(*branch,90,0);
        assert(branch->damage(Player::a)==65); // Revived ally started at 100%.
    }
    while (r.number()<r.size()) {
        if (r.decision()==Decision::fork) {vote(r,0); vote(r,Market::save);}
        portal(r);
        clear(r,90,0);
    }
    assert(r.phase()==Phase::victory && r.damage(Player::a)==65 && !r.damage(Player::b));

    cfg.seed=14;
    Run golden(cfg);
    clear(golden,0,0); vote(golden,0); vote(golden,0); portal(golden);
    clear(golden,0,0); portal(golden); clear(golden,0,0);
    vote(golden,0); vote(golden,2); portal(golden);
    const auto& bag=golden.journey().inventory;
    assert(bag.golden_age() && bag.coins==2 && !bag.golden_attack());
    clear(golden);
    assert(!golden.rewarded() && bag.last_income==3 && bag.coins==5 && bag.golden_attack());
    portal(golden); clear(golden); vote(golden,0); vote(golden,Market::save); portal(golden);
    auto missed=golden;
    clear(missed,90,{});
    assert(!missed.rewarded() && missed.journey().inventory.last_income==3);
    clear(golden);
    assert(golden.rewarded() && bag.last_income==7 && bag.goal_income()==4);
    auto bounty=acquire(Good::bounty,13).journey().inventory;
    assert(!bounty.golden_age() && bounty.win_income(2,true,2)==7 && bounty.win_income(2,false,2)==3);
}

static void crest_shop() {
    auto cfg=config(15,13);
    cfg.lineup=Lineup::captains;
    Run r(cfg);
    clear(r,0,0); vote(r,0);
    const auto original=r.journey().markets;
    const auto& bag=r.journey().inventory;
    vote(r,2);
    assert(bag.has(Good::crest) && bag.coins==1 && bag.reroll_cost()==0);
    assert(bag.shop_price(1)==1 && bag.shop_price(2)==1);
    assert(r.journey().markets[1].shop[2].price==4);
    for (unsigned n=3;n<r.size();n+=2) for (unsigned i=0;i<3;++i) {
        const auto old=original[n].shop[i], offer=r.journey().markets[n].shop[i];
        if (old.item!=Good::crest) assert(old.item==offer.item && old.price==offer.price+1);
        else assert(tonic(offer.item)!=Tonic::none && offer.price==2);
    }
    portal(r); clear(r,0,0); portal(r); clear(r,0,0); vote(r,0);
    const auto before=bag.coins;
    const auto& shop=r.journey().markets[3];
    vote(r,Market::reroll);
    assert(shop.rerolled && r.decision()==Decision::shop && bag.coins==before && !r.can_choose(4));
    for (auto [item,price]:shop.shop) {
        assert(!bag.has(item));
        const bool cheap=item<=Good::wind || item==Good::spark || item==Good::meal || tonic(item)!=Tonic::none;
        const bool premium=(item>=Good::bond && item<=Good::seed) || item==Good::titan || item==Good::heart;
        assert(price==(cheap?2u:premium?4u:3u));
    }
    const auto pick=r.initial_selection();
    assert(pick<3);
    vote(r,pick);
    assert(r.decision()==Decision::none && bag.coins==before-shop.shop[pick].price);
    // Normal shops open after a payout. Exercise an empty wallet explicitly.
    Inventory empty;
    Market stop;
    assert(!empty.can_choose(stop,Market::reroll));
    empty.owned=1u<<unsigned(Good::crest);
    assert(empty.can_choose(stop,Market::reroll));
    stop.rerolled=true;
    assert(!empty.can_choose(stop,Market::reroll));
}

static void reroll_shop() {
    Run r(config());
    clear(r);
    vote(r,0);
    const auto& shop=r.journey().markets[1];
    const auto& bag=r.journey().inventory;
    const auto before=shop.shop;
    auto twin=r;
    const auto ballot=r.ballot();
    assert(r.options()==5 && r.can_choose(4) && !r.can_choose(5));
    r.choose(r.id(),ballot,Player::a,4);
    r.choose(r.id(),ballot,Player::b,3);
    assert(r.revote() && r.ballot()==ballot+1 && bag.coins==5);
    for (unsigned i=0;i<3;++i) assert(shop.shop[i].item==before[i].item);
    vote(r,4);
    vote(twin,4);
    assert(r.decision()==Decision::shop && r.ballot()==ballot+2 && !r.revote());
    assert(!r.can_choose(4) && !shop.receipt && bag.coins==4 && bag.earned==5);
    vote(r,4);
    assert(r.ballot()==ballot+2 && bag.coins==4);
    std::set<Good> goods;
    for (unsigned i=0;i<3;++i) {
        const auto offer=shop.shop[i], other=twin.journey().markets[1].shop[i];
        assert(offer.item==other.item && offer.price==other.price);
        assert(goods.insert(offer.item).second && offer.price && !bag.has(offer.item));
        for (auto old:before) assert(old.item!=offer.item);
    }
    // Dispute just the visit flag, preserving the exact wallet and offers.
    DecisionExchange sender,peer;
    Packet packet;
    assert(sender.tick(r,0,Market::save,[&](const Packet& p){packet=p; return true;}));
    constexpr unsigned first_shop=45; // 44 bytes before the path history, then index 1.
    assert(packet.size()==115 && packet[first_shop]==(1u | 1u<<5));
    packet[first_shop]^=1u<<5;
    assert(peer.receive(packet,r));
    assert(!peer.tick(r,1,Market::save,[](const Packet&){return true;}));
    assert(!shop.receipt && r.decision()==Decision::shop && bag.coins==4);
    vote(r,Market::save);
    assert(r.decision()==Decision::none && shop.receipt==4 && bag.coins==4);
    portal(r); clear(r); portal(r); clear(r); vote(r,0);
    assert(r.can_choose(4));
}

static void altars() {
    std::set<Good> forged;
    static_assert(unsigned(Good::momentum)==16 && unsigned(Good::soul_tax)==23);
    for (unsigned length:{7,13,25}) for (unsigned seed=0;seed<80;++seed) {
        Run r(config(seed,length));
        std::set<Good> dark, fresh;
        for (unsigned n=1;n<length;n+=2) {
            const auto& m=r.journey().markets[n];
            if (m.relic_forge()) {
                assert(std::string_view(m.event_name())=="Relic Forge");
                for (auto offer:m.event) {
                    assert(!offer.price && offer.item>=Good::momentum && offer.item<=Good::phoenix);
                    forged.insert(offer.item);
                }
            }
            if (m.altar()) {
                assert(std::string_view(m.event_name())=="Cursed Altar");
                assert(!m.event[0].price && !m.event[1].price && !cursed(m.event[1].item));
                assert(dark.insert(m.event[0].item).second);
            }
            for (auto o:m.shop) if (o.item>=Good::momentum && o.item<=Good::phoenix)
                fresh.insert(o.item);
        }
        assert(dark.size()==length/6 && fresh.size()==length/6);
    }
    assert(forged.size()==4);
    for (auto item:curses) {
        unsigned seed=0;
        while (seed<1000 && Run(config(seed)).journey().markets[1].event[0].item!=item) ++seed;
        assert(seed<1000);
        Run a(config(seed));
        clear(a);
        const auto coins=a.journey().inventory.coins, hearts=a.hearts();
        vote(a,1); vote(a,0);
        const auto& bag=a.journey().inventory;
        assert(bag.has(item) && bag.coins==coins+6*(item==Good::greed_pact));
        assert(a.hearts()==hearts+2*(item==Good::soul_tax));
        portal(a); clear(a); portal(a); clear(a);
        auto b=a;
        DecisionExchange left,right;
        Packet p,q;
        auto send=[&](const Packet& data){q=data; return true;};
        assert(left.tick(a,0,0,[&](const Packet& data){p=data; return true;}));
        assert(p.size()==115 && p[75]==1u<<(unsigned(item)-16) && !p[76]);
        for (unsigned offset:{75,76}) {
            auto bad=p;
            bad[offset]^=1;
            DecisionExchange peer;
            assert(peer.receive(bad,b) && !peer.tick(b,1,0,send));
            assert(b.decision()==Decision::fork);
        }
        assert(right.receive(p,b) && right.tick(b,1,0,send));
        assert(left.receive(q,a) && left.tick(a,0,-1,send));
        assert(a.decision()==Decision::shop && b.decision()==Decision::shop);
    }
}

// Follow actual seeded offers through two unanimous votes, then test the next win.
static Run pair_build(Good first,Good second) {
    for (unsigned seed=0;seed<10000;++seed) {
        Run r(config(seed,13));
        for (auto item:{first,second}) {
            clear(r,0,0);
            const auto& m=r.journey().markets[r.number()];
            if (m.event[0].item==item || m.event[1].item==item) {
                vote(r,1); vote(r,m.event[0].item==item ? 0 : 1);
            } else {
                vote(r,0);
                for (unsigned i=0;i<m.shop.size();++i)
                    if (m.shop[i].item==item && r.can_choose(i)) vote(r,i);
            }
            if (!r.journey().inventory.has(item)) break;
            portal(r);
            if (item==second) return r;
            clear(r,0,0); portal(r);
        }
    }
    throw std::logic_error("Missing seeded build");
}

// Buy each pair in one real Run, including any forge or altar needed for it.
static void solo_synergies() {
    constexpr Good pairs[][2]={
        {Good::glass,Good::titan}, {Good::berserk,Good::wind}, {Good::berserk,Good::leech},
        {Good::tea,Good::spirit}, {Good::purse,Good::bounty}, {Good::anchor,Good::titan},
        {Good::blood_oath,Good::leech}, {Good::fragile_crown,Good::charm}, {Good::momentum,Good::spark}
    };
    for (unsigned index=0;index<std::size(pairs);++index) {
        bool unlocked=false;
        for (unsigned seed=0;seed<128 && !unlocked;++seed) {
            auto c=config(seed,25);
            c.solo_format=SoloFormat::one_v_one;
            Run r(c);
            while (r.phase()==Phase::fight) {
                clear(r,90,{});
                if (r.phase()==Phase::victory) break;
                if (r.decision()==Decision::fork) {
                    const auto& m=r.journey().markets[r.number()];
                    const auto wanted=[&](Good g) { return g==pairs[index][0] || g==pairs[index][1]; };
                    const bool gift=wanted(m.event[0].item) || wanted(m.event[1].item);
                    vote(r,gift);
                    unsigned choice=Market::save;
                    for (unsigned i=0;i<(gift?2u:3u);++i)
                        if (wanted(m.offer(!gift,i).item) && r.can_choose(i)) choice=i;
                    vote(r,choice);
                    assert(r.decision()==Decision::none);
                }
                portal(r);
                if (!r.journey().inventory.synergies()[index].unlocked) continue;
                unlocked=true;
                clear(r,90,{});
                if (index==1) assert(r.damage(Player::a)==65);
                if (index==3) assert(r.damage(Player::a)==55);
                break;
            }
        }
        assert(unlocked);
    }
}

int main() {
    solo_synergies();
    {
        Inventory pool;
        auto inspect=[&](Offer o) {
            assert(o.item!=Good::bond && o.item!=Good::bell && o.item!=Good::phoenix);
            if (upgrade(o.item)) pool.owned|=1u<<unsigned(o.item);
        };
        for (unsigned seed=0;seed<100;++seed) {
            Classic c{25,Difficulty::easy,seed};
            c.mode=Mode::roguelike;
            c.solo_format=SoloFormat::outnumbered;
            Run r(c);
            for (const auto& m:r.journey().markets) {
                for (auto o:m.shop) inspect(o);
                for (auto o:m.event) inspect(o);
                if (m.forge()) assert(m.event[1].item==Good::wind);
            }
            r.finish(r.id(),{Player::a,90},{Player::b,{}});
            r.choose(r.id(),r.ballot(),Player::a,0);
            r.choose(r.id(),r.ballot(),Player::a,Market::reroll);
            assert(r.journey().markets[1].rerolled);
            for (auto o:r.journey().markets[1].shop) inspect(o);
        }
        for (auto synergy:pool.synergies()) assert(synergy.unlocked);
        Inventory bag;
        for (auto item:{Good::wind,Good::spirit}) bag.owned|=1u<<unsigned(item);
        assert(bag.solo_heal(79)==15 && bag.solo_heal(80)==40 && bag.solo_heal(100)==25);
        bag.owned|=1u<<unsigned(Good::tea);
        assert(bag.solo_heal(99)==50);
    }
    altars();
    auto greed=pair_build(Good::tea,Good::greed_pact);
    clear(greed,90,90);
    assert(greed.damage(Player::a)==85 && greed.damage(Player::b)==85);
    // Greed Pact halves combined passive recovery once rather than double-truncating Charm.
    {
        bool checked=false;
        for (unsigned seed=1; seed<200 && !checked; ++seed) {
            auto c=config(seed); c.length=25; c.goals=Goals::off;
            Run r(c);
            while (r.phase()!=Phase::victory) {
                clear(r,90,90);
                if (r.phase()==Phase::victory) break;
                const auto& bag=r.journey().inventory;
                if (bag.has(Good::greed_pact) && bag.has(Good::leech) && bag.has(Good::charm) &&
                    !bag.has(Good::tea) && !bag.has(Good::spirit) && (bag.last_charm % 2 == 1)) {
                    const auto& stop=r.itinerary()[r.number()-1];
                    const unsigned fang=fang_heal+(stop.captain || r.number()==r.size() ? boss_heal : 0u);
                    // Odd Vampire Fang (15 or 25) + odd Charm (5 or 15) sums to even -> halved once.
                    const unsigned expected=90-(fang+bag.last_charm)/2;
                    assert(r.damage(Player::a)==expected && r.damage(Player::b)==expected);
                    checked=true;
                    break;
                }
                if (r.decision()==Decision::fork) {
                    const auto& m=r.journey().markets[r.number()];
                    int ev=-1;
                    for (int i=0;i<2;++i)
                        if ((m.event[i].item==Good::charm && !bag.has(Good::charm)) ||
                            (m.event[i].item==Good::greed_pact && !bag.has(Good::greed_pact)) ||
                            (m.event[i].item==Good::leech && !bag.has(Good::leech)))
                            ev=i;
                    vote(r,ev>=0 ? 1 : 0);
                    if (ev>=0) vote(r,unsigned(ev));
                    else {
                        auto find_leech=[&]() -> unsigned {
                            for (unsigned i=0;i<Market::offers;++i)
                                if (r.journey().markets[r.number()].shop[i].item==Good::leech && r.can_choose(i))
                                    return i;
                            return Market::save;
                        };
                        unsigned pick=find_leech();
                        if (pick==Market::save && !bag.has(Good::leech) && r.can_choose(Market::reroll)) {
                            vote(r,Market::reroll);
                            pick=find_leech();
                        }
                        if (pick==Market::save && (bag.has(Good::leech) || bag.coins>=6) && bag.coins>=3) {
                            for (unsigned i=0;i<Market::offers;++i) {
                                const auto item=r.journey().markets[r.number()].shop[i].item;
                                if (item!=Good::tea && item!=Good::spirit && item!=Good::purse &&
                                    item!=Good::bounty && item!=Good::fragile_crown && item!=Good::scavenger &&
                                    item!=Good::blood_oath && item!=Good::berserk && r.can_choose(i)) {
                                    pick=i; break;
                                }
                            }
                            if (pick==Market::save && r.can_choose(Market::reroll))
                                vote(r,Market::reroll);
                        }
                        vote(r,pick);
                    }
                }
                portal(r);
            }
        }
        assert(checked);
    }
    auto pact=pair_build(Good::leech,Good::blood_oath);
    clear(pact,90,90);
    assert(pact.itinerary()[3].captain);
    assert(pact.damage(Player::a)==55 && pact.damage(Player::b)==55);
    // Solo Second Wind (80%+) and Fighting Spirit (<100%) evaluate normalized finish damage
    // after Blitz / Blood Oath opening bonuses are stripped.
    {
        Inventory bag;
        bag.owned=(1u<<unsigned(Good::wind))|(1u<<unsigned(Good::spirit))|(1u<<unsigned(Good::blood_oath));
        const auto norm90=after_heal(90,team_opening(bag,Twist::none,0)); // 65%
        assert(norm90==65 && bag.solo_heal(norm90)==spirit_heal);
        const auto norm110=after_heal(110,team_opening(bag,Twist::none,0)); // 85%
        assert(norm110==85 && bag.solo_heal(norm110)==25+spirit_heal);
        const auto blitz145=after_heal(145,team_opening(bag,Twist::blitz,0)); // 60%
        assert(blitz145==60 && bag.solo_heal(blitz145)==spirit_heal);
    }
    for (auto item:{Good::wind,Good::bell}) {
        auto rescue=pair_build(item,Good::phoenix);
        clear(rescue,90,{});
        const unsigned bell=item==Good::bell ? 25 : 0;
        assert(rescue.damage(Player::a)==70-bell && rescue.damage(Player::b)==50-bell);
    }
    new_upgrades();
    crest_shop();
    reroll_shop();
    combat_evidence();
    combat_markets();
    auto c=config();
    assert(Classic::parse(c.settings()).mode==Mode::roguelike);
    forge_and_bounty();
    forged_stacks();
    charm_low_balance();
    meal_previews();
    market();
    early_purchase();
    forge_exchange();
    last_shop();
    save_for_later();
    event();
    bond_and_undo();
    passive_effects();
    stacked_recovery();
    seed_blooms();
    goals_use_pre_recovery_damage();
    route_economy();
    std::cout<<"Roguelike purchases, events, limited funds and continue passed\n";
}

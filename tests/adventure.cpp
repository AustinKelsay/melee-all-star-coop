#include "pair.hpp"
#include <algorithm>
#include <cassert>
#include <iostream>
#include <set>
using namespace campaign;
using P=Player;

static void confirm(Run& run, Choice c=Choice::save) {
    const auto b=run.ballot();
    for (auto p : {P::a,P::b}) run.confirm(run.id(),b,p,c);
}
static void choose(Run& run, unsigned pick) {
    const auto b=run.ballot();
    for (auto p : {P::b,P::a}) run.choose(run.id(),b,p,pick);
}
static void win(Run& run) {
    run.finish(run.id(),{P::a,60},{P::b,11},900,Credit{3,{1,1},2,30});
}
static void loss(Run& run) {
    run.finish(run.id(),{P::a,{}},{P::b,{}});
}
static void play(Classic c) {
    static_assert(refuge_seat(51,51)==0 && refuge_seat(51,52)==1);
    Run run(c);
    auto copy=run;
    unsigned previous=0;
    for (unsigned i=1; i<=c.length; ++i) {
        assert(run.phase()==Phase::fight && run.number()==i);
        assert(run.upcoming().stage!=previous && run.upcoming().level<=9 && run.upcoming().level);
        assert(run.upcoming().opponents==copy.upcoming().opponents);
        assert(run.upcoming().stage==copy.upcoming().stage && run.challenge()==copy.challenge());
        previous=run.upcoming().stage;
        const auto opponents=run.upcoming().opponents;
        win(run);
        win(copy);
        assert(run.defeated(i-1)==opponents && run.review().rows.back().pair==opponents);
        if (i==c.length) break;
        if (i%2) {
            assert(run.decision()==Decision::fork && !run.carryover(Choice::save));
            const auto safe=run.upcoming(), trial=run.journey().alternative[i];
            assert(safe.opponents!=trial.opponents && safe.stage!=trial.stage);
            assert(trial.level>safe.level && trial.level<=9 && safe.challenge==Challenge::none);
            assert((trial.challenge==Challenge::none)==(c.goals==Goals::off));
            assert(bool(trial.theme)==bool(safe.theme));
            constexpr Path left[]={Path::spring,Path::cache,Path::shrine,Path::refuge};
            constexpr Path right[]={Path::trial,Path::captain,Path::gauntlet,Path::summit};
            const unsigned step=(i/2)%4;
            assert(safe.path==left[step] && trial.path==right[step]);
            assert(safe.captain==(c.lineup==Lineup::captains && milestone(i+1)));
            assert(trial.captain==(safe.captain || step==1 || step==2));
            assert(trial.level==safe.level+1 && trial.boosted);
            if (trial.path==Path::summit) {
                assert(trial.prize_on_win(true).recovery);
                assert(trial.prize_on_win(false).recovery==(c.goals==Goals::off));
            }
            assert(trial.stage!=previous && trial.stage!=run.itinerary()[i+1].stage);
            assert(trial.opponents[0]!=trial.opponents[1]);
            for (auto fighter:trial.enemies()) {
                for (auto pair:{safe.opponents,opponents,run.itinerary()[i+1].opponents})
                    assert(pair[0]!=fighter && pair[1]!=fighter);
            }
            const auto b=run.ballot();
            const auto hearts=run.hearts();
            const auto id=run.id();
            confirm(run); // no Heart decision before the fork
            choose(run,2);
            run.choose(id,b,P::a,0);
            run.choose(id,b,P::a,1);
            run.choose({id.run+1,id.encounter},b,P::b,0);
            assert(run.decision()==Decision::fork && run.damage(P::b)==11 && run.ballot()==b);
            run.choose(id,b,P::b,1);
            assert(run.revote() && run.ballot()==b+1 && run.hearts()==hearts && run.damage(P::a)==60);
            run.choose(id,b,P::a,1);
            unsigned road=(c.seed+i/2)%2;
            choose(run,road);
            choose(copy,road);
            assert(run.decision()==Decision::none && !run.revote());
            assert(run.upcoming().opponents==(road ? trial : safe).opponents);
            const bool cache=!road && step==1;
            const unsigned damage=road || cache ? 60u : step>=2 ? 0u : 40u;
            assert(run.hearts()==hearts+unsigned(cache));
            assert(run.damage(P::a)==damage && run.damage(P::b)==(road || cache || step==3 ? 11u : 0u));
            assert(run.journey().choice[i]==road+1);
            run.choose(id,run.ballot(),P::a,0);
            run.choose(id,run.ballot(),P::b,0);
            assert(run.damage(P::a)==damage);
            assert(run.hearts()==hearts+unsigned(cache));
        } else assert(run.decision()==Decision::none);
        const auto supply=run.hearts();
        assert(!run.review().rows.back().hearts_offered);
        confirm(run);
        confirm(copy);
        assert(run.review().rows.back().hearts_offered==supply);
        assert(copy.review().rows.back().hearts_offered==supply);
    }
    assert(run.phase()==Phase::victory && run.cleared()==c.length);
    assert(run.upcoming().finale==c.finale && run.upcoming().stage==32);
    run.restart();
    assert(run.mode()==Mode::adventure && run.number()==1 && !run.journey().choice[1]);
}
// A team should never draw the same opponent on two nearby forks.
// On short shuffled routes there is space to keep every option distinct.
static void variety(Classic c) {
    for (unsigned length : {7,13,25})
        for (unsigned seed=0; seed<250; ++seed) {
            c.length=length;
            c.seed=seed;
            Run run(c);
            auto settings=c;
            settings.goals=Goals::off;
            Run without_goals(settings);
            std::set<unsigned> roster;
            for(unsigned index=0; index<c.length; ++index) {
                std::set<unsigned> pool;
                for(const auto& f:{run.itinerary()[index],run.journey().alternative[index]}) {
                    if (!f.stage) continue;
                    for (auto id:f.enemies()) {
                        assert(pool.insert(id).second);
                        if (length==7) assert(roster.insert(id).second);
                    }
                }
                if (run.journey().fork(index+1)) {
                    const auto& alt=run.journey().alternative[index];
                    const auto& off=without_goals.journey().alternative[index];
                    assert(alt.opponents==off.opponents && alt.stage==off.stage);
                    if (index<2) continue;
                    // The original deck resets after fight 13. The new
                    // alternate must still avoid both prior possibilities.
                    for(const auto& prev:{run.itinerary()[index-2],run.journey().alternative[index-2]})
                        for(auto id:prev.enemies())
                            assert(alt.opponents[0]!=id && alt.opponents[1]!=id);
                }
            }
        }
}

static void branch_goals() {
    auto family=[](Challenge c) { return c==Challenge::guard_b ? Challenge::guard_a : c; };
    for (unsigned seed=0;seed<180;++seed)
        for (unsigned length:{7,13,25})
            for (auto mode:{Mode::adventure,Mode::roguelike})
                for (auto goals:{Goals::classic,Goals::teamwork,Goals::doubles,Goals::off}) {
                    Classic c{length,Difficulty(seed%4),seed};
                    c.mode=mode;
                    c.lineup=seed%2 ? Lineup::themed : Lineup::shuffle;
                    c.goals=goals;
                    const Run r(c);
                    std::set<Challenge> seen;
                    Challenge last=Challenge::none;
                    const unsigned cycle=goals==Goals::doubles ? 4 : 5;
                    for (unsigned i=1;i<length;i+=2) {
                        const auto g=family(r.journey().alternative[i].challenge);
                        if (goals==Goals::off) { assert(g==Challenge::none); continue; }
                        assert(g!=Challenge::none && g!=last);
                        if (seen.size()==cycle) seen.clear();
                        assert(seen.insert(g).second);
                        // The same goal should not also be on an adjacent fixed fight.
                        for (auto k:{i-1,i+1}) assert(g!=family(r.itinerary()[k].challenge));
                        last=g;
                    }
                }
}

static void stay_close() {
    auto c=Classic::parse("7-easy-33811-curated-competitive-off-shuffle-classic-elite-adventure");
    Run r(c);
    for (unsigned n=1;n<6;++n) {
        win(r);
        if (r.decision()==Decision::fork) choose(r,1);
        confirm(r);
    }
    assert(r.challenge()==Challenge::close);
    assert(r.upcoming().captain && r.upcoming().prize_on_win(false).hearts==2);
    const auto description=describe(r.challenge());
    assert(std::string_view(description.title)=="Stay Close");
    assert(description.second.find("15")!=std::string::npos);
    // Compare new damage, even if carryover differs or was reduced.
    assert(r.damage(P::a)==60 && r.damage(P::b)==11);
    const auto a=Finish{P::a,70};
    assert(r.meets_goal(a,{P::b,36},600));
    assert(r.meets_goal({P::b,36},a,600));
    assert(!r.meets_goal(a,{P::b,37},600));
    assert(!r.meets_goal({P::a,{}},{P::b,11},600));
    assert(!r.meets_goal(a,{P::b,{}},600));
    assert(r.meets_goal({P::a,0},{P::b,26},600));
    auto recoverable=r.goal_progress(a,{P::b,37},600);
    assert(recoverable.pending && !recoverable.on_target && recoverable.detail.find("16")!=std::string::npos);
    const auto hearts=r.hearts();
    auto miss=r;
    miss.finish(miss.id(),a,{P::b,37},600);
    assert(miss.rewarded() && miss.hearts()==hearts+2);
    assert(!miss.review().rows.back().bonus && miss.review().rows.back().prize.hearts==2);
    assert(miss.damage(P::a)==70 && miss.damage(P::b)==37);
    r.finish(r.id(),a,{P::b,36},600);
    assert(r.rewarded() && r.hearts()==hearts+3 && r.review().rows.back().bonus);
    assert(r.damage(P::a)==70 && r.damage(P::b)==36);
}

static void paths(Classic c) {
    for (auto goals : {Goals::off,Goals::classic}) {
        c.goals=goals;
        Run first(c);
        first.enable_survival();
        for (unsigned n=1;n<=3;++n) {
            win(first);
            if (n==2) confirm(first);
            if (n==1) { choose(first,0); confirm(first); }
        }
        const auto stock=first.hearts(), count=first.goals_met();
        assert(first.upcoming().path==Path::cache);
        auto safe=first;
        const auto id=safe.id();
        const auto b=safe.ballot();
        safe.choose(id,b,P::a,0);
        assert(safe.hearts()==stock);
        safe.choose(id,b,P::b,1);
        assert(safe.revote() && safe.hearts()==stock);
        choose(safe,0);
        assert(safe.damage(P::a)==60 && safe.hearts()==stock+1);
        safe.choose(id,b,P::b,0);
        assert(safe.carryover(Choice::heal_a)->hearts==stock);
        confirm(safe,Choice::heal_a);
        assert(safe.damage(P::a)==0 && safe.damage(P::b)==11);
        loss(safe);
        safe.resume();
        assert(safe.hearts()==stock && !safe.upcoming().captain);
        win(safe);
        assert(!safe.rewarded() && safe.hearts()==stock);
        choose(first,1);
        assert(first.upcoming().path==Path::captain && first.upcoming().captain);
        assert(first.hearts()==stock && first.damage(P::a)==60);
        confirm(first);
        auto no_goal=first;
        assert((goals==Goals::off)==(no_goal.challenge()==Challenge::none));
        no_goal.finish(no_goal.id(),{P::b,{}},{P::a,90},5000);
        assert(no_goal.rewarded() && no_goal.hearts()==stock+(goals==Goals::off?2u:1u));
        assert(no_goal.goals_met()==count && !no_goal.review().rows.back().bonus);
        const auto fight=first.upcoming();
        const auto old=first.id();
        loss(first);
        assert(first.hearts()==stock && !first.rewarded());
        first.resume();
        first.finish(old,{P::b,22},{P::a,11},600);
        assert(first.phase()==Phase::fight && first.hearts()==stock);
        assert(first.upcoming().opponents==fight.opponents && first.upcoming().captain);
        win(first);
        assert(first.hearts()==stock+2 && first.review().rows.back().prize.hearts==2);
        assert(first.goals_met()==count+unsigned(goals!=Goals::off));
        win(first);
        assert(first.hearts()==stock+2 && first.review().rows.back().attempts==2);
    }

    c.goals=Goals::off;
    c.length=13;
    Run final(c);
    final.enable_survival();
    for (unsigned n=1;n<8;++n) {
        win(final);
        if (final.decision()==Decision::fork) choose(final,1);
        confirm(final);
    }
    assert(final.upcoming().path==Path::summit);
    const auto stock=final.hearts();
    final.finish(final.id(),{P::b,155},{P::a,{}});
    assert(final.objective()==Objective::missed && final.review().sweep_loss->fight==8);
    assert(final.rewarded() && final.review().rows.back().prize.recovery);
    assert(!final.damage(P::a) && !final.damage(P::b) && final.hearts()==stock);
    confirm(final);
    assert(final.number()==9 && !final.damage(P::a) && !final.damage(P::b));
    while (final.phase()==Phase::fight) {
        win(final);
        if (final.decision()==Decision::fork) choose(final,0);
        if (final.phase()==Phase::rest) confirm(final);
    }
    assert(final.phase()==Phase::victory);
    final.restart();
    assert(final.number()==1 && final.review().rows.empty() && !final.journey().choice[3]);
}

static void double_stakes(Classic c) {
    c.special=SpecialFreq::frequent;
    c.twist_mask=all_twists;
    c.friendly_fire=false;
    c.goals=Goals::off;
    Run run(c);
    run.enable_survival();
    for (unsigned n=1;n<5;++n) {
        win(run);
        if (run.decision()==Decision::fork) choose(run,0);
        confirm(run);
    }
    run.finish(run.id(),{P::a,172},{P::b,{}});
    const auto hearts=run.hearts();
    assert(run.damage(P::a)==172 && run.damage(P::b)==100);
    auto safe=run;
    safe.choose(safe.id(),safe.ballot(),P::a,0);
    assert(safe.damage(P::a)==172 && safe.damage(P::b)==100);
    safe.choose(safe.id(),safe.ballot(),P::b,0);
    assert(safe.upcoming().path==Path::shrine && safe.hearts()==hearts);
    assert(!safe.damage(P::a) && !safe.damage(P::b) && safe.objective()==Objective::missed);
    confirm(safe);
    assert(!safe.damage(P::a) && !safe.damage(P::b));

    static_assert(sizeof(DecisionExchange)<128);
    DecisionExchange x,y;
    Packet a,b;
    auto peer=run;
    assert(x.tick(run,0,1,[&](const Packet& p){a=p; return true;}));
    assert(a.size()==98 && a.size()<128 && y.receive(a,peer));
    assert(y.tick(peer,1,1,[&](const Packet& p){b=p; return true;}));
    assert(b.size()<128 && x.receive(b,run));
    assert(x.tick(run,0,1,[](const Packet&){return false;}));
    for (auto* r:{&run,&peer}) {
        const auto& f=r->upcoming();
        assert(f.path==Path::gauntlet && f.captain && f.level==safe.upcoming().level+1);
        assert(f.stocks(f.opponents[0])==2 && f.stocks(f.opponents[1])==1);
        assert(r->damage(P::a)==172 && r->damage(P::b)==100 && r->hearts()==hearts);
        confirm(*r);
        loss(*r);
        assert(r->hearts()==hearts && r->can_continue());
        r->resume();
        win(*r);
        win(*r);
        assert(r->hearts()==hearts+3 && r->review().rows.back().prize.hearts==3);
        assert(r->damage(P::a)==60 && r->damage(P::b)==11);
    }
}

static void rare_stops() {
    auto c=Classic::parse("7-easy-33811-curated-vanilla-curated-themed-teamwork-boss-roguelike");
    const Run featured(c);
    const auto& m=featured.journey().markets[3];
    assert(std::string_view(m.event_name())=="Star Forge");
    assert(std::string_view(describe(m.event[0].item).name)=="Coin Charm");
    assert(std::string_view(describe(m.event[1].item).name)=="Rescue Bell");
    assert(!m.event[0].price && !m.event[1].price);
    for (unsigned length:{7,13,25}) {
        c.length=length;
        unsigned seen=0;
        std::set<unsigned> locations;
        for (unsigned seed=0;seed<500;++seed) {
            c.seed=seed;
            Run run(c);
            auto other=c;
            other.goals=Goals::off;
            other.lineup=Lineup::captains;
            other.stages=StagePool::home;
            other.difficulty=Difficulty::very_hard;
            const Run copy(other);
            unsigned count=0;
            for (unsigned n=2;n<length;n+=2) {
                const auto& a=run.journey().markets[n-1];
                const auto& b=copy.journey().markets[n-1];
                assert(a.event[0].item==b.event[0].item && a.event[1].item==b.event[1].item);
                const auto& event=run.journey().alternative[n-1];
                assert(event.captain==(n%6==4));
                assert(!run.itinerary()[n-1].captain);
                assert(copy.journey().alternative[n-1].captain==(n%6==4 || n%6==0));
                if (std::string_view(a.event_name())!="Star Forge") continue;
                ++count;
                locations.insert(n);
                assert(n+2<length && a.event[0].item==m.event[0].item && a.event[1].item==m.event[1].item);
                assert(!a.event[0].price && !a.event[1].price);
            }
            assert(count<=1);
            seen+=count;
        }
        assert(seen>180 && seen<320);
        assert(locations.size()==length/2-1);
    }
}

static void couch_ready(Classic config) {
    Run run(config);
    win(run);
    // Both orders matter if B and the teammate's A land on one frame.
    for (unsigned ready:{0u,1u}) {
        Panel menu;
        menu.enter(Screen::decision,run.ballot());
        const auto other=1-ready;
        Pads input{};
        input[ready].confirm=true;
        menu.update(input,true,&run);  // held into this fork
        assert(!menu.locked[ready]);
        menu.update({},true,&run);
        input[ready].right=true;
        menu.update(input,true,&run);
        assert(menu.selection[ready]==1 && menu.locked[ready]);
        menu.update({},true,&run);
        input={};
        input[ready].back=input[ready].left=input[other].confirm=true;
        menu.update(input,true,&run);
        assert(!menu.locked[ready] && menu.locked[other]);
        assert(menu.selection[ready]==1 && menu.selection[other]==0);
        menu.update(input,true,&run);  // a withdrawal doesn't also move the cursor
        assert(!menu.locked[ready] && menu.selection[ready]==1);
        menu.update({},true,&run);
        input={};
        input[ready].left=input[ready].confirm=true;
        menu.update(input,true,&run);
        assert(menu.both() && !menu.selection[0] && !menu.selection[1]);
        menu.update({},true,&run);
        input={};
        input[other].back=true;
        menu.update(input,true,&run);
        assert(menu.both());  // both players have already committed
        menu.enter(Screen::decision,run.ballot()+1);
        input[ready].confirm=true;
        menu.update(input,true,&run);
        assert(!menu.locked[0] && !menu.locked[1]);
        assert(run.decision()==Decision::fork && run.ballot()==1);
    }
}

static void ballots(Classic config) {
    Run a(config), b(config);
    win(a);
    Panel p,q;
    p.enter(Screen::decision,a.ballot());
    p.update_solo({false,true,true},false,&a);
    assert(!p.both() && !p.selection[0]); // held during the previous game
    p.update_solo({},false,&a);
    p.update_solo({false,true,true},false,&a);
    assert(p.both() && p.selection[0]==1 && p.selection[1]==1);
    p.update({{{true,false,false,true},{}}},false,&a);
    assert(p.both() && p.selection[0]==1);
    PeerMenu preview;
    q.enter(Screen::decision,a.ballot());
    assert(preview.receive(describe(p,0,a.id().run,true),1));
    assert(preview.apply(q,1,a.id().run) && q.selection[0]==1 && q.locked[0] && !q.locked[1]);
    DecisionExchange x,y;
    Packet left,right;
    auto send_left=[&](const Packet& msg){ left=msg; return true; };
    auto send_right=[&](const Packet& msg){ right=msg; return true; };
    auto stuck=[](const Packet&){return false;};
    assert(x.tick(a,0,1,stuck) && a.ballot()==1);
    assert(x.tick(a,0,1,send_left) && a.ballot()==1 && left.size()<128);
    assert(y.receive(left,b)); // in transit while local confirmation is pending
    win(b);
    assert(y.receive(left,b) && y.tick(b,1,0,send_right));
    assert(b.revote() && b.ballot()==2 && b.damage(P::a)==60);
    assert(x.receive(right,a) && x.tick(a,0,0,send_left)); // first lock is immutable
    assert(a.revote() && a.ballot()==2);
    assert(y.receive(left,b)); // stale duplicate
    assert(y.tick(b,1,0,send_right) && b.decision()==Decision::fork);
    assert(x.receive(right,a) && x.tick(a,0,0,send_left));
    assert(y.receive(left,b) && y.tick(b,1,0,send_right));
    assert(a.damage(P::a)==40 && b.damage(P::a)==40 && a.ballot()==3 && b.ballot()==3);
    assert(a.decision()==Decision::none && b.decision()==Decision::none);

    // Stale, malformed or conflicting evidence cannot move the team.
    Run old(config);
    win(old);
    DecisionExchange first,second;
    assert(first.tick(old,1,0,send_right));
    Packet broken=right;
    broken.pop_back();
    assert(second.receive(broken,old));
    assert(!second.tick(old,0,0,send_left) && old.decision()==Decision::fork);
    second={};
    assert(second.receive(right,old));
    right.back()^=1;
    assert(second.receive(right,old));
    assert(!second.tick(old,0,0,send_left) && old.damage(P::a)==60);
    second={};
    assert(second.receive(right,old));
    assert(!second.tick(old,0,0,send_left) && old.ballot()==1);
}

int main() {
    for (unsigned side:{0u,1u}) {
        Classic c{13,Difficulty::normal,42};
        c.mode=Mode::adventure;
        c.goals=Goals::off;
        c.solo_format=SoloFormat::outnumbered;
        Run r(c);
        for (unsigned i=1;i<=8;++i) {
            auto hearts=r.hearts();
            r.finish(r.id(),{P::a,80},{P::b,{}});
            if (r.decision()==Decision::fork) r.choose(r.id(),r.ballot(),P::a,side);
            if (side) {
                assert(r.hearts()==hearts+(i==2?1:i==4?2:i==6?3:0));
                assert(r.damage(P::a)==(i==8?0u:80u));
            } else {
                assert(r.damage(P::a)==(i==1?60u:i==5 || i==7?0u:80u));
                assert(r.hearts()==hearts+(i==3));
            }
            assert(!r.damage(P::b));
            r.confirm(r.id(),r.ballot(),P::a,Choice::save);
        }
    }
    const std::string spec="7-easy-33811-curated-competitive-off-shuffle-classic-elite-adventure";
    auto c=Classic::parse(spec);
    assert(c.settings()==spec && c.mode==Mode::adventure);
    try { (void)Run::single_fight(c,2); assert(false); } catch(const std::invalid_argument&) {}
    for(unsigned seed=0;seed<200;++seed)
        for(unsigned length:{7,13,25})
            play({length,Difficulty(seed%4),seed,StagePool(seed%3),AIStyle(seed%3),Items(seed%3),
                  Lineup(seed%3),Goals(seed/2%4),Finale(seed/3%3),Mode::adventure});
    branch_goals();
    stay_close();
    rare_stops();
    paths(c);
    double_stakes(c);
    couch_ready(c);
    ballots(c);
    variety(c);
    c.goals=Goals::off;
    Run run(c);
    win(run);
    choose(run,1);
    confirm(run);
    auto next=run.upcoming();
    auto stock=run.hearts();
    loss(run);
    assert(run.can_continue() && run.hearts()==stock);
    run.resume();
    assert(run.upcoming().opponents==next.opponents && run.decision()==Decision::none);
    const auto attempt=run.id();
    win(run);
    assert(run.hearts()==stock+1 && run.goals_met()==0);
    run.finish(attempt,{P::a,0},{P::b,0});
    assert(run.hearts()==stock+1);
    confirm(run);
    win(run);
    run.disconnect(run.id());
    choose(run,0);
    assert(run.phase()==Phase::interrupted && run.damage(P::a)==60);
    std::cout<<"Adventure 600 seeded Runs, forks, split, continue and reset passed\n";
}

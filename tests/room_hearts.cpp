#include "portal.hpp"
#include "rest_hud.hpp"
#include "exit_prompt.hpp"
#include "goal_text.hpp"
#include "upgrade_text.hpp"
#include <cassert>
using namespace campaign;

template<class Sample> void check_chimes(unsigned rate) {
    using namespace room_audio;
    std::array<Sample,48000> buffer{};
    std::array<Sample,48000> previous{};
    for (auto cue : {offer,heal,undo,depart,target1,target2,target3,target4,target5,rush_clear}) {
        buffer.fill(0);
        play(cue);
        mix(buffer.data(),rate/4,100,rate);
        mix(buffer.data()+rate/2,rate/4,100,rate);
        assert(buffer!=previous);
        previous=buffer;
        float peak=0;
        for (unsigned i=0;i<rate;i+=2) {
            assert(buffer[i]==buffer[i+1]);
            peak=std::max(peak,std::abs(float(buffer[i])));
            if (i>rate*9/10) assert(!buffer[i]);
        }
        assert(peak>300 && peak<4200);
        buffer.fill(0);
        mix(buffer.data(),rate/2,100,rate);
        assert(std::all_of(buffer.begin(),buffer.end(),[](Sample v){return !v;}));
        play(cue);
        mix(buffer.data(),rate/2,0,rate);
        mix(buffer.data(),rate/2,100,rate);
        assert(std::all_of(buffer.begin(),buffer.end(),[](Sample v){return !v;}));
    }
}

static void rest_result() {
    using local_play::art::RestResult;
    local_play::View v;
    v.classic=Classic{7,Difficulty::easy,33811};
    v.classic->mode=Mode::adventure;
    v.encounter=1;
    v.challenge=Challenge::sprint;
    v.goal_result="9s / 60s";
    v.prize={1};
    const RestResult last(v);
    assert(last.source=="FIGHT 1 RESULT" && last.title=="Fast Friends" && last.outcome=="+1 HEART");
    assert(last.line()=="FIGHT 1 RESULT    /    Fast Friends    /    9s / 60s    /    +1 HEART");
    v.classic->mode=Mode::roguelike;
    v.journey.inventory.collect(1,true,0,true);
    auto shop=RestResult(v);
    assert(shop.outcome=="+1 HEART   +2 COINS");
    assert(local_play::art::result_line(v).find(shop.outcome)!=std::string::npos);
    assert(local_play::art::result_line(v,false)=="Fast Friends    /    9s / 60s    /    +1 HEART EARNED");
    v.upcoming.challenge=v.challenge;
    assert(local_play::art::bonus_line(v,v.upcoming).find(shop.outcome)!=std::string::npos);
    // A purchase changes the next preview, never the confirmed payout.
    v.journey.inventory.owned=1u<<unsigned(Good::bounty);
    assert(local_play::art::goal_coins_text(v)=="   +4 COINS");
    assert(RestResult(v).outcome==shop.outcome);
    v.journey.inventory.collect(2,true,0,true);
    assert(RestResult(v).outcome=="+1 HEART   +4 COINS");
    v.prize={};
    v.goal_result="P2 KO";
    assert(RestResult(v).line()=="FIGHT 1 RESULT    /    Fast Friends    /    P2 KO    /    BONUS MISSED");
    v.goal_result.clear();
    v.challenge=Challenge::none;
    assert(RestResult(v).line().empty());
    v.classic->mode=Mode::adventure;
    v.classic->goals=Goals::off;
    v.encounter=2;
    v.journey.choice[1]=2;
    v.itinerary[1].path=Path::trial;
    v.prize={1};
    assert(RestResult(v).line()=="FIGHT 2 RESULT    /    Trial cleared    /    +1 HEART");
    v.encounter=4;
    v.itinerary[3].path=Path::captain;
    v.journey.choice[3]=2;
    v.prize={2};
    assert(RestResult(v).line()=="FIGHT 4 RESULT    /    Captain cleared    /    +2 HEARTS");
    v.challenge=Challenge::together;
    v.goal_result="P2 KO";
    v.prize={1};
    const RestResult partial(v);
    // Preview either card even when the other is next. The Captain lineup
    // alone never pays a second Heart.
    auto f=v.upcoming;
    f.path=Path::captain;
    f.captain=true;
    f.challenge=Challenge::full_credit;
    using local_play::art::bonus_line;
    using local_play::art::offer_text;
    assert(bonus_line(v,f).find("both final KOs")!=std::string::npos);
    assert(offer_text(f)=="WIN +1 HEART    /    GOAL +1 MORE");
    assert(local_play::art::stock_reward(f)=="WIN +1 HEART");
    assert(local_play::art::goal_reward(f)=="GOAL +1 HEART");
    f.path=Path::plain;
    assert(offer_text(f)=="+1 HEART");
    assert(local_play::art::stock_reward(f).empty());
    f.path=Path::summit;
    assert(offer_text(f)=="GOAL REWARD    /    BOTH AT 0%");
    assert(bonus_line(v,f).find("HEART")==std::string::npos);
    f.challenge=Challenge::none;
    assert(offer_text(f)=="WIN    /    BOTH AT 0%");
    f.path=Path::captain;
    assert(offer_text(f)=="WIN    /    +2 HEARTS");
    assert(local_play::art::stock_reward(f)=="WIN +2 HEARTS");
    assert(partial.title=="Stand Together missed" && partial.outcome=="WIN +1 HEART");
    assert(local_play::art::result_line(v,false)=="Stand Together missed    /    P2 KO    /    WIN +1 HEART");
    v.challenge=Challenge::none;
    v.goal_result.clear();
    v.encounter=6;
    v.itinerary[5].path=Path::summit;
    v.journey.choice[5]=2;
    v.prize={0,true};
    assert(RestResult(v).line()=="FIGHT 6 RESULT    /    Summit cleared    /    BOTH AT 0%");
    // Final damage of 27% and 13% looks close, but P2 began at 13%.
    // Retain the measured gap from the report even after a heal.
    v.challenge=Challenge::close;
    v.prize={};
    v.goal_result="Gap 27% / 15%";
    assert(RestResult(v).line()=="FIGHT 6 RESULT    /    Stay Close    /    Gap 27% / 15%    /    BONUS MISSED");
    v.classic->mode=Mode::classic;
    v.encounter=23;
    v.prize={1};
    v.challenge=Challenge::together;
    v.goal_result="Both survived";
    assert(RestResult(v).line()=="FIGHT 23 RESULT    /    Stand Together    /    Both survived    /    +1 HEART");
}

static void forge_messages() {
    using namespace local_play::art;
    Inventory bag;
    Encounter fight{};
    fight.bounty=2;
    fight.captain=true;
    fight.challenge=Challenge::together;
    assert(stock_reward(fight)=="WIN +2 COINS");
    assert(forge_preview(Good::charm,bag,fight,4)=="WIN   15%    /    WITH GOAL   20%");
    fight.challenge=Challenge::none;
    assert(offer_text(fight)=="WIN +2 COINS");
    assert(forge_preview(Good::charm,bag,fight,4)=="NEXT WIN   15%");
    bag.owned=1u<<unsigned(Good::purse);
    assert(forge_preview(Good::charm,bag,fight,4)=="NEXT WIN   20%");
    assert(forge_preview(Good::bell,bag,fight,4)=="REVIVE   100% TO 75%");
    bag.owned|=1u<<unsigned(Good::wind);
    assert(forge_preview(Good::bell,bag,fight,4)=="SECOND WIND   60% TO 35%");
    assert(upgrade_label(Good::bell,bag)=="STAR FORGE");
    bag.owned|=1u<<unsigned(Good::bell);
    assert(upgrade_label(Good::bell,bag)=="REVIVE AT 35%");
    assert(upgrade_label(Good::wind,bag)=="WITH BELL   35%");
    bag.collect(4,false,2,false);
    assert(win_effects(bag)=="CAPTAIN +2 COINS    /    BELL -25%");
    bag={};
    bag.owned=1u<<unsigned(Good::charm);
    bag.collect(2,false,0,true);
    bag.deposit(4);
    assert(win_effects(bag)=="CHARM UP TO 5%");
    assert(upgrade_label(Good::charm,bag)=="20% AT THIS BALANCE");
    assert(upgrade_label(Good::bell,bag)=="STAR FORGE");
    assert(upgrades.size()==16);
}

// A path payment must never replace the evidence for a goal in the recap.
static void recap_goal() {
    using local_play::art::RecapGoal;
    Review::Fight row{4,{17,24},Challenge::together};
    Encounter fight{28,"Dream Land",{17,24}};
    fight.captain=true;
    fight.bounty=2;
    assert(RecapGoal(row,fight,true).team.empty());
    row.won=true;
    row.detail="P2 KO";
    const RecapGoal missed(row,fight,false);
    assert(missed.team=="CAPTAIN +2 COINS" && missed.detail=="P2 KO");
    assert(missed.label=="Stand Together    /    MISSED");
    fight.path=Path::captain;
    fight.bounty=0;
    row.prize={1};
    assert(RecapGoal(row,fight,false).team=="WIN +1 HEART");
    row.prize={2};
    row.bonus=true;
    row.detail="Both survived";
    assert(RecapGoal(row,fight,false).team=="+2 HEARTS");
    fight.path=Path::summit;
    row.theme="Secret Identity";
    row.prize={0,true};
    row.goal=Challenge::close;
    row.detail="Gap 15% / 15%";
    const RecapGoal summit(row,fight,false);
    assert(summit.team=="Secret Identity    /    BOTH AT 0%" && summit.detail==row.detail);
    assert(summit.label=="Stay Close    /    MET");
    fight.path=Path::plain;
    row.prize={1};
    assert(RecapGoal(row,fight,false).team==row.theme);
    row.goal=Challenge::none;
    row.won=false;
    row.prize={};
    row.theme=nullptr;
    fight.path=Path::cache;
    assert(RecapGoal(row,fight,true).team=="+1 HEART AT FORK");
}

static void target_feedback() {
    room_audio::TargetSound targets;
    const std::array<room_audio::Cue,3> silent{};
    assert(targets.update(0)==silent);
    float pitch=0;
    for (unsigned count=1;count<=5;++count) {
        auto [cue,other,clear]=targets.update(count,count==5);
        assert(cue && !other && targets.update(count,count==5)==silent);
        assert(room_audio::tones[cue].pitch[0]>pitch);
        pitch=room_audio::tones[cue].pitch[0];
        assert(clear==(count==5 ? room_audio::rush_clear : room_audio::none));
    }
    assert(targets.update(0)==silent && targets.update(1)[0]==room_audio::target1);
    const auto pair=targets.update(3);
    assert(pair[0]==room_audio::target3 && pair[1]==room_audio::target2 && !pair[2]);
    local_play::View view;
    assert(view.rush_label().empty());
    view.portal.rush=TargetRush{};
    auto& rush=*view.portal.rush;
    assert(view.rush_label().find("BREAK 5 TARGETS")!=std::string::npos);
    rush.start_frame=60;
    rush.frame=276;
    rush.broken=3;
    assert(view.rush_label().find("11.4s")!=std::string::npos);
    rush.frame=959;
    assert(view.rush_label().find("0.1s")!=std::string::npos);
    rush.expired=true;
    assert(view.rush_label()=="TARGET RUSH ENDED");
    rush.expired=false;
    rush.cleared=true;
    assert(view.rush_label().find("+1 SHARED HEART")!=std::string::npos);
}

int main() {
    target_feedback();
    forge_messages();
    rest_result();
    recap_goal();
    check_chimes<float>(48000);
    check_chimes<int16_t>(32000);
    Classic config{7,Difficulty::easy,17};
    config.goals=Goals::off;
    Run run(config);
    run.finish(run.id(),{Player::a,55},{Player::b,34});
    const auto id=run.id();
    const auto hearts=run.hearts();
    const auto ballot=run.ballot();
    Portal room;
    const auto saved=room.preview(run);
    assert(saved && saved->hearts==hearts && saved->damage[0]==55 && saved->damage[1]==34);
    auto press=[&](unsigned port, int f, float x, unsigned button) {
        room.observe(f,port,14,x,0,0);
        room.observe(f+1,port,14,x,0,button);
    };
    // The visible prompt must match who can actually press A, including
    // the shared spawn and a remote partner who can accept from anywhere.
    using local_play::art::HeartPrompt;
    room.holds[0].nearby=room.holds[1].nearby=Choice::heal_a;
    assert(HeartPrompt(room,0,-1,false,false).key=="F / J");
    assert(HeartPrompt(room,0,-1,true,true).key=="A");
    assert(HeartPrompt(room,1,-1,true,true).key.empty());
    room.votes[0]=Choice::heal_b;
    assert(HeartPrompt(room,1,-1,false,false).key=="J");
    assert(HeartPrompt(room,1,0,true,false).key.empty());
    assert(HeartPrompt(room,1,1,false,true).key=="A");
    assert(HeartPrompt(room,0,-1,true,true).key.empty());
    room={};
    room.solo=true;
    room.holds[0].nearby=Choice::heal_b;
    assert(HeartPrompt(room,1,-1,false,false).key=="F");
    room.track(2,1,-62,4);
    room.track(1,1,-18,0);
    assert(room.fighters[1].x==-62 && room.fighters[1].y==4);
    assert(room.votes[1]==Choice::save && room.holds[1].nearby==Choice::save);
    // Neither player has seen a proposal if they press on the same frame.
    for (unsigned first : {0u,1u}) {
        room={};
        room.observe(0,0,14,-66,0,0);
        room.observe(0,1,14,-18,0,0);
        room.observe(1,first,14,first ? -18 : -66,0,Portal::take);
        room.observe(1,1-first,14,first ? -66 : -18,0,Portal::take);
        assert(room.votes[0]==Choice::heal_a && room.votes[1]==Choice::heal_b);
    }
    room={};
    press(0,0,-66,256);
    assert(room.votes[0]==Choice::heal_a && room.votes[1]==Choice::save);
    assert(!room.preview(run));
    press(1,2,-12,256); // The other player can agree from anywhere.
    assert(room.agreed() && room.votes[1]==Choice::heal_a);
    const auto heal_a=room.preview(run);
    assert(heal_a && heal_a->damage[0]==0 && heal_a->damage[1]==34 && heal_a->hearts==hearts-1);
    assert(run.damage(Player::a)==55 && run.review().spent==0 && run.ballot()==ballot);
    assert(room.pickup_frame==3);
    // Native fighter damage may change while exploring Rest. The HUD should
    // still describe what the portal will carry into the next fight.
    coop_probe::RestHud saved_hud;
    Portal saving;
    saving.vote_frame=2;
    saved_hud.record(saving,run,2);
    assert(saved_hud.damage(2,Player::a)==55);
    assert(saved_hud.damage(2,Player::b)==34);
    // Record only confirmed votes. Re-simulating an older tick must show
    // that tick's damage, including an undo on the very next tick.
    coop_probe::RestHud hud;
    for (int f=3; f<=39; ++f) {
        auto phase=room;
        phase.vote_frame=f;
        hud.record(phase,run,f);
        assert(hud.damage(f,Player::b)==34);
        if (f==3) assert(hud.damage(f,Player::a)==55);
        if (f==21) assert(hud.damage(f,Player::a)==14);
    }
    assert(hud.damage(39,Player::a)==0);
    auto undone=room;
    undone.observe(40,1,14,-12,0,Portal::cancel);
    hud.record(undone,run,40);
    assert(hud.damage(40,Player::a)==55 && hud.damage(40,Player::b)==34);
    assert(hud.damage(39,Player::a)==0 && !hud.damage(41,Player::a));
    assert(!hud.damage(3,Player::a) && !hud.damage(-1,Player::a));
    press(1,4,-12,256);
    assert(room.treatment()==Choice::heal_a && room.pickup_frame==3);
    press(1,6,-12,512);
    assert(!room.preview(run));
    assert(!room.agreed() && room.votes[1]==Choice::save);
    assert(room.pickup_frame==-1);
    for(int f=8;f<40;++f) room.observe(f,1,40,-18,0,0);
    assert(room.votes[1]==Choice::heal_b && !room.agreed());
    assert(run.damage(Player::a)==55 && run.hearts()==hearts);
    assert(!room.leave(run,id,6));
    assert(run.revote() && run.phase()==Phase::rest && run.ballot()==ballot+1);
    assert(run.hearts()==hearts && run.damage(Player::a)==55 && run.damage(Player::b)==34);
    room={};
    press(0,42,-17,256);
    press(1,43,-17,256);
    assert(room.agreed() && room.votes[0]==Choice::heal_b);
    hud={};
    assert(!hud.damage(39,Player::a));
    room.vote_frame+=36;
    hud.record(room,run,room.vote_frame);
    assert(hud.damage(room.vote_frame,Player::a)==55 && hud.damage(room.vote_frame,Player::b)==0);
    const auto heal_b=room.preview(run);
    assert(heal_b && heal_b->damage[0]==55 && heal_b->damage[1]==0 && heal_b->hearts==hearts-1);
    assert(room.leave(run,id,6));
    assert(!room.preview(run) && run.hearts()==heal_b->hearts && run.review().spent==1);
    assert(run.hearts()+1==hearts && run.damage(Player::b)==0 && run.damage(Player::a)==55);
    assert(!room.leave(run,id,6));
    run.finish(run.id(),{Player::a,0},{Player::b,32});
    room.votes.fill(Choice::heal_a);
    const auto already_full=room.preview(run);
    assert(already_full && already_full->damage[0]==0 && already_full->damage[1]==32);
    assert(already_full->hearts+1==run.hearts() && run.review().spent==1);

    // A room with no supply still needs confirmed carryover in both HUD slots.
    // A stale prior vote must not animate a heal when no Heart can be spent.
    Run empty_run(config);
    for (int i=0;i<2;++i) {
        empty_run.finish(empty_run.id(),{Player::a,10},{Player::b,20});
        Portal spend;
        spend.votes.fill(Choice::heal_a);
        assert(spend.leave(empty_run,empty_run.id(),6));
    }
    empty_run.finish(empty_run.id(),{Player::a,81},{Player::b,115});
    assert(!empty_run.hearts());
    Portal empty_room;
    empty_room.votes.fill(Choice::heal_a);
    empty_room.pickup_frame=1;
    coop_probe::RestHud empty_hud;
    empty_hud.record(empty_room,empty_run,12);
    assert(empty_hud.damage(12,Player::a)==81 && empty_hud.damage(12,Player::b)==115);
    empty_hud.record(empty_room,empty_run,13);
    assert(empty_hud.damage(12,Player::a)==81 && empty_hud.damage(13,Player::b)==115);

    using local_play::art::ExitPrompt;
    room={};
    // On re-entry, the last room's heal must not play a confirm sound.
    local_play::art::HeartSound sound;
    assert(!sound.update(room));
    room.started=true;
    room.votes[0]=Choice::heal_b;
    assert(sound.update(room)==room_audio::offer);
    room.votes[1]=Choice::heal_b;
    assert(sound.update(room)==room_audio::heal && !sound.update(room));
    room.votes[1]=Choice::save;
    assert(sound.update(room)==room_audio::undo);
    room.votes[1]=Choice::heal_b;
    assert(sound.update(room)==room_audio::heal);
    // Loading may still carry the old votes until the next scene is set up.
    // A split exit must not produce a back sound when movement resumes.
    assert(!sound.update(room,true));
    room={};
    room.started=true;
    assert(!sound.update(room));
    room.votes[0]=Choice::heal_b;
    assert(sound.update(room)==room_audio::offer);
    room={};
    assert(!sound.update(room));
    room.started=true;
    assert(!sound.update(room));
    assert(room.approach()==0);
    room.track(1,1,22,1);
    assert(room.approach()==0);
    room.track(1,0,2,1);
    assert(room.approach()>0 && room.approach()<1);
    room.leader=1;
    assert(room.approach()==1);
    room.track(2,1,22,60);
    assert(room.approach()==0);
    room.leader=0;
    auto shared=[&]{ return ExitPrompt(room,2,-1,false,false); };
    assert(shared().status=="SAVE HEARTS" && shared().action.empty() && shared().undo.empty());
    assert(shared().leader=="P1");
    assert(shared().exit_label()=="P1 EXIT" && shared().warning().empty());
    room.votes={Choice::heal_b,Choice::save};
    assert(shared().warning()=="RESETS VOTES" && shared().status=="HEAL P2?");
    assert(shared().split && shared().action=="P2   J   AGREE" && shared().undo=="P1   G   UNDO");
    assert(ExitPrompt(room,2,0,false,false).action=="Wait for P2");
    const ExitPrompt guest(room,2,1,false,true);
    assert(guest.action=="A   AGREE" && guest.undo.empty());
    room.votes[1]=Choice::heal_a;
    assert(shared().status=="MATCH VOTES" && shared().action=="F / J   ONE AGREES");
    room.votes[1]=Choice::heal_b;
    assert(shared().status=="HEAL P2" && shared().action.empty());
    assert(shared().undo=="G / K   BOTH UNDO" && shared().warning().empty());
    // The balance already says zero. Show who can get the team moving
    // instead of repeating "NO HEARTS" alongside "0 HEARTS".
    for (int seat : {-1,0,1}) {
        const ExitPrompt drained(room,0,seat,false,true);
        assert(drained.status=="P1 TO PORTAL" && !drained.split);
        assert(drained.action.empty() && drained.undo.empty());
    }
    room.leader=1;
    const ExitPrompt empty(room,0,-1,true,true);
    assert(empty.leader=="P2" && !empty.split && empty.status=="P2 TO PORTAL");
    assert(empty.exit_label()=="P2 EXIT" && empty.warning().empty());
    assert(empty.action.empty() && empty.undo.empty());
    room.solo=true;
    const ExitPrompt solo(room,2,-1,true,false);
    assert(solo.undo=="B   UNDO" && solo.action.empty());
}

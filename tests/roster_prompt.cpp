#include "roster_prompt.hpp"
#include "rules_text.hpp"
#include <cassert>
using namespace campaign;
using namespace local_play;
static void return_to_menu() {
    MenuReturn back;
    View v;
    Pads pads{};
    auto now=MenuReturn::Clock::time_point{};
    auto tick=[&](bool down,int elapsed=0,bool enabled=true) {
        pads[0].back=down;
        now+=std::chrono::milliseconds(elapsed);
        return back.update(v,pads,enabled,now);
    };
    assert(!tick(true) && !tick(true,1200)); // held on arrival
    assert(!tick(false) && v.menu_hold==0 && menu_shortcut(v)=="P1   Hold G   Menu");
    v.inputs[0].pad=true;
    assert(menu_shortcut(v)=="P1   Hold B   Menu");
    assert(!tick(true) && !tick(true,350) && v.menu_hold==50);
    assert(!tick(false) && v.menu_hold==0);
    for (bool* blocker:{&v.panel.placed[0],&v.panel.placed[1],&v.panel.locked[0],
                        &v.panel.locked[1],&v.reconnect[1],&v.setup.open,&v.preview.open,
                        &v.gallery.open,&v.practice,&v.inputs[1].remote}) {
        *blocker=true;
        assert(!tick(true) && !v.menu_hold && menu_shortcut(v).empty());
        *blocker=false;
        assert(!tick(true,850) && !tick(true,850) && menu_shortcut(v).empty());
        assert(!tick(false) && !menu_shortcut(v).empty());
    }
    v.game_select=true;
    assert(!tick(true) && !v.menu_hold);
    v.roster_visible=true;
    assert(!tick(true,1000) && !tick(false));
    v.seat=0;
    assert(!tick(false) && !v.menu_hold);
    v.seat=1;
    v.panel.placed[0]=true;
    assert(!back.update(v,pads,true,now,true));
    pads[0].back=true;
    assert(!back.update(v,pads,true,now+std::chrono::seconds(2),true));
    pads[1].back=true;
    assert(!back.update(v,pads,true,now,true));
    assert(back.update(v,pads,true,now+std::chrono::seconds(1),true));
    pads={};
    v.panel.placed[0]=false;
    v.seat=-1;
    v.panel.screen=Screen::fight;
    assert(!tick(true) && !v.menu_hold);
    v.panel.screen=Screen::lobby;
    assert(!tick(false,0,false) && !v.menu_hold);
    assert(!tick(true,1000) && !tick(false));
    pads[1].back=true;
    assert(!tick(false) && !tick(false,800));
    pads[1]={};
    assert(!tick(false) && !tick(true));
    pads[1].confirm=true;
    assert(!tick(true,710)); // P2 has just picked a fighter
    pads[1]={};
    assert(!tick(true,800) && !tick(false));
    v.single=true; // The campaign menu is still reachable after switching.
    assert(!tick(true) && !tick(true,699) && tick(true,1));
}

static void release_hint() {
    View v;
    Pads input{};
    v.panel.placed={true,true};
    for (auto guide:std::array<RoomGuide*,2>{&v.gallery,&v.preview}) {
        auto prompt=[&] {return RosterPrompt(v,false);};
        assert(guide->update(input,{false,true},7,1));
        assert(prompt().release.empty());
        input[1].confirm=true;
        for (int i=0;i<11;++i) {
            assert(guide->update(input,{},7,1));
            assert(prompt().release.empty());
        }
        assert(guide->update(input,{},7,1));
        assert(prompt().release=="P2    Release controls");
        assert(prompt().start.empty() && prompt().key[1].empty());
        input[0].right=true;
        assert(guide->update(input,{},7,1));
        assert(prompt().release=="P1 + P2    Release controls");
        input[1]={};
        assert(guide->update(input,{},7,1));
        assert(prompt().release=="P1    Release controls");
        input={};
        assert(!guide->update(input,{},7,1));
        assert(prompt().release.empty() && prompt().start=="P" && prompt().key[1]=="K");
    }
}

static void route_cards() {
    using namespace local_play::art;
    for (auto mode:{Mode::classic,Mode::adventure,Mode::roguelike}) {
        Classic cfg{13,Difficulty::easy,33811};
        cfg.mode=mode;
        cfg.finale=Finale::boss;
        cfg.special=SpecialFreq::mixed;
        const Run run(cfg);
        assert(hidden_route_title(cfg,3,1)=="???");
        assert(hidden_route_title(cfg,13,11)=="FINALE    /    BOSS DUO");
        assert(hidden_route_title(cfg,13,12).empty());
        assert(hidden_route_title(cfg,2,1).empty());
        if (run.journey().fork(2)) {
            const FieldPreview left(run.itinerary()[1],false), right(run.journey().alternative[1],false);
            assert(left.opponent!=right.opponent);
        }
        for (const auto& f:run.itinerary()) if (f.twist!=Twist::none) {
            assert(FieldPreview(f,false).feature.find(f.twist_label())!=std::string::npos);
            assert(matchup_preview(f).find(f.twist_label())!=std::string::npos);
        }
    }
}

int main() {
    route_cards();
    release_hint();
    return_to_menu();
    Setup draft;
    draft.draft={7,Difficulty::easy,33811};
    for (auto mode:{Mode::classic,Mode::adventure,Mode::roguelike}) {
        draft.draft.mode=mode;
        const auto chips=rules_preview(draft).chips;
        assert(chips[0]=="7 FIGHTS" && chips[1]=="EASY" && chips[2]=="2 HEARTS");
        assert(chips[3]=="UNLIMITED CONTINUES" && chips[4]=="0 SPECIALS" && chips[5]=="0 TRAINED");
    }
    draft.draft={13,Difficulty::hard,33811};
    assert(rules_preview(draft).chips[3]=="1 CONTINUE");
    draft.draft={25,Difficulty::very_hard,33811};
    assert(rules_preview(draft).chips[3]=="0 CONTINUES");
    draft.models=2;
    draft.draft=draft.defaults();
    assert(rules_preview(draft).chips[4]!="0 SPECIALS");
    for (unsigned page:{0,1,2}) {
        draft.page=page;
        const auto list=draft.layout(true);
        for (unsigned n=0;n<list.count;++n) {
            draft.row=list.fields[n];
            const auto value=rule_value(draft,draft.row);
            assert(!value.empty() && !rules_detail(draft).empty());
            for (auto forbidden:{"Curated","Captain Finale","Adaptive+","Shuffle"})
                assert(value.find(forbidden)==std::string::npos);
        }
    }
    draft.row=Setup::cpu_row;
    assert(rules_detail(draft).find("Luigi, Sheik and Captain Falcon")!=std::string::npos);
    draft.bosses=true;
    assert(rules_detail(draft).find("RL Bosses")!=std::string::npos);
    draft.bosses=false;
    draft.draft={7,Difficulty::easy,33811};
    draft.draft.finale=Finale::boss;
    draft.row=Setup::mode_row;
    assert(rules_detail(draft).find("fight 1")!=std::string::npos);
    draft.fight=7;
    assert(rules_detail(draft).find("no career credit")!=std::string::npos);
    draft.row=Setup::fight_row;
    assert(rules_detail(draft).find("matchup")!=std::string::npos);
    draft.row=2;
    assert(rules_detail(draft).find("Hearts")==std::string::npos);
    const auto bosses=rules_preview(draft).matchup;
    assert(bosses.find("Peach   x2 + Marth   x2")!=std::string::npos);
    assert(bosses.find("Final Destination")!=std::string::npos);
    draft.fight=1;
    assert(rules_preview(draft).matchup!=bosses);
    assert(rules_preview(draft).matchup==matchup_preview(Run::single_fight(draft.draft,1).upcoming()));
    draft.draft.ai=AIStyle::adaptive;
    draft.row=5;
    assert(rules_preview(draft).matchup.find("PRO 22f")!=std::string::npos);
    assert(rules_detail(draft).find("faster")!=std::string::npos);
    draft.fight=0;
    for (auto mode:{Mode::classic,Mode::adventure,Mode::roguelike}) {
        draft.draft.mode=mode;
        auto run=draft.planned_run();
        unsigned low=0, high=0;
        for (unsigned i=0;i<run.size();++i) {
            const auto a=run.itinerary()[i].pilot_count();
            const auto b=run.journey().fork(i+1)?run.journey().alternative[i].pilot_count():a;
            low+=std::min(a,b);
            high+=std::max(a,b);
        }
        assert(low && rules_preview(draft).chips[5]==(low==high?"":std::to_string(low)+"-")+std::to_string(high)+" TRAINED");
    }
    draft.draft.mode=Mode::classic;
    draft.draft.ai=AIStyle::competitive;
    auto tip=[&](unsigned row,const char* detail) {
        draft.row=row;
        return rules_detail(draft).find(detail)!=std::string::npos;
    };
    draft.models=2;
    draft.pro_partner=true;
    // Edits in Rules do not change the live roster until Apply.
    auto cpu=PartnerLabel(draft,20);
    assert(cpu.marker=="CPU" && cpu.source=="CPU LV 7" && cpu.status=="CPU PARTNER");
    draft.saved_pro=true;
    draft.pro_partner=false;
    auto pro=PartnerLabel(draft,20);
    assert(pro.marker=="PRO" && pro.source=="PRO PARTNER" && pro.status=="18f REACTION");
    assert(PartnerLabel(draft,0).status=="21f REACTION");
    draft.saved_pro=false;
    draft.pro_partner=true;
    draft.partner=0;
    assert(tip(1,"21 frames"));
    draft.partner=20;
    assert(tip(1,"18 frames") && tip(1,"rivals only"));
    for (auto style:{AIStyle::competitive,AIStyle::vanilla,AIStyle::progressive}) {
        draft.draft.ai=style;
        assert(tip(5,"Rivals") && tip(5,"partner stays at 18 frames"));
    }
    draft.pro_partner=false;
    draft.draft.ai=AIStyle::competitive;
    assert(tip(5,"every rival"));
    draft.draft.lineup=Lineup::captains;
    assert(tip(7,"2 stocks"));
    draft.fight=3;
    assert(rules_preview(draft).matchup.find("Kirby   x2")!=std::string::npos);
    draft.fight=0;
    draft.draft=Classic::parse("13-normal-0-competitive-competitive-off-shuffle-off-elite");
    assert(tip(4,"before repeating") && tip(8,"No fight bonuses"));
    draft.draft.mode=Mode::adventure;
    assert(tip(4,"repeat") && !tip(4,"before repeating"));
    assert(tip(2,"Captain") && tip(2,"Summit") && tip(8,"win"));
    draft.draft=Classic::parse("7-veryhard-0-curated-competitive-off-themed-classic-elite-adventure");
    assert(tip(7,"Left") && tip(7,"8") && tip(3,"Right"));
    assert(tip(8,"Heart") && !tip(8,"coins"));
    draft.draft.mode=Mode::roguelike;
    assert(tip(2,"shop or event") && tip(2,"Forge") && tip(3,"Event"));
    assert(tip(7,"Shop") && tip(7,"8") && tip(8,"2 coins"));
    draft.draft.goals=Goals::off;
    assert(tip(8,"No fight goals") && !tip(8,"2 coins"));
    View v;
    auto prompt=[&](bool solo=false) {return RosterPrompt(v,solo);};
    assert(prompt().start.empty() && prompt().key[0]=="F" && prompt().key[1]=="J");
    v.panel.placed[0]=true;
    assert(prompt().start.empty() && prompt().key[0]=="G");
    assert(prompt(true).start=="P" && prompt(true).key[1]=="Y");
    v.inputs[1].pad=true;
    v.panel.placed[1]=true;
    assert(prompt().start=="START" && prompt().key[1]=="B");
    v.reconnect[1]=true;
    assert(prompt().start.empty() && prompt().action[1]=="Rejoin");
    v.reconnect[1]=false;
    v.panel.opted[0]=true;
    assert(prompt().sweep.find("P2   X")!=std::string::npos);
    v.seat=1;
    assert(prompt().key[0].empty() && prompt().start=="START");
    v.inputs[1].pad=false;
    assert(prompt().key[1]=="G" && prompt().sweep.find("P2   H")!=std::string::npos);
    v.panel.locked[1]=true;
    assert(prompt().start.empty() && prompt().key[1].empty() && prompt().sweep.find("H ")==std::string::npos);
    v.single=true;
    assert(prompt().sweep.empty());
}

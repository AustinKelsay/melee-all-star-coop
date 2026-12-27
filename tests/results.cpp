#include "campaign_page.hpp"
#include "result_prompt.hpp"
#include "decision_prompt.hpp"
#include <cassert>
using namespace local_play;
using namespace campaign;

static void decisions() {
    View v;
    auto& p=v.panel;
    p.enter(Screen::decision,1);
    auto keys=[&](unsigned seat) {return std::string(decision_keys(v,seat));};
    assert(keys(0).find("F    CONFIRM")!=std::string::npos);
    assert(keys(1).find("J    CONFIRM")!=std::string::npos);
    assert(decision_sound({},p,{})==0);
    p.selection[0]=1;
    assert(decision_sound({},p,{})==1);
    p.locked[0]=true;
    assert(decision_sound({},p,p.selection)==2);
    assert(keys(0)=="G    CHANGE PICK");
    assert(keys(1).find("CONFIRM")!=std::string::npos);
    assert(std::string(DecisionNotice(v,false).text).find("Different")!=std::string::npos);
    v.inputs[0].pad=true;
    assert(keys(0)=="B    CHANGE PICK");
    v.seat=0;
    assert(keys(0)=="PICK LOCKED");
    assert(std::string(DecisionNotice(v,false).text)=="Different picks. Waiting for P2.");
    v.seat=-1;
    p.locked={false,true};
    assert(keys(1)=="K    CHANGE PICK");
    assert(decision_sound({true,false},p,p.selection)==3);
    v.seat=1;
    assert(keys(1)=="PICK LOCKED");
    assert(std::string(DecisionNotice(v,false).text)=="Different picks. Waiting for P1.");
    p.locked[0]=true;
    assert(keys(0).empty() && keys(1).empty());
    assert(std::string(DecisionNotice(v,true).text).find("Checking")!=std::string::npos);
}

static void release_after_map() {
    View v;
    v.panel.enter(Screen::decision,1);
    Pads input{};
    v.pack.update(input,{true,false},7,2);
    v.panel.fighter[1]=20;
    v.setup.saved_pro=true;
    assert(DecisionNotice(v,true).text=="Pro Falco follows your choice.");
    assert(DecisionNotice(v,false).text=="Picks match. Both players confirm.");
    v.setup.saved_pro=false;
    input[0].confirm=true;
    for (int i=0;i<11;++i) {
        assert(v.pack.update(input,{},7,2));
        assert(std::string(DecisionNotice(v,true).text)=="Your CPU partner follows your choice.");
    }
    assert(v.pack.update(input,{},7,2));
    auto notice=[&]() {return std::string(DecisionNotice(v,false).text);};
    assert(notice()=="P1    Release controls");
    assert(!*decision_keys(v,0) && !*decision_keys(v,1));
    input[1].left=true;
    v.pack.update(input,{},7,2);
    assert(notice()=="P1 + P2    Release controls");
    input[0]={};
    v.pack.update(input,{},7,2);
    assert(notice()=="P2    Release controls");
    v.seat=1;
    v.panel.locked[0]=true;
    assert(notice()=="P2    Release controls" && !*decision_keys(v,1));
    assert(!v.pack.update({}, {},7,2));
    assert(notice()=="P1 ready. Waiting for P2.");
    assert(std::string(decision_keys(v,1)).find("F    CONFIRM")!=std::string::npos);
}

static void release_after_recap() {
    View v;
    v.classic=Classic{7,Difficulty::hard,33811};
    v.panel.enter(Screen::defeat,1);
    v.can_continue=true;
    v.continues=1;
    const auto prompt=[&]() {return ResultPrompt(v,false);};
    Pads input{};
    v.recap.update(input,{false,true},1,1);
    input[1].confirm=true;
    for (int i=0;i<11;++i) {
        assert(v.recap.update(input,{},1,1));
        assert(prompt().key[0]=="F" && prompt().key[1]=="J");
    }
    assert(v.recap.update(input,{},1,1));
    auto held=prompt();
    assert(held.key[0].empty() && held.key[1].empty() && held.reselect.empty());
    assert(held.title=="Continue?" && held.budget=="1 CONTINUE LEFT");
    assert(held.action=="P2    Release controls");
    input[0].back=true;
    v.recap.update(input,{},1,1);
    assert(prompt().action=="P1 + P2    Release controls");
    input[1]={};
    v.recap.update(input,{},1,1);
    assert(ResultPrompt(v,true).action=="P1    Release controls");
    assert(!v.recap.update({}, {},1,1));
    assert(prompt().action=="RETRY FIGHT" && prompt().key[1]=="J" && prompt().reselect=="G");
}

static void run_badges() {
    View v;
    v.classic=Classic{7,Difficulty::easy,33811};
    v.panel.enter(Screen::victory);
    v.attempts=v.score.rounds=v.encounter=v.total=v.cleared=7;
    v.hearts=2;
    auto badges=[&] {return ResultPrompt(v,false).badges;};
    using List=std::vector<std::string>;
    assert(badges().empty());
    auto& [a,b]=v.score.players;
    a={2,99.9,49.99};
    b={2,0,0};
    assert(badges()==List{"Co-MVPs"});
    a={3,100,50};
    v.hearts=1;
    assert(badges()==List({"P1  KO Leader","P1  Damage Engine","P2  Untouchable","Clutch Survivor"}));
    std::swap(a,b);
    v.hearts=0;
    assert(badges()==List({"P2  KO Leader","P2  Damage Engine","P1  Untouchable","Clutch Survivor"}));
    v.hearts=3;
    assert(badges().back()=="Heart Saver");
    v.review.continues=1;
    assert(badges()==List({"P2  KO Leader","P2  Damage Engine","P1  Untouchable","Clutch Survivor","Heart Saver"}));
    a.dealt=b.dealt;
    v.review.continues=0;
    v.objective=Objective::earned;
    assert(badges()==List({"P2  KO Leader","Untouchable","Heart Saver"}));
    v.objective=Objective::off;
    v.panel.enter(Screen::defeat);
    assert(badges()==List({"P2  KO Leader","P1  Untouchable"}));
    v.encounter=1;
    assert(badges().empty());
    v.encounter=2;
    v.single=true;
    assert(badges().empty());
    v.single=false;
    ++v.attempts;
    assert(badges().empty());
    v.attempts=v.score.rounds;
    v.classic.reset();
    assert(badges().empty());
}

static void victory_unlocks() {
    View v;
    v.classic=Classic{7,Difficulty::easy,33811};
    v.classic->goals=Goals::off;
    v.classic->finale=Finale::boss;
    v.panel.enter(Screen::victory);
    v.panel.fighter={9,2};
    Run run(*v.classic);
    run.enable_survival();
    for (unsigned i=1;i<=run.size();++i) {
        run.finish(run.id(),{Player::a,5},{Player::b,8});
        if (i<run.size()) for (auto p:{Player::a,Player::b}) run.confirm(run.id(),run.ballot(),p,Choice::save);
    }
    const auto skies=[&] {return ResultPrompt(v,false).skies;};
    const auto pills=[&] {return ResultPrompt(v,false).unlocks;};
    assert(pills().empty() && skies().empty());
    v.awards.emplace(2);
    v.awards->update(run,v.panel.fighter);
    using List=std::vector<std::string>;
    const List expected={"NEW CLEAR  ·  Marth & Fox","NEW MEDAL  ·  Clean Sweep","NEW FINALE  ·  Boss Duo"};
    assert(pills()==expected);
    CampaignPage celebration{};
    campaign_page(celebration,v,false);
    assert(celebration.kind==LH_WIN && celebration.rows==5 && celebration.medal);
    assert(std::string(celebration.text[11])=="NEW MEDAL  /  Clean Sweep");
    assert(std::string(celebration.text[14])=="NEW SKY  /  Golden Zenith");
    assert((skies()==List{"NEW SKY  ·  Eclipse","NEW SKY  ·  Golden Zenith"}));
    v.seat=0;
    assert(pills()==expected);
    assert((skies()==List{"NEW SKY  ·  Eclipse","NEW SKY  ·  Golden Zenith"}));
    v.seat=1;
    assert(pills()==expected && skies().size()==2);
    v.seat=-1;
    v.inputs[1].remote=true;
    assert(pills().empty() && skies().empty());
    v.inputs[1].remote=false;
    v.single=true;
    assert(pills().empty() && skies().empty());
    v.single=false;
    v.practice=true;
    assert(pills().empty() && skies().empty());
    CampaignPage rehearsal{};
    campaign_page(rehearsal,v,false);
    assert(!rehearsal.medal && !rehearsal.rows);
    v.practice=false;
    for (auto mode:{Mode::adventure,Mode::roguelike}) {
        v.classic->mode=mode;
        assert(pills()==expected && skies().size()==2);
    }
    v.classic->mode=Mode::classic;
    v.panel.enter(Screen::defeat);
    assert(pills().empty() && skies().empty());
    v.panel.enter(Screen::victory);
    v.awards.emplace(0);
    v.awards->update(run,v.panel.fighter);
    assert((skies()==List{"NEW SKY  ·  Sunrise","NEW SKY  ·  Eclipse","NEW SKY  ·  Golden Zenith"}));
    v.awards.emplace(2|256,0x1f);
    v.awards->update(run,v.panel.fighter);
    assert(skies().empty()); // Clean Sweep after five wall entries.
    v.awards.emplace(2|16|256,0xf);
    v.awards->update(run,v.panel.fighter);
    assert(skies().empty()); // Fifth wall entry after Clean Sweep.
    v.awards.emplace(511,1u<<9);
    v.awards->update(run,v.panel.fighter);
    assert(pills()==List{"NEW CLEAR  ·  Fox"});
    v.awards.emplace(511,Awards::all_fighters);
    v.awards->update(run,v.panel.fighter);
    assert(pills().empty() && skies().empty());

    Run ordinary(*v.classic);
    for (unsigned i=1;i<=ordinary.size();++i) {
        ordinary.finish(ordinary.id(),{Player::a,10},{Player::b,20});
        if (i<ordinary.size()) for (auto p:{Player::a,Player::b})
            ordinary.confirm(ordinary.id(),ordinary.ballot(),p,Choice::save);
    }
    v.awards.emplace(2|256,0xf);
    v.awards->update(ordinary,v.panel.fighter);
    assert(skies()==List{"NEW SKY  ·  Golden Zenith"});
    v.awards.emplace(2|256,0x7);
    v.awards->update(ordinary,v.panel.fighter);
    assert(skies().empty()); // Fox was already on the wall.
}

static void rival_stocks() {
    View v;
    v.classic=Classic{7,Difficulty::easy,33811};
    v.panel.enter(Screen::victory,0);
    v.cleared=v.total=7;
    v.hearts=0;
    v.score.rounds=v.attempts=9;
    v.score.players[0].kos=5;
    v.score.players[1].kos=9;
    v.score.team_kos=16;
    auto summary=[&]() {return ResultPrompt(v,false).summary;};
    assert(summary()=="7 / 7 won     /     0 Hearts left     /     16 rival stocks lost");
    v.panel.enter(Screen::defeat,0);
    v.score.team_kos=1;
    v.cleared=0;
    assert(summary().find("1 rival stock lost")!=std::string::npos);
    v.score.team_kos=0;
    assert(summary().find("0 rival stocks lost")!=std::string::npos);
    ++v.attempts;
    assert(summary().find("stock")==std::string::npos);
}

static void partner_results() {
    View v;
    v.classic=Classic{7,Difficulty::easy,33811};
    v.can_continue=true;
    v.panel.enter(Screen::defeat,0);
    v.setup.saved_pro=true; // the applied choice, regardless of the draft
    const auto solo=[&]() {return ResultPrompt(v,true);};
    assert(solo().status[1]=="PRO" && solo().key[1].empty());
    v.upcoming.stage=14;
    assert(solo().status[1]=="CPU" && v.setup.saved_pro);
    v.upcoming.stage=32;
    assert(solo().status[1]=="PRO");
    assert(solo().action=="RETRY FIGHT" && solo().key[0]=="F");
    assert(ResultPrompt(v,false).status[1]=="Confirm" && ResultPrompt(v,false).key[1]=="J");
    v.can_continue=false;
    v.panel.enter(Screen::victory);
    assert(solo().status[1]=="PRO" && solo().action=="NEW RUN");
    v.single=true;
    assert(solo().status[1]=="PRO" && solo().action=="RETRY FIGHT");
    v.panel.enter(Screen::defeat);
    assert(solo().status[1]=="PRO" && solo().action=="RETRY FIGHT");
    v.recap.update({},{true,false},1,1);
    Pads pad{};
    pad[0].confirm=true;
    for (int i=0;i<12;++i) v.recap.update(pad,{},1,1);
    assert(solo().releasing && solo().status[1]=="PRO" && solo().key[0].empty());
    v.setup.saved_pro=false;
    v.setup.pro_partner=true;
    assert(solo().status[1]=="CPU" && solo().key[1].empty());
}

static void retry_summary() {
    View v;
    v.classic=Classic{7,Difficulty::easy,33811};
    v.panel.enter(Screen::defeat,1);
    v.can_continue=true;
    v.hearts=0;
    auto summary=[&]() {return ResultPrompt(v,true).summary;};
    assert(summary()=="UNLIMITED CONTINUES     /     Retry at 0% each. No Hearts left.");
    v.upcoming.twist=Twist::blitz;
    assert(summary().find("Retry at 60% each")!=std::string::npos);
    v.upcoming.twist=Twist::none;
    v.classic->mode=Mode::roguelike;
    assert(summary()=="UNLIMITED CONTINUES     /     Retry at 0% each. No Hearts left. Keep coins and upgrades.");
    v.hearts=1;
    v.continues=1;
    assert(summary()=="1 CONTINUE LEFT     /     Retry at 0% each. Keep 1 Heart, coins and upgrades.");
    v.classic->mode=Mode::adventure;
    v.hearts=3;
    assert(summary()=="1 CONTINUE LEFT     /     Retry at 0% each. Keep 3 Hearts.");
    v.classic->mode=Mode::classic;
    v.can_continue=false;
    v.single=true;
    assert(summary()=="Practice only    /    No career credit    /    Seed 33811");
}

static void shop_hints() {
    View v;
    v.encounter=3;
    auto& shop=v.journey.markets[v.encounter];
    shop.shop[0]={Good::tea,3};
    shop.shop[1]={Good::bond,5};
    shop.shop[2]={Good::leech,4};
    v.journey.pending=Decision::shop;
    v.journey.inventory.coins=2;
    v.panel.enter(Screen::decision,1,Market::save);
    auto keys=[&](unsigned seat) {return std::string(decision_keys(v,seat));};
    auto notice=[&]() {return std::string(DecisionNotice(v,false).text);};
    assert(keys(1).find("CONFIRM")!=std::string::npos);
    v.panel.selection[0]=0;
    assert(notice()=="Choose Save coins to continue.");
    assert(keys(0)=="A / D    MOVE" && keys(1).find("J    CONFIRM")!=std::string::npos);
    v.inputs[0].pad=true;
    v.panel.selection[1]=1;
    assert(keys(0)=="STICK    MOVE" && keys(1)=="LEFT / RIGHT    MOVE");
    // Only the player who tried to buy hears the response in a private invite.
    auto& p=v.panel;
    p.rejected[1]=Panel::rejection_polls;
    assert(rejected_offer(v,1) && !rejected_offer(v,0));
    assert(decision_sound({},p,p.selection)==3);
    v.seat=0;
    assert(!rejected_offer(v,1) && decision_sound({},p,p.selection,0)==0);
    v.seat=1;
    assert(rejected_offer(v,1) && decision_sound({},p,p.selection,1)==3);
    p.update({});
    assert(rejected_offer(v,1) && decision_sound({},p,p.selection,1)==0);
    v.seat=-1;
    v.journey.inventory.coins=3;
    assert(notice()=="Not enough coins. Pick another item or save.");
    assert(keys(0).find("A    CONFIRM")!=std::string::npos);
    assert(keys(1)=="LEFT / RIGHT    MOVE");
    v.journey.inventory.coins=5;
    assert(!DecisionNotice(v,false).blocked);
    assert(keys(1).find("J    CONFIRM")!=std::string::npos);
    p.enter(Screen::decision,2);
    assert(!rejected_offer(v,0) && !rejected_offer(v,1));
}

static void engine_pages() {
    launcher::Home menu;
    menu.page=launcher::Page::career;
    menu.career_tab=3;
    for(bool pad:{true,false}) {
        CampaignPage page{};
        menu.unlocked_skies=1;
        main_page(page,menu,pad);
        assert(!*page.text[16] && *page.text[17]);
        menu.unlocked_skies=2;
        main_page(page,menu,pad);
        assert(std::string(page.text[16])==(pad?"A   Cycle unlocked skies":"F   Cycle unlocked skies"));
    }
    menu.page=launcher::Page::practice;
    for(int i=0;i<3;++i) {
        CampaignPage page{};
        menu.length=i;
        main_page(page,menu,false);
        assert(std::string(page.text[6])=="Fight Range");
        assert(std::string(page.text[7])=="1 to "+std::to_string(menu.lengths[i]));
        assert(std::string(page.text[15]).find("one fight")!=std::string::npos);
    }
    launcher::Home lobby;
    lobby.page=launcher::Page::online;
    CampaignPage online{};
    main_page(online,lobby,true);
    assert(std::string(online.text[2])=="Create Room");
    lobby.page=launcher::Page::room;
    lobby.roomRules="All-Star\nTeam attack off";
    CampaignPage connected{};
    main_page(connected,lobby,true);
    assert(std::string(connected.text[3])=="All-Star" && std::string(connected.text[6])=="Team attack off");
    launcher::Home home;
    CampaignPage front{};
    main_page(front,home,false);
    assert(front.kind==LH_MAIN && front.rows==4);
    launcher::Home quick;
    quick.engine=true;
    for(bool pad:{true,false}) {
        CampaignPage defaults{};
        main_page(defaults,quick,pad);
        assert(std::string(defaults.text[16])=="Edit rules and teams on the next screen.");
        assert(std::string(defaults.text[17]).find("Choose Fighters")!=std::string::npos);
    }
    quick.mode=1; quick.length=2; quick.difficulty=2; quick.format=2;
    quick.items=1;
    CampaignPage summary{};
    main_page(summary,quick,true);
    assert(std::string(summary.text[15])=="Adventure   /   25 fights   /   Hard   /   CPU Partner");
    assert(std::string(summary.text[16])=="Items Off");
    assert(std::string(summary.text[17]).find("B   Quit")!=std::string::npos);
    quick.team_attack=2; quick.launch=2; quick.special=3;
    quick.row=1;
    summary={};
    main_page(summary,quick,false);
    assert(std::string(summary.text[15])=="Adventure   /   25 fights   /   Hard");
    assert(std::string(summary.text[16])=="Items Off  /  Team Attack On  /  Launch 1.25x  /  Specials Mixed");
    assert(std::string(summary.text[17]).find("G   Quit")!=std::string::npos);
    quick.row=3;
    summary={};
    main_page(summary,quick,true);
    assert(std::string(summary.text[17]).find("Play")==std::string::npos);
    home.step(0);
    home.step(launcher::choose);
    front={};
    main_page(front,home,true);
    assert(front.rows==5 && std::string(front.text[11])=="1 vs 1");

    View v;
    v.classic=Classic{7,Difficulty::easy,1};
    v.total=7;
    v.hearts=2;
    v.panel.enter(Screen::lobby);
    v.setup.open=true;
    v.setup.draft=*v.classic;
    v.setup.row=Setup::difficulty_row;
    auto page=[&] {
        CampaignPage p{};
        campaign_page(p,v,true);
        return p;
    };
    const auto rules=page();
    assert(std::string(rules.text[14]).find("Seed 1")!=std::string::npos);
    assert(rules.kind==LH_RULES && std::string(rules.text[2+2*rules.cursor])=="Difficulty");
    v.setup.row=Setup::preset_row;
    const auto first=page();
    assert(std::string(first.text[6])=="Difficulty" && std::string(first.text[8])=="Partner");
    assert(std::string(first.text[17]).find("A / D   Change")!=std::string::npos);
    v.setup.open=false;
    v.game_select=v.roster_visible=true;
    assert(page().kind==LH_SELECT);
    v.classic->solo_format=SoloFormat::one_v_one;
    CampaignPage outfit{};
    outfit.hover[0]=3;
    outfit.costume_count=[](unsigned char) -> unsigned char { return 5; };
    v.panel.costume_steps=-1;
    campaign_page(outfit,v,true);
    assert(std::string(outfit.text[2])=="1 / 2   Color");
    assert(std::string(outfit.text[14])=="Difficulty   Easy" && std::string(outfit.text[15])=="Partner   Off");
    assert(outfit.outfit==5 && std::string(outfit.text[3])=="P1    Color 5 / 5");
    v.panel.placed[0]=true;
    v.panel.fighter[0]=2;
    v.panel.costume_steps=-1;
    CampaignPage fox{};
    fox.costume_count=[](unsigned char) -> unsigned char { return 4; };
    fox.team_costume=[](int team,int) -> unsigned char { return team; };
    campaign_page(fox,v,true);
    assert(std::string(fox.text[4])=="G   Repick");
    assert(fox.outfit==4 && std::string(fox.text[16])=="Green");
    v.inputs[0].pad=true;
    const auto controller=page();
    assert(std::string(controller.text[4])=="B   Repick" && std::string(controller.text[2])=="C-Stick   Color");
    v.inputs[0].pad=false;
    v.panel.placed[0]=false;
    assert(lh_costume_index(5,5)==0 && lh_costume_index(-6,5)==4);
    v.classic->solo_format=SoloFormat::doubles;
    CampaignPage hover{};
    hover.hover[0]=5;
    campaign_page(hover,v,true);
    assert(hover.model[0]==5 && std::string(hover.text[11])=="Kirby" && !(hover.count&1));
    v.panel.fighter[0]=2;
    v.panel.placed[0]=true;
    CampaignPage placed{};
    placed.hover[0]=5;
    campaign_page(placed,v,true);
    assert(placed.model[0]==3 && std::string(placed.text[11])=="Fox" && (placed.count&1));
    v.panel.placed[0]=false;
    assert(!page().model[0]);
    v.single=true;
    v.encounter=2;
    assert(std::string(page().text[8])=="Fight 2 / 7");
    v.single=false;
    v.encounter=1;
    v.preview.open=true;
    v.preview.fight=1;
    v.itinerary[0]={1,"Dream Land",{14,15},8};
    auto map=page();
    assert(map.kind==LH_MAP && map.model[0]==15 && map.model[1]==16);
    v.preview.fight=7;
    map=page();
    assert(map.kind==LH_MAP && !map.model[0] && !map.model[1] && !map.forks);
    v.preview={};
    v.panel.enter(Screen::rest);
    v.panel.map_fight=2;
    v.classic->mode=Mode::adventure;
    v.itinerary[1]={1,"Dream Land",{14,15},8};
    v.journey.alternative[1]={2,"Battlefield",{2,20},6};
    v.journey.choice[1]=2;
    map=page();
    assert(map.kind==LH_MAP && map.rows==2 && map.path_b==2);
    assert(map.model[0]==3 && map.model[1]==15);
    v.classic->mode=Mode::classic;
    v.panel.enter(Screen::lobby);
    v.gallery.open=true;
    assert(page().kind==LH_CAREER);
    v.gallery.wall=true;
    assert(page().kind==LH_TROPHY);
    CampaignPage display{};
    trophy_page(display,0,0,0,0);
    assert(std::string(display.text[2])=="Clear a Run with this fighter");
    trophy_page(display,0,0,0,1);
    assert(std::string(display.text[2])=="Run cleared with this fighter");
    v.gallery={};
    v.roster_visible=false;
    assert(page().kind==LH_LOAD && !page().players);
    v.panel.enter(Screen::loading);
    v.upcoming={31,"Battlefield",{12,9}};
    v.upcoming.captain=true;
    v.panel.team_color=1;
    v.panel.fighter[1]=20;
    v.hearts=1;
    const auto vs=page();
    assert(vs.kind==LH_LOAD && vs.players==2 && vs.total==2 && vs.goal && vs.rows==25);
    assert(vs.model[0]==3 && vs.model[1]==21 && vs.model[2]==13 && vs.model[3]==10);
    assert(vs.team[0]==2 && vs.team[3]==1);
    v.intro=true;
    const auto splash=page();
    assert(splash.kind==LH_LOAD && splash.players==2 && splash.model[3]==10);
    v.intro=false;
    assert(std::string(vs.text[2])=="CAPTAIN");
    assert(std::string(vs.text[12]).find("x2")!=std::string::npos);
    assert(std::string(vs.text[5]).find("1 Hearts")==std::string::npos);
    v.upcoming.captain=false;
    v.upcoming.finale=Finale::boss;
    assert(std::string(page().text[2])=="BOSS BATTLE");
    assert(std::string(page().text[13]).find("x2")!=std::string::npos);
    v.upcoming.finale=Finale::elite;
    v.walking=true;
    assert(!page().players && !page().model[0]);
    v.walking=false;
    assert(std::string(page().text[4]).find("2 rival stocks")!=std::string::npos);
    v.panel.enter(Screen::decision);
    v.journey.pending=Decision::shop;
    assert(page().kind==LH_CHOICE && page().rows==5);
    v.journey.markets[v.encounter].shop[0]={Good::heart,2};
    assert(page().goods[0]==1+int(Good::heart));
    Pads browse{};
    auto inspect=[&](){
        assert(v.pack.update(browse,{true,false},7,2));
        return page();
    };
    const auto guide=inspect();
    assert(guide.kind==LH_GUIDE && guide.goods[0] && guide.total>1);
    browse[0].next_color=true;
    assert(inspect().goods[0]!=guide.goods[0] && inspect().cursor==1);
    browse[0]={};
    inspect();
    browse[0].previous_color=true;
    assert(inspect().goods[0]==guide.goods[0]);
    v.pack={};
    v.panel.enter(Screen::fight);
    v.rivals=RivalStocks{{1,0,0},3};
    assert(page().kind==LH_FIGHT && std::string(page().text[4])=="LAST STOCK");
    v.walking=true;
    assert(page().kind==LH_REST && page().players==2 && !page().section);
    v.native=true;
    assert(page().section);  // Reserve room for the native ping overlay.
    v.native=false;
    v.guide.open=v.guide.team=true;
    assert(page().kind==LH_GUIDE && page().section==1);
    v.guide={};
    v.portal.votes[0]=Choice::heal_b;
    auto split=page();
    assert(std::string(split.text[11])=="RESETS VOTES" && *split.text[12]);
    v.portal.votes[1]=Choice::heal_b;
    auto agreed=page();
    assert(!*agreed.text[9] && !*agreed.text[11] && *agreed.text[13]);
    v.walking=false;
    v.panel.enter(Screen::defeat);
    v.can_continue=true;
    assert(page().kind==LH_CONTINUE);
    v.can_continue=false;
    assert(page().kind==LH_OVER);
    v.panel.enter(Screen::victory);
    v.score.players[0].kos=3;
    v.score.players[0].dealt=193.9;
    v.score.rounds=v.attempts=2;
    assert(page().kind==LH_WIN && page().stats[0]==3 && page().stats[1]==193);
    assert(!page().medal && std::string(page().text[4])=="193.9%");
    ++v.attempts;
    assert(page().stats[0]==-1);
    v.recap.open=true;
    assert(page().kind==LH_RECAP && page().model[0]==3 && page().model[1]==21);
}

int main() {
    engine_pages();
    run_badges();
    victory_unlocks();
    decisions();
    release_after_map();
    release_after_recap();
    shop_hints();
    rival_stocks();
    partner_results();
    retry_summary();
    View v;
    v.classic=Classic{7,Difficulty::hard,33811};
    v.panel.enter(Screen::defeat,1);
    v.can_continue=true;
    v.continues=1;
    const ResultPrompt couch(v,false);
    assert(couch.title=="Continue?" && couch.action=="RETRY FIGHT");
    assert(couch.budget=="1 CONTINUE LEFT");
    assert(couch.key[0]=="F" && couch.key[1]=="J" && couch.reselect=="G");
    auto before=v.panel.locked;
    v.panel.locked[0]=true;
    assert(result_sound(before,v.panel,-1)==2);
    ResultPrompt waiting(v,false);
    assert(waiting.reselect.empty() && waiting.key[0]=="G" && waiting.status[0]=="Undo");
    assert(waiting.key[1]=="J");
    assert(result_sound(before,v.panel,1)==0); // guest never hears a remote menu press
    before=v.panel.locked;
    assert(result_sound(before,v.panel,-1)==0);
    v.inputs[0].pad=true;
    assert(ResultPrompt(v,false).key[0]=="B");
    v.inputs[0].pad=false;
    v.seat=1;
    ResultPrompt guest(v,false);
    assert(guest.key[0].empty() && guest.status[0]=="Ready" && guest.key[1]=="F");
    assert(guest.reselect.empty());
    v.panel.locked[0]=false;
    assert(result_sound(before,v.panel,-1)==3);
    v.panel.locked[1]=true;
    assert(ResultPrompt(v,false).key[1].empty());
    v.panel.locked={};
    v.inputs[1].pad=true;
    assert(ResultPrompt(v,false).key[1]=="A");
    v.seat=-1;
    v.inputs[0].pad=true;
    v.continues=2;
    assert(ResultPrompt(v,false).budget=="2 CONTINUES LEFT");
    v.continues.reset();
    ResultPrompt solo(v,true);
    assert(solo.budget=="UNLIMITED CONTINUES" && solo.key[0]=="A" && solo.reselect=="B");
    assert(solo.status[1]=="CPU" && solo.key[1].empty());
    v.can_continue=false;
    v.continues=0;
    ResultPrompt loss(v,true);
    assert(loss.title=="Run over" && loss.action=="NEW RUN" && loss.budget.empty());
    v.panel.enter(Screen::victory);
    assert(ResultPrompt(v,true).title=="Team victory" && ResultPrompt(v,true).action=="NEW RUN");
    v.single=true;
    assert(ResultPrompt(v,true).action=="RETRY FIGHT" && ResultPrompt(v,true).title=="Fight won");
    v.panel.enter(Screen::defeat);
    assert(ResultPrompt(v,true).title=="Team down");
    v.panel.enter(Screen::fight);
    assert(result_sound(before,v.panel,-1)==0);
}

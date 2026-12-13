#include "setup.hpp"
#include <cassert>
using namespace campaign;

int main() {
    {
        Panel p;
        Setup menu;
        menu.models=2;
        Classic c{7,Difficulty::easy,112};
        auto press=[&](bool Buttons::*key) {
            menu.update({},p,c,true);
            Buttons b{}; b.*key=true;
            return menu.update(b,p,c,true);
        };
        press(&Buttons::settings);
        press(&Buttons::down);
        for (int i=0;i<3;++i) press(&Buttons::right);
        assert(menu.pro_partner);
        press(&Buttons::up);
        for (auto fighter:{19,17,9,7,2,20}) {
            press(&Buttons::left);
            assert(menu.partner==unsigned(fighter) && menu.pro_partner);
        }
        for (int i=0;i<5;++i) press(&Buttons::down);
        press(&Buttons::left);
        assert(menu.planned_run().upcoming().pilot_count()==2);
        assert(menu.planned_run().upcoming().reaction()==22);
        press(&Buttons::left);
        assert(menu.planned_run().upcoming().pilot_count()==2);
        assert(menu.planned_run().upcoming().reaction()==18);
        press(&Buttons::left);
        assert(menu.planned_run().upcoming().pilot_count()==0);
    }
    for (bool ready:{false,true}) {
        Panel p;
        Setup menu;
        menu.models=ready;
        Classic c{7,Difficulty::easy,33811};
        auto push=[&](bool Buttons::*control) {
            menu.update({},p,c,false);
            Buttons pad{}; pad.*control=true;
            return menu.update(pad,p,c,false);
        };
        push(&Buttons::settings);
        for (int i=0;i<3;++i) push(&Buttons::down);
        assert(menu.row==5);
        push(&Buttons::left);
        assert(menu.draft.ai==(ready ? AIStyle::adaptive : AIStyle::progressive));
        assert(menu.planned_run().upcoming().pilot_count()==(ready ? 2u : 0u));
        if (ready) {
            assert(menu.planned_run().upcoming().reaction()==22);
            push(&Buttons::left);
            assert(menu.draft.ai==AIStyle::pro && menu.planned_run().upcoming().reaction()==18);
            push(&Buttons::right);
        }
        push(&Buttons::right);
        assert(menu.draft.ai==AIStyle::competitive);
    }
    // The same Solo level row works offline, with an extra setting only for
    // fighters installed on this machine. B keeps the previous partnership.
    for (bool ready:{false,true}) {
        Panel p;
        Setup menu;
        menu.models=ready;
        auto press=[&](bool Buttons::*key) {
            menu.update({},p,{},true);
            Buttons b{}; b.*key=true;
            return menu.update(b,p,{},true);
        };
        press(&Buttons::settings);
        press(&Buttons::down);
        for (int i=0;i<3;++i) press(&Buttons::right);
        assert(menu.pro_partner==ready);
        if (!ready) { assert(menu.level==1); continue; }
        assert(menu.partner==20);
        press(&Buttons::up);
        for (unsigned i=0;i<pilots.size();++i) {
            press(&Buttons::right);
            assert(menu.pro_partner && pilot_for(menu.partner));
        }
        assert(menu.partner==20);
        press(&Buttons::left);
        const auto chosen=menu.partner;
        assert(chosen!=20);
        assert(press(&Buttons::confirm)==Action::apply && p.fighter[1]==chosen && menu.saved_pro);
        press(&Buttons::settings);
        assert(menu.pro_partner);
        press(&Buttons::down);
        press(&Buttons::left);
        assert(!menu.pro_partner && menu.level==9);
        assert(press(&Buttons::back)==Action::cancel && menu.saved_pro);
        press(&Buttons::settings);
        press(&Buttons::down);
        press(&Buttons::right);
        assert(!menu.pro_partner && menu.level==1);
        press(&Buttons::confirm);
        assert(!menu.saved_pro && menu.saved_level==1);
        p.fighter[1]=21;
        press(&Buttons::settings);
        press(&Buttons::down);
        press(&Buttons::left);
        assert(!menu.pro_partner && menu.level==9);
    }
    Panel p;
    Classic config{7, Difficulty::easy, 33811};
    Setup menu;
    auto input = [&](Buttons b) { return menu.update(b, p, config, true); };
    auto tap = [&](bool Buttons::*key) {
        input({});
        Buttons b{};
        b.*key = true;
        return input(b);
    };
    assert(tap(&Buttons::settings) == Action::editing);
    assert(menu.open && menu.partner == 20 && menu.level == 7);
    tap(&Buttons::right);
    tap(&Buttons::down);
    tap(&Buttons::right);
    assert(menu.level == 8 && menu.partner == 21);
    assert(tap(&Buttons::back) == Action::cancel);
    assert(!menu.open && p.fighter[1] == 20 && menu.saved_level == 7);
    tap(&Buttons::settings);
    tap(&Buttons::left);
    tap(&Buttons::down);
    tap(&Buttons::right);
    tap(&Buttons::down);
    tap(&Buttons::right);
    tap(&Buttons::down);
    tap(&Buttons::right);
    tap(&Buttons::down);
    tap(&Buttons::left);
    tap(&Buttons::down);
    tap(&Buttons::right);
    tap(&Buttons::down);
    tap(&Buttons::right);
    tap(&Buttons::down);
    tap(&Buttons::right);
    assert(menu.draft.lineup == Lineup::themed);
    tap(&Buttons::right);
    assert(menu.draft.lineup==Lineup::captains && menu.planned_run().itinerary()[2].captain);
    tap(&Buttons::right);
    assert(menu.draft.lineup==Lineup::shuffle);
    tap(&Buttons::right);
    tap(&Buttons::down);
    tap(&Buttons::right);
    assert(menu.draft.goals == Goals::teamwork);
    tap(&Buttons::right);
    assert(menu.draft.goals == Goals::off);
    tap(&Buttons::right);
    assert(menu.draft.goals == Goals::doubles);
    tap(&Buttons::right);
    assert(menu.draft.goals == Goals::classic);
    tap(&Buttons::right);
    tap(&Buttons::down);
    tap(&Buttons::right);
    assert(menu.draft.finale == Finale::encore);
    tap(&Buttons::right);
    assert(menu.draft.finale == Finale::boss);
    tap(&Buttons::right);
    assert(menu.draft.finale == Finale::elite);
    tap(&Buttons::left);
    assert(menu.draft.finale == Finale::boss);
    assert(tap(&Buttons::confirm) == Action::apply);
    assert(p.fighter[1] == 19 && menu.saved_level == 8);
    assert(menu.draft.length == 13 && menu.draft.difficulty == Difficulty::normal);
    assert(menu.draft.stages == StagePool::home && menu.draft.ai == AIStyle::vanilla && menu.draft.items == Items::classic);
    assert(menu.draft.seed == config.seed);
    Buttons held{};
    held.confirm = true;
    assert(input(held) == Action::consumed);
    assert(input({}) == Action::pass);
    held = {};
    held.settings = true;
    menu.update(held, p, config, false);
    assert(menu.row == 2);
    menu.update({}, p, config, false);
    held = {};
    held.up = true;
    menu.update(held, p, config, false);
    assert(menu.row == 9);
    Setup drill;
    auto press = [&](bool Buttons::*key) {
        drill.update({},p,config,false,7);
        Buttons b{};
        b.*key=true;
        return drill.update(b,p,config,false,7);
    };
    assert(press(&Buttons::settings)==Action::editing && drill.fight==7);
    press(&Buttons::right);
    assert(drill.fight==1 && drill.draft.length==7);
    assert(press(&Buttons::back)==Action::cancel);
    press(&Buttons::settings);
    assert(drill.fight==7);
    press(&Buttons::left);
    assert(press(&Buttons::confirm)==Action::apply && drill.fight==6);
    for (const auto mode : {Mode::adventure,Mode::roguelike}) {
        auto journey=config;
        journey.mode=mode;
        Setup full;
        Buttons settings{};
        settings.settings=true;
        assert(full.update(settings,p,journey,false,3)==Action::editing);
        assert(full.fight==0 && !full.planned_run().single());
        full.fight=3; // Defensive: stale practice selection cannot truncate a journey.
        assert(!full.planned_run().single());
    }
    Setup header;
    Buttons up{};
    up.up=up.confirm=up.settings=true;
    assert(header.update(up,p,config,true)==Action::editing);
    up.settings=false;
    up.up=false;
    up.right=true; // a stick still held against the edge when entering
    assert(header.update(up,p,config,true)==Action::editing && header.partner==p.fighter[1]);
    header.update({},p,config,true);
    Buttons jump{};
    jump.next_color=true;
    header.update(jump,p,config,true);
    assert(header.row==5);
    header.update({},p,config,true);
    jump.next_color=false;
    jump.previous_color=true;
    header.update(jump,p,config,true);
    assert(header.row==0);
    // The invitation already fixed both players' rules. Either can inspect
    // the same settings, even after the other player has readied.
    Setup invited;
    Panel peers;
    peers.locked[0]=true;
    auto review=[&](Buttons b) {return invited.update(b,peers,config,false,0,true);};
    Buttons y{};
    y.settings=true;
    assert(review(y)==Action::editing && invited.open);
    review({});
    Buttons change{};
    change.right=true;
    review(change);
    assert(invited.draft.length==config.length && invited.draft.seed==config.seed);
    review({});
    change={};
    change.confirm=true;
    assert(review(change)==Action::cancel && !invited.open);
    assert(review(change)==Action::consumed && !peers.locked[1]);
    p.enter(Screen::interrupted);
    held.confirm = true;
    assert(input(held) == Action::pass && input(held) == Action::pass);
    input({});
    assert(!menu.open && tap(&Buttons::confirm) == Action::reselect);
    p.enter(Screen::defeat);
    assert(tap(&Buttons::confirm) == Action::pass);
    assert(tap(&Buttons::back) == Action::reselect);

    // On the couch, first B withdraws readiness. A held B cannot quit.
    for (auto screen : {Screen::victory,Screen::defeat}) {
        Panel team;
        Setup local;
        team.enter(screen);
        auto step=[&](Buttons first) {
            auto action=local.update(first,team,config,false);
            if (action==Action::pass) team.update({first,Buttons{}});
            return action;
        };
        Buttons a{},b{};
        a.confirm=b.back=true;
        step(a);
        assert(!team.locked[0]);
        step({});
        step(a);
        assert(team.locked[0] && !team.both());
        assert(step(b)==Action::pass && !team.locked[0]);
        assert(step(b)==Action::pass);
        step({});
        assert(step(b)==Action::reselect);
    }
}

#include "menu.hpp"
#include <cassert>
#include <iostream>

int main() {
    using namespace launcher;
    const Viewport full(2560,1440), narrow(1024,768), original(960,580);
    assert(full.menu_x(1280)==480 && full.menu_y(720)==290);
    assert(full.menu_x(0)<0 && full.menu_y(0)==0);
    assert(full.menu_x(1164)==433 && full.menu_y(683)==275);
    assert(narrow.menu_x(0)==0 && narrow.menu_y(767)>=height);
    assert(original.menu_x(735)==735 && original.menu_y(460)==460);
    assert(input_label(0,false)=="KEYBOARD");
    assert(input_label(0,true)=="CONTROLLER");
    assert(input_label(8,false)=="GC PORT 4");
    assert(input_label(9,true)=="GC PORTS 1 + 4");
    assert(input_label(15,false)=="GC PORTS 1 + 2 + 3 + 4");
    // Every local launch returns to the same highlighted command. A held
    // B must be released before it can close the restored launcher.
    for (int row:{0,1}) for (int route:{0,1,2,3}) for (int mode:{0,1,2})
        for (bool full:{false,true}) for (bool roster:{false,true}) {
            Menu before;
            before.row=row;
            before.route=route;
            before.mode=mode;
            before.fullscreen=full;
            before.native=roster;
            auto restored=Menu::returning(before.command());
            assert(restored.command()==before.command() && !restored.armed);
            assert(!restored.step(back) && !restored.step(0));
            assert(!restored.step(campaign) && restored.mode==(mode+1)%3);
        }
    for (auto invalid:{"", "play", "fullscreen solo boss grid rogue", "solo first grid extra"})
        assert(Menu::returning(invalid).command()=="solo classic grid");
    Menu m;
    // Do not carry a held button from the desktop into a room.
    assert(!m.step(choose) && !m.step(choose));
    assert(!m.step(0));
    assert(m.row==0 && m.route==0 && !m.native);
    assert(m.step(choose) && m.command()=="solo classic grid");
    m=Menu{};
    auto tap=[&](int button) { assert(!m.step(0)); return m.step(button); };
    assert(!tap(down) && !m.step(down) && m.row==1);
    assert(!tap(right) && !m.step(right) && m.route==1);
    assert(!tap(toggle) && !m.step(toggle) && m.native);
    assert(!tap(display) && !m.step(display) && m.fullscreen);
    assert(m.command()=="fullscreen classic first doubles");
    assert(!tap(display) && !m.fullscreen);
    assert(tap(start) && m.command()=="classic first doubles");
    assert(!tap(left) && !tap(left) && m.command()=="classic doubles doubles");
    assert(!tap(up) && !tap(left) && m.command()=="solo boss doubles");
    assert(!tap(up) && m.command()=="play");
    assert(!tap(toggle) && !tap(right) && m.command()=="play");
    assert(!tap(down) && m.command()=="solo boss doubles");
    assert(!tap(campaign) && !m.step(campaign));
    assert(m.command()=="solo boss doubles adventure");
    assert(!tap(down) && m.command()=="classic boss doubles adventure");
    assert(!tap(campaign) && m.command()=="classic boss doubles roguelike");
    assert(!tap(campaign) && m.command()=="classic boss doubles");
    assert(!tap(down) && m.command()=="play");
    assert(!tap(campaign) && !tap(down) && m.command()=="solo boss doubles");
    assert(!tap(display));
    assert(tap(back|choose) && m.command().empty());
    // Every route surfaces length, difficulty and continue budget before launch.
    for (const auto& r:routes) {
        const std::string rules=r.rules, tag=r.tagline;
        assert(!tag.empty() && rules.find("fights")!=std::string::npos);
        assert(rules.find("continues")!=std::string::npos);
        const bool short_easy=std::string(r.key)=="first" || std::string(r.key)=="boss";
        assert(rules.find(short_easy?"7 fights":"13 fights")!=std::string::npos);
        assert(rules.find(short_easy?"Easy":"Normal")!=std::string::npos);
        assert(rules.find(short_easy?"Unlimited":"2 continues")!=std::string::npos);
    }
    // Classic explicitly saves career progress; Adventure and Roguelike are playtests.
    assert(campaigns[0].career && std::string(campaigns[0].career_note).find("career")!=std::string::npos);
    for (int i:{1,2}) {
        const std::string note=campaigns[i].career_note;
        assert(!campaigns[i].career && note.find("Playtest")!=std::string::npos);
        assert(note.find("No career")!=std::string::npos);
    }
    std::puts("PASS launch menu, route and roster, hold, rehearsal and cancel");
}

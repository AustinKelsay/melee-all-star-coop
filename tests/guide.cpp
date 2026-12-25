#include "room_guide.hpp"
#include <cassert>

using namespace campaign;
static void find_duos(unsigned owner, unsigned home) {
    RoomGuide guide;
    // Deliberately not every third stop. Navigation reads the actual route.
    std::array<Encounter,25> plan{};
    plan[2].theme="First";
    plan[4].theme="Second";
    plan[23].theme="Last";
    Pads p{};
    std::array<bool,2> inspect{};
    inspect[owner]=true;
    const auto check=[&](unsigned expected) {
        assert(guide.update(p,inspect,plan.size(),4,home,plan.data()));
        assert(guide.fight==expected);
    };
    p[owner].confirm=true;
    check(home);
    check(home);
    p[owner]={};
    p[1-owner].confirm=true;
    check(home);
    p={};
    check(home);
    auto tap=[&](unsigned expected) {
        p[owner].confirm=true;
        check(expected);
        check(expected);
        p[owner].confirm=false;
        check(expected);
    };
    if (home) tap(3);
    tap(5);
    tap(24);
    tap(3);
    plan={};
    tap(3); // Shuffle.
    p[owner].confirm=true;
    inspect={};
    check(0);
    assert(!guide.open);
    check(0);
    assert(!guide.update({},inspect,25,4,home,plan.data()));
}

static void team_page(unsigned owner) {
    RoomGuide guide;
    Pads pads{};
    std::array<bool,2> inspect{};
    inspect[owner]=true;
    auto update=[&] { return guide.update(pads,inspect,13,5,0,nullptr,true); };
    assert(update() && guide.open && !guide.team);
    pads[owner].right=true;
    assert(update() && guide.fight==5);
    pads={};
    pads[1-owner].goal=true;
    assert(update() && !guide.team);
    pads[owner].goal=true;
    assert(update() && guide.team);
    assert(update() && guide.team);
    pads={};
    pads[1-owner].right=true;
    assert(update() && guide.bonus_step==0);
    pads[owner].left=true;
    assert(update() && guide.bonus_step==-1 && guide.fight==5);
    assert(update() && guide.bonus_step==-1);
    pads={};
    assert(update());
    pads[owner].right=true;
    assert(update() && guide.bonus_step==0);
    pads={};
    pads[owner].down=pads[owner].confirm=pads[owner].back=true;
    assert(update() && guide.team && guide.fight==5);
    pads[owner].goal=true;
    assert(update() && !guide.team && guide.fight==5);
    pads={};
    assert(update());
    pads[owner].goal=true;
    assert(update() && guide.team);
    inspect={};
    assert(update() && !guide.open && !guide.team);
    assert(update()); // Still holding jump on the way out.
    pads={};
    assert(!update());
    inspect[owner]=true;
    pads[owner].goal=true;
    assert(update() && guide.team); // Direct shortcut while opening.
    // Non-menu controls only block input on the way out. A fresh
    // trigger after neutral still reaches the game immediately.
    auto held=[&](bool active) {return guide.update({}, {},13,5,0,nullptr,true,{active,false});};
    assert(held(true) && !guide.open);
    assert(held(true));
    assert(!held(false));
    assert(!held(true));
    RoomGuide scout;
    assert(scout.update(pads,inspect,13,1,1) && !scout.team);
}

static void resume_hint() {
    for (unsigned owner : {0u,1u}) {
        RoomGuide guide;
        std::array<bool,2> inspect{},held{};
        Pads pads{};
        auto poll=[&] { return guide.update(pads,inspect,7,2,0,nullptr,true,held); };
        auto hint=[&]()->std::string_view { return guide.waiting_for(); };
        inspect[owner]=true;
        assert(poll() && hint().empty());
        inspect={};
        assert(!poll() && hint().empty()); // A normal close needs no prompt.
        inspect[owner]=true;
        assert(poll());
        inspect={};
        held[1-owner]=true; // Shield or vertical C-stick on the other pad.
        assert(poll() && !guide.open && hint().empty());
        for (int i=0;i<20;++i) assert(poll());
        assert(hint()==(owner?"P1":"P2"));
        pads[owner].confirm=true;
        assert(poll() && hint()=="P1 + P2");
        held={};
        assert(poll() && hint()==(owner?"P2":"P1"));
        pads={};
        assert(!poll() && hint().empty());
        pads[owner].right=true;
        assert(!poll() && hint().empty());
    }
}

int main() {
    resume_hint();
    team_page(0);
    team_page(1);
    for (unsigned player : {0,1}) for (unsigned home : {0,1}) find_duos(player,home);
    for (unsigned n : {7,13,25}) {
        RoomGuide preview;
        Pads nav{};
        const auto browse=[&]() {
            assert(preview.update(nav,{false,true},n,1,1));
            assert(preview.open && preview.owner==1);
            return preview.fight;
        };
        assert(browse()==1);
        nav[1].left=true;
        assert(browse()==n && browse()==n);
        nav[1]={};
        nav[1].up=true;
        assert(browse()==1);
        nav[1]={};
        nav[1].right=true;
        assert(browse()==2);
        nav[1].down=true;
        assert(browse()==n);
        nav[0].confirm=true;
        assert(preview.update(nav,{},n,1,1) && !preview.open);
        assert(!preview.update({}, {},n,1,1));

        RoomGuide guide;
        Pads p{};
        assert(!guide.update(p,{false,false},n,2));
        p[1].up=true;
        assert(guide.update(p,{false,true},n,2));
        assert(guide.open && guide.owner==1 && !guide.fight);
        p[1]={};
        guide.update(p,{false,true},n,2);
        p[1].right=true;
        assert(guide.update(p,{true,true},n,2));
        assert(guide.fight==2);
        guide.update(p,{false,true},n,2);
        assert(guide.fight==2);
        p[1]={};
        guide.update(p,{false,true},n,2);
        p[1].down=true;
        guide.update(p,{false,true},n,2);
        assert(guide.fight==n);
        p[1].up=true;
        guide.update(p,{false,true},n,2);
        assert(!guide.fight);
        p[0].confirm=true;
        assert(guide.update(p,{false,false},n,2));
        assert(!guide.open);
        assert(guide.update(p,{false,false},n,2));
        p[1]={};
        assert(guide.update(p,{false,false},n,2));
        p={};
        assert(!guide.update(p,{false,false},n,2));
        p[0].goal=p[0].settings=true; // X/Y jump without opening a view.
        assert(!guide.update(p,{false,false},n,2));
        assert(guide.update(p,{true,false},n,2));
        assert(guide.open && !guide.owner);
    }
}

#include "room_guide.hpp"
#include <cassert>

using namespace campaign;
int main() {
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

#include "sky.hpp"
#include <cassert>
#include <cstdio>
#include <string>
int main(int argc, char** argv) {
    assert(argc==2);
    using local_play::Sky;
    using campaign::Awards;
    const std::string file=std::string(argv[1])+"/sky";
    const auto path=file.c_str();
    auto tap=[&](Sky& sky,unsigned medals) {
        sky.update(path,Awards(medals),true,false);
        sky.update(path,Awards(medals),true,true);
    };
    Sky sky;
    tap(sky,0);
    assert(sky.look==Sky::starlight && !sky.error);
    sky.update(path,Awards(1),false,false);
    sky.update(path,Awards(1),true,true); // X already down on entry
    assert(sky.look==Sky::starlight);
    tap(sky,1);
    assert(sky.look==Sky::aurora && !sky.error);
    sky.update(path,Awards(1),true,true);
    assert(sky.look==Sky::aurora);
    Sky locked, restored;
    locked.update(path,Awards(2),false,false);
    assert(locked.look==Sky::starlight);
    restored.update(path,Awards(1),false,false);
    assert(restored.look==Sky::aurora);
    tap(restored,1);
    assert(restored.look==Sky::starlight);
    Sky reset;
    reset.update(path,Awards(1),false,false);
    assert(reset.look==Sky::starlight);

    // First clear with goals off still unlocks Sunrise. Skip the locked sky.
    tap(reset,2);
    assert(reset.look==Sky::sunrise && !reset.error);
    Sky next, old;
    next.update(path,Awards(3),false,false);
    old.update(path,Awards(1),false,false);
    assert(next.look==Sky::sunrise && old.look==Sky::starlight);
    tap(next,3);
    assert(next.look==Sky::starlight);
    tap(next,3);
    assert(next.look==Sky::aurora);
    tap(next,3);
    assert(next.look==Sky::sunrise);
    next.update(path,Awards(3),false,false);
    next.update(path,Awards(3),false,true);
    assert(next.look==Sky::sunrise);
    next.update(nullptr,Awards(3),true,false);
    next.update(nullptr,Awards(3),true,true);
    assert(next.look==Sky::starlight && !next.error);
    Sky missing;
    missing.update(argv[1],Awards(3),true,false);
    missing.update(argv[1],Awards(3),true,true);
    assert(missing.look==Sky::starlight && missing.error);
    tap(next,1u<<8);
    assert(next.look==Sky::eclipse);
    const auto check_file=[&](char digit) {
        auto* f=std::fopen(path,"rb");
        assert(f && std::fgetc(f)==digit && std::fgetc(f)==EOF);
        std::fclose(f);
    };
    check_file('3');
    Sky boss;
    boss.update(path,Awards(256),false,false);
    assert(boss.look==Sky::eclipse);
    assert(!Sky::unlocked(Sky::eclipse,Awards(255)));
    tap(boss,256|16);
    assert(boss.look==Sky::golden_zenith && std::string(boss.name())=="Golden Zenith");
    check_file('4');
    const Awards four(0,0xf), five(0,0xf|(1u<<25));
    Sky wall;
    wall.update(path,five,false,false);
    assert(wall.look==Sky::golden_zenith);
    wall.update(path,four,true,false);
    wall.update(path,four,true,true);
    assert(wall.look==Sky::starlight);
    check_file('4'); // No unlocked alternative, leave the file alone.
    wall.update(path,five,true,false);
    wall.update(path,five,true,true);
    assert(wall.look==Sky::golden_zenith);
    for (unsigned mask=0;mask<8;++mask)
        assert(Sky::unlocked(Sky::meteor,Awards(mask<<6))==(mask==7));
    tap(wall,511);
    assert(wall.look==Sky::meteor);
    check_file('5');
    for (int i=0;i<Sky::count;++i) {
        tap(wall,511);
        assert(wall.look==i);
        check_file('0'+i);
    }
    auto* broken=std::fopen(path,"wb");
    assert(broken);
    std::fputc('9',broken);
    std::fclose(broken);
    Sky fallback;
    fallback.update(path,Awards(3),false,false);
    assert(fallback.look==Sky::starlight);
    std::remove(path);
}

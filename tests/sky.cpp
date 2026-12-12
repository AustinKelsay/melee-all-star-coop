#include "sky.hpp"
#include <cassert>
#include <cstdio>
#include <string>
int main(int argc, char** argv) {
    assert(argc==2);
    using local_play::Sky;
    const std::string file=std::string(argv[1])+"/sky";
    const auto path=file.c_str();
    auto tap=[&](Sky& sky,unsigned medals) {
        sky.update(path,medals,true,false);
        sky.update(path,medals,true,true);
    };
    Sky sky;
    tap(sky,0);
    assert(sky.look==Sky::starlight && !sky.error);
    sky.update(path,1,false,false);
    sky.update(path,1,true,true); // X already down on entry
    assert(sky.look==Sky::starlight);
    tap(sky,1);
    assert(sky.look==Sky::aurora && !sky.error);
    sky.update(path,1,true,true);
    assert(sky.look==Sky::aurora);
    Sky locked, restored;
    locked.update(path,2,false,false);
    assert(locked.look==Sky::starlight);
    restored.update(path,1,false,false);
    assert(restored.look==Sky::aurora);
    tap(restored,1);
    assert(restored.look==Sky::starlight);
    Sky reset;
    reset.update(path,1,false,false);
    assert(reset.look==Sky::starlight);

    // First clear with goals off still unlocks Sunrise. Skip the locked sky.
    tap(reset,2);
    assert(reset.look==Sky::sunrise && !reset.error);
    Sky next, old;
    next.update(path,3,false,false);
    old.update(path,1,false,false);
    assert(next.look==Sky::sunrise && old.look==Sky::starlight);
    tap(next,3);
    assert(next.look==Sky::starlight);
    tap(next,3);
    assert(next.look==Sky::aurora);
    tap(next,3);
    assert(next.look==Sky::sunrise);
    next.update(path,3,false,false);
    next.update(path,3,false,true);
    assert(next.look==Sky::sunrise);
    next.update(nullptr,3,true,false);
    next.update(nullptr,3,true,true);
    assert(next.look==Sky::starlight && !next.error);
    Sky missing;
    missing.update(argv[1],3,true,false);
    missing.update(argv[1],3,true,true);
    assert(missing.look==Sky::starlight && missing.error);
    auto* broken=std::fopen(path,"wb");
    assert(broken);
    std::fputc('9',broken);
    std::fclose(broken);
    Sky fallback;
    fallback.update(path,3,false,false);
    assert(fallback.look==Sky::starlight);
    std::remove(path);
}

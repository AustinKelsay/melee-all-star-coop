#include "sky.hpp"
#include <cassert>
#include <cstdio>
#include <string>
int main(int argc, char** argv) {
    assert(argc==2);
    using local_play::Sky;
    const std::string file=std::string(argv[1])+"/sky";
    const auto path=file.c_str();
    Sky sky;
    sky.update(path,0,false,false);
    sky.update(path,0,true,true);
    assert(!sky.aurora);
    sky.update(path,1,false,false);
    sky.update(path,1,true,true); // X already down on entry
    assert(!sky.aurora);
    sky.update(path,1,true,false);
    sky.update(path,1,true,true);
    assert(sky.aurora && !sky.error);
    sky.update(path,1,true,true);
    assert(sky.aurora);
    Sky locked, restored;
    locked.update(path,2,false,false);
    assert(!locked.aurora);
    restored.update(path,1,false,false);
    assert(restored.aurora);
    restored.update(path,1,true,false);
    restored.update(path,1,true,true);
    assert(!restored.aurora);
    Sky reset;
    reset.update(path,1,false,false);
    assert(!reset.aurora);
    Sky guest;
    guest.update(nullptr,1,true,false);
    guest.update(nullptr,1,true,true);
    assert(!guest.aurora);
    Sky missing;
    missing.update(argv[1],1,true,false);
    missing.update(argv[1],1,true,true);
    assert(!missing.aurora && missing.error);
    std::remove(path);
}

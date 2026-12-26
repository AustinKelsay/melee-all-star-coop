#include "materials.hpp"
#include <cassert>
#include <cstdio>
using local_play::MaterialSheet;

int main() {
    // One hero material, a narrow sash and many tiny fittings. A uniform
    // grid would reduce the 256px emblem to just 32px at this count.
    MaterialSheet sheet;
    sheet.add(256,128);
    sheet.add(32,192);
    for(int i=0;i<30;++i) sheet.add(8,8);
    assert(sheet.pack(512,384));
    assert(sheet.tiles[0].w==256 && sheet.tiles[0].h==128);
    assert(sheet.tiles[1].w==32 && sheet.tiles[1].h==192);
    for(int width:{512,256}) {
        const int height=width==512?384:256;
        assert(sheet.pack(width,height));
        std::vector<int> occupied(width*height);
        for(auto& tile:sheet.tiles) {
            assert(tile.w>=1 && tile.h>=1);
            for(int y=tile.y-1;y<=tile.y+tile.h;++y)
                for(int x=tile.x-1;x<=tile.x+tile.w;++x) {
                    assert(x>=0 && x<width && y>=0 && y<height);
                    assert(!occupied[y*width+x]++);
                }
        }
        assert(!occupied.back());
    }
    // A transparent red texel must leave no red fringe on opaque blue.
    const uint32_t edge[]={0x000000ff,0xffff0000};
    assert(MaterialSheet::sample(edge,2,1,1,1,0,0)==0x80ff0000);
    assert(MaterialSheet::sample(edge,2,1,2,1,1,0)==edge[1]);
    const uint32_t stripe[]={0xff000000,0xffffffff,0xff000000};
    assert(MaterialSheet::sample(stripe,3,1,2,1,0,0)==0xff555555);
    assert(MaterialSheet::sample(stripe,3,1,2,1,1,0)==0xff555555);
    std::puts("PASS packed fighter materials, gutters, native detail and alpha coverage");
}

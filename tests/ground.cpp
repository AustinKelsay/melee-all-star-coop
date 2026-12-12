#include "ground.hpp"
#include <array>
#include <cassert>
#include <vector>
struct Draw {
    unsigned vertex_count=86, matrix_index_a=0;
    uint32_t xf_regs[0x58]{};
    float posMatrices[256]{1.097f,0,-.08f,52.38f,-.003f,1.099f,-.044f,-26.34f,
                            .08f,.044f,1.096f,-217.99f};
};
int main() {
    Draw draw;
    float projection=5.1446f;
    std::memcpy(&draw.xf_regs[0x22],&projection,4);
    auto lens=local_play::rest_camera(std::array{draw});
    // Resizing from widescreen to 4:3 at the same height only removes side bars.
    assert(lens.field_scale(1152,648)==lens.field_scale(864,648));
    assert(std::abs(lens.field_scale(864,648)-.9f)<.001f);
    assert(std::abs(lens.field_scale(438,648)-.5f)<.001f);
    auto foot=lens.position(-69.3f,.66f);
    assert(foot && std::abs(foot->x-502)<5 && std::abs(foot->y-574)<6);
    assert(lens.position(-18,0)->x>foot->x+415);
    draw.posMatrices[3]=0;
    assert(local_play::rest_camera(std::array{draw}).position(-18,0)->x<640);
    draw.matrix_index_a=63;
    assert(!local_play::rest_camera(std::array{draw}).position(-18,0));
    draw.matrix_index_a=0;
    draw.posMatrices[0]=0;
    assert(!local_play::rest_camera(std::array{draw}).position(-18,0));
}

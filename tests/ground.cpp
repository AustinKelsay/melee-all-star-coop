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
    auto back=lens.position(-69.3f,.66f,-15.f);
    assert(back && back->scale<foot->scale && back->y<foot->y);
    assert(!lens.position(0,0,300));
    // At the tree the actual exit is beyond the right edge of the field.
    auto edge=lens.exit_marker();
    assert(edge.direction==1 && edge.x<1078 && edge.x>940);
    // A missing camera must never point at a fictitious spot on the floor.
    assert(local_play::RestCamera{}.exit_marker().direction==1);
    draw.posMatrices[3]=0;
    const auto middle=local_play::rest_camera(std::array{draw}).exit_marker();
    assert(middle.direction==0 && middle.x>805 && middle.x<851);
    // Follow the column as the camera pans. The game owns collision.
    draw.posMatrices[3]=-12;
    const auto near=local_play::rest_camera(std::array{draw}).exit_marker();
    assert(near.direction==0 && near.x<middle.x-90 && near.y>=140 && near.y<=260);
    draw.posMatrices[3]=-90;
    const auto past=local_play::rest_camera(std::array{draw}).exit_marker();
    assert(past.direction==-1 && past.x>202 && past.x<340);
    draw.posMatrices[3]=0;
    assert(local_play::rest_camera(std::array{draw}).position(-18,0)->x<640);
    draw.matrix_index_a=63;
    assert(!local_play::rest_camera(std::array{draw}).position(-18,0));
    draw.matrix_index_a=0;
    draw.posMatrices[0]=0;
    assert(!local_play::rest_camera(std::array{draw}).position(-18,0));
}

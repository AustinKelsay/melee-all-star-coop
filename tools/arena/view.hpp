#pragma once
#include "panel.hpp"
#include "score.hpp"
namespace local_play {
struct Input {
    bool pad = false;
    bool active = false;
    unsigned port = 0;
    int id = -1;
    bool remote = false;
};
struct View {
    std::array<Input, 2> inputs{};
    campaign::Panel panel;
    campaign::Score score;
    campaign::Objective objective = campaign::Objective::off;
    unsigned encounter = 1;
    unsigned hearts = 1;
    unsigned damage[2]{};
    bool native = false;
    bool practice = false;
    int seat = -1;
};
View snapshot();
}

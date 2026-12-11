#pragma once
#include "panel.hpp"
namespace local_play {
struct View {
    campaign::Panel panel;
    unsigned encounter = 1;
    unsigned hearts = 1;
    unsigned damage[2]{};
    bool practice = false;
};
View snapshot();
}

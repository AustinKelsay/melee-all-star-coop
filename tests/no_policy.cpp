// Controller and paired-room tests link the private bridge without ONNX.
// A model request outside a trained Solo fight is a test failure.
#include "../hle/phillip_ai.h"
#include <cstdlib>
namespace phillip_ai {
void prewarm(unsigned, int, unsigned) {}
bool available(unsigned) { std::abort(); }
bool act(const MuGhostObs&,MuGhostAct&) { std::abort(); }
}
// These fixtures have no disc reader or graphics context.
namespace local_play {
void* result_pose(unsigned,bool) { std::abort(); }
}

// Controller and paired-room tests link the private bridge without ONNX.
// A model request outside a trained Solo fight is a test failure.
#include "../hle/phillip_ai.h"
#include <cstdlib>
namespace gx {
bool true_widescreen_active() { return false; }
float true_widescreen_factor() { return 1.f; }
}
namespace phillip_ai {
void prewarm(unsigned, int, unsigned) {}
bool available(unsigned) { std::abort(); }
bool act(const MuGhostObs&,MuGhostAct&) { std::abort(); }
}
// These fixtures have no disc reader or graphics context.
struct CampaignPage;
namespace local_play {
void live_models(CampaignPage*) { std::abort(); }
void* result_pose(unsigned,bool) { std::abort(); }
}

#pragma once
#include <mutex>

// SDL2-compat replaces a process-wide device list on every SDL_NumJoysticks.
// Share this lock across the Linux input worker, ImGui and local seat discovery.
namespace local_play {
inline std::mutex& scan_mutex() {
    static std::mutex guard;
    return guard;
}
}

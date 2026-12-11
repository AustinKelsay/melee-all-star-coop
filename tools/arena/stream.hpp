#pragma once
#include <cstdint>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <fcntl.h>
#include <sys/mman.h>
#include <unistd.h>

// Private, disposable shared file. One writer per stream. The isolated game
// never opens a network socket outside its loopback namespace.
namespace coop_stream {
struct Page {
    uint64_t heartbeat, pad, audio_frames, frame;
    uint32_t width, height;
    uint8_t reserved[4096 - 40];
    int16_t audio[65536][2];
    uint8_t pixels[3840 * 2160 * 4];
};
static_assert(sizeof(Page) == 4096 + 65536 * 4 + 3840 * 2160 * 4);
inline Page* page() {
    static Page* value = []() -> Page* {
        if (!std::getenv("COOP_STREAM") || std::getenv("COOP_GUEST")) return nullptr;
        int fd = open("/stream", O_RDWR);
        void* data = mmap(nullptr, sizeof(Page), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
        close(fd);
        if (data == MAP_FAILED) { std::perror("remote play"); std::exit(1); }
        return static_cast<Page*>(data);
    }();
    return value;
}
inline uint64_t now() {
    timespec t{};
    clock_gettime(CLOCK_MONOTONIC, &t);
    return uint64_t(t.tv_sec) * 1000000000 + t.tv_nsec;
}
inline bool sample(Page& p, void* dest) {
    const auto stamp = __atomic_load_n(&p.heartbeat, __ATOMIC_ACQUIRE);
    const auto current = now();
    if (!stamp || current < stamp || current - stamp > 250000000) return false;
    const auto pad = __atomic_load_n(&p.pad, __ATOMIC_ACQUIRE);
    std::memcpy(dest, &pad, 8);
    return true;
}
inline void sound(const float* mix, size_t frames) {
    auto p = page();
    if (!p) return;
    auto start = p->audio_frames;
    for (size_t n=0; n<frames; ++n)
        for (size_t ch=0; ch<2; ++ch)
            p->audio[(n + start) % 65536][ch] = int16_t(mix[2*n + ch] * 32767);
    __atomic_store_n(&p->audio_frames, start + frames, __ATOMIC_RELEASE);
}
}

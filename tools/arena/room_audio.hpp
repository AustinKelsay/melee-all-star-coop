#pragma once
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

// Short original sounds. Only the device thread touches the playing voice.
// Like the host menu sounds, use the latest request and the output volume.
namespace room_audio {
enum Cue { none, offer, heal, undo, depart, target1, target2, target3, target4, rush_clear };
struct TargetSound {
    unsigned previous=0;
    Cue update(unsigned count) {
        constexpr Cue hits[]={none,target1,target2,target3,target4,rush_clear};
        const auto cue=count>previous && count<=5 ? hits[count] : none;
        previous=count;
        return cue;
    }
};
inline std::atomic<Cue> request{none};
inline void play(Cue cue) {
    if (std::getenv("COOP_TEST_AUDIO"))
        std::fprintf(stderr,"sanctuary sound %d\n",int(cue));
    request.store(cue,std::memory_order_relaxed);
}

struct Chime {
    float spacing, duration, pitch[3];
};
inline constexpr Chime tones[]={
    {},
    {0,.11f,{880}},
    {.055f,.19f,{659,831,988}},
    {.045f,.11f,{659,494}},
    {.075f,.25f,{392,587,784}},
    {.024f,.13f,{659,988}},
    {.024f,.13f,{784,1175}},
    {.024f,.13f,{880,1319}},
    {.024f,.13f,{988,1480}},
    // The fifth hit leads directly into the fanfare on the single voice.
    {.070f,.25f,{1319,1568,2093}}
};

// Both float and signed short host paths use 16-bit sample units here.
template<class Sample>
void mix(Sample* out, std::size_t frames, int volume, std::uint32_t rate) {
    static Cue voice=none;
    static unsigned index=0;
    if (const Cue cue=request.exchange(none,std::memory_order_relaxed)) {
        voice=cue;
        index=0;
    }
    if (!voice) return;
    if (!rate || volume<=0) { voice=none; return; }
    const auto& chime=tones[voice];
    for (std::size_t f=0;f<frames;++f,++index) {
        const float time=float(index)/rate;
        if (time>=chime.duration+2*chime.spacing) { voice=none; break; }
        float value=0;
        for (int n=0;n<3 && chime.pitch[n];++n) {
            const float t=time-n*chime.spacing;
            if (t<0 || t>=chime.duration) continue;
            const float decay=1-t/chime.duration;
            value+=std::sin(6.2831853f*t*chime.pitch[n])*std::min(1.f,t*250)*decay*decay;
        }
        for (int c=0;c<2;++c) {
            auto& sample=out[2*f+c];
            sample=Sample(std::clamp(float(sample)+value*13*volume,-32768.f,32767.f));
        }
    }
}
}

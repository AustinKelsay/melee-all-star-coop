#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <type_traits>

namespace room_audio {
enum Cue { none, offer, heal, undo, depart, target1, target2, target3, target4, target5,
           rush_clear, cursor, confirm, cancel, ready, enrage,
           tonic, synergy, twist_alert, victory_mvp };
struct TargetSound {
    unsigned previous=0;
    // Two players can break targets between draws. After a longer gap
    // keep the latest pair, leaving room for the clear and a Heart pickup.
    std::array<Cue,3> update(unsigned count,bool cleared=false) {
        constexpr Cue hits[]={none,target1,target2,target3,target4,target5};
        const auto before=previous;
        previous=count;
        if (count<=before || count>5) return {};
        return {hits[count],count>before+1 ? hits[count-1] : none,
                count==5 && cleared ? rush_clear : none};
    }
};

// Original arpeggios. Sweep is the change in frequency over one note.
// A short delay leaves the fifth shatter audible under the clear fanfare.
struct Chime {
    float spacing, duration, pitch[3];
    float gain=1, sweep=0, delay=0;
};
inline constexpr Chime tones[]={
    {},
    {0,.100f,{880}},
    {.044f,.21f,{659,988,1568},1,110},
    {.035f,.12f,{659,494},1,-180},
    {.054f,.28f,{392,784,1175},1,620},
    {.014f,.13f,{659,988,1976},.85f,80},
    {.014f,.13f,{784,1175,2349},.85f,80},
    {.014f,.13f,{880,1319,2637},.85f,80},
    {.014f,.13f,{988,1480,2960},.85f,80},
    {.014f,.13f,{1175,1760,3520},.85f,80},
    {.065f,.25f,{1319,1568,2093},1,0,.055f},
    {.004f,.033f,{1150,1725},.48f,-145},
    {.026f,.14f,{988,1480,1976},.88f},
    {.011f,.12f,{840,630},.8f,-490},
    {.009f,.24f,{523,659,784},.82f},
    {.049f,.22f,{330,311,622},1.1f,-98},
    {.038f,.17f,{784,1175,1568},.71f,45},  // tonic, sparkling G fifth and octave
    {.045f,.31f,{587,740,880},.91f},       // synergy, overlapping D major triad
    {.120f,.115f,{392,587},1.14f,-135},    // twist, two separated down-sweeps
    {.083f,.29f,{523,784,1319},1,0,.014f}  // victory, open C major
};
static_assert(std::size(tones)==victory_mvp+1);

class Mixer {
    static constexpr unsigned capacity=4;
    // Input/confirmed events and the renderer can publish concurrently.
    // Each slot is the entire message. No shared payload or producer lock.
    static_assert(std::atomic<Cue>::is_always_lock_free);
    std::array<std::atomic<Cue>,capacity> requests{{none,none,none,none}};
    struct Voice {
        Cue cue=none, next=none;
        double age=0;
        float fade=1;

        float sample(double step) {
            const auto& sound=tones[cue];
            const float time=float(age)-sound.delay;
            float sum=0;
            for (unsigned n=0;n<3 && sound.pitch[n];++n) {
                const float t=time-n*sound.spacing;
                if (t<0 || t>=sound.duration) continue;
                const float attack=std::min(1.f,t/.003f);
                const float decay=1-t/sound.duration;
                const float phase=t*(sound.pitch[n]+.5f*sound.sweep*t/sound.duration);
                sum+=std::sin(6.2831853f*phase)*attack*attack*(3-2*attack)*decay*decay;
            }
            const float value=sum*sound.gain*fade;
            age+=step;
            if (next!=none) fade-=float(step/.003);
            if (fade<=0 || time>=sound.duration+2*sound.spacing) *this=Voice{next};
            return value;
        }
    };
    // Only the output thread touches the voices. At saturation fade the
    // oldest voice for 3 ms before reusing it, keeping four oscillating cues.
    std::array<Voice,capacity> voices{};
    void start(Cue cue) {
        Voice* oldest=nullptr;
        for (auto& voice:voices) {
            if (!voice.cue) { voice=Voice{cue}; return; }
            if (!voice.next && (!oldest || voice.age>oldest->age)) oldest=&voice;
        }
        if (oldest) oldest->next=cue;
    }
public:
    void play(Cue cue) {
        if (!cue) return;
        for (auto& slot:requests) {
            auto empty=none;
            if (slot.compare_exchange_strong(empty,cue,std::memory_order_relaxed)) return;
        }
        // A burst beyond one device period's capacity drops excess requests.
    }

    template<class Sample>
    void mix(Sample* out,std::size_t frames,int volume,std::uint32_t rate,
             float scale=std::is_floating_point_v<Sample> ? 1.f : 32768.f) {
        for (auto& slot:requests)
            if (auto cue=slot.exchange(none,std::memory_order_relaxed)) start(cue);
        if (!rate || volume<=0) { voices={}; return; }
        const double step=1./rate;
        const float gain=.00042f*std::min(volume,100);
        for (std::size_t f=0;f<frames;++f) {
            bool active=false;
            float sum=0;
            for (auto& voice:voices) if (voice.cue) {
                active=true;
                sum+=voice.sample(step);
            }
            if (!active) break;
            // Soft-limit the wet signal to 25% of full scale. Ease it back
            // near either rail without compressing the music underneath.
            const float wet=gain*sum/(1+.168f*std::abs(sum));
            for (int c=0;c<2;++c) {
                auto& sample=out[2*f+c];
                const float dry=float(sample)/scale;
                const float room=1-(wet>0?dry:-dry);
                const float mixed=dry+wet*std::clamp(4*room,0.f,1.f);
                sample=Sample(std::clamp(mixed*scale,-scale,scale==1 ? 1.f : 32767.f));
            }
        }
    }
};

inline Mixer device;
inline std::atomic<bool> enabled{true};
inline void play(Cue cue) {
    if(!enabled.load()) return;
    if (cue>=offer && cue<=depart && std::getenv("COOP_TEST_AUDIO"))
        std::fprintf(stderr,"sanctuary sound %d\n",int(cue));
    device.play(cue);
}

// Both hosts inject this call before their final PCM conversion. Even the
// float buffers here use signed 16-bit units, unlike normalized float output.
template<class Sample>
void mix(Sample* out,std::size_t frames,int volume,std::uint32_t rate) {
    device.mix(out,frames,volume,rate,32768.f);
}
}

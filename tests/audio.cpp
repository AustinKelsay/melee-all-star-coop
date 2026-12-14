#include "room_audio.hpp"
#include <cassert>
#include <type_traits>
#include <vector>

using namespace room_audio;

template<class Sample>
static void check(unsigned rate) {
    const float scale=std::is_same_v<Sample,float> ? 1.f : 32768.f;
    using Buffer=std::vector<Sample>;
    auto render=[&](Mixer& mixer,int volume=100) {
        Buffer out(rate);
        for (unsigned frame=0;frame<rate/2;frame+=113)
            mixer.mix(out.data()+2*frame,std::min(113u,rate/2-frame),volume,rate);
        return out;
    };
    Mixer mixer;
    Buffer silence(rate);
    for (auto cue:{cursor,confirm,cancel,ready,offer,heal,undo,depart,target1,target2,target3,target4,target5,rush_clear,enrage}) {
        mixer.play(cue);
        const auto out=render(mixer);
        assert(out.front()==0 && out.back()==0 && out!=silence);
        for (unsigned i=0;i<out.size();i+=2) {
            assert(out[i]==out[i+1] && std::abs(float(out[i]))<scale);
            if (i) assert(std::abs(float(out[i])-out[i-2])<.055f*scale);
        }
        assert(render(mixer)==silence);
    }
    for (auto cue:{target1,target2,heal,depart}) mixer.play(cue);
    const auto four=render(mixer);
    for (auto value:four) assert(std::abs(float(value))<scale);
    // Removing any of four simultaneous requests changes the first 20 ms.
    for (auto skip:{target1,target2,heal,depart}) {
        for (auto cue:{target1,target2,heal,depart}) if (cue!=skip) mixer.play(cue);
        const auto three=render(mixer);
        assert(!std::equal(four.begin(),four.begin()+rate/25,three.begin()));
    }
    // A second hit 80 ms later must leave the first tail intact at the
    // buffer boundary. The new voice starts at exactly zero.
    Mixer reference;
    mixer.play(target1);
    reference.play(target1);
    Buffer pair(rate),single(rate);
    const unsigned offset=rate*80/1000;
    mixer.mix(pair.data(),offset,100,rate);
    mixer.play(target2);
    mixer.mix(pair.data()+2*offset,rate/2-offset,100,rate);
    reference.mix(single.data(),rate/2,100,rate);
    assert(std::equal(pair.begin(),pair.begin()+2*offset+2,single.begin()));
    assert(pair!=single);
    mixer.play(ready);
    const auto loud=render(mixer);
    mixer.play(ready);
    const auto quiet=render(mixer,25);
    for (unsigned i=0;i<rate;++i) assert(std::abs(4.f*quiet[i]-loud[i])<=3);
    mixer.play(depart);
    Buffer hot(rate);
    mixer.mix(hot.data(),128,100,rate);
    mixer.play(heal);
    assert(render(mixer,0)==silence && render(mixer)==silence);
    mixer.play(confirm);
    mixer.mix(hot.data(),128,100,0);
    assert(render(mixer)==silence);
    for (unsigned i=0;i<rate;i+=2) {
        hot[i]=Sample(.99f*scale);
        hot[i+1]=Sample(-.99f*scale);
    }
    for (int i=0;i<12;++i) {
        mixer.play(ready);
        mixer.mix(hot.data()+i*512,256,100,rate);
    }
    for (unsigned i=0;i<rate;i+=2) {
        assert(hot[i]>0 && hot[i]<scale && hot[i+1]<0 && hot[i+1]>-scale);
    }
}

int main() {
    for (unsigned rate:{32000,44100,48000}) {
        check<float>(rate);
        check<int16_t>(rate);
    }
    std::puts("PASS four voices, envelopes, headroom, volume and mute at 32/44.1/48 kHz");
}

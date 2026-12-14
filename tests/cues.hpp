#pragma once
#include "room_audio.hpp"
#include <cassert>
#include <initializer_list>
#include <vector>

// Drain a full half-second so the next redraw has no residual tails.
static void expect_cues(std::initializer_list<room_audio::Cue> cues) {
    room_audio::Mixer expected;
    for (auto cue:cues) expected.play(cue);
    std::vector<float> actual(32000),reference(32000);
    room_audio::device.mix(actual.data(),16000,100,32000);
    expected.mix(reference.data(),16000,100,32000);
    assert(actual==reference);
}

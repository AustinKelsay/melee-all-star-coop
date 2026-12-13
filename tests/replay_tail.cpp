#include "replay_tail.hpp"
#include "probe.hpp"
#include <cassert>
#include <vector>

int main() {
    // The partner reply contains [current, current-1, ..., current-6].
    // After six predictions the next advance needs at least one new input.
    for (int latest=10;latest<=180;++latest) {
        int frame=latest+1;
        while (frame<=latest+8 && coop_probe::partner_history_fits(frame,latest,7)) ++frame;
        assert(frame==latest+7);
        assert(frame-(latest+1)<7);
        assert(coop_probe::partner_history_fits(frame,latest+1,7));
    }
    // Retry at 211. The host received through 204 and predicted P2 idle.
    // The corrected C-stick changes P2's action on 207..211.
    std::vector<int> actions;
    int ends = 0;
    auto save = [&](uint8_t command, const uint8_t* data, uint32_t) {
        if (command == 0x38) actions.push_back(data[8]);
        if (command == 0x39) ++ends;
    };
    coop_probe::ReplayTail replay;
    auto frame = [&](int number, uint8_t action, int stable) {
        uint8_t data[12] = {0,0,0,uint8_t(number),1,0,22,0,action};
        replay.event(0x3a, data, 12, save);
        replay.event(0x38, data, 9, save);
        data[4] = 0;
        data[7] = uint8_t(stable);
        replay.event(0x3c, data, 8, save);
    };
    auto ko = [&] {
        uint8_t data[] = {3,255,1,0,3,2};
        replay.event(0x39, data, 6, save);
    };
    replay.begin(true);
    assert(replay.confirmed_frame(212)==204);
    for (int f = 204; f <= 211; ++f) frame(f, 14, 204);
    ko();
    frame(212, 99, 205); // Post-game display, outside the playable recording.
    assert(replay.pending() && !ends);
    for (int f = 205; f <= 211; ++f) frame(f, f >= 207 ? 63 : 14, f);
    ko();
    assert(replay.pending() && !ends);
    assert(replay.replaced_ends() == 1);
    replay.report(save);
    replay.report(save);
    assert(!replay.pending() && ends == 1);
    assert(actions == std::vector<int>({14,14,14,63,63,63,63,63}));

    // A predicted KO can disappear. The original ending must not leak into
    // a later finish or the next game.
    actions.clear();
    replay.begin(true);
    frame(10, 14, 9);
    ko();
    frame(10, 63, 10);
    assert(!replay.pending());
    for (int f = 11; f <= 30; ++f) frame(f, 63, f);
    assert(!actions.empty() && actions.front() == 63 && ends == 1);
    ko();
    replay.report(save);
    assert(actions == std::vector<int>(21, 63) && ends == 2);
    replay.begin(true);
    frame(1, 14, 0);
    ko();
    replay.begin(false);
    assert(replay.confirmed_frame(212)==211);
    frame(1, 63, 1);
    ko();
    assert(ends == 3 && actions.size() == 22 && actions.back() == 63);

    replay.begin(true);
    assert(replay.replaced_ends() == 0);
    frame(1, 63, 1);
    uint8_t disconnect[] = {7, 0, 0, 0, 0, 0};
    replay.event(0x39, disconnect, 6, save);
    assert(ends == 4 && !replay.pending());

    // Provisional portal exits must disappear just like provisional KOs.
    replay.begin(true);
    actions.clear();
    frame(14, 44, 8);
    uint8_t portal[]={6,255,0,0,0,0};
    replay.event(0x39,portal,6,save);
    assert(replay.pending() && ends==4 && actions.empty());
    frame(14, 40, 10);
    frame(15, 40, 11);
    assert(!replay.pending() && replay.replaced_ends()==1);
    replay.event(0x39,portal,6,save);
    replay.report(save);
    replay.report(save);
    assert(ends==5 && actions==std::vector<int>({40,40}));
}

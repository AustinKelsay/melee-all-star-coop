#pragma once
#include <cstdint>
#include <deque>
#include <vector>

namespace coop_probe {
// A team KO (3) or portal exit (6) sends Game End before ReportGame. The game can
// still roll back and replace that ending. Hold the seven-frame prediction
// window plus the current frame, including any provisional ending.
class ReplayTail {
    struct Event { uint8_t command; std::vector<uint8_t> data; };
    struct Frame { int32_t number; std::vector<Event> events; };
    std::deque<Frame> frames;
    bool enabled = false;
    unsigned corrections = 0;

    template<class Sink> void flush_one(Sink save) {
        for (const auto& e : frames.front().events)
            save(e.command, e.data.data(), uint32_t(e.data.size()));
        frames.pop_front();
    }

public:
    static constexpr int delay=8;
    int confirmed_frame(int frame) const { return frame-(enabled ? delay : 1); }
    void begin(bool paired) {
        frames.clear();
        enabled = paired;
        corrections = 0;
    }
    bool pending() const {
        return !frames.empty() && frames.back().events.back().command == 0x39;
    }
    unsigned replaced_ends() const { return corrections; }

    template<class Sink>
    void event(uint8_t command, const uint8_t* p, uint32_t size, Sink save) {
        if (!enabled) return save(command, p, size);
        if (command == 0x3a && size >= 4) {
            const auto number = int32_t(uint32_t(p[0]) << 24 | uint32_t(p[1]) << 16 |
                                        uint32_t(p[2]) << 8 | p[3]);
            if (pending()) {
                if (number > frames.back().number) return; // GAME! display only
                ++corrections;
            }
            // Rollback replaces whole frames. A fighter present in a prediction
            // need not have any events at all in the corrected frame.
            while (!frames.empty() && frames.back().number >= number) frames.pop_back();
            if (frames.size() == delay) flush_one(save);
            frames.push_back({number, {}});
        } else if (pending()) {
            return;
        }
        if (frames.empty()) return save(command, p, size);
        frames.back().events.push_back({command, {p, p + size}});
        // Keep other end methods (disconnect, timeout) on their usual path.
        if (command == 0x39 && (size != 6 || (p[0] != 3 && p[0] != 6))) report(save);
    }

    template<class Sink> void report(Sink save) {
        enabled = false;
        while (!frames.empty()) flush_one(save);
    }
};
}

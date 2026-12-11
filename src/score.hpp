#pragma once
#include <array>
#include <algorithm>
#include <cmath>
#include <map>

namespace campaign {
struct Totals {
    unsigned kos = 0;
    double dealt = 0, taken = 0;
};

class Round {
    struct Sample { float damage; unsigned stocks, attacker; };
    std::array<std::map<int, Sample>, 4> ports;
    friend struct Score;
public:
    void observe(int frame, unsigned port, float damage, unsigned stocks, unsigned attacker) {
        if (port < ports.size() && std::isfinite(damage) && damage >= 0)
            ports[port][frame] = {damage, stocks, attacker};
    }
};

struct Score {
    std::array<Totals, 2> players{};
    unsigned rounds = 0, team_kos = 0;

    // Only call after the game report. Re-simulated frames have already
    // replaced the predictions. The countdown is the baseline for each port.
    bool accept(unsigned number, const Round& round) {
        if (number != rounds + 1) return false;
        for (const auto& port : round.ports)
            if (port.size() < 2 || port.begin()->first >= 0) return false;
        for (unsigned p=0; p<4; ++p) {
            const auto& samples = round.ports[p];
            auto prev = samples.begin()->second;
            for (const auto& entry : samples) {
                const auto& s = entry.second;
                const auto delta = std::max(0.f, s.damage - prev.damage);
                if (p < 2) players[p].taken += delta;
                else {
                    const bool ko = s.stocks < prev.stocks;
                    team_kos += ko;
                    if (s.attacker < 2) {
                        players[s.attacker].dealt += delta;
                        players[s.attacker].kos += ko;
                    }
                }
                prev = s;
            }
        }
        ++rounds;
        return true;
    }
};
}

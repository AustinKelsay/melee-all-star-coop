#pragma once
#include "run.hpp"
#include <array>
#include <iterator>
#include <algorithm>
#include <cmath>
#include <map>
#include <optional>

namespace campaign {
struct Totals {
    unsigned kos = 0;
    double dealt = 0, taken = 0;
};

class Round {
    struct Sample {
        float damage;
        unsigned stocks, attacker, hits=0;
    };
    std::array<std::map<int, Sample>, 4> ports;
    friend struct Score;
public:
    struct Team {
        int frame;
        std::array<std::optional<unsigned>,2> damage{};
    };

    std::optional<Team> latest_team() const {
        if (ports[0].empty() || ports[1].empty()) return {};
        Team team{std::max(ports[0].rbegin()->first, ports[1].rbegin()->first)};
        for (unsigned i=0; i<2; ++i) {
            const auto& [frame, sample] = *ports[i].rbegin();
            // An eliminated port may stop reporting. Never mix live frames.
            if (!sample.stocks) continue;
            if (frame!=team.frame || sample.damage>65535) return {};
            team.damage[i]=static_cast<unsigned>(sample.damage);
        }
        return team;
    }

    std::optional<Credit> credit(bool reversed=false) const {
        Credit result;
        int frame[2]{};
        for (unsigned i=0; i<2; ++i) {
            const auto& samples=ports[2+i];
            if (samples.size()<2 || samples.begin()->first>=0 || samples.begin()->second.stocks!=1)
                return {};
            auto last=std::prev(samples.end());
            result.hits |= last->second.hits;
            if (!last->second.stocks) {
                // Knocked-out ports may send trailing zero-stock samples.
                while (last!=samples.begin() && !std::prev(last)->second.stocks) --last;
                ++result.outs;
                if (last->second.attacker<2) ++result.kos[last->second.attacker];
            }
            frame[i]=last->first;
        }
        if (result.outs)
            result.gap=unsigned(std::max(frame[0],frame[1]))-unsigned(std::min(frame[0],frame[1]));
        if (reversed) {
            std::swap(result.kos[0],result.kos[1]);
            result.hits=(result.hits&1u)<<1 | (result.hits&2u)>>1;
        }
        return result;
    }

    void observe(int frame, unsigned port, float damage, unsigned stocks, unsigned attacker) {
        if (port>=ports.size() || !std::isfinite(damage) || damage<0) return;
        auto& samples=ports[port];
        auto it=samples.insert_or_assign(frame,Sample{damage,stocks,attacker}).first;
        if (port<2) return;
        // Store the cumulative hit mask so the HUD never scans the fight.
        // A correction rebuilds just the affected tail, including the next delta.
        if (it==samples.begin()) ++it;
        for (; it!=samples.end(); ++it) {
            auto& s=it->second;
            const auto& prev=std::prev(it)->second;
            s.hits=prev.hits;
            if (it->first>=0 && prev.stocks && s.damage>prev.damage && s.attacker<2)
                s.hits |= 1u<<s.attacker;
        }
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

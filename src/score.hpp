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
    unsigned deaths = 0, saved = 0;
};

// Enemy slots in Arena can be swapped. Keep both the display and the
// confirmed result in the order of the named opponents on the route.
struct RivalStocks {
    std::array<unsigned,2> left{};
    unsigned total=0;
    unsigned taken() const { return total-left[0]-left[1]; }

    static std::optional<RivalStocks> read(const Encounter& fight, bool swapped,
                                           unsigned first, unsigned second) {
        if (!fight.extra_stocks() && fight.twist!=Twist::enrage) return {};
        if (swapped) std::swap(first,second);
        const auto a=fight.stocks(fight.opponents[0]), b=fight.stocks(fight.opponents[1]);
        if (first>a || second>b) return {};
        return RivalStocks{{first,second},a+b};
    }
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

    // A live estimate only. A corrected frame can restore a spent stock.
    std::optional<RivalStocks> rivals(const Encounter& fight, bool swapped) const {
        if (ports[2].empty() || ports[3].empty()) return {};
        const auto& [a,first]=*ports[2].rbegin();
        const auto& [b,second]=*ports[3].rbegin();
        if ((a<b && first.stocks) || (b<a && second.stocks)) return {};
        return RivalStocks::read(fight,swapped,first.stocks,second.stocks);
    }

    // Physical ports, as used by the controllers. A possible KO is not
    // enough. Even the last trailing post must be outside rollback, and
    // any later report with a live stock overrides the earlier loss.
    bool rival_out(unsigned port, int confirmed) const {
        if (port<2 || port>=ports.size()) return false;
        const auto& samples=ports[port];
        if (samples.empty() || !samples.begin()->second.stocks) return false;
        const auto& [frame,last]=*samples.rbegin();
        return frame>=0 && frame<=confirmed && last.stocks==0;
    }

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

    std::optional<Credit> credit(bool reversed=false, std::array<unsigned,2> opening={1,1}) const {
        Credit result;
        int frame[2]{};
        for (unsigned i=0; i<2; ++i) {
            const auto& samples=ports[2+i];
            if (opening[i]<1 || opening[i]>2 || samples.size()<2 || samples.begin()->first>=0 ||
                samples.begin()->second.stocks!=opening[i])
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
    std::array<Totals, 2> players{}, last{};
    std::array<bool, 2> fell{};
    unsigned processed = 0, rounds = 0, team_kos = 0;
    struct {
        RivalStocks last{};
        unsigned tries=0, best=0;
    } finale;

    // Only call after the game report. Re-simulated frames have already
    // replaced the predictions. The countdown is the baseline for each port.
    bool accept(unsigned number, const Round& round, std::optional<RivalStocks> result={},
                bool reversed=false, std::optional<std::array<bool, 2>> confirmed_fell={}) {
        if (!number || number <= processed) return false;
        for (const auto& port : round.ports)
            if (port.size() < 2 || port.begin()->first >= 0) return false;
        processed = number;
        last={};
        const auto player=[reversed](unsigned port) { return reversed ? 1-port : port; };
        for (unsigned p=0; p<4; ++p) {
            const auto& samples = round.ports[p];
            auto prev = samples.begin()->second;
            if (p<2) {
                const auto seat=player(p);
                fell[seat]=confirmed_fell ? (*confirmed_fell)[seat] : !samples.rbegin()->second.stocks;
                last[seat].deaths=fell[seat];
                last[seat].saved=!fell[seat];
            }
            for (const auto& entry : samples) {
                const auto& s = entry.second;
                const auto delta = std::max(0.f, s.damage - prev.damage);
                if (p < 2) last[player(p)].taken += delta;
                else {
                    const bool ko = s.stocks < prev.stocks;
                    team_kos += ko;
                    if (s.attacker < 2) {
                        last[player(s.attacker)].dealt += delta;
                        last[player(s.attacker)].kos += ko;
                    }
                }
                prev = s;
            }
        }
        for (unsigned i=0;i<2;++i) {
            players[i].dealt+=last[i].dealt;
            players[i].taken+=last[i].taken;
            players[i].kos+=last[i].kos;
            players[i].deaths+=last[i].deaths;
            players[i].saved+=last[i].saved;
        }
        if (result) {
            finale.last=*result;
            ++finale.tries;
            finale.best=std::max(finale.best,result->taken());
        }
        ++rounds;
        return true;
    }
};
}

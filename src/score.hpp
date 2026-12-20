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
    std::array<unsigned,3> left{};
    unsigned total=0;
    unsigned taken() const { return total-left[0]-left[1]-left[2]; }

    static std::optional<RivalStocks> read(const Encounter& fight, bool swapped,
                                           unsigned first, unsigned second, unsigned third=0) {
        if (!fight.solo_stocks && !fight.extra_stocks() && fight.twist!=Twist::enrage) return {};
        if (swapped) std::swap(first,second);
        RivalStocks result{{first,second,third}};
        for (unsigned i=0;i<3;++i) {
            if (i>=fight.enemy_count) { result.left[i]=0; continue; }
            auto stocks=fight.stocks(fight.opponents[i]);
            if (result.left[i]>stocks) return {};
            result.total+=stocks;
        }
        return result;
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
    unsigned players=2, enemies=2;
    void configure(const Encounter& f,bool solo) {
        enemies=f.enemy_count;
        players=solo ? 1 : 2;
    }
    bool active(unsigned p) const {
        return p<players || p==2 || (p==3 && enemies>=2) || (p==1 && enemies==3);
    }
    struct Team {
        int frame;
        std::array<std::optional<unsigned>,2> damage{};
    };

    // A live estimate only. A corrected frame can restore a spent stock.
    std::optional<RivalStocks> rivals(const Encounter& fight, bool swapped) const {
        int frame=ports[2].empty() ? 0 : ports[2].rbegin()->first;
        unsigned left[3]{};
        for (unsigned i=0;i<fight.enemy_count;++i) {
            const auto& samples=ports[i==2 ? 1 : i+2];
            if (samples.empty()) return {};
            frame=std::max(frame,samples.rbegin()->first);
            left[i]=samples.rbegin()->second.stocks;
        }
        for (unsigned i=0;i<fight.enemy_count;++i)
            if (left[i] && ports[i==2 ? 1 : i+2].rbegin()->first!=frame) return {};
        return RivalStocks::read(fight,swapped,left[0],left[1],left[2]);
    }

    // Physical ports, as used by the controllers. A possible KO is not
    // enough. Even the last trailing post must be outside rollback, and
    // any later report with a live stock overrides the earlier loss.
    bool rival_out(unsigned port, int confirmed) const {
        if (port<players || !active(port)) return false;
        const auto& samples=ports[port];
        if (samples.empty() || !samples.begin()->second.stocks) return false;
        const auto& [frame,last]=*samples.rbegin();
        return frame>=0 && frame<=confirmed && last.stocks==0;
    }

    std::optional<Team> latest_team() const {
        if (ports[0].empty() || (players==2 && ports[1].empty())) return {};
        Team team{players==1 ? ports[0].rbegin()->first : std::max(ports[0].rbegin()->first, ports[1].rbegin()->first)};
        for (unsigned i=0; i<players; ++i) {
            const auto& [frame, sample] = *ports[i].rbegin();
            // An eliminated port may stop reporting. Never mix live frames.
            if (!sample.stocks) continue;
            if (frame!=team.frame || sample.damage>65535) return {};
            team.damage[i]=static_cast<unsigned>(sample.damage);
        }
        return team;
    }

    std::optional<Credit> credit(bool reversed=false, std::array<unsigned,2> opening={1,1}, unsigned third=1) const {
        Credit result;
        int frame[3]{};
        for (unsigned i=0; i<enemies; ++i) {
            const auto& samples=ports[i==2 ? 1 : 2+i];
            const auto start=i==2 ? third : opening[i];
            if (start<1 || start>(players==1 ? 3u : 2u) || samples.size()<2 || samples.begin()->first>=0 ||
                samples.begin()->second.stocks!=start)
                return {};
            auto last=std::prev(samples.end());
            result.hits |= last->second.hits;
            if (!last->second.stocks) {
                // Knocked-out ports may send trailing zero-stock samples.
                while (last!=samples.begin() && !std::prev(last)->second.stocks) --last;
                ++result.outs;
                if (last->second.attacker<players) ++result.kos[last->second.attacker];
            }
            frame[i]=last->first;
        }
        if (result.outs)
            result.gap=unsigned(*std::max_element(frame,frame+enemies))-unsigned(*std::min_element(frame,frame+enemies));
        if (reversed) {
            std::swap(result.kos[0],result.kos[1]);
            result.hits=(result.hits&1u)<<1 | (result.hits&2u)>>1;
        }
        return result;
    }

    void observe(int frame, unsigned port, float damage, unsigned stocks, unsigned attacker) {
        if (!active(port) || !std::isfinite(damage) || damage<0) return;
        auto& samples=ports[port];
        auto it=samples.insert_or_assign(frame,Sample{damage,stocks,attacker}).first;
        if (port<players) return;
        // Store the cumulative hit mask so the HUD never scans the fight.
        // A correction rebuilds just the affected tail, including the next delta.
        if (it==samples.begin()) ++it;
        for (; it!=samples.end(); ++it) {
            auto& s=it->second;
            const auto& prev=std::prev(it)->second;
            s.hits=prev.hits;
            if (it->first>=0 && prev.stocks && s.damage>prev.damage && s.attacker<players)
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
        for (unsigned p=0;p<4;++p) {
            const auto& port=round.ports[p];
            if (round.active(p) && (port.size()<2 || port.begin()->first>=0)) return false;
        }
        processed = number;
        last={};
        const auto player=[reversed](unsigned port) { return reversed ? 1-port : port; };
        for (unsigned p=0; p<4; ++p) {
            if (!round.active(p)) continue;
            const auto& samples = round.ports[p];
            auto prev = samples.begin()->second;
            if (p<round.players) {
                const auto seat=player(p);
                fell[seat]=confirmed_fell ? (*confirmed_fell)[seat] : !samples.rbegin()->second.stocks;
                last[seat].deaths=fell[seat];
                last[seat].saved=!fell[seat];
            }
            for (const auto& entry : samples) {
                const auto& s = entry.second;
                const auto delta = std::max(0.f, s.damage - prev.damage);
                if (p < round.players) last[player(p)].taken += delta;
                else {
                    const bool ko = s.stocks < prev.stocks;
                    team_kos += ko;
                    if (s.attacker < round.players) {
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

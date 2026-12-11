#pragma once
#include "panel.hpp"
#include <vector>

namespace campaign {
// Arena supplies ordered reliable delivery. Keep readiness separate from the
// committed Rest votes, which still travel on the campaign's vote channel.
using Packet = std::vector<std::uint8_t>;
constexpr std::uint8_t menu_kind = 0xe2;

inline Packet describe(const Panel& p, unsigned seat, std::uint64_t run, bool online) {
    Packet m{menu_kind, 1, std::uint8_t(seat), std::uint8_t(p.screen)};
    for (unsigned i=0; i<8; ++i) m.push_back(run >> (i*8));
    for (unsigned i=0; i<4; ++i) m.push_back(p.ballot >> (i*8));
    m.push_back(p.fighter[seat]);
    m.push_back(std::uint8_t(p.choice[seat]));
    m.push_back(p.locked[seat] | p.opted[seat]<<1 | online<<2);
    return m;
}

class PeerMenu {
    Packet remote;
public:
    bool receive(const Packet& m, unsigned local) {
        if (m.size()!=19 || m[0]!=menu_kind || m[1]!=1 || m[2]!=1-local ||
            m[3]>unsigned(Screen::interrupted) || m[16]>=26 || m[17]>2 || m[18]>7)
            return false;
        remote = m;
        return true;
    }
    bool apply(Panel& p, unsigned local, std::uint64_t run) const {
        if (remote.empty() || remote[3]!=unsigned(p.screen)) return false;
        for (unsigned i=0; i<8; ++i) if (remote[4+i]!=std::uint8_t(run >> (i*8))) return false;
        for (unsigned i=0; i<4; ++i) if (remote[12+i]!=std::uint8_t(p.ballot >> (i*8))) return false;
        const unsigned other = 1-local;
        p.fighter[other] = remote[16];
        p.choice[other] = Choice(remote[17]);
        p.locked[other] = remote[18]&1;
        p.opted[other] = remote[18]&2;
        return remote[18]&4;
    }
};
}

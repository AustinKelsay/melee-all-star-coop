#pragma once
#include "panel.hpp"
#include <vector>

namespace campaign {
// Arena supplies ordered reliable delivery. Keep readiness separate from the
// committed Rest votes, which still travel on the campaign's vote channel.
using Packet = std::vector<std::uint8_t>;
constexpr std::uint8_t menu_kind = 0xe2;

inline Packet describe(const Panel& p, unsigned seat, std::uint64_t run, bool online) {
    Packet m{menu_kind, 2, std::uint8_t(seat), std::uint8_t(p.screen)};
    for (unsigned i=0; i<8; ++i) m.push_back(run >> (i*8));
    for (unsigned i=0; i<4; ++i) m.push_back(p.ballot >> (i*8));
    m.push_back(p.fighter[seat]);
    m.push_back(std::uint8_t(p.choice[seat]));
    m.push_back(p.locked[seat] | p.opted[seat]<<1 | online<<2 | p.placed[seat]<<3);
    m.push_back(seat ? 0 : p.team_color);
    return m;
}

class PeerMenu {
    Packet remote;
public:
    bool receive(const Packet& m, unsigned local) {
        if (m.size()!=20 || m[0]!=menu_kind || m[1]!=2 || m[2]!=1-local ||
            m[3]>unsigned(Screen::interrupted) || m[16]>=26 || m[17]>2 || m[18]>15 ||
            m[19]>(m[2] ? 0 : 2))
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
        p.placed[other]=remote[18]&8;
        if (!other) p.team_color=remote[19];
        p.choice[other] = Choice(remote[17]);
        p.locked[other] = remote[18]&1;
        p.opted[other] = remote[18]&2;
        return remote[18]&4;
    }
};

// ReportGame arrives only after the engine's rollback window has elapsed.
// Compare the campaign-relevant fields, never the guessed state of a live frame.
constexpr std::uint8_t result_kind = 0xe3;
struct ChallengeCheck {
    Challenge goal = Challenge::none;
    unsigned hearts = 0;
    bool reward = false;
    std::optional<Credit> credit{};
};
inline Packet outcome(unsigned game, unsigned frames, std::array<std::uint8_t,4> stocks,
                      std::array<unsigned,2> damage, ChallengeCheck check = {}) {
    Packet m{result_kind, 2};
    for (auto value : {game,frames})
        for (unsigned i=0; i<4; ++i) m.push_back(value >> (8*i));
    m.insert(m.end(), stocks.begin(), stocks.end());
    for (auto value : damage) {
        m.push_back(value);
        m.push_back(value >> 8);
    }
    // Compare the proposed reward and shared inventory before either side pays out.
    m.push_back(std::uint8_t(check.goal));
    m.push_back(std::uint8_t(check.hearts));  // At most 5 + 8 on Extended.
    m.push_back(check.reward);
    if (check.credit) {
        // Keep existing result packets intact. Doubles peers also compare
        // attribution and the exact interval between enemy eliminations.
        m[1]=4;
        const auto& c=*check.credit;
        for (auto value:{c.hits,c.kos[0],c.kos[1],c.outs}) m.push_back(std::uint8_t(value));
        for (unsigned i=0;i<4;++i) m.push_back(c.gap>>(8*i));
    }
    return m;
}

// The transport scene number is distinct from the campaign Encounter. A
// split replays Rest with a new ballot but the same Encounter and resources.
constexpr unsigned portal_bytes = 2 + 4+4+8+4+4+4+4+4 + 2;
inline Packet portal_outcome(unsigned game, unsigned frames, EncounterId visit,
                             unsigned ballot, unsigned hearts, std::array<unsigned,2> damage,
                             std::array<Choice,2> votes) {
    Packet m{result_kind,3};
    m.reserve(portal_bytes);
    auto append=[&](std::uint64_t value, unsigned width=4) {
        for (unsigned i=0;i<width;++i) m.push_back(std::uint8_t(value>>(8*i)));
    };
    append(game);
    append(frames);
    append(visit.run,8);
    append(visit.encounter);
    append(ballot);
    append(hearts);
    for (auto n:damage) append(n);
    for (auto choice:votes) append(unsigned(choice),1);
    return m;
}

class ResultGate {
    Packet local, peer;
    bool delivered = false;
    bool conflict = false;
public:
    void record(const Packet& report) { local = report; }
    bool receive(const Packet& m, unsigned game) {
        if (m.size()<2 || m[0]!=result_kind) return false;
        if (!(m[1]==2 && m.size()==21) && !(m[1]==3 && m.size()==portal_bytes) &&
            !(m[1]==4 && m.size()==29)) return false;
        for (unsigned i=0; i<4; ++i) if (m[2+i]!=std::uint8_t(game >> (8*i))) return false;
        if (peer.empty()) peer = m;
        else if (peer != m) conflict = true;
        return true;
    }
    const Packet& pending() const { return local; }
    bool needs_send() const { return !delivered && !local.empty(); }
    void sent() { delivered = true; }
    bool ready() const { return delivered && !local.empty() && !peer.empty(); }
    bool matches() const { return ready() && !conflict && local == peer; }
};
}

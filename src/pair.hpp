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
    m.push_back(p.screen==Screen::decision ? p.selection[seat] : std::uint8_t(p.choice[seat]));
    m.push_back(p.locked[seat] | p.opted[seat]<<1 | online<<2 | p.placed[seat]<<3);
    m.push_back(seat ? 0 : p.team_color);
    return m;
}

class PeerMenu {
    Packet remote;
public:
    bool receive(const Packet& m, unsigned local) {
        if (m.size()!=20 || m[0]!=menu_kind || m[1]!=2 || m[2]!=1-local ||
            m[3]>unsigned(Screen::decision) || m[16]>=26 ||
            m[17]>(m[3]==unsigned(Screen::decision)?Market::reroll:2u) || m[18]>15 ||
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
        if (p.screen==Screen::decision) p.selection[other]=remote[17];
        else p.choice[other] = Choice(remote[17]);
        p.locked[other] = remote[18]&1;
        p.opted[other] = remote[18]&2;
        return remote[18]&4;
    }
};

// Cursor snapshots are cosmetic. A committed choice is a separate reliable
// message that compares all offers and resources before either seat spends.
constexpr std::uint8_t decision_kind=0xe4;
class DecisionExchange {
    struct Inbound {
        unsigned ballot=0;
        Packet packet;
        bool conflict=false;
    };
    std::array<Inbound,2> queued{};
    unsigned sent=0, locked=0;

    static Packet evidence(const Run& run, unsigned seat, unsigned option) {
        const auto& c=*run.classic();
        const auto& map=run.journey();
        Packet m{decision_kind,1,std::uint8_t(seat),std::uint8_t(option)};
        auto add=[&](std::uint64_t v,unsigned n=1) {
            for (unsigned i=0;i<n;++i) m.push_back(std::uint8_t(v>>(8*i)));
        };
        add(run.id().run,8);
        add(run.id().encounter,4);
        add(run.ballot(),4);
        add(unsigned(run.decision()));
        add(unsigned(c.mode));
        add(c.seed,4);
        add(c.length);
        add(unsigned(c.difficulty));
        add(unsigned(c.stages));
        add(unsigned(c.ai));
        add(unsigned(c.items));
        add(unsigned(c.lineup));
        add(unsigned(c.goals));
        add(unsigned(c.finale));
        if (c.special!=SpecialFreq::off) {
            add(unsigned(c.special));
            add(c.twist_mask);
        }
        if (c.modifiers() || c.ai_rules()) add(c.modifiers()+6*c.ai_rules());
        add(run.number());
        add(run.hearts());
        for (auto p:{Player::a,Player::b}) add(run.damage(p),4);
        // Two path bits, three receipt bits and one reroll bit per visit.
        for (unsigned i=0;i<map.choice.size();++i) {
            const auto& stop=map.markets[i];
            add(map.choice[i] | (stop.receipt<<2) | (stop.rerolled<<5));
        }
        if (c.mode==Mode::roguelike) {
            const auto& bag=map.inventory;
            add(bag.coins,2);
            add(bag.earned,2);
            add(bag.owned,2);
            add(unsigned(bag.next_tonic));
            add(bag.seed_wins);
            const auto& market=map.markets[run.number()];
            for (auto offer:market.shop) { add(unsigned(offer.item)); add(offer.price); }
            for (auto offer:market.event) { add(unsigned(offer.item)); add(offer.price); }
        }
        for (const auto& fight:{run.upcoming(),map.alternative[run.number()]}) {
            add(fight.stage,4);
            for (auto id:fight.opponents) add(id);
            add(fight.level);
            add(unsigned(fight.challenge));
            add(fight.boosted);
            add(fight.captain);
            add(unsigned(fight.path));
            add(fight.bounty);
            add(unsigned(fight.finale));
        }
        return m;
    }
public:
    bool receive(const Packet& m, const Run& run) {
        if (m.empty() || m[0]!=decision_kind) return false;
        if (run.mode()==Mode::classic || m.size()<20 || m.size()>=128) return true;
        auto read=[&](unsigned pos,unsigned count) {
            std::uint64_t value=0;
            for (unsigned i=0;i<count;++i) value |= std::uint64_t(m[pos+i])<<(8*i);
            return value;
        };
        const auto b=unsigned(read(16,4));
        // The peer may already have processed our report or prior vote.
        if (read(4,8)!=run.id().run || read(12,4)!=run.id().encounter ||
            b<run.ballot() || b>run.ballot()+1) return true;
        auto& msg=queued[b%2];
        if (msg.ballot!=b) msg={b,m,false};
        else if (msg.packet!=m) msg.conflict=true;
        return true;
    }
    template<class Sender>
    bool tick(Run& run, unsigned seat, int pick, const Sender& send) {
        if (run.decision()==Decision::none) return true;
        const auto b=run.ballot();
        const auto& msg=queued[b%2];
        if (msg.ballot==b && (msg.conflict || !run.can_choose(msg.packet[3]) ||
            msg.packet!=evidence(run,1-seat,msg.packet[3]))) return false;
        if (sent!=b && pick>=0) {
            if (!run.can_choose(unsigned(pick))) return false;
            if (!send(evidence(run,seat,pick))) return true;
            sent=b;
            locked=unsigned(pick);
        }
        if (sent==b && msg.ballot==b) {
            run.choose(run.id(),b,Player(seat),locked);
            run.choose(run.id(),b,Player(1-seat),msg.packet[3]);
        }
        return true;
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
    m.push_back(std::uint8_t(check.hearts));  // Shared supply including path and upgrade rewards.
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

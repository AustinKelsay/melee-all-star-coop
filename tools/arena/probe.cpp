#include "probe.hpp"
#include "run.hpp"
#include <cstdlib>
#include <cstdio>
#include <string_view>

namespace coop_probe {
using namespace campaign;
namespace {
Run run;
Player seats[2];
unsigned active = 0;

bool option(const char* name) {
    auto value = std::getenv("COOP_PROBE");
    return value && std::string_view(value) == name;
}

void stop() {
    run.disconnect(run.id());
    std::fprintf(stderr, "coop: interrupted\n");
}
}

bool duo() { return option("duo"); }

namespace {
// A private two-seat, one-Run fixture. Arena's reliable room link can deliver
// a vote before this machine receives its own final ReportGame.
constexpr uint8_t vote_kind = 0xe1;
std::array<std::optional<Choice>, 2> received;
void show_next() {
    std::fprintf(stderr, "coop: next A %u B %u hearts %u\n",
                 run.damage(Player::a), run.damage(Player::b), run.hearts());
}
}

void link_lost() {
    if (run.phase() != Phase::rest) return;
    run.disconnect(run.id());
    if (run.phase() == Phase::interrupted)
        std::fprintf(stderr, "coop: peer left at Rest, interrupted, hearts %u\n", run.hearts());
}

bool receive_vote(const std::vector<uint8_t>& m) {
    if (m.empty() || m[0] != vote_kind) return false;
    if (m.size() != 5 || m[1] != run.id().run || m[2] != run.id().encounter ||
        m[3] < run.ballot() || m[3] > received.size() || m[4] > unsigned(Choice::heal_b))
        return true;
    auto& slot = received[m[3] - 1];
    if (!slot) slot = static_cast<Choice>(m[4]);
    return true;
}

void vote_tick(unsigned index, const std::function<bool(const std::vector<uint8_t>&)>& send) {
    if (run.phase() != Phase::rest || index > 1) return;
    static unsigned sent = 0, ticks = 0;
    const auto id = run.id();
    const auto ballot = run.ballot();
    const char* script = std::getenv("COOP_VOTES");
    if (!script || ballot > received.size()) return stop();
    const auto me = seats[index];
    const auto other = seats[1-index];
    ++ticks;
    if (ticks == 180)
        std::fprintf(stderr, "coop: still waiting ballot %u hearts %u\n", ballot, run.hearts());
    const std::string_view votes(script);
    if (sent != ballot && ballot <= votes.size() && (me == Player::a || ticks >= 60)) {
        const auto choice = static_cast<uint8_t>(votes[ballot - 1] - '0');
        if (choice > unsigned(Choice::heal_b)) return stop();
        if (!send({vote_kind, uint8_t(id.run), uint8_t(id.encounter), uint8_t(ballot), choice})) return;
        std::fprintf(stderr, "coop: sent ballot %u player %u choice %u tick %u\n",
                     ballot, unsigned(me), choice, ticks);
        run.confirm(id, ballot, me, static_cast<Choice>(choice));
        sent = ballot;
    }
    auto& remote = received[ballot - 1];
    if (remote) {
        std::fprintf(stderr, "coop: received ballot %u player %u choice %u\n",
                     ballot, unsigned(other), unsigned(*remote));
        run.confirm(id, ballot, other, *remote);
        remote.reset();
    }
    if (run.ballot() != ballot) {
        std::fprintf(stderr, "coop: split vote hearts %u\n", run.hearts());
        ticks = 0;
    }
    if (run.phase() == Phase::fight) show_next();
}

bool enabled() {
    return duo() || option("fixture") || option("save") || option("heal-a") || option("heal-b") || option("victory");
}

unsigned stage(const std::string& match) {
    return match == "arena:ARENA#0:0" || option("victory") ? 28 : 8;
}

bool ended() { return run.phase() != Phase::fight; }

void cancel_setup() {
    if (ended()) return;
    active = 0;
    run.disconnect(run.id());
    std::fprintf(stderr, "coop: setup cancelled before play\n");
}

bool ready(unsigned games) {
    return run.phase() == Phase::fight && games + 1 == run.id().encounter;
}

bool setup(const std::string& match, const std::string& first, const std::string& second,
           std::vector<uint8_t>& block) {
    const auto encounter = run.id().encounter;
    if (run.phase() != Phase::fight || match != "arena:ARENA#0:" + std::to_string(encounter - 1)
        || block.size() < 0x60 + 4 * 0x24
        || !((first == "ARENA#0" && second == "ARENA#1") ||
             (first == "ARENA#1" && second == "ARENA#0"))) {
        stop();
        return false;
    }
    const bool reversed = std::getenv("COOP_REVERSE") != nullptr;
    seats[0] = (first == "ARENA#0") != reversed ? Player::a : Player::b;
    seats[1] = seats[0] == Player::a ? Player::b : Player::a;
    for (unsigned i = 0; i < 4; ++i) {
        auto* slot = block.data() + 0x60 + i * 0x24;
        if (slot[1] != (i < 2 ? 0 : 1) || slot[9] != (i < 2 ? 0 : 1)) {
            stop();
            return false;
        }
        slot[2] = 1;
        unsigned damage = i < 2 ? run.damage(seats[i]) : 0;
        // A high-damage CPU fixture makes a scripted first win practical.
        if (i >= 2 && !option("fixture") && (encounter == 1 || option("victory"))) damage = 300;
        if (i == 0 && encounter == 2 && std::getenv("COOP_MISMATCH")) ++damage;
        slot[0x10] = damage >> 8;
        slot[0x11] = damage & 255;
    }
    active = encounter;
    return true;
}

void report(unsigned game, int end, int winner, const uint8_t* players) {
    if (!active || active != game || active != run.id().encounter) return;
    active = 0;
    if (end != 3 || winner < -1) return stop();
    // ReportGame has four nine-byte player records. Use stock outcome and
    // the synchronized percent, never the damage dealt statistic.
    auto finish = [&](unsigned port) {
        const auto* p = players + port * 9;
        Finish f{seats[port], std::nullopt};
        if (p[1]) f.damage = (unsigned(p[7]) << 8) | p[8];
        std::fprintf(stderr, "coop: game %u port %u stocks %u sync %u percent %u\n",
                     game, port, p[1], p[6], f.damage.value_or(0));
        return f;
    };
    auto a = finish(0);
    auto b = finish(1);
    if (game == 1 && option("fixture")) {
        std::fprintf(stderr, "coop: synthetic first win\n");
        a = {Player::a, 37};
        b = {Player::b, 81};
    }
    auto id = run.id();
    run.finish(id, a, b);
    if (run.phase() == Phase::rest) {
        if (duo()) return;  // Each peer supplies only its own choice over the Arena link.
        const Choice choice = option("heal-a") ? Choice::heal_a :
                              option("heal-b") ? Choice::heal_b : Choice::save;
        run.confirm(id, run.ballot(), Player::a, choice);
        run.confirm(id, run.ballot(), Player::b, choice);
        show_next();
    } else {
        std::fprintf(stderr, "coop: %s\n", run.phase() == Phase::victory ? "victory" : "defeat");
    }
}
}

#include "probe.hpp"
#include "play.hpp"
#include <map>
#include <cstring>
#include "run.hpp"
#include "score.hpp"
#include "pair.hpp"
#include <chrono>
#include <cstdlib>
#include <cstdio>
#include <string_view>

namespace coop_probe {
using namespace campaign;
namespace {
Run run;
Round round_stats;
Score score;
Player seats[2];
unsigned active = 0;
unsigned planned = 0;
ResultGate gate;
Finish first_finish{}, second_finish{};
std::chrono::steady_clock::time_point deadline;
void commit(Finish a, Finish b);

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
std::map<unsigned, Choice> received;
unsigned sent = 0, ticks = 0;
void show_next() {
    std::fprintf(stderr, "coop: next A %u B %u hearts %u\n",
                 run.damage(Player::a), run.damage(Player::b), run.hearts());
}
}

bool menu_tick(unsigned seat, unsigned games, uint8_t& fighter, const local_play::Send& send) {
    if (!local_play::enabled()) return true;
    if (run.phase() == Phase::fight && !gate.pending().empty()) {
        if (gate.needs_send() && send(gate.pending())) gate.sent();
        if (gate.ready() || std::chrono::steady_clock::now() >= deadline) {
            if (gate.matches()) {
                std::fprintf(stderr, "coop: confirmed game %u with peer\n", next_game());
                commit(first_finish, second_finish);
            } else {
                std::fprintf(stderr, "coop: %s game %u\n", gate.ready() ? "result mismatch" : "result timeout", next_game());
                stop();
            }
            gate = {};
        }
    }
    const auto prior = run.id().run;
    const bool started = local_play::tick(seat, games, fighter, run, score, send);
    if (prior != run.id().run) {
        received.clear();
        score = {};
        ticks = sent = 0;
    }
    return started;
}
uint8_t opponent(bool host) { return run.upcoming().opponents[host ? 0 : 1]; }
unsigned encounter() { return run.upcoming_number(); }
unsigned next_game() { return local_play::base() + encounter(); }

void link_lost() {
    if (local_play::enabled() && run.phase() == Phase::fight) return stop();
    if (run.phase() != Phase::rest) return;
    run.disconnect(run.id());
    if (run.phase() == Phase::interrupted)
        std::fprintf(stderr, "coop: peer left at Rest, interrupted, hearts %u\n", run.hearts());
}

bool receive_vote(const std::vector<uint8_t>& m) {
    if (local_play::receive_menu(m)) return true;
    if (!m.empty() && m[0] == result_kind) {
        if (local_play::paired() && run.phase() == Phase::fight && (active || !gate.pending().empty()))
            gate.receive(m, next_game());
        return true;
    }
    if (m.empty() || m[0] != vote_kind) return false;
    if (m.size() != 11 || m[1] != run.id().encounter || m[2] > unsigned(Choice::heal_b)) return true;
    uint32_t attempt, ballot;
    std::memcpy(&attempt, m.data()+3, 4);
    std::memcpy(&ballot, m.data()+7, 4);
    if (attempt == run.id().run && ballot >= run.ballot() && ballot <= run.ballot()+1)
        received.emplace(ballot, static_cast<Choice>(m[2]));
    return true;
}

void vote_tick(unsigned index, const std::function<bool(const std::vector<uint8_t>&)>& send) {
    if (run.phase() != Phase::rest || index > 1) return;
    const auto id = run.id();
    const auto ballot = run.ballot();
    const char* script = std::getenv("COOP_VOTES");
    if (!script && !local_play::enabled()) return stop();
    const auto me = seats[index];
    const auto other = seats[1-index];
    ++ticks;
    if (ticks == 180)
        std::fprintf(stderr, "coop: still waiting ballot %u hearts %u\n", ballot, run.hearts());
    int pick = -1;
    if (local_play::enabled()) pick = local_play::vote(unsigned(me), ballot);
    else if (ballot <= std::strlen(script) && (me == Player::a || ticks >= 60))
        pick = script[ballot - 1] - '0';
    if (sent != ballot && pick >= 0) {
        const auto choice = static_cast<uint8_t>(pick);
        if (choice > unsigned(Choice::heal_b)) return stop();
        std::vector<uint8_t> message(11);
        message[0] = vote_kind;
        message[1] = uint8_t(id.encounter);
        message[2] = choice;
        const uint32_t attempt = id.run;
        std::memcpy(message.data()+3, &attempt, 4);
        std::memcpy(message.data()+7, &ballot, 4);
        if (!send(message)) return;
        std::fprintf(stderr, "coop: sent ballot %u player %u choice %u tick %u\n",
                     ballot, unsigned(me), choice, ticks);
        run.confirm(id, ballot, me, static_cast<Choice>(choice));
        sent = ballot;
    }
    auto remote = received.find(ballot);
    if (remote != received.end()) {
        std::fprintf(stderr, "coop: received ballot %u player %u choice %u\n",
                     ballot, unsigned(other), unsigned(remote->second));
        run.confirm(id, ballot, other, remote->second);
        received.erase(remote);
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

unsigned stage(const std::string&) {
    return option("victory") ? route.front().stage : run.upcoming().stage;
}

// During a retry the old selection is still polled while bot edits travel
// over the room link. Only accept a lock after Arena has rebuilt its plan.
void plan_ready(unsigned game) { planned = game; }
bool ended() {
    return !gate.pending().empty() || run.phase() != Phase::fight || planned != next_game();
}

void cancel_setup() {
    if (ended()) return;
    active = 0;
    run.disconnect(run.id());
    std::fprintf(stderr, "coop: setup cancelled before play\n");
}

bool ready(unsigned games) {
    return gate.pending().empty() && run.phase() == Phase::fight && games + 1 == next_game();
}

bool setup(const std::string& match, const std::string& first, const std::string& second,
           std::vector<uint8_t>& block) {
    const auto encounter = run.id().encounter;
    if (run.phase() != Phase::fight || match != "arena:ARENA#0:" + std::to_string(next_game() - 1)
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
        if (i >= 2 && (!local_play::enabled() || local_play::assist()) && !option("fixture") && (encounter == 1 || option("victory"))) damage = 300;
        if (i == 0 && encounter == 2 && std::getenv("COOP_MISMATCH")) ++damage;
        slot[0x10] = damage >> 8;
        slot[0x11] = damage & 255;
    }
    round_stats = {};
    active = next_game();
    return true;
}

// Slippi post-frame payload excludes the event byte. Ignore followers.
void post_frame(const uint8_t* p, uint32_t size) {
    if (!active || !local_play::enabled() || size < 33 || p[5]) return;
    auto u32 = [](const uint8_t* b) {
        return uint32_t(b[0])<<24 | uint32_t(b[1])<<16 | uint32_t(b[2])<<8 | b[3];
    };
    const auto bits = u32(p+21);
    float damage;
    std::memcpy(&damage, &bits, sizeof damage);
    round_stats.observe(int32_t(u32(p)), p[4], damage, p[32], p[31]);
}

void report(unsigned game, unsigned frames, int end, int winner, const uint8_t* players) {
    if (!active || active != game || active != next_game()) return;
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
    if (local_play::paired()) {
        first_finish = a;
        second_finish = b;
        gate.record(outcome(game, frames, {players[1],players[10],players[19],players[28]},
                            {a.damage.value_or(0),b.damage.value_or(0)}));
        deadline = std::chrono::steady_clock::now() + std::chrono::seconds(15);
        return;
    }
    commit(a,b);
}

namespace {
void commit(Finish a, Finish b) {
    const auto game = next_game();
    auto id = run.id();
    run.finish(id, a, b);
    if (local_play::enabled() && score.accept(id.encounter, round_stats)) {
        std::fprintf(stderr,"score: game %u cpu outs %u",game,score.team_kos);
        for (const auto& player : score.players)
            std::fprintf(stderr," | %u KO %.2f dealt %.2f taken",player.kos,player.dealt,player.taken);
        std::fprintf(stderr,"\n");
    }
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
}

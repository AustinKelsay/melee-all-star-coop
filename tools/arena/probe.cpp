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

bool enabled() {
    return option("fixture") || option("save") || option("heal-a") || option("heal-b") || option("victory");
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
        const Choice choice = option("heal-a") ? Choice::heal_a :
                              option("heal-b") ? Choice::heal_b : Choice::save;
        run.confirm(id, run.ballot(), Player::a, choice);
        run.confirm(id, run.ballot(), Player::b, choice);
        std::fprintf(stderr, "coop: next A %u B %u hearts %u\n",
                     run.damage(Player::a), run.damage(Player::b), run.hearts());
    } else {
        std::fprintf(stderr, "coop: %s\n", run.phase() == Phase::victory ? "victory" : "defeat");
    }
}
}

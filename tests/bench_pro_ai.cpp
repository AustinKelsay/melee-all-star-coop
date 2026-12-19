#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <numeric>
#include <string>
#include <vector>

#include "host.h"
#include "updater.h"
#include "probe.hpp"
#include "mu_ghost_ai.h"

namespace host {
std::atomic<unsigned> loads{0};
void log(const char* format, ...) {
    if (std::strstr(format, " loaded in ")) ++loads;
}
double now_seconds() {
    using clock = std::chrono::steady_clock;
    static const auto t0 = clock::now();
    return std::chrono::duration<double>(clock::now() - t0).count();
}
namespace updater {
bool fetch_verified(const std::string&, const std::string&, const std::string&, std::string* why) {
    if (why) *why = "disabled in benchmark";
    return false;
}
}
}
namespace yougame { bool active() { return false; } }
namespace coop_probe {
bool duo() { return true; }
bool pack=false, boss=false;
bool bosses_enabled() { return pack; }
bool boss_rival(unsigned slot) { return boss && slot==2; }
void guard_rival(const MuGhostObs&,MuGhostAct&) {}
unsigned rival_target(MuGhostObs&) { return 4; }
bool sleeping_rival(const MuGhostObs&) { return false; }
bool enraged() { return false; }
unsigned rival_delay() { return 0; }
}

// Compile the real production implementation directly for both micro and end-to-end benchmarks.
#include "phillip_ai.cpp"

namespace {

static uint64_t fnv1a_bytes(uint64_t h, const void* data, size_t n) {
    const auto* p = static_cast<const uint8_t*>(data);
    for (size_t i = 0; i < n; ++i) {
        h ^= p[i];
        h *= 1099511628211ull;
    }
    return h;
}

static uint64_t hash_act(uint64_t h, const MuGhostAct& a) {
    h = fnv1a_bytes(h, &a.lx, sizeof(a.lx));
    h = fnv1a_bytes(h, &a.ly, sizeof(a.ly));
    h = fnv1a_bytes(h, &a.cx, sizeof(a.cx));
    h = fnv1a_bytes(h, &a.cy, sizeof(a.cy));
    h = fnv1a_bytes(h, &a.l, sizeof(a.l));
    h = fnv1a_bytes(h, &a.r, sizeof(a.r));
    h = fnv1a_bytes(h, &a.buttons, sizeof(a.buttons));
    return h;
}

static MuGhostObs make_obs(uint32_t frame, uint8_t slot, uint8_t pro, uint8_t self_kind, uint8_t opp_kind, bool with_items) {
    MuGhostObs o{};
    o.version = MU_GHOST_VERSION;
    o.slot = slot;
    o.pro = pro;
    o.frame = frame;
    o.match_frame = int32_t(frame);
    o.stage = (frame / 100) % 2 == 0 ? 31 : 8; // Battlefield / Yoshi's Story (Randall)
    o.fod_left = 18.5f;
    o.fod_right = 24.0f;

    o.self.kind = self_kind;
    o.self.motion = uint16_t(0x0E + (frame % 20));
    o.self.hurtbox = (frame % 30 == 0) ? 1 : 0;
    o.self.num[0] = -35.0f + float(frame % 70);
    o.self.num[1] = float(frame % 15);
    o.self.num[2] = (frame % 40 < 20) ? 1.0f : -1.0f;
    o.self.num[3] = float((frame / 5) % 140);
    o.self.num[4] = 60.0f - float(frame % 25);
    o.self.num[8] = (frame % 7 == 0) ? 1.0f : 0.0f;
    o.self.num[9] = (frame % 7 == 0) ? 1.0f : 2.0f;

    o.opp.kind = opp_kind;
    o.opp.motion = uint16_t(0xC7 + (frame % 3)); // exercises tech-masking path
    o.opp.hurtbox = 0;
    o.opp.num[0] = 35.0f - float(frame % 60);
    o.opp.num[1] = float((frame * 3) % 20);
    o.opp.num[2] = -1.0f;
    o.opp.num[3] = float((frame / 4) % 120);
    o.opp.num[4] = 55.0f;
    o.opp.num[8] = (frame % 5 == 0) ? 1.0f : 0.0f;
    o.opp.num[9] = 2.0f;

    if (with_items) {
        o.item_count = 8;
        for (int i = 0; i < 8; ++i) {
            // Rotate spawns periodically to exercise item slot assign/free churn.
            o.items[i].spawn = uint32_t(100 + i + (frame / 16) * 2);
            o.items[i].kind = uint16_t(0x36 + (i % 6));
            o.items[i].state = uint8_t(i % 4);
            o.items[i].x = -40.0f + 10.0f * i + float(frame % 10);
            o.items[i].y = 5.0f + float((frame + i) % 12);
        }
    }
    return o;
}

struct Stats {
    double mean = 0, p50 = 0, p95 = 0, p99 = 0, max = 0;
};

static Stats summarize(std::vector<double> xs) {
    Stats s;
    if (xs.empty()) return s;
    std::sort(xs.begin(), xs.end());
    s.mean = std::accumulate(xs.begin(), xs.end(), 0.0) / double(xs.size());
    auto pct = [&](double p) {
        const size_t i = std::min(xs.size() - 1, size_t(p * double(xs.size() - 1)));
        return xs[i];
    };
    s.p50 = pct(0.50);
    s.p95 = pct(0.95);
    s.p99 = pct(0.99);
    s.max = xs.back();
    return s;
}

// Fixed-noise controller fingerprints from the pinned policies. Check outside
// the timed sections, including the catch-up inputs in the concurrent cases.
static void check_hash(const char* label, uint64_t actual, uint64_t expected) {
    if (actual == expected) return;
    std::fprintf(stderr, "FAIL: %s controller hash %016llx, expected %016llx\n",
                 label, (unsigned long long)actual, (unsigned long long)expected);
    std::exit(1);
}

static void bench_policy(const std::string& file, uint8_t self_kind, uint8_t opp_kind, bool with_items,
                         uint64_t expected) {
    const phillip_ai::Policy* pol = phillip_ai::load_policy(file);
    if (!pol) {
        std::fprintf(stderr, "FAIL: %s missing or failed to load\n", file.c_str());
        std::exit(1);
    }
    phillip_ai::Buffers buf;
    phillip_ai::Memory mem;
    std::mt19937 rng(0x9E3779B9u);
    phillip_ai::start(*pol, buf);

    constexpr int kWarmup = 40;
    constexpr int kSteps = 300;
    std::vector<double> t_obs, t_run, t_dec, t_tot;
    t_obs.reserve(kSteps);
    t_run.reserve(kSteps);
    t_dec.reserve(kSteps);
    t_tot.reserve(kSteps);

    uint64_t hash = 14695981039346656037ull;
    for (int i = 0; i < kWarmup + kSteps; ++i) {
        const MuGhostObs o = make_obs(uint32_t(i + 1), 2, 0, self_kind, opp_kind, with_items);
        const double s0 = host::now_seconds();
        phillip_ai::observe(*pol, buf, o, 0, i == 0, rng, mem, 1.0f);
        const double s1 = host::now_seconds();
        const bool ok_run = phillip_ai::run(*pol, buf);
        const double s2 = host::now_seconds();
        const MuGhostAct a = ok_run ? phillip_ai::decode(*pol, buf) : MuGhostAct{};
        const double s3 = host::now_seconds();
        if (!ok_run) {
            std::fprintf(stderr, "FAIL: run() failed for %s\n", file.c_str());
            std::exit(1);
        }
        if (i >= kWarmup) {
            hash = hash_act(hash, a);
            t_obs.push_back((s1 - s0) * 1e6);
            t_run.push_back((s2 - s1) * 1e6);
            t_dec.push_back((s3 - s2) * 1e6);
            t_tot.push_back((s3 - s0) * 1e6);
        }
    }
    check_hash(file.c_str(), hash, expected);
    const Stats obs = summarize(t_obs);
    const Stats rn = summarize(t_run);
    const Stats dec = summarize(t_dec);
    const Stats tot = summarize(t_tot);
    std::printf("MICRO %-32s %-7s obs=%6.1f  run=%7.1f  dec=%5.1f | tot mean=%7.1f p50=%7.1f p95=%7.1f p99=%7.1f max=%7.1f us | hash=%016llx\n",
                file.c_str(), with_items ? "8items" : "0items",
                obs.mean, rn.mean, dec.mean,
                tot.mean, tot.p50, tot.p95, tot.p99, tot.max,
                (unsigned long long)hash);
}

struct SlotSpec {
    uint8_t slot;
    uint8_t pro;
    uint8_t self_kind;
    uint8_t opp_kind;
};

static void bench_concurrent(const char* label, const std::vector<SlotSpec>& slots, bool with_items,
                             bool rollback_bursts, uint64_t expected) {
    constexpr int kWarmup = 30;
    constexpr int kFrames = 240;
    // Start at a high, distinct frame base per scenario so PolicyClock cleanly restarts.
    static uint32_t base_frame = 1000;
    base_frame += 10000;

    std::vector<double> frame_us;
    std::vector<double> burst_ms;
    frame_us.reserve(kFrames);

    uint64_t hash = 14695981039346656037ull;
    // Prime slots with reset=true on first frame.
    for (int f = 0; f < kWarmup + kFrames; ++f) {
        const double t0 = host::now_seconds();
        for (const SlotSpec& sp : slots) {
            MuGhostObs o = make_obs(base_frame + uint32_t(f), sp.slot, sp.pro, sp.self_kind, sp.opp_kind, with_items);
            o.reset = (f == 0) ? 1 : 0;
            MuGhostAct out{};
            if (!phillip_ai::act(o, out)) {
                std::fprintf(stderr, "FAIL: act() returned false for %s slot %u\n", label, sp.slot);
                std::exit(1);
            }
            if (f >= kWarmup) hash = hash_act(hash, out);
        }
        const double dt = (host::now_seconds() - t0) * 1e6;
        if (f >= kWarmup) frame_us.push_back(dt);
    }

    if (rollback_bursts) {
        // Measure 20 consecutive 7-frame rollback catch-up bursts (140 frames total, no pacing sleep).
        for (int b = 0; b < 20; ++b) {
            const double b0 = host::now_seconds();
            for (int step = 0; step < 7; ++step) {
                const uint32_t fr = base_frame + uint32_t(kWarmup + kFrames + b * 7 + step);
                for (const SlotSpec& sp : slots) {
                    MuGhostObs o = make_obs(fr, sp.slot, sp.pro, sp.self_kind, sp.opp_kind, with_items);
                    MuGhostAct out{};
                    if (!phillip_ai::act(o, out)) {
                        std::fprintf(stderr, "FAIL: burst act() failed for %s\n", label);
                        std::exit(1);
                    }
                    hash = hash_act(hash, out);
                }
            }
            burst_ms.push_back((host::now_seconds() - b0) * 1e3);
        }
    }

    check_hash(label, hash, expected);
    const Stats st = summarize(frame_us);
    if (rollback_bursts) {
        const Stats bs = summarize(burst_ms);
        std::printf("MULTI %-26s frame mean=%7.1f p50=%7.1f p95=%7.1f p99=%7.1f us | 7f-burst mean=%6.2f p95=%6.2f max=%6.2f ms | hash=%016llx\n",
                    label, st.mean, st.p50, st.p95, st.p99, bs.mean, bs.p95, bs.max, (unsigned long long)hash);
    } else {
        std::printf("MULTI %-26s frame mean=%7.1f p50=%7.1f p95=%7.1f p99=%7.1f max=%7.1f us | hash=%016llx\n",
                    label, st.mean, st.p50, st.p95, st.p99, st.max, (unsigned long long)hash);
    }
}

// act() queues immediately. Its first blocking deadline is the meaningful hitch.
static void first_answer(const std::string& mode) {
    using namespace phillip_ai;
    const auto start = host::now_seconds();
    if (mode != "cold") {
        prewarm(5, 2);
        if (mode == "exit") {
            // Exit from the roster without ever calling act(), with more work queued.
            prewarm(3, 1);
            prewarm(0, 22);
            return;
        }
        if (mode == "warm") {
            std::unique_lock<std::mutex> lk(g_policy_mutex);
            const bool complete = g_wake.wait_for(lk, std::chrono::seconds(10), [] { return g_pending.empty(); });
            lk.unlock();
            if (!complete || host::loads != 1) {
                std::fprintf(stderr, "FAIL: prewarm did not load exactly one Wizzrobe session\n");
                std::exit(1);
            }
        }
    }
    const auto ready = host::now_seconds();
    double first = 0, due = 0;
    uint64_t hash = 14695981039346656037ull;
    for (unsigned f = 0; f < 64; ++f) {
        if (mode != "cold") prewarm(5, 2);
        auto o = make_obs(500 + f, 2, 5, 2, 1, true);
        o.reset = f == 0;
        MuGhostAct out{};
        const auto before = host::now_seconds();
        if (!act(o, out) || bool(out.buttons & MU_GHOST_ACT_OWN_RECOVERY) != (f >= 21)) {
            std::fprintf(stderr, "FAIL: Wizzrobe missed frame %u in %s\n", f, mode.c_str());
            std::exit(1);
        }
        if (!f) first = host::now_seconds() - before;
        if (f == 21) due = host::now_seconds() - before;
        hash = hash_act(hash, out);
    }
    std::printf("START %-5s prepare=%6.2f ms first act=%5.2f ms first due=%6.2f ms loads=%u hash=%016llx\n",
                mode.c_str(), (ready-start)*1000, first*1000, due*1000, host::loads.load(), (unsigned long long)hash);
    if (host::loads != 1 || hash != 0x3c1e811d26c040a5ull) {
        std::fprintf(stderr, "FAIL: Wizzrobe startup parity or session count changed\n");
        std::exit(1);
    }
}

} // namespace

// Exercise the production selector on local placeholders, without ORT or downloads.
static int selection(const std::string& root) {
    using namespace phillip_ai;
    coop_probe::pack=coop_probe::boss=true;
    const std::string boss=root+"/boss";
    std::filesystem::create_directory(boss);
    setenv("MELEE_PRO_AI_DIR",root.c_str(),1);
    setenv("MELEE_PRO_AI_BOSS_DIR",boss.c_str(),1);
    setenv("MELEE_PRO_AI_LARGE","0",1);
    g_catalog_state=1;
    auto add=[&](std::string file, std::vector<int> matchups, int priority) {
        Entry e;
        e.kind=matchups.empty()?"imitation":"rl";
        e.file=file;
        e.character=1;
        e.name[3]=4;
        e.priority=priority;
        e.heavy=priority==2;
        e.opponents=matchups;
        g_catalog.push_back(e);
        std::ofstream((matchups.empty()?root:boss)+"/"+file).put('x');
    };
    add("base.onnx",{},1);
    add("heavy.onnx",{1,18},2);
    add("cody.onnx",{1},4);
    auto expect=[](unsigned seat,int opponent,const char* file) {
        const auto* e=choose(3,seat,1,opponent);
        if (!e || e->file!=file) {
            std::fprintf(stderr,"P%u expected %s, got %s\n",seat+1,file,e?e->file.c_str():"none");
            std::exit(1);
        }
    };
    expect(1,1,"base.onnx");
    expect(3,1,"base.onnx");
    expect(2,1,"cody.onnx");
    expect(2,18,"heavy.onnx");
    expect(2,10,"base.onnx");
    const std::string plus=root+"/plus";
    std::filesystem::create_directory(plus);
    setenv("MELEE_PRO_AI_BOSS_PLUS_DIR",plus.c_str(),1);
    add("light.onnx",{18},3);
    std::filesystem::rename(boss+"/light.onnx",plus+"/light.onnx");
    expect(2,18,"heavy.onnx");
    setenv("MELEE_PRO_AI_HEAVY","0",1);
    expect(2,18,"light.onnx");
    expect(2,1,"cody.onnx");
    coop_probe::boss=false;
    expect(2,18,"base.onnx");
    coop_probe::boss=true;
    std::filesystem::remove(boss+"/cody.onnx");
    expect(2,1,"base.onnx");
    setenv("MELEE_PRO_AI_HEAVY","1",1);
    expect(2,1,"heavy.onnx");
    std::filesystem::remove(boss+"/heavy.onnx");
    expect(2,1,"base.onnx");
    return 0;
}

// Real ORT, verified local Fox model, deliberately unreadable RL fixture.
// The worker must warm both, fall back and keep producing pads through
// Enrage and an 18 -> 21 -> 18 frame transition on the same seat.
static int transition(const std::string& root) {
    using namespace phillip_ai;
    setenv("MELEE_PRO_AI_BOSS_DIR",root.c_str(),1);
    const std::string heavy="fox_d21_v6.2.onnx";
    std::ofstream(root+"/"+heavy).put('x');
    prewarm(3,1,1u<<18);
    {
        std::unique_lock<std::mutex> lock(g_policy_mutex);
        if (!g_wake.wait_for(lock,std::chrono::seconds(10),[]{ return g_pending.empty(); }) ||
            !g_policies.count(heavy) || g_policies.at(heavy) || host::loads!=1) return 1;
    }
    for (unsigned f=0;f<100;++f) {
        coop_probe::boss=f>=30;
        auto o=make_obs(f,2,3,1,f<65?18:10,false);
        MuGhostAct a{}, repeat{};
        auto& seat=g_slot[2];
        const bool rl=f>=30 && f<65;
        if (!act(o,a) || !act(o,repeat) || hash_act(0,a)!=hash_act(0,repeat) ||
            (seat.entry->file==heavy)!=rl || seat.generation!=1 ||
            bool(a.buttons & MU_GHOST_ACT_OWN_RECOVERY)!=(f>=18)) {
            std::fprintf(stderr,"Policy transition failed at frame %u\n",f);
            return 1;
        }
        // Frames 0..29 are due at 18..47, then three neutral frames.
        // The 21-frame queue drains through frame 85. The first free
        // deadline for a new 18-frame input is 86 (observation 68).
        if (f>=18) {
            MuGhostAct expected{};
            if (f<48 || f>=51) {
                const unsigned due=f-(f>=51 && f<86 ? 21 : 18);
                std::lock_guard<std::mutex> lock(seat.m);
                const auto& answer=seat.answers[due % kHistory];
                if (!answer.ready || answer.frame!=due || seat.last_due!=due) {
                    std::fprintf(stderr,"Wrong deadline at %u, expected observation %u, got %u\n",
                                 f,due,seat.last_due);
                    return 1;
                }
                expected=answer.act;
            }
            expected.buttons|=MU_GHOST_ACT_OWN_RECOVERY;
            if (hash_act(0,a)!=hash_act(0,expected)) return 1;
        }
        if (f==56 && seat.playing!=seat.fallback) return 1;
    }
    return 0;
}

int main(int argc, char** argv) {
    if (argc==3 && std::string(argv[1])=="selection") return selection(argv[2]);
    setenv("MELEE_PRO_AI_FIXED_NOISE", "0.37", 1);
    setenv("MELEE_PRO_AI_NO_DOWNLOAD", "1", 1);
    if (!std::getenv("MELEE_PRO_AI_DIR")) {
        if (std::filesystem::exists(".local/pro-ai-plus/ProAI/catalog.json"))
            setenv("MELEE_PRO_AI_DIR", ".local/pro-ai-plus/ProAI", 1);
        else if (std::filesystem::exists(".local/pro-ai/ProAI/catalog.json"))
            setenv("MELEE_PRO_AI_DIR", ".local/pro-ai/ProAI", 1);
    }
    if (!phillip_ai::runtime_ready()) {
        std::fprintf(stderr, "FAIL: ONNX Runtime not found beside bench-pro-ai\n");
        return 1;
    }
    phillip_ai::read_catalog();
    if (argc==3 && std::string(argv[1])=="transition") {
        coop_probe::pack=true;
        return transition(argv[2]);
    }
    const bool plus = std::filesystem::exists(phillip_ai::pro_dir() + "cptfalcon_d21_wizzrobe_v1_b50.onnx");
    phillip_ai::prewarm(99, 2); // unavailable
    phillip_ai::prewarm(3, 2);  // wrong character
    if (plus) first_answer(argc > 1 ? argv[1] : "warm");
    if (argc > 1) return 0;
    if (plus) {
        // Duplicate menu requests for two rivals and a partner must share the sessions.
        auto request = [] {
            phillip_ai::prewarm(3, 1);
            phillip_ai::prewarm(0, 22);
            phillip_ai::prewarm(5, 2);
        };
        std::thread other(request);
        request();
        other.join();
        std::unique_lock<std::mutex> lock(phillip_ai::g_policy_mutex);
        if (!phillip_ai::g_wake.wait_for(lock, std::chrono::seconds(10), [] {
                return phillip_ai::g_pending.empty();
            }) || host::loads != 3) {
            std::fprintf(stderr, "FAIL: expected exactly three prewarmed sessions\n");
            return 1;
        }
    }

    std::printf("=== Pro AI Single-Step Micro-Benchmark (fixed noise 0.37, 300 steps after 40 warmup) ===\n");
    // Default controller models (Fox, Marth, Yoshi) + custom_v1 models (Falco, Luigi, Sheik, Captain Falcon)
    bench_policy("fox_d18_imitation_v3.onnx", 1, 18, false, 0x7a87bc24cc92a845ull);
    bench_policy("marth_d18_imitation_v3.onnx", 18, 1, false, 0xa38732eccabf3785ull);
    bench_policy("yoshi_d18_imitation_v3.onnx", 14, 1, false, 0xb7de4def4fd743a5ull);
    bench_policy("falco_d18_mang0_v1.onnx", 22, 1, false, 0xa37b4c9944ecf7e5ull);
    bench_policy("falco_d18_mang0_v1.onnx", 22, 1, true, 0xa37b4c9944ecf7e5ull);
    // Older packs can include Luigi and Sheik without Captain Falcon.
    if (plus || std::filesystem::exists(phillip_ai::pro_dir() + "luigi_d18_rapmonster_v1_b50.onnx"))
        bench_policy("luigi_d18_rapmonster_v1_b50.onnx", 17, 1, true, 0x8132f02d7288c685ull);
    if (plus || std::filesystem::exists(phillip_ai::pro_dir() + "sheik_d18_jmook_v1_b50.onnx"))
        bench_policy("sheik_d18_jmook_v1_b50.onnx", 7, 1, true, 0xbd573442d7d43b43ull);
    if (plus)
        bench_policy("cptfalcon_d21_wizzrobe_v1_b50.onnx", 2, 1, true, 0x858132a8ae255365ull);

    std::printf("\n=== Pro AI End-to-End Multi-Slot Concurrent Benchmark (phillip_ai::act) ===\n");
    // Pro IDs: 0=mang0(Falco), 1=zain(Marth), 3=cody(Fox), 4=amsa(Yoshi), 5=wizzrobe(Captain Falcon), 6=rapmonster(Luigi), 7=jmook(Sheik)
    bench_concurrent("1-AI Fox",              {{2, 3, 1, 18}}, false, false, 0x4503ee33b98dca25ull);
    bench_concurrent("2-AI Fox+Falco",        {{2, 3, 1, 18}, {3, 0, 22, 1}}, true, true, 0xbc4b8c3f66a84125ull);
    bench_concurrent("2-AI Double-Fox",       {{2, 3, 1, 18}, {3, 3, 1, 22}}, false, true, 0xc82165ff6cd883e5ull);
    bench_concurrent("3-AI Marth+Fox+Falco",  {{1, 1, 18, 1}, {2, 3, 1, 18}, {3, 0, 22, 1}}, true, true, 0xd3fc3d85a4e6e2c5ull);
    if (plus) bench_concurrent("1-AI Captain Falcon",   {{2, 5, 2, 1}}, true, true, 0xae32bd2caf300c65ull);
    return 0;
}

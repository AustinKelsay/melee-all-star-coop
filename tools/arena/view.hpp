#pragma once
#include "setup.hpp"
#include "tactics.hpp"
#include "awards.hpp"
#include "sky.hpp"
#include "portal.hpp"
#include "room_guide.hpp"
#include "ground.hpp"
#include "score.hpp"
#include <atomic>
#include <cstdlib>
#include <memory>
#include <optional>
#include <string>
#include <utility>
namespace local_play {
// One room per process. Own strings so later changes to the environment
// cannot invalidate a path or label while the renderer is using it.
struct RoomOptions {
    static std::optional<std::string> read(const char* name) {
        if (const char* value=std::getenv(name)) return std::string(value);
        return {};
    }
    bool guest=std::getenv("COOP_GUEST")!=nullptr;
    bool native=std::getenv("COOP_NATIVE")!=nullptr;
    bool game_select=std::getenv("COOP_GAME_SELECT")!=nullptr;
    bool from_launcher=std::getenv("COOP_FROM_LAUNCHER")!=nullptr;
    std::optional<std::string> sky=read("COOP_SKY"), rules=read("COOP_RETURN_RULES");
    std::string best=read("COOP_BEST").value_or("");
    std::optional<campaign::Awards> career;

    RoomOptions() {
        if (const char* mask=std::getenv("COOP_TROPHIES"))
            career.emplace(unsigned(std::strtoul(mask,nullptr,10)),
                           campaign::Awards::parse_clears(std::getenv("COOP_FIGHTER_CLEARS")));
    }
};
inline RoomOptions& room_options() {
    // Lazy so forked rooms see the seat selected in the child.
    static RoomOptions options;
    return options;
}

struct Input {
    bool pad = false;
    bool active = false;
    unsigned port = 0;
    int id = -1;
    bool remote = false;
};
struct Link {
    unsigned ping = 0;
    uint64_t rollbacks = 0;
    unsigned depth = 0;
    uint64_t stalls = 0;
    unsigned waiting = 0;
    bool desync = false;
    const char* status() const {
        if (desync) return "DESYNC";
        if (waiting >= 6) return "WAITING";
        return ping ? "LIVE" : "SYNCING";
    }
};
// Display the applied partner even while a different setting is being previewed.
inline const char* partner_marker(const campaign::Setup& setup) {
    return setup.saved_pro ? "PRO" : "CPU";
}

inline constexpr const char* release_help="Center the stick and let go of the buttons.";
inline std::string release_prompt(const campaign::RoomGuide& guide) {
    const auto* who=guide.waiting_for();
    return *who ? std::string(who)+"    Release controls" : "";
}

struct RulesSummary {
    std::array<std::string,6> chips;
    std::string matchup;
};

// Reuse the route guide's owner and neutral-release handling. Only a fresh
// press inside the gallery changes pages, even if Z opened it with L held.
struct Gallery : campaign::RoomGuide {
    bool wall=false;
    int fighter=0, angle=0, zoom=0;
    bool browse(const campaign::Pads& pads, std::array<bool,2> inspect, std::array<bool,2> shield) {
        const bool browsing=open;
        const bool active=update(pads,inspect,0,0,0,nullptr,false,shield);
        const auto& pad=pads[owner];
        const unsigned pressed=pad.left | (pad.right<<1) | (shield[owner]<<2);
        if (!open || !browsing) wall=false;
        else if (pressed & ~previous_press) wall=!wall;
        if(open && browsing) {
            if(pad.up && !last.up) fighter=(fighter+25)%26;
            if(pad.down && !last.down) fighter=(fighter+1)%26;
            if(pad.confirm && !last.confirm) zoom=!zoom;
            angle=(angle+360+4*(pad.next_color-pad.previous_color))%360;
        }
        last=pad;
        previous_press=pressed;
        return active;
    }
private:
    campaign::Buttons last{};
    unsigned previous_press=0;
};

struct View {
    bool true_solo() const { return classic && classic->true_solo(); }
    unsigned players() const { return true_solo() ? 1 : 2; }
    Link link;
    std::array<Input, 2> inputs{};
    campaign::Panel panel;
    campaign::Journey journey;
    campaign::Setup setup;
    RulesSummary rules_summary;
    std::optional<unsigned> menu_hold;
    campaign::Score score;
    std::optional<campaign::RivalStocks> rivals;
    bool enraged=false, enrage_banner=false;
    std::optional<coop_probe::PartnerTactic> partner_banner;
    campaign::Objective objective = campaign::Objective::off;
    unsigned encounter = 1, total = 2, cleared = 0;
    unsigned attempts = 0;
    std::array<campaign::Encounter,25> itinerary{};
    bool revote = false, can_continue = false;
    std::optional<unsigned> continues;
    std::optional<campaign::Classic> classic;
    campaign::Encounter upcoming = campaign::route.front();
    campaign::Challenge challenge = campaign::Challenge::none;
    unsigned goals_met = 0, goals_played = 0;
    campaign::GoalProgress meter{};
    std::string goal_result;
    campaign::Prize prize;
    bool review_goal_met = false;
    unsigned hearts = 1;
    unsigned damage[2]{};
    bool walking = false, intro = false, game_over = false;
    unsigned departures = 0;
    campaign::Portal portal;
    std::optional<campaign::Carryover> opening;
    RestCamera camera;
    campaign::RoomGuide guide, preview, recap, pack;
    Gallery gallery;
    campaign::Review review;
    Sky sky;
    std::optional<campaign::Awards> awards;
    bool native = false;
    bool from_launcher = false;
    std::array<bool,2> reconnect{};
    bool rules_hover = false, game_select = false, roster_visible = false;
    bool practice = false, single = false;
    int seat = -1;

    // The playable Sanctuary also uses the host's fight screen.
    bool combat_screen() const { return panel.screen==campaign::Screen::fight && !walking; }

    std::string rush_label() const {
        if (!portal.rush) return {};
        const auto& rush=*portal.rush;
        if (rush.cleared) return "TARGET RUSH CLEAR!    +1 SHARED HEART";
        if (rush.expired) return "TARGET RUSH ENDED";
        if (!rush.broken) return "BREAK 5 TARGETS   +1 HEART";
        const int tenths=(rush.remaining()+5)/6;
        return "TARGETS    "+std::to_string(rush.broken)+" / 5    ·    "+
               std::to_string(tenths/10)+"."+std::to_string(tenths%10)+"s";
    }

    const campaign::RoomGuide& roster_guide() const {
        return gallery.blocking() ? gallery : preview;
    }

    std::string campaign_title() const {
        switch (classic->mode) {
        case campaign::Mode::adventure: return "ADVENTURE";
        case campaign::Mode::bossrush: return "BOSS RUSH";
        case campaign::Mode::roguelike: return "ROGUELIKE";
        default: return "CLASSIC";
        }
    }
    std::string double_act() const {
        if (true_solo() || !classic || classic->goals!=campaign::Goals::doubles) return {};
        const auto goal=campaign::Awards::doubles_target;
        return "Double Act  "+std::to_string(std::min(goals_met,goal))+"/"+std::to_string(goal);
    }
    std::string doubles_note() const {
        const auto badge=double_act();
        return badge.empty() ? "" : "     /     "+badge;
    }

    std::string sweep_status() const {
        using namespace campaign;
        if (objective==Objective::off) return {};
        if (objective==Objective::earned) return "Earned";
        if (const auto& loss=review.sweep_loss) {
            const std::string who=true_solo() ? "P1" : !loss->player ? "Both" : *loss->player==Player::a ? "P1" : "P2";
            return who+" KO in fight "+std::to_string(loss->fight);
        }
        return std::to_string(cleared)+" / "+std::to_string(total)+(true_solo()?" survived":" together");
    }
    std::string sweep_note() const {
        return objective==campaign::Objective::off ? "" : "     /     CLEAN SWEEP    "+sweep_status();
    }
};

// One simulation writer, one HUD reader. Each owns a slot. They exchange
// only the middle slot, so a slow renderer can skip any number of updates.
// Acquire/release transfers ownership in both directions, including reuse.
template<class T>
class Latest {
    static_assert(std::atomic<unsigned>::is_always_lock_free);
    static constexpr unsigned fresh=4;
    T slots[3]{};
    unsigned writer=0, reader=1;
    std::atomic<unsigned> middle{2};
public:
    Latest() = default;
    explicit Latest(T initial) { slots[reader]=std::move(initial); }

    void publish(T value) {
        slots[writer]=std::move(value);
        writer=middle.exchange(writer|fresh,std::memory_order_acq_rel) & ~fresh;
    }
    T read() {
        if (middle.load(std::memory_order_acquire) & fresh)
            reader=middle.exchange(reader,std::memory_order_acq_rel) & ~fresh;
        return slots[reader];
    }
};

// Camera and splash follow the frame being presented. Network samples
// can arrive independently, even while simulation is waiting for a peer.
struct RenderFrame {
    std::shared_ptr<const View> view;
    Link link;
    RestCamera camera;
    bool intro;
};
RenderFrame render_frame();

// Diagnostics and integration tests sometimes retain a mutable copy.
inline View snapshot() {
    const auto frame=render_frame();
    View result=*frame.view;
    result.intro=frame.intro;
    result.camera=frame.camera;
    result.link=frame.link;
    return result;
}
}

#pragma once
#include "probe.hpp"
#include "play.hpp"
#include "yougame_lobby_setup.h"
#include "phillip_ai.h"

// The first two positions always belong to rollback owners, even when
// the second primary port is empty or controlled by Melee. Assign an extra
// rollback pad to each trained rival. No new input stream in Sanctuary.
namespace coop_probe {
inline bool train_rivals(yougame::lobby::Plan& plan) {
    namespace lb=yougame::lobby;
    // Matchmaking uses the plan names for both the in-game HUD and replay.
    // The validated room still calls its initial CPU seats "20XX CPU".
    if (!plan.ok || plan.ports!=4) return false;
    plan.campaign=true;
    // setup_digest hashes the frozen plan before play. Distinguish Enrage
    // from an ordinary 22-frame Adaptive seat even at identical levels.
    // Both owners must have agreed on the same verified pack before play.
    if (ai_rules()) plan.frozen["aiRules"]=ai_rules();
    if (bosses_enabled()) {
        plan.frozen["rlBosses"]=true;
        plan.frozen["bossTier"]=std::getenv("MELEE_PRO_AI_BOSS_PLUS_DIR") ? 2 : 1;
        plan.frozen["heavyAI"]=heavy_enabled();
    }
    if (enrage_fight()) plan.frozen["enrage"]=true;
    // The second machine remains a rollback owner even when its primary
    // pad is empty. Only active rivals can allocate a secondary pad.
    const auto count=enemy_count();
    if (pro_partner_active()) plan.port[1].name="P2 Pro";
    if (rival_pilot(plan.port[2].pick.ch)<0 && (count<2 || rival_pilot(plan.port[3].pick.ch)<0)) return true;
    if (!plan.rules.teams || plan.humans!=2 || plan.machines!=2 ||
        plan.local_port<0 || plan.local_port>1 || plan.second_local_port!=-1) return false;
    for (int port=2;port<4 && unsigned(port-2)<count;++port) {
        auto& seat=plan.port[port];
        const auto& owner=plan.port[port-2];
        if (seat.kind!=lb::Kind::Cpu || seat.pick.team!=1 ||
            owner.kind!=lb::Kind::Human || owner.pick.team!=0 || owner.local_index!=0)
            return false;
        const auto id=rival_pilot(seat.pick.ch);
        if (id<0) continue;
        if (plan.humans!=port) return false; // pad ports precede built-in CPU ports
        seat.kind=lb::Kind::Human;
        seat.local_index=1;
        seat.connection_id=owner.connection_id;
        seat.connection_explicit=true;
        seat.id=plan.ids[port]="proai:"+owner.connection_id;
        seat.name=port==2 ? "P3 Pro" : "P4 Pro";
        seat.pro=id;
        seat.level=int(rival_level());
        ++plan.humans;
        if (plan.local_port==port-2) {
            if (!phillip_ai::available(id)) return false;
            plan.second_local_port=port;
            plan.local_ports.push_back(port);
        }
        plan.frozen["ports"][port]={{"id",seat.id},{"pro",id},{"level",seat.level},
                                    {"ch",seat.pick.ch},{"team",seat.pick.team}};
    }
    return true;
}
}

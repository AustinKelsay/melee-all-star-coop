#pragma once
#include "view.hpp"

namespace local_play {
struct SweepPrompt {
    std::array<std::string,2> label;
    std::string message;
};

// Read the synchronized lobby choices. Never promise the team goal for
// one player's vote, or tell a guest to press the host's buttons.
inline SweepPrompt sweep_prompt(const View& v, bool solo) {
    SweepPrompt out;
    const auto& p=v.panel;
    const auto remote=[&](int i) { return v.seat>=0 && v.seat!=i; };
    const auto key=[&](int i) { return v.inputs[i].pad ? "X" : i && v.seat<0 ? "L" : "H"; };
    const bool pending=p.opted[0]!=p.opted[1];
    for (int i=0;i<2;++i) {
        const std::string hint=remote(i) || p.locked[i] ? "" : std::string(key(i))+"   /   ";
        const auto state=p.challenge() ? "CLEAN SWEEP   ON" : p.opted[i] ? "REQUEST SENT" :
                         pending && !p.locked[i] ? (remote(i) ? "DECIDING" : "JOIN CLEAN SWEEP") : "CLEAN SWEEP   OFF";
        out.label[i]=hint+state;
    }
    if (v.true_solo()) out.message="Clean Sweep    /    Clear every fight without a continue.";
    else if (p.challenge()) out.message="Clean Sweep is on. Both players must survive every fight.";
    else if (solo) out.message="Optional Clean Sweep    /    You and your partner must survive every fight.";
    else if (!pending) out.message="Optional Clean Sweep    /    Both opt in before readying up.";
    else {
        const int other=p.opted[0]?1:0;
        const std::string name=other?"P2":"P1";
        const std::string request=other?"P1 wants Clean Sweep. ":"P2 wants Clean Sweep. ";
        if (p.locked[other]) out.message="Clean Sweep is off. "+name+" is ready without it.";
        else if (remote(other) || v.inputs[other].remote)
            out.message=request+name+" can join before readying up.";
        else {
            const auto ready=v.inputs[other].pad ? "A" : other && v.seat<0 ? "J" : "F";
            out.message=request+name+", press "+key(other)+" to join or "+ready+" to skip.";
        }
    }
    return out;
}
}

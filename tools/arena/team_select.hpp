#pragma once
#include "panel.hpp"
#include "../abi/mu_lobby_wire.h"
#include <cstdio>

namespace local_play {
// Private Classic owns both seats. Never forward commands to the Friends service.
struct TeamSelect {
    bool paired=false, solo=false;
    unsigned owner=0;
    int hover[2]={-1,-1};

    bool accept(campaign::Panel& menu,const uint8_t* p,size_t n,bool trained=false,bool plus=false) {
        if (!mu_lobby_request_ok(p,n)) return false;
        const unsigned op=p[0];
        if (op==MU_LOBBY_OP_ENTER || op==MU_LOBBY_OP_COSTUMES) return true;
        const bool second=op==MU_LOBBY_OP_LOCAL_HOVER || op==MU_LOBBY_OP_LOCAL_PICK ||
                          op==MU_LOBBY_OP_LOCAL_UNPICK;
        if (second && (paired || solo)) return false;
        const unsigned i=second ? 1 : owner;
        if (menu.screen!=campaign::Screen::lobby || menu.locked[i]) return false;
        switch (op) {
        case MU_LOBBY_OP_HOVER: case MU_LOBBY_OP_LOCAL_HOVER:
            hover[i]=p[1]<26 ? int(p[1]) : -1;
            return true;
        case MU_LOBBY_OP_UNPICK: case MU_LOBBY_OP_LOCAL_UNPICK:
            menu.placed[i]=false;
            return true;
        case MU_LOBBY_OP_PICK: case MU_LOBBY_OP_LOCAL_PICK:
            if (p[1]>=26) return false;
            menu.placed[i]=true;
            menu.fighter[i]=p[1];
            return true;
        case MU_LOBBY_OP_CPU_PICK:
            // A positive reply gives the game's local coin priority for 60
            // frames. A color echo is not a new pick. Let Rules refresh it.
            if (!solo || p[1]!=1 || p[2]>=26 || p[2]==menu.fighter[1] ||
                (trained && !campaign::pilot_for(p[2],plus))) return false;
            menu.fighter[1]=p[2];
            return true;
        default: return false;
        }
    }

    MuLobbyView room(const campaign::Panel& menu,unsigned level,bool started,bool trained=false) const {
        MuLobbyView v{};
        v.flags=MU_LOBBY_F_ARMED | MU_LOBBY_F_KNOWN | (owner?0:MU_LOBBY_F_HOST) |
                (started?MU_LOBBY_F_STARTED:0);
        v.mode=MU_LOBBY_M_DOUBLES | (!paired && !solo ? MU_LOBBY_M_LOCAL_OWNER : 0);
        v.my_seat=owner;
        v.seat_count=MU_LOBBY_SEATS_V1;
        v.arm=1;
        v.rules={1,1,0,1,0,0};
        for (unsigned i=0;i<2;++i) {
            auto& seat=v.seats[i];
            const bool cpu=solo && i;
            seat.kind=cpu ? MU_LOBBY_KIND_CPU : (i && !paired ? MU_LOBBY_KIND_LOCAL : MU_LOBBY_KIND_HUMAN);
            std::snprintf(seat.name,sizeof seat.name,"%s",cpu?(trained?"PRO":"CPU"):(i?"P2":"P1"));
            seat.level=cpu?(trained?9:level):0;
            seat.pick_team=seat.hover_team=menu.team_color;
            if (menu.placed[i] || cpu || started) {
                seat.flags|=MU_LOBBY_S_PICKED;
                seat.pick_ch=menu.fighter[i];
            }
            if (hover[i]>=0) {
                seat.flags|=MU_LOBBY_S_HOVERING;
                seat.hover_ch=hover[i];
            }
        }
        return v;
    }
};
}

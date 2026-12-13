#pragma once
#include "run.hpp"
#include <algorithm>
#include <cmath>

namespace campaign {
// Input comes from the same replay stream as the fighters. The room only
// previews a treatment until the installed stage confirms a portal exit.
struct Portal {
    static constexpr float spot[2] = {-66, -18};
    static constexpr float reach = 20, height = 32;
    static constexpr unsigned crouch_frames = 24;
    static constexpr unsigned take = 0x100, cancel = 0x200;
    static constexpr int pickup_grace=4;
    struct Hold {
        int last = -1;
        unsigned count = 0, buttons = take | cancel;
        Choice nearby = Choice::save;
        Choice recent=Choice::save;
        int last_touch=-1;
        bool used_crouch=false;
    };
    // Presentation only. A Solo partner has a body but no voting input.
    struct Fighter { int frame=-1; float x=0, y=0; };
    std::array<Fighter,2> fighters{};
    void track(int frame, unsigned player, float x, float y) {
        if (player<2 && frame>fighters[player].frame && std::isfinite(x) && std::isfinite(y))
            fighters[player]={frame,x,y};
    }
    std::array<Hold,2> holds{};
    std::array<Choice,2> votes{};
    // Two simultaneous picks must resolve from the same visible proposals.
    std::array<Choice,2> prior{};
    int vote_frame=-1, pickup_frame=-1;
    unsigned leader = 0; // The stage uses port zero for its exit.
    bool solo = false, started = false;
    // Visual feedback only. The stage decides when a player has entered.
    static constexpr float exit_x=22.f;
    float approach() const {
        const auto& f=fighters[leader];
        if (f.frame<0) return 0;
        return std::max(0.f,1.f-std::hypot(f.x-exit_x,std::max(0.f,f.y-5.f))/42.f);
    }
    bool agreed() const { return votes[0]==votes[1]; }
    Choice treatment() const { return agreed() ? votes[0] : Choice::save; }

    static constexpr int heal_frames=36;
    unsigned display_damage(unsigned original) const {
        if (pickup_frame<0) return original;
        const int left=std::max(0,heal_frames-(vote_frame-pickup_frame));
        constexpr unsigned duration=heal_frames*heal_frames;
        return (original*left*left+duration/2)/duration;
    }

    // Two unused bits travel with the same delayed pad as movement. Only
    // Rest decodes them. The fighter never gets a jab or special for a pickup.
    static constexpr unsigned pickup_bit=0x80, undo_bit=0x2000;
    unsigned room_buttons(unsigned port, unsigned buttons, unsigned& captured) const {
        buttons &= ~(pickup_bit | undo_bit);
        // Keep consuming a held button after the delayed decision arrives.
        if (holds[port].nearby!=Choice::save || !agreed()) captured |= take;
        if (votes[port]!=Choice::save) captured |= cancel;
        captured &= buttons;
        return (buttons & ~captured) | (captured & take ? pickup_bit : 0)
                                    | (captured & cancel ? undo_bit : 0);
    }

    static Choice target(float x, float y) {
        if (y < -5 || y > height+5) return Choice::save;
        for (unsigned i=0; i<2; ++i)
            if (std::abs(x-spot[i])<=reach) return i ? Choice::heal_b : Choice::heal_a;
        return Choice::save;
    }

    void observe(int frame, unsigned port, unsigned action, float x, float y, unsigned buttons) {
        if (port>=2 || (solo && port) || frame<0) return;
        auto& h=holds[port];
        if (frame<=h.last || frame<vote_frame) return;
        if (frame!=vote_frame) {
            prior=votes;
            vote_frame=frame;
        }
        const auto next=target(x,y);
        // A tagged pickup may arrive after movement has carried the fighter
        // past the ring. Never extend the reach of a jab or a held crouch.
        if (h.last+1!=frame) h.recent=Choice::save;
        if (next!=Choice::save) {
            h.recent=next;
            h.last_touch=frame;
        }
        const bool crouching=y<=5 && (action==39 || action==40);
        if (!crouching || h.last+1!=frame) h.used_crouch=false;
        if (h.last+1!=frame || h.nearby!=next) h.count=0;
        if (buttons & pickup_bit) buttons |= take;
        if (buttons & undo_bit) buttons |= cancel;
        const auto pressed=buttons & ~h.buttons;
        h.buttons=buttons;
        h.nearby=next;
        h.last=frame;
        // Once a button decides this crouch, wait for a fresh crouch.
        if (crouching && (pressed & (take|cancel))) h.used_crouch=true;
        if (!crouching || h.used_crouch || next==Choice::save) h.count=0;
        else ++h.count;
        auto& mine=votes[port];
        const auto other=prior[1-port];
        if (pressed & cancel) mine=Choice::save;
        // Once the Heart is taken, crossing the other spot cannot redirect
        // the heal. Undo before choosing again. A partner may still agree.
        else if (prior[0]==prior[1] && prior[0]!=Choice::save) {
            if (h.count==crouch_frames && next==mine) mine=Choice::save;
        } else if (pressed & take) {
            if (mine!=other && other!=Choice::save) mine=other;
            else if (next!=Choice::save) mine=next;
            else if (prior[0]==prior[1] && (pressed & pickup_bit) && frame-h.last_touch<=pickup_grace)
                mine=h.recent;
        } else if (h.count==crouch_frames) mine=mine==next ? Choice::save : next;
        if (solo) votes[1]=votes[0];
        if (treatment()==Choice::save) pickup_frame=-1;
        else if (pickup_frame<0) pickup_frame=frame;
    }

    std::optional<Carryover> preview(const Run& run) const {
        if (!run.hearts()) return run.carryover(Choice::save);
        if (!agreed()) return {};
        return run.carryover(treatment());
    }

    bool leave(Run& run, EncounterId visit, int method) const {
        if (method!=6 || run.phase()!=Phase::rest) return false;
        const auto ballot=run.ballot();
        for (unsigned i=0;i<2;++i)
            run.confirm(visit,ballot,Player(i),run.hearts()?votes[i]:Choice::save);
        return run.phase()==Phase::fight;
    }
};
}

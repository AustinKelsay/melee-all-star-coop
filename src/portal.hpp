#pragma once
#include "run.hpp"
#include <algorithm>
#include <cmath>
#include <iterator>

namespace campaign {
struct TargetRush {
    struct Point { int x, y; };
    using Course=std::array<Point,5>;
    // Stage 85 at 1.1 scale. The floor here is between y=0 and 1.58.
    // At y=36 even the top target needs only a 15-unit rise directly below it.
    // Keep dash targets left of spawn (-66,11) and leave the exit lane clear.
    static constexpr Course courses[]={
        {{{-116,10},{-110,36},{-85,24},{-43,36},{-6,25}}},
        {{{-116,34},{-96,12},{-80,35},{-45,25},{-4,35}}},
        {{{-115,12},{-91,32},{-55,31},{-29,35},{-4,24}}},
        {{{-118,29},{-88,36},{-93,10},{-42,28},{-5,32}}},
    };
    static constexpr int radius=13, body=8, duration=900;
    EncounterId visit;
    Course targets;
    std::array<int,5> broken_frame{{-1,-1,-1,-1,-1}};
    std::array<int,2> last{{-1,-1}};
    int frame=-1, start_frame=-1;
    unsigned broken=0;
    bool cleared=false, expired=false;

    static std::optional<TargetRush> begin(const Run& run) {
        const auto slot=run.target_rush_slot();
        if (!slot) return {};
        // Rotate through all four layouts on Extended without consuming route RNG.
        return TargetRush{run.id(),courses[(run.classic()->seed+*slot)%std::size(courses)]};
    }

    int remaining() const { return start_frame<0 ? duration : duration-(frame-start_frame); }

    // Test the swept fighter hitbox in the plane of the targets. Quantize
    // before projecting to keep tangent hits identical on both platforms.
    unsigned strike(float ax,float ay,float bx,float by,float size) const {
        if(!(std::abs(ax)<=512 && std::abs(ay)<=512 && std::abs(bx)<=512 &&
             std::abs(by)<=512 && size>0 && size<=128)) return 0;
        auto fixed=[](float x)->int64_t { return std::lround(x*16); };
        const auto x=fixed(ax),y=fixed(ay),dx=fixed(bx)-x,dy=fixed(by)-y;
        const auto norm=dx*dx+dy*dy,r=fixed(size+7);
        unsigned mask=0;
        for(unsigned i=0;i<targets.size();++i) {
            const auto a=targets[i].x*16-x,b=targets[i].y*16-y;
            const auto dot=a*dx+b*dy,cross=a*dy-b*dx;
            const bool hit=dot<=0 ? a*a+b*b<=r*r : dot>=norm ?
                (a-dx)*(a-dx)+(b-dy)*(b-dy)<=r*r : cross*cross<=r*r*norm;
            if(hit) mask|=1u<<i;
        }
        return mask;
    }

    void observe(Run& run, int now, unsigned player, float x, float y, bool solo, unsigned strikes=0) {
        if (player>=2 || (solo && player) || now<frame || now<=last[player]) return;
        frame=last[player]=now;
        if (cleared || expired) return;
        if (remaining()<=0) {
            expired=true;
            return;
        }
        for (unsigned i=0;i<targets.size();++i) {
            if (broken_frame[i]>=0) continue;
            if(!(strikes&(1u<<i))) {
                const double dx=double(x)-targets[i].x, dy=double(y)+body-targets[i].y;
                if (!(std::abs(dx)<=radius && std::abs(dy)<=radius)) continue;
                // Fixed-point distance keeps the boundary identical with or without
                // fused multiply-add. The bounding box also excludes non-finite input.
                constexpr int scale=1024;
                const int u=int(std::lround(dx*scale)), v=int(std::lround(dy*scale));
                if (u*u+v*v>radius*radius*scale*scale) continue;
            }
            if (start_frame<0) start_frame=frame;
            broken_frame[i]=frame;
            if (++broken==targets.size()) cleared=run.award_target_rush(visit);
        }
    }
};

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
    std::optional<TargetRush> rush;
    // Presentation only. A Solo partner has a body but no voting input.
    struct Fighter { int frame=-1; float x=0, y=0; };
    std::array<Fighter,2> fighters{}, return_origin{};
    std::array<int,2> return_frame{{-1,-1}};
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
    bool solo = false, true_solo = false, started = false;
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
        const auto spot_choice=target(x,y);
        const auto next=true_solo && spot_choice==Choice::heal_b ? Choice::save : spot_choice;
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
        const auto held=treatment();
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
        if (treatment()==Choice::save) {
            if (held!=Choice::save) {
                const unsigned recipient=held==Choice::heal_a?0:1;
                return_origin[recipient]=fighters[recipient];
                return_frame[recipient]=frame;
            }
            pickup_frame=-1;
        } else if (pickup_frame<0) {
            return_frame.fill(-1);
            pickup_frame=frame;
        }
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

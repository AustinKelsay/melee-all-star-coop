#pragma once
#include "portal.hpp"
#include "room_audio.hpp"

namespace local_play::art {

struct HeartSound {
    std::array<campaign::Choice,2> previous{};
    room_audio::Cue update(const campaign::Portal& room, bool loading=false) {
        if (loading) {
            previous={};
            return room_audio::none;
        }
        const auto before=previous;
        previous=room.votes;
        if (!room.started || before==previous) return room_audio::none;
        if (room.treatment()!=campaign::Choice::save) return room_audio::heal;
        for (unsigned i=0; i<2; ++i)
            if (before[i]!=previous[i] && previous[i]==campaign::Choice::save) return room_audio::undo;
        return room_audio::offer;
    }
};

// Offer the button only to players who can actually select this Heart.
// Once a teammate asks, the other player can accept from anywhere.
struct HeartPrompt {
    std::string key;
    int proposer=-1;
    bool mixed() const { return key.size()>1; }
    HeartPrompt(const campaign::Portal& room,unsigned recipient,int seat,bool pad1,bool pad2) {
        using campaign::Choice;
        const auto target=recipient ? Choice::heal_b : Choice::heal_a;
        const bool shared=seat<0 && !room.solo;
        if (!room.agreed()) {
            if (room.votes[0]==target) proposer=0;
            else if (room.votes[1]==target) proposer=1;
            else return;
        }
        for (int player=0; player<(room.solo?1:2); ++player) {
            if (seat>=0 && seat!=player) continue;
            if (proposer>=0 ? player==proposer : room.holds[player].nearby!=target) continue;
            const char* button=(player?pad2:pad1)?"A":player && shared?"J":"F";
            if (key.empty()) key=button;
            else if (key!=button) key+=std::string(" / ")+button;
        }
    }
};

// Keep the compact and wide room instructions tied to the same visible vote.
// A negative seat means both local players share this display.
struct ExitPrompt {
    std::string leader, status, action, undo;
    bool split, contested=false;

    std::string exit_label() const { return leader+" EXIT"; }
    std::string warning() const { return split ? "RESETS VOTES" : ""; }

    ExitPrompt(const campaign::Portal& room, unsigned hearts, int seat, bool pad1, bool pad2)
        : leader(room.leader ? "P2" : "P1"), split(hearts && !room.agreed()) {
        using campaign::Choice;
        if (!hearts) {
            status=leader+" TO PORTAL";
            return;
        }
        const bool shared=seat<0 && !room.solo;
        const std::string pick[]={pad1?"A":"F", pad2?"A":shared?"J":"F"};
        const std::string back[]={pad1?"B":"G", pad2?"B":shared?"K":"G"};
        auto keys=[&](const std::string* key) {
            if (!shared) return key[seat==1];
            return key[0]==key[1] ? key[0] : key[0]+" / "+key[1];
        };
        if (!split && room.treatment()==Choice::save) {
            status="SAVE HEARTS";
            return;
        }
        undo=keys(back)+"   UNDO";
        if (!split) {
            status=room.treatment()==Choice::heal_a ? "HEAL P1" : "HEAL P2";
            if (!room.solo) undo=keys(back)+"   BOTH UNDO";
            return;
        }
        if (room.votes[0]!=Choice::save && room.votes[1]!=Choice::save) {
            contested=true;
            status="MATCH VOTES";
            // Simultaneous accepts would exchange the two proposals.
            action=shared ? keys(pick)+"   ONE AGREES" : keys(pick)+"   TAKE THEIRS";
            return;
        }
        const int waiting=room.votes[0]==Choice::save ? 0 : 1;
        status=room.votes[1-waiting]==Choice::heal_a ? "HEAL P1?" : "HEAL P2?";
        if (shared) {
            action=(waiting?"P2   ":"P1   ")+pick[waiting]+"   AGREE";
            undo=(waiting?"P1   ":"P2   ")+back[1-waiting]+"   UNDO";
        } else if (seat==waiting) {
            action=pick[waiting]+"   AGREE";
            undo.clear();
        } else {
            action=waiting ? "Wait for P2" : "Wait for P1";
        }
    }
};
}

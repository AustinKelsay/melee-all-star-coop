#pragma once
#include "portal.hpp"

namespace local_play::art {

// The host supplies cursor, select and back sounds (1, 2, 3).
struct HeartSound {
    std::array<campaign::Choice,2> previous{};
    int update(const campaign::Portal& room, bool loading=false) {
        if (loading) {
            previous={};
            return 0;
        }
        const auto before=previous;
        previous=room.votes;
        if (!room.started || before==previous) return 0;
        if (room.treatment()!=campaign::Choice::save) return 2;
        for (unsigned i=0; i<2; ++i)
            if (before[i]!=previous[i] && previous[i]==campaign::Choice::save) return 3;
        return 1;
    }
};

// Keep the compact and wide room instructions tied to the same visible vote.
// A negative seat means both local players share this display.
struct ExitPrompt {
    std::string leader, status, action, undo;
    bool split;

    ExitPrompt(const campaign::Portal& room, unsigned hearts, int seat, bool pad1, bool pad2)
        : leader(room.leader ? "P2" : "P1"), split(hearts && !room.agreed()) {
        using campaign::Choice;
        if (!hearts) {
            status="NO HEARTS";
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
            action=keys(pick)+"   PICK";
            return;
        }
        undo=keys(back)+"   UNDO";
        if (!split) {
            status=room.treatment()==Choice::heal_a ? "HEAL P1" : "HEAL P2";
            action=room.solo ? "Undo to save" : "Both undo to save";
            return;
        }
        status="MATCH VOTES";
        if (room.votes[0]!=Choice::save && room.votes[1]!=Choice::save) {
            // Simultaneous accepts would exchange the two proposals.
            action=shared ? keys(pick)+"   ONE AGREES" : keys(pick)+"   TAKE THEIRS";
            return;
        }
        const int waiting=room.votes[0]==Choice::save ? 0 : 1;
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

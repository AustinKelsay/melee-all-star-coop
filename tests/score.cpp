#include "score.hpp"
#include <cassert>
using namespace campaign;
int main() {
    Encounter boss{32,"Final Destination",{12,9}};
    Round rivals;
    rivals.observe(-123,2,0,1,6);
    rivals.observe(-123,3,0,2,6);
    assert(!rivals.rivals(boss,true)); // Original Elite never adds a panel.
    boss.finale=Finale::encore;
    auto live_stocks=rivals.rivals(boss,true);
    assert(live_stocks && live_stocks->left[0]==2 && live_stocks->left[1]==1);
    assert(live_stocks->total==3 && live_stocks->taken()==0);
    assert(!rivals.rivals(boss,false)); // Invalid order would give the wrong rival two lives.
    rivals.observe(20,2,0,0,1);
    rivals.observe(20,3,0,1,0);
    assert(rivals.rivals(boss,true)->taken()==2);
    rivals.observe(20,3,0,2,6); // A predicted KO got rolled back.
    assert(rivals.rivals(boss,true)->taken()==1);
    rivals.observe(60,3,12,2,6); // Eliminated slot stopped reporting.
    assert(rivals.rivals(boss,true)->taken()==1);
    rivals.observe(20,2,12,1,6);
    assert(!rivals.rivals(boss,true)); // Never mix two different live frames.
    boss.finale=Finale::boss;
    const auto attempt=RivalStocks::read(boss,false,0,1);
    assert(attempt && attempt->taken()==3 && attempt->total==4);

    Round live;
    live.observe(-123,1,12.9f,1,6);
    assert(!live.latest_team());
    live.observe(-123,0,20,1,6);
    assert(live.latest_team()->frame==-123 && live.latest_team()->damage[1]==12);
    live.observe(30,1,30,1,3);
    assert(!live.latest_team());
    live.observe(30,0,45,1,3);
    assert(live.latest_team()->damage[0]==45);
    live.observe(30,0,20,0,3);
    live.observe(31,1,34,1,3);
    assert(live.latest_team()->frame==31 && !live.latest_team()->damage[0]);
    live.observe(30,0,25,1,3);
    assert(!live.latest_team());
    live.observe(31,0,28,1,3);
    assert(live.latest_team()->damage[0]==28 && live.latest_team()->damage[1]==34);

    Round duel;
    duel.observe(-123,2,300,1,0);
    duel.observe(-123,3,300,1,1);
    assert(!duel.credit());
    duel.observe(12,2,304,1,0);
    duel.observe(12,3,300,1,1);
    assert(duel.credit()->hits==1 && !duel.credit()->outs);
    duel.observe(20,2,314,0,1);
    duel.observe(21,2,0,0,6);
    duel.observe(500,3,312,1,2);
    assert(duel.credit()->hits==3 && duel.credit()->kos[1]==1);
    assert(duel.credit()->gap==480 && duel.credit()->outs==1);
    duel.observe(20,2,304,0,0); // Correct an apparent P2 hit and KO.
    duel.observe(620,3,312,0,2); // CPU last hit.
    auto stats=duel.credit();
    assert(stats->hits==1 && stats->kos[0]==1 && stats->kos[1]==0);
    assert(stats->outs==2 && stats->gap==600);
    stats=duel.credit(true);
    assert(stats->hits==2 && stats->kos[1]==1 && stats->kos[0]==0);
    duel.observe(12,2,300,1,0);
    duel.observe(20,2,300,0,0);
    assert(!duel.credit()->hits);

    Score score;
    Round round;
    round.observe(-123, 0, 80, 1, 6);
    round.observe(-123, 1, 0, 1, 6);
    round.observe(-123, 2, 300, 1, 6);
    round.observe(-123, 3, 300, 1, 6);
    round.observe(1, 0, 92, 1, 3);
    round.observe(1, 2, 310, 0, 1); // Replaced by corrected frame.
    round.observe(1, 2, 306, 1, 0);
    round.observe(2, 2, 306, 0, 0);
    round.observe(3, 3, 320, 0, 2); // CPU friendly fire.
    round.observe(3, 1, 7, 0, 0);
    assert(score.accept(1, round));
    assert(!score.accept(1, round));
    assert(score.team_kos == 2 && score.players[0].kos == 1 && !score.players[1].kos);
    assert(score.players[0].dealt == 6 && score.players[0].taken == 12);
    assert(score.players[1].taken == 7 && !score.players[1].dealt);
    assert(score.last[0].dealt==6 && score.last[1].taken==7 && score.last[0].kos==1);
    assert(!score.fell[0] && score.fell[1]);
    assert(score.accept(2, round) && score.players[0].dealt == 12);
    assert(score.last[0].dealt==6 && score.last[0].taken==12 && score.last[1].taken==7);
    assert(!score.accept(3,Round{}) && score.last[0].dealt==6);
    // Player identity survives a swap of the two human ports.
    assert(score.accept(3,round,{},true));
    assert(score.last[1].dealt==6 && score.last[1].kos==1 && score.last[1].taken==12);
    assert(!score.last[0].kos && score.last[0].taken==7 && score.fell[0] && !score.fell[1]);
    assert(score.players[0].taken==31 && score.players[1].dealt==6);
    assert(!score.accept(3,round,{},true) && score.last[1].dealt==6);
    score = {};
    assert(!score.players[0].kos && !score.team_kos && !score.last[1].kos && !score.fell[0]);
    assert(!score.accept(1, Round{}));
    assert(score.accept(1,round,attempt));
    assert(!score.accept(1,round,RivalStocks::read(boss,false,0,0)));
    assert(score.finale.tries==1 && score.finale.best==3);
    assert(score.accept(2,round,RivalStocks::read(boss,true,2,1)));
    assert(score.finale.tries==2 && score.finale.last.taken()==1 && score.finale.best==3);
    assert(score.accept(3,round,RivalStocks::read(boss,true,0,0)));
    assert(score.finale.tries==3 && score.finale.best==4);
    score={};
    assert(!score.finale.tries && !score.finale.best);
}

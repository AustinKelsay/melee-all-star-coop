#include "score.hpp"
#include <cassert>
using namespace campaign;
static void last_stock() {
    // P4 loses a stock and respawns. P3, who has only one, is eliminated.
    Round fight;
    for (unsigned port=0; port<4; ++port)
        fight.observe(-123,port,0,port==3?2:1,6);
    fight.observe(189,2,94,0,0);
    fight.observe(189,3,120,1,1);
    fight.observe(248,2,0,0,6);
    fight.observe(260,3,0,1,6);
    assert(!fight.rival_out(2,247)); // The last recorded state isn't confirmed yet.
    assert(fight.rival_out(2,248));
    assert(!fight.rival_out(3,260));
    fight.observe(261,3,70,0,1);
    fight.observe(261,3,70,1,1); // The KO was reversed in the same frame.
    assert(!fight.rival_out(3,300));
    assert(fight.rival_out(2,300));
    fight.observe(270,2,0,1,6); // A new stock re-enables the pad immediately.
    assert(!fight.rival_out(2,260));
    fight.observe(280,1,0,0,6);
    assert(!fight.rival_out(1,300) && !fight.rival_out(4,300));
    fight={};
    assert(!fight.rival_out(2,300));
    fight.observe(248,2,0,0,6); // No known live fighter in this attempt.
    assert(!fight.rival_out(2,300));
}

int main() {
    for (unsigned n:{1u,2u,3u}) {
        Encounter fight{31,"Battlefield",{2,20,9}};
        fight.enemy_count=n;
        fight.solo_stocks=1;
        fight.twist=Twist::enrage;
        Round r;
        r.configure(fight,true);
        r.observe(-123,0,10,1,6);
        r.observe(90,0,30,1,2);
        for (unsigned p:{2u,3u,1u}) {
            if (!fight.enemy_port(p)) continue;
            r.observe(-123,p,0,1,6);
            r.observe(10,p,15,1,0);
            r.observe(20+p, p,0,0,0);
        }
        Score score;
        assert(r.rivals(fight,false)->taken()==n && r.credit()->kos[0]==n);
        assert(r.latest_team()->damage[0]==30 && !r.latest_team()->damage[1]);
        assert(score.accept(1,r) && score.players[0].kos==n && score.players[0].dealt==15*n);
        assert(score.players[0].taken==20 && !score.players[1].deaths && !score.players[1].kos);
    }
    last_stock();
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

    // A captain's first stock contributes to score, but not to the two
    // final eliminations used by Doubles goals.
    for (unsigned captain=0; captain<2; ++captain) {
        Round fight;
        const unsigned cp=2+captain, rival=3-captain;
        std::array<unsigned,2> opening{1,1};
        opening[captain]=2;
        for (unsigned p=0;p<2;++p) {
            fight.observe(-123,p,0,1,6);
            fight.observe(100,p,0,1,6);
        }
        fight.observe(-123,cp,0,2,6);
        fight.observe(-123,rival,0,1,6);
        fight.observe(10,cp,80,1,0);
        fight.observe(10,rival,5,1,1);
        assert(!fight.credit()); // Default one-stock protocol rejects this start.
        auto c=fight.credit(false,opening);
        assert(c && c->outs==0 && c->kos[0]==0 && c->kos[1]==0 && c->hits==3);
        fight.observe(20,rival,90,0,1);
        fight.observe(21,rival,0,0,6); // Trailing zero does not move elimination.
        fight.observe(50,cp,30,1,0);
        c=fight.credit(false,opening);
        assert(c && c->outs==1 && c->kos[1]==1 && c->gap==30);
        auto reversed_live=fight.credit(true,opening);
        assert(reversed_live && reversed_live->kos[0]==1 && !reversed_live->kos[1]);
        fight.observe(60,cp,100,0,0);
        fight.observe(61,cp,0,0,6);
        c=fight.credit(false,opening);
        assert(c && c->outs==2 && c->kos[0]==1 && c->kos[1]==1 && c->gap==40);
        auto reversed=fight.credit(true,opening);
        assert(reversed && reversed->kos[0]==1 && reversed->kos[1]==1);
        Score captain_score;
        assert(captain_score.accept(1,fight));
        assert(captain_score.team_kos==3 && captain_score.players[0].kos==2);
        assert(!captain_score.finale.tries);
        fight.observe(60,cp,30,1,6); // Correct the predicted final KO.
        fight.observe(61,cp,31,1,0);
        c=fight.credit(false,opening);
        assert(c && c->outs==1 && c->kos[0]==0 && c->gap==41);
        fight.observe(20,rival,90,1,1); // Correct the other KO, including its tail.
        fight.observe(21,rival,90,1,6);
        c=fight.credit(false,opening);
        assert(c && c->outs==0 && c->kos[0]==0 && c->kos[1]==0);
        opening[captain]=1;
        assert(!fight.credit(false,opening));
        opening[captain]=0;
        assert(!fight.credit(false,opening));
        opening[captain]=3;
        assert(!fight.credit(false,opening));
    }
    Encounter captain_fight{32,"Final Destination",{12,9}};
    captain_fight.captain=true;
    const auto captain_result=RivalStocks::read(captain_fight,true,0,1);
    assert(captain_result && captain_result->total==3 && captain_result->taken()==2);
    assert(!RivalStocks::read(captain_fight,false,0,2));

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
    assert(score.last[0].deaths==1 && !score.last[0].saved);
    assert(!score.last[1].deaths && score.last[1].saved==1);
    assert(score.players[0].deaths==1 && score.players[0].saved==2);
    assert(score.players[1].deaths==2 && score.players[1].saved==1);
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
    // A missing attempt must not disable scoring for later attempts, while
    // keeping rounds < attempts so incomplete-score badges stay suppressed.
    score={};
    assert(score.accept(1,round));
    assert(!score.accept(2,Round{}));
    assert(score.accept(3,round,{},false,std::array<bool,2>{true,true}));
    assert(score.rounds==2 && score.processed==3);
    assert(score.last[0].deaths==1 && score.last[1].deaths==1 && !score.last[0].saved && !score.last[1].saved);
    assert(score.accept(4,round,{},false,std::array<bool,2>{false,false}));
    assert(score.rounds==3 && !score.last[0].deaths && !score.last[1].deaths && score.last[1].saved==1);
    assert(!score.accept(4,round));
    score={};
    assert(!score.finale.tries && !score.finale.best);
}

#include "score.hpp"
#include <cassert>
using namespace campaign;
int main() {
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
    assert(score.accept(2, round) && score.players[0].dealt == 12);
    score = {};
    assert(!score.players[0].kos && !score.team_kos);
    assert(!score.accept(1, Round{}));
}

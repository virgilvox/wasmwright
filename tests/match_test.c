// sources: fight/match.c
#include "check.h"
#include "match.h"

static const float DT = 1.0f / 60;

/* steps until any of the events in want, returning the events of that step */
static int until(ww_match *m, int want, const float *score) {
  for (int i = 0; i < 60 * 200; i++) {
    int ev = ww_match_step(m, DT, score);
    if (ev & want) return ev;
  }
  return 0;
}

int main(void) {
  ww_match m;
  float even[2] = { 50, 50 }, p1[2] = { 80, 20 };

  /* the intro, then the fight, then a knockout and the result */
  ww_match_start(&m, &WW_MATCH_DUEL);
  CHECK(m.round == 1 && !ww_match_live(&m) && !m.final_round);
  CHECK(until(&m, WW_MATCH_EV_FIGHT, p1) & WW_MATCH_EV_FIGHT);
  CHECK(ww_match_live(&m));
  ww_match_ko(&m, 1);
  CHECK(!ww_match_live(&m) && m.phase == WW_MATCH_KO);
  int ev = until(&m, WW_MATCH_EV_ROUND_OVER, p1);
  CHECK(m.round_winner == 1 && m.wins[1] == 1 && m.by_ko);
  CHECK(!(ev & WW_MATCH_EV_TIME_UP));

  /* round two is the one that can decide it */
  ev = until(&m, WW_MATCH_EV_ROUND, p1);
  CHECK(m.round == 2 && m.final_round);

  /* time up goes to the higher score, and that is the match */
  ev = until(&m, WW_MATCH_EV_TIME_UP, p1);
  CHECK(ev & WW_MATCH_EV_ROUND_OVER);
  CHECK(m.round_winner == 0 && !m.by_ko && m.clock == 0);
  ev = until(&m, WW_MATCH_EV_ROUND | WW_MATCH_EV_OVER, p1);
  CHECK(ev & WW_MATCH_EV_ROUND);   /* 1 to 1: a third round */
  CHECK(m.round == 3);
  ww_match_ko(&m, 0);   /* ignored in the intro */
  CHECK(m.phase == WW_MATCH_INTRO);
  until(&m, WW_MATCH_EV_FIGHT, p1);
  ww_match_ko(&m, 0);
  ev = until(&m, WW_MATCH_EV_OVER, p1);
  CHECK(m.phase == WW_MATCH_OVER && m.winner == 0);
  CHECK(ww_match_step(&m, DT, p1) == 0);

  /* level at time up is a draw for both; a match that ends level goes to sudden death */
  ww_match_start(&m, &WW_MATCH_DUEL);
  for (int r = 0; r < 2; r++) {
    until(&m, WW_MATCH_EV_TIME_UP, even);
    CHECK(m.round_winner == -1);
    ev = until(&m, WW_MATCH_EV_ROUND | WW_MATCH_EV_OVER, even);
  }
  CHECK(m.wins[0] == 2 && m.wins[1] == 2);
  CHECK((ev & WW_MATCH_EV_SUDDEN) && (ev & WW_MATCH_EV_ROUND) && m.round == 3 && m.final_round);
  until(&m, WW_MATCH_EV_FIGHT, even);
  ww_match_ko(&m, 1);
  ev = until(&m, WW_MATCH_EV_OVER | WW_MATCH_EV_ROUND, even);
  CHECK((ev & WW_MATCH_EV_OVER) && m.winner == 1);

  /* without sudden death a level match is a draw; a double knockout counts for both */
  ww_match_rules plain = WW_MATCH_DUEL;
  plain.sudden_death = false;
  ww_match_start(&m, &plain);
  for (int r = 0; r < 2; r++) {
    until(&m, WW_MATCH_EV_FIGHT, even);
    ww_match_ko(&m, -1);
    ev = until(&m, WW_MATCH_EV_ROUND | WW_MATCH_EV_OVER, even);
  }
  CHECK((ev & WW_MATCH_EV_OVER) && m.winner == -1);

  /* four sides: time up with two level at the top gives those two the round */
  ww_match_rules four = WW_MATCH_DUEL;
  four.sides = 4;
  float s4[4] = { 30, 60, 60, 10 };
  ww_match_start(&m, &four);
  until(&m, WW_MATCH_EV_TIME_UP, s4);
  CHECK(m.round_winner == -1);
  CHECK(m.wins[0] == 0 && m.wins[1] == 1 && m.wins[2] == 1 && m.wins[3] == 0);

  return check_done("match");
}

/* match.h: rounds. A match is rounds until a side has won enough of them:
 * an intro, the fight on a clock, a knockout or time up, a pause to show who
 * took it, the next round. Time up goes to the side with the higher score
 * (health left, usually); a round nobody takes counts for every side still
 * tied, and a match that ends level can go to sudden death. Each step returns
 * what happened so the game can ring the bell and show the banners.
 * From COFFEE & KILL's phase_logic (game.c) and YEEHAW YOKOZUNA's rounds. */
#ifndef WW_MATCH_H
#define WW_MATCH_H
#include <stdbool.h>

#define WW_MATCH_SIDES 4

typedef struct {
  int sides;            /* 2 to WW_MATCH_SIDES */
  int rounds_to_win;    /* 2: best of three */
  float round_time;     /* seconds on the clock; 0 none */
  float intro, ko, between; /* seconds of ROUND n / FIGHT, of the knockout, of the result */
  float tie;            /* scores closer than this at time up are a draw */
  bool sudden_death;    /* a match that ends level plays one more round */
} ww_match_rules;

/* COFFEE & KILL: best of three, a minute a round, sudden death when level */
extern const ww_match_rules WW_MATCH_DUEL;

enum { WW_MATCH_INTRO, WW_MATCH_FIGHT, WW_MATCH_KO, WW_MATCH_BETWEEN, WW_MATCH_OVER };

enum {
  WW_MATCH_EV_ROUND = 1,       /* a round begins: show ROUND n (final round flag set on the decider) */
  WW_MATCH_EV_FIGHT = 2,       /* the intro is done: the fighters can move */
  WW_MATCH_EV_TIME_UP = 4,
  WW_MATCH_EV_ROUND_OVER = 8,  /* round_winner says who took it, -1 a draw */
  WW_MATCH_EV_SUDDEN = 16,     /* the match ended level and one more round follows */
  WW_MATCH_EV_OVER = 32,       /* winner says who took the match, -1 a draw */
};

typedef struct {
  const ww_match_rules *rules;
  int phase;
  float t;              /* seconds in this phase */
  float clock;          /* seconds left in the round */
  int round;            /* from 1 */
  int wins[WW_MATCH_SIDES];
  int round_winner;     /* the last round's, -1 a draw */
  bool by_ko;           /* the last round ended on a knockout */
  bool final_round;     /* this round can decide the match */
  int winner;           /* when over: the side, -1 a draw */
} ww_match;

void ww_match_start(ww_match *m, const ww_match_rules *r);
/* score: one number a side for a time up decision (health left); NULL draws */
int ww_match_step(ww_match *m, float dt, const float *score);
/* the fight is decided: side won by knockout (-1 a double knockout). Ignored outside the fight. */
void ww_match_ko(ww_match *m, int side);
/* the fighters may act */
bool ww_match_live(const ww_match *m);

#endif

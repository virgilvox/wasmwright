/* match.c: rounds (match.h). */
#include "match.h"
#include <string.h>

const ww_match_rules WW_MATCH_DUEL = {
  .sides = 2, .rounds_to_win = 2, .round_time = 60, .intro = 2, .ko = 3, .between = 2.6f, .tie = 0.01f, .sudden_death = true,
};

static int sides(const ww_match *m) {
  int n = m->rules->sides;
  return n < 2 ? 2 : n > WW_MATCH_SIDES ? WW_MATCH_SIDES : n;
}

static int top_wins(const ww_match *m) {
  int top = 0;
  for (int i = 0; i < sides(m); i++) if (m->wins[i] > top) top = m->wins[i];
  return top;
}

static int begin_round(ww_match *m) {
  m->phase = WW_MATCH_INTRO;
  m->t = 0;
  m->clock = m->rules->round_time;
  /* a round that can decide it: some side is one win short (or past the target, in sudden death) */
  m->final_round = top_wins(m) >= m->rules->rounds_to_win - 1;
  return WW_MATCH_EV_ROUND;
}

void ww_match_start(ww_match *m, const ww_match_rules *r) {
  memset(m, 0, sizeof *m);
  m->rules = r;
  m->round = 1;
  m->round_winner = -1;
  m->winner = -1;
  begin_round(m);
}

bool ww_match_live(const ww_match *m) { return m->phase == WW_MATCH_FIGHT; }

/* the round is over: side took it, or -1 and every side tied at the top takes it */
static int end_round(ww_match *m, int side, const float *score) {
  m->round_winner = side;
  if (side >= 0) {
    m->wins[side]++;
  } else {
    float best = -1e30f;
    for (int i = 0; score && i < sides(m); i++) if (score[i] > best) best = score[i];
    for (int i = 0; i < sides(m); i++)
      if (!score || score[i] >= best - m->rules->tie) m->wins[i]++;
  }
  m->phase = WW_MATCH_BETWEEN;
  m->t = 0;
  return WW_MATCH_EV_ROUND_OVER;
}

void ww_match_ko(ww_match *m, int side) {
  if (m->phase != WW_MATCH_FIGHT) return;
  m->phase = WW_MATCH_KO;
  m->t = 0;
  m->by_ko = true;
  m->round_winner = side < sides(m) ? side : -1;
}

int ww_match_step(ww_match *m, float dt, const float *score) {
  const ww_match_rules *r = m->rules;
  int ev = 0;
  m->t += dt;
  switch (m->phase) {
  case WW_MATCH_INTRO:
    if (m->t >= r->intro) {
      m->phase = WW_MATCH_FIGHT;
      m->t = 0;
      ev |= WW_MATCH_EV_FIGHT;
    }
    break;
  case WW_MATCH_FIGHT:
    if (r->round_time > 0 && (m->clock -= dt) <= 0) {
      m->clock = 0;
      m->by_ko = false;
      /* time up: the clear leader takes it, else a draw */
      int lead = -1;
      if (score) {
        lead = 0;
        for (int i = 1; i < sides(m); i++) if (score[i] > score[lead]) lead = i;
        for (int i = 0; i < sides(m); i++)
          if (i != lead && score[i] > score[lead] - r->tie) {
            lead = -1;
            break;
          }
      }
      ev |= WW_MATCH_EV_TIME_UP | end_round(m, lead, score);
    }
    break;
  case WW_MATCH_KO:
    if (m->t >= r->ko) {
      /* a double knockout: every side shares the draw */
      ev |= end_round(m, m->round_winner, NULL);
    }
    break;
  case WW_MATCH_BETWEEN:
    if (m->t >= r->between) {
      /* over when one side alone has the most wins and has reached the target */
      int top = top_wins(m), done = 0, at = -1;
      for (int i = 0; i < sides(m); i++)
        if (top >= r->rounds_to_win && m->wins[i] == top) { done++; at = i; }
      if (done == 1) {
        m->phase = WW_MATCH_OVER;
        m->winner = at;
        ev |= WW_MATCH_EV_OVER;
      } else if (done > 1 && !r->sudden_death) {
        m->phase = WW_MATCH_OVER;
        m->winner = -1;
        ev |= WW_MATCH_EV_OVER;
      } else {
        if (done > 1) ev |= WW_MATCH_EV_SUDDEN;
        m->round++;
        m->by_ko = false;
        ev |= begin_round(m);
      }
    }
    break;
  }
  return ev;
}

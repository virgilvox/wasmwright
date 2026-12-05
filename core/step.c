/* step.c: the fixed step clock (step.h). */
#include "step.h"
#include <string.h>

void ww_clock_init(ww_clock *c) {
  memset(c, 0, sizeof *c);
  c->max_steps = 6;
}

float ww_clock_time(const ww_clock *c) { return (float)c->frame * WW_STEP_DT; }

int ww_after(ww_clock *c, float seconds, ww_timer_fn fn, void *user) {
  if (c->ntimers >= WW_TIMERS) return 0;
  uint32_t steps = seconds > 0 ? (uint32_t)(seconds * WW_STEP_HZ + 0.5f) : 0;
  if (steps < 1) steps = 1;
  int i = c->ntimers++;
  c->timers[i].at = c->frame + steps;
  c->timers[i].order = c->order++;
  c->timers[i].fn = fn;
  c->timers[i].user = user;
  return 1;
}

/* the due timer set first, or -1 */
static int next_due(const ww_clock *c) {
  int best = -1;
  for (int i = 0; i < c->ntimers; i++) {
    if (c->timers[i].at > c->frame) continue;
    if (best < 0 || c->timers[i].at < c->timers[best].at ||
        (c->timers[i].at == c->timers[best].at && c->timers[i].order < c->timers[best].order))
      best = i;
  }
  return best;
}

void ww_step_once(ww_clock *c, void (*update)(float dt, void *user), void *user) {
  c->frame++;
  for (int i; (i = next_due(c)) >= 0;) {
    ww_timer_fn fn = c->timers[i].fn;
    void *u = c->timers[i].user;
    c->timers[i] = c->timers[--c->ntimers];
    fn(u);
  }
  if (update) update(WW_STEP_DT, user);
}

int ww_step_advance(ww_clock *c, float seconds, void (*update)(float dt, void *user), void *user) {
  c->carry += seconds;
  float cap = WW_STEP_DT * (float)c->max_steps;
  if (c->carry > cap) c->carry = cap;
  int n = 0;
  while (c->carry >= WW_STEP_DT) {
    c->carry -= WW_STEP_DT;
    ww_step_once(c, update, user);
    n++;
  }
  return n;
}

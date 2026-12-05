/* utility.c: the utility brain (utility.h). */
#include "utility.h"
#include <string.h>

void ww_utility_init(ww_utility *u) {
  memset(u, 0, sizeof *u);
  u->stick = 0.1f;
  u->every = 6;
}

int ww_utility_add(ww_utility *u, const ww_goal *g) {
  if (u->ngoals >= WW_GOALS) return -1;
  u->goals[u->ngoals] = g;
  return u->ngoals++;
}

void ww_mind_init(ww_mind *m, int id, int phase) {
  memset(m, 0, sizeof *m);
  m->id = id;
  m->goal = -1;
  m->target.thing = -1;
  m->phase = phase;
}

static int holder(const ww_utility *u, int goal, int thing) {
  for (int i = 0; i < u->nheld; i++)
    if (u->held[i].goal == goal && u->held[i].thing == thing) return u->held[i].agent;
  return -1;
}

void ww_utility_release(ww_utility *u, ww_mind *m) {
  for (int i = 0; i < u->nheld; i++)
    if (u->held[i].agent == m->id) u->held[i--] = u->held[--u->nheld];
}

bool ww_utility_think(ww_utility *u, ww_mind *m, void *agent, uint32_t frame) {
  int every = u->every > 0 ? u->every : 1;
  if ((int)(frame % (uint32_t)every) != m->phase % every) return false;
  int best = -1;
  float best_score = 0;
  ww_target best_target = { 0, 0, 0, -1 };
  for (int i = 0; i < u->ngoals; i++) {
    const ww_goal *g = u->goals[i];
    ww_target t = { 0, 0, 0, -1 };
    float s = g->score(g, agent, &t);
    if (s <= 0) continue;
    if (g->reserve && t.thing >= 0) {
      int h = holder(u, i, t.thing);
      if (h >= 0 && h != m->id) continue; /* someone else has that job */
    }
    if (i == m->goal) s += u->stick;
    if (s > best_score) best = i, best_score = s, best_target = t;
  }
  if (best != m->goal || best_target.thing != m->target.thing) {
    ww_utility_release(u, m);
    if (best >= 0 && u->goals[best]->reserve && best_target.thing >= 0 && u->nheld < WW_RESERVED)
      u->held[u->nheld++] = (ww_hold){ best, best_target.thing, m->id };
  }
  m->goal = best;
  m->target = best_target;
  m->score = best_score;
  return true;
}

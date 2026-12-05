// sources: ai/utility.c ai/token.c
#include "check.h"
#include "token.h"
#include "utility.h"

/* two jobs on a line and an agent that likes the nearer one; "rest" is always worth a little */
typedef struct { float x; } bot;
static const float JOBS[2] = { 2, 8 };

static float score_job(const ww_goal *g, void *agent, ww_target *t) {
  (void)g;
  bot *b = agent;
  int near = fabsf(b->x - JOBS[0]) < fabsf(b->x - JOBS[1]) ? 0 : 1;
  t->x = JOBS[near], t->thing = near;
  return 1.0f / (1.0f + fabsf(b->x - JOBS[near]));
}
static float score_rest(const ww_goal *g, void *agent, ww_target *t) {
  (void)g, (void)agent, (void)t;
  return 0.12f;
}

int main(void) {
  ww_utility u;
  ww_utility_init(&u);
  ww_goal job = { "job", score_job, true, NULL }, rest = { "rest", score_rest, false, NULL };
  int gj = ww_utility_add(&u, &job), gr = ww_utility_add(&u, &rest);
  bot a = { 2.5f }, b = { 1.5f };
  ww_mind ma, mb;
  ww_mind_init(&ma, 1, 0);
  ww_mind_init(&mb, 2, 0);
  /* it thinks only on its frames */
  CHECK(!ww_utility_think(&u, &ma, &a, 1));
  CHECK(ww_utility_think(&u, &ma, &a, 6));
  CHECK(ma.goal == gj && ma.target.thing == 0);
  /* job 0 is reserved: the second bot, also nearest it, falls back to resting */
  ww_utility_think(&u, &mb, &b, 6);
  CHECK(mb.goal == gr);
  /* once the first lets go, the second takes it */
  ww_utility_release(&u, &ma);
  ww_utility_think(&u, &mb, &b, 12);
  CHECK(mb.goal == gj && mb.target.thing == 0);
  /* stickiness: a bot holding a job keeps it once the job scores a little under resting (0.11 against 0.12),
   * where a fresh bot in the same spot rests */
  bot c = { 10 };
  ww_mind mc, fresh;
  ww_mind_init(&mc, 3, 0);
  ww_utility_think(&u, &mc, &c, 0);
  CHECK(mc.goal == gj && mc.target.thing == 1);
  c.x = 16.1f;
  ww_utility_think(&u, &mc, &c, 6);
  CHECK(mc.goal == gj);
  ww_mind_init(&fresh, 4, 0);
  ww_utility_release(&u, &mc);
  ww_utility_think(&u, &fresh, &c, 6);
  CHECK(fresh.goal == gr);

  ww_tokens t;
  ww_tokens_init(&t, 2);
  CHECK(ww_tokens_take(&t, 10) && ww_tokens_take(&t, 11));
  CHECK(!ww_tokens_take(&t, 12)); /* a third waits its turn */
  CHECK(ww_tokens_take(&t, 10));  /* a holder asking again keeps it */
  ww_tokens_give(&t, 10);
  CHECK(ww_tokens_take(&t, 12) && !ww_tokens_has(&t, 10));
  return check_done("brain");
}

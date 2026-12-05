/* utility.h: a brain that picks what to do by scoring every goal.
 *
 * Each think, every registered goal scores itself for this agent and names
 * a target (a point, a thing); the best wins. The goal the agent already
 * holds gets a small bonus (stickiness) so a bot does not flip between two
 * near equal choices, and a goal may reserve its target so two bots do not
 * chase the same job. Brains think a few times a second, staggered so a
 * crowd does not all think on one frame; steering runs every frame between.
 * Generalised from RED TAG RUMBLE's bots (scores and stickiness) and
 * DO-OCRACY's (job reservation). */
#ifndef WW_UTILITY_H
#define WW_UTILITY_H
#include <stdbool.h>
#include <stdint.h>

#define WW_GOALS 32
#define WW_RESERVED 64

/* what a goal aims at: a point and the game's own id for a thing (-1 none) */
typedef struct {
  float x, y, z;
  int thing;
} ww_target;

typedef struct ww_goal {
  const char *name;
  /* this goal's worth now for agent (the game's pointer); fill *target; <= 0: not now */
  float (*score)(const struct ww_goal *g, void *agent, ww_target *target);
  bool reserve;   /* the target's thing is taken while an agent holds this goal */
  void *user;
} ww_goal;

/* a job an agent holds: (goal, thing) taken by agent */
typedef struct { int goal, thing, agent; } ww_hold;

typedef struct {
  const ww_goal *goals[WW_GOALS];
  int ngoals;
  float stick;   /* bonus for the goal an agent holds: 0.1 */
  int every;     /* frames between thinks: 6 (10 Hz) */
  /* things reserved by agents: (goal, thing) -> agent id */
  ww_hold held[WW_RESERVED];
  int nheld;
} ww_utility;

typedef struct {
  int id;           /* the game's agent id, for reservations */
  int goal;         /* index into the brain's goals, -1 none */
  ww_target target;
  float score;
  int phase;        /* which frame of `every` this agent thinks on */
} ww_mind;

void ww_utility_init(ww_utility *u);
int ww_utility_add(ww_utility *u, const ww_goal *g);
void ww_mind_init(ww_mind *m, int id, int phase);
/* on this agent's think frames, score every goal and pick; true when it thought */
bool ww_utility_think(ww_utility *u, ww_mind *m, void *agent, uint32_t frame);
/* let go of whatever the agent holds (it died, left, finished) */
void ww_utility_release(ww_utility *u, ww_mind *m);

#endif

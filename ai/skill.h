/* skill.h: a CPU's difficulty as numbers, not separate code paths.
 *
 * A ww_skill is a handful of knobs a brain reads (how late it sees, how
 * often it blocks, dodges, presses, chains and punishes, how far off its aim
 * is); a game blends levels for a ramp, or keeps a gentler table when a
 * person is in the match. ww_seen gives the honest form of reaction delay:
 * the brain reads the world from a ring of the game's snapshots, react
 * frames old, so a rookie answers what happened a moment ago.
 * Generalised from our brawlers and bot games: the levels are COFFEE & KILL's
 * cpu_level, the ring RED TAG RUMBLE's bot perception; YEEHAW YOKOZUNA,
 * KEYHOLDER and DO-OCRACY had their own versions. */
#ifndef WW_SKILL_H
#define WW_SKILL_H
#include <stddef.h>
#include "rng.h"

typedef struct {
  const char *name;
  int react;        /* frames late it sees the world */
  float block;      /* chance it guards a hit it saw coming */
  float dodge;      /* chance it dodges instead */
  float aggression; /* how often it presses in, 0..1+ */
  float combo;      /* chance it carries on a chain */
  float punish;     /* chance it answers an opening */
  float aim;        /* aim error, radians at most */
} ww_skill;

enum { WW_SKILL_ROOKIE, WW_SKILL_JOURNEYMAN, WW_SKILL_EXTREME, WW_SKILL_LEVELS };
extern const ww_skill WW_SKILLS[WW_SKILL_LEVELS];

/* a blend between two levels, t 0..1 (a ramp through a ladder) */
ww_skill ww_skill_lerp(const ww_skill *a, const ww_skill *b, float t);
/* a roll against one of the chances: ww_skill_roll(&rng, s->block) */
static inline int ww_skill_roll(ww_rng *r, float chance) { return ww_rng_f(r) < chance; }

/* the perception ring: the last frames of a game's snapshot struct, newest last */
#define WW_SEEN_FRAMES 64
typedef struct {
  unsigned char *buf; /* frames * size bytes, the game's */
  size_t size;
  int frames, head, count;
} ww_seen;

void ww_seen_init(ww_seen *s, void *storage, size_t snapshot_size, int frames);
/* this frame's snapshot */
void ww_seen_push(ww_seen *s, const void *snapshot);
/* the snapshot `late` frames ago (the oldest kept when fewer frames have passed); NULL before the first push */
const void *ww_seen_at(const ww_seen *s, int late);

#endif

/* rng.h: seeded random streams. A game keeps one stream for play (spawns,
 * drops, AI choices) and others for looks (particles, shake), so a spark
 * never moves where the next pickup lands and one seed replays a run. */
#ifndef WW_RNG_H
#define WW_RNG_H
#include <stdint.h>

typedef struct { uint32_t s; } ww_rng;

/* a stream from a seed and a name, so streams from one seed differ */
ww_rng ww_rng_make(uint32_t seed, const char *name);
uint32_t ww_rng_u32(ww_rng *r);
/* [0, 1) */
float ww_rng_f(ww_rng *r);
/* [lo, hi) */
float ww_rng_range(ww_rng *r, float lo, float hi);
/* 0 .. n-1; n must be at least 1 */
int ww_rng_int(ww_rng *r, int n);
/* true with probability p */
int ww_rng_chance(ww_rng *r, float p);

#endif

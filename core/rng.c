/* rng.c: mulberry32 streams (rng.h). It is the jsgame templates' sim.js
 * generator: a stream made with no name gives sim.js's mulberry32(seed)
 * words from ww_rng_u32. Floats keep 24 bits (sim.js divides all 32) and
 * ww_rng_int takes a remainder, so a port that needs JS's exact floats or
 * floor(random() * n) should build them from ww_rng_u32. */
#include "rng.h"

static uint32_t fnv1a(const char *s) {
  uint32_t h = 0x811c9dc5u;
  for (; s && *s; s++) { h ^= (uint8_t)*s; h *= 0x01000193u; }
  return h;
}

ww_rng ww_rng_make(uint32_t seed, const char *name) {
  ww_rng r = { seed ^ (name ? fnv1a(name) : 0u) };
  return r;
}

uint32_t ww_rng_u32(ww_rng *r) {
  uint32_t t = (r->s += 0x6d2b79f5u);
  t = (t ^ (t >> 15)) * (t | 1u);
  t ^= t + (t ^ (t >> 7)) * (t | 61u);
  return t ^ (t >> 14);
}

float ww_rng_f(ww_rng *r) { return (float)(ww_rng_u32(r) >> 8) * (1.0f / 16777216.0f); }

float ww_rng_range(ww_rng *r, float lo, float hi) { return lo + (hi - lo) * ww_rng_f(r); }

int ww_rng_int(ww_rng *r, int n) { return n <= 1 ? 0 : (int)(ww_rng_u32(r) % (uint32_t)n); }

int ww_rng_chance(ww_rng *r, float p) { return ww_rng_f(r) < p; }

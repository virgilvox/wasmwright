/* hit.h: how a hit feels, from one table. A game reports a hit with its
 * band (tap, hit, heavy, huge, clash, KO, or its own) and where it landed;
 * the band's row says how long the fighters freeze, how hard the camera
 * punches and shakes, how bright the flash is, how many sparks fly and how
 * the pads rumble. The game draws the sparks and plays the sound; this keeps
 * the timers and gives the camera its offset.
 *
 * Hit stop is scoped: only the actors named in the hit freeze (the defender
 * a little longer), so the rest of a brawl keeps moving; name none and the
 * whole game freezes. Shake, flash and rumble scale by the player's comfort
 * settings, and shake can be off entirely.
 * Generalised from our brawlers: the band table and shake are RED TAG RUMBLE's
 * (juice.h), the scoped freeze KEYHOLDER's; COFFEE & KILL and YEEHAW YOKOZUNA
 * had their own versions. */
#ifndef WW_HIT_H
#define WW_HIT_H
#include <stdbool.h>
#include "rng.h"
#include "v3.h"

#define WW_JUICE_ACTORS 32

typedef struct {
  int stop;          /* hit stop, frames */
  float punch;       /* camera kick along the hit, metres */
  float shake;       /* shake amplitude, metres */
  float flash;       /* screen flash, 0..1 */
  int sparks, chips; /* how many the game spawns */
  float rumble_lo, rumble_hi; /* 0..1 per motor */
  int rumble_ms;
  int sfx;           /* the game's sound id */
} ww_hit_band;

enum { WW_BAND_TAP, WW_BAND_HIT, WW_BAND_HEAVY, WW_BAND_HUGE, WW_BAND_CLASH, WW_BAND_KO, WW_BAND_COUNT };
/* the default table, by WW_BAND_*: a game may pass its own */
extern const ww_hit_band WW_HIT_BANDS[WW_BAND_COUNT];

typedef struct {
  float shake;   /* 0 off, 0.5 gentle, 1 normal, 1.5 strong */
  float flash;   /* 0 off .. 1 */
  float rumble;  /* 0 off .. 1 */
} ww_comfort;

/* what a hit asks of the game this frame */
typedef struct {
  int sparks, chips, sfx;
  float flash;
  float rumble_lo, rumble_hi;
  int rumble_ms;
  ww_v3 at, dir;
} ww_hit_fx;

typedef struct {
  const ww_hit_band *bands;
  int nbands;
  ww_comfort comfort;
  float shake_clamp, shake_tau, shake_hz;
  /* state */
  ww_rng rng;
  float shake_amp, shake_t, n0x, n0y, n1x, n1y;
  ww_v3 punch;
  float punch_t;
  float flash;
  int freeze_all;
  int freeze[WW_JUICE_ACTORS];
  /* slow motion: time scale held for hold frames, then eased back over ease frames */
  float slow_scale;
  int slow_hold, slow_ease, slow_left;
} ww_juice;

/* bands NULL: WW_HIT_BANDS. Comfort starts at normal, everything on. */
void ww_juice_init(ww_juice *j, const ww_hit_band *bands, int nbands, uint32_t seed);
/* a hit of band at a point along dir; actors[0] is the attacker, actors[1] the defender (or none: a global freeze) */
ww_hit_fx ww_juice_hit(ww_juice *j, int band, ww_v3 at, ww_v3 dir, const int *actors, int nactors);
/* one step: timers run down, shake and punch decay, the flash fades */
void ww_juice_step(ww_juice *j, float dt);
/* whether an actor sits frozen in hit stop this frame */
bool ww_juice_frozen(const ww_juice *j, int actor);
/* the camera's offset this frame: shake plus punch */
ww_v3 ww_juice_camera(const ww_juice *j);
/* slow the game to scale for hold frames, then ease back over ease frames (a KO) */
void ww_juice_slowmo(ww_juice *j, float scale, int hold, int ease);
/* the time scale to run the game's dt through this frame */
float ww_juice_timescale(const ww_juice *j);

#endif

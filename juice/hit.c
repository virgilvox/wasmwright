/* hit.c: hit feel (hit.h). */
#include "hit.h"
#include "dmath.h"
#include <string.h>

/* RED TAG RUMBLE's table: stop frames, punch, shake, flash, sparks, chips, rumble lo, hi, ms, sfx */
const ww_hit_band WW_HIT_BANDS[WW_BAND_COUNT] = {
  { 0, 0.05f, 0.06f, 0.30f, 6, 0, 0.2f, 0.0f, 60, 0 },
  { 2, 0.09f, 0.12f, 0.50f, 12, 2, 0.4f, 0.2f, 80, 0 },
  { 4, 0.13f, 0.18f, 0.70f, 20, 4, 0.8f, 0.4f, 120, 0 },
  { 6, 0.15f, 0.24f, 0.90f, 32, 6, 1.0f, 0.6f, 160, 0 },
  { 8, 0.14f, 0.28f, 1.00f, 40, 8, 1.0f, 1.0f, 200, 0 },
  { 6, 0.14f, 0.30f, 0.00f, 40, 8, 1.0f, 1.0f, 400, 0 },
};

#define PUNCH_T 0.30f

void ww_juice_init(ww_juice *j, const ww_hit_band *bands, int nbands, uint32_t seed) {
  memset(j, 0, sizeof *j);
  j->bands = bands ? bands : WW_HIT_BANDS;
  j->nbands = bands ? nbands : WW_BAND_COUNT;
  j->comfort = (ww_comfort){ 1, 1, 1 };
  j->shake_clamp = 0.34f;
  j->shake_tau = 0.12f;
  j->shake_hz = 28;
  j->rng = ww_rng_make(seed, "juice");
  j->punch_t = PUNCH_T;
  j->slow_scale = 1;
}

ww_hit_fx ww_juice_hit(ww_juice *j, int band, ww_v3 at, ww_v3 dir, const int *actors, int nactors) {
  ww_hit_fx fx = { 0 };
  if (band < 0 || band >= j->nbands) return fx;
  const ww_hit_band *b = &j->bands[band];
  /* hit stop: the attacker for the band's frames, the defender 15% longer; nobody named: everyone */
  if (nactors <= 0) {
    if (b->stop > j->freeze_all) j->freeze_all = b->stop;
  } else {
    for (int i = 0; i < nactors; i++) {
      int a = actors[i];
      if (a < 0 || a >= WW_JUICE_ACTORS) continue;
      int f = i == 1 ? (b->stop * 115 + 99) / 100 : b->stop;
      if (f > j->freeze[a]) j->freeze[a] = f;
    }
  }
  j->shake_amp += b->shake * j->comfort.shake;
  if (j->shake_amp > j->shake_clamp) j->shake_amp = j->shake_clamp;
  ww_v3 d = ww_v3_norm(ww_v3_(dir.x, 0, dir.z));
  j->punch = ww_v3_scale(d, b->punch * (j->comfort.shake < 1 ? j->comfort.shake : 1)); /* a kick is a shake too */
  j->punch_t = 0;
  float fl = b->flash * j->comfort.flash;
  if (fl > j->flash) j->flash = fl;
  fx.sparks = b->sparks, fx.chips = b->chips, fx.sfx = b->sfx, fx.flash = fl;
  fx.rumble_lo = b->rumble_lo * j->comfort.rumble, fx.rumble_hi = b->rumble_hi * j->comfort.rumble;
  fx.rumble_ms = j->comfort.rumble > 0 ? b->rumble_ms : 0;
  fx.at = at, fx.dir = dir;
  return fx;
}

void ww_juice_step(ww_juice *j, float dt) {
  if (j->freeze_all > 0) j->freeze_all--;
  for (int i = 0; i < WW_JUICE_ACTORS; i++)
    if (j->freeze[i] > 0) j->freeze[i]--;
  /* shake: value noise stepped at shake_hz, decaying with shake_tau */
  float step = 1.0f / j->shake_hz;
  j->shake_t += dt;
  while (j->shake_t >= step) {
    j->shake_t -= step;
    j->n0x = j->n1x, j->n0y = j->n1y;
    j->n1x = ww_rng_f(&j->rng) * 2 - 1, j->n1y = ww_rng_f(&j->rng) * 2 - 1;
  }
  j->shake_amp *= ww_exp(-dt / j->shake_tau);
  if (j->shake_amp < 0.001f) j->shake_amp = 0;
  if (j->punch_t < PUNCH_T) j->punch_t += dt;
  j->flash *= ww_exp(-dt / 0.08f);
  if (j->flash < 0.01f) j->flash = 0;
  if (j->slow_left > 0) j->slow_left--;
}

bool ww_juice_frozen(const ww_juice *j, int actor) {
  return j->freeze_all > 0 || (actor >= 0 && actor < WW_JUICE_ACTORS && j->freeze[actor] > 0);
}

ww_v3 ww_juice_camera(const ww_juice *j) {
  float t = j->shake_t * j->shake_hz;
  ww_v3 o = ww_v3_((j->n0x + (j->n1x - j->n0x) * t) * j->shake_amp, (j->n0y + (j->n1y - j->n0y) * t) * j->shake_amp, 0);
  if (j->punch_t < PUNCH_T) {
    /* out fast, back with an ease */
    float k = 1 - ww_ease_apply(WW_EASE_OUT_CUBIC, j->punch_t / PUNCH_T);
    o = ww_v3_mad(o, j->punch, k);
  }
  return o;
}

void ww_juice_slowmo(ww_juice *j, float scale, int hold, int ease) {
  j->slow_scale = scale;
  j->slow_hold = hold;
  j->slow_ease = ease;
  j->slow_left = hold + ease;
}

float ww_juice_timescale(const ww_juice *j) {
  if (j->slow_left <= 0) return 1;
  if (j->slow_left > j->slow_ease) return j->slow_scale;
  float u = 1 - (float)j->slow_left / (float)(j->slow_ease > 0 ? j->slow_ease : 1);
  return j->slow_scale + (1 - j->slow_scale) * ww_ease_apply(WW_EASE_IN_OUT_SINE, u);
}

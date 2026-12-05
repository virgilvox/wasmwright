/* driver.c: the CPU racer (driver.h). */
#include "driver.h"
#include "dmath.h"
#include <math.h>
#include <string.h>

static float clampf(float x, float lo, float hi) { return x < lo ? lo : x > hi ? hi : x; }

void ww_driver_init(ww_driver *d, int skill, uint32_t seed, int id) {
  memset(d, 0, sizeof *d);
  d->skill = skill < 0 ? 0 : skill > 2 ? 2 : skill;
  d->rng = ww_rng_make(seed * 2654435761u + (uint32_t)id * 40503u + 1u, "driver");
  /* the lights run 180 ticks: an ace goes at 163, a pro at 168, a rookie anywhere from 150 (a flood) to 189 */
  d->launch_at = d->skill == 2 ? 163 : d->skill == 1 ? 168 : 150 + ww_rng_int(&d->rng, 40);
}

ww_kart_input ww_driver_think(ww_driver *d, const ww_race *race, int me, const ww_kart *const *karts, int ticks_to_go) {
  ww_kart_input in = { 0 };
  const ww_track *t = race->track;
  const ww_racer *r = &race->r[me];
  const ww_kart *k = karts[me];
  if (!r->on || !k) return in;
  float spd = k->speed;
  float look = 7.0f + clampf(spd, 0, 60) * 0.42f;

  /* the line: a lane that drifts, pulled off the walls, away from the kart it is about to hit */
  if (--d->lane_ticks <= 0) {
    float hw = t->s[r->loc.i].hw - 2.5f;
    d->lane_want = (ww_rng_f(&d->rng) * 2 - 1) * hw * (d->skill == 2 ? 0.55f : 0.7f);
    d->lane_ticks = 120 + ww_rng_int(&d->rng, 200);
  }
  d->lane += clampf(d->lane_want - d->lane, -0.05f, 0.05f);
  ww_tsample here = ww_track_at_loc(t, &r->loc, 0);
  float hw = here.hw - 2.0f;
  if (hw < 0.3f) hw = 0.3f;
  float lane = clampf(d->lane, -hw, hw);
  for (int j = 0; j < WW_RACERS; j++) {
    const ww_racer *o = &race->r[j];
    if (j == me || !o->on || o->loc.br >= 0 || !karts[j]) continue;
    float ds = o->loc.s - r->loc.s;
    if (t->circuit) {
      if (ds > t->length * 0.5f) ds -= t->length;
      if (ds < -t->length * 0.5f) ds += t->length;
    }
    if (ds > 0 && ds < 14 && fabsf(o->loc.lat - r->loc.lat) < 2.4f) lane += (r->loc.lat > o->loc.lat ? 1.0f : -1.0f) * 2.6f;
    /* a person closing from behind in its lane: it gives way */
    if (o->human && ds < 0 && ds > -12 && karts[j]->speed > spd - 1 && fabsf(o->loc.lat - r->loc.lat) < 2.6f)
      lane += (r->loc.lat > o->loc.lat ? 1.0f : -1.0f) * 3.0f;
  }
  lane = clampf(lane, -hw, hw);
  if (here.flags & WW_TF_LOOP) lane = 0;

  ww_tsample tgt = ww_track_at_loc(t, &r->loc, look);
  ww_v3 target = ww_v3_add(tgt.p, ww_v3_scale(tgt.r, lane));
  ww_v3 up = ww_kart_up(k), f = ww_kart_forward(k);
  ww_v3 rt = ww_quat_rotate(k->body.rot, ww_v3_(-1, 0, 0));
  ww_v3 dv = ww_v3_sub(target, k->body.pos);
  dv = ww_v3_sub(dv, ww_v3_scale(up, ww_v3_dot(dv, up)));
  float ang = ww_atan2(ww_v3_dot(dv, rt), ww_v3_dot(dv, f)); /* + the target is to the right */
  float st = clampf(ang * 2.2f, -1, 1);
  d->steer_smooth += (st - d->steer_smooth) * 0.35f;
  in.steer = clampf(d->steer_smooth, -1, 1);
  if (k->air_ticks > 5) in.steer = 0; /* hands off in the air */

  /* corners: the speed the road ahead allows, and braking early for a sharp one further on */
  float curv = 0, vbrake = 99;
  for (int c = 1; c <= 9; c++) {
    const ww_tsample *ahead = &t->s[(r->loc.i + c * 14) % t->n];
    if (ahead->flags & (WW_TF_LOOP | WW_TF_GAP)) continue;
    float cv = fabsf(ww_track_curvature(t, r->loc.s + (float)c * 14.0f, 14.0f));
    if (c <= 4 && cv > curv) curv = cv;
    if (c > 4 && cv > 1e-4f) vbrake = fminf(vbrake, sqrtf(32.0f / cv + 2.0f * 12.0f * (float)c * 14.0f));
  }
  float vmax = fminf(curv > 1e-4f ? sqrtf(32.0f / curv) : 99, vbrake);
  vmax *= d->skill == 0 ? 0.80f : d->skill == 1 ? 0.92f : 1.0f;
  in.throttle = 1;
  if (ticks_to_go > 0) {
    in.throttle = 180 - ticks_to_go >= d->launch_at ? 1 : 0;
    return in;
  }
  if (spd > vmax + 2) in.throttle = spd > vmax * 1.2f ? -1 : 0;
  for (int c = 0; c < 6; c++)
    if (t->s[(r->loc.i + c * 6) % t->n].flags & (WW_TF_GAP | WW_TF_RAMP | WW_TF_LOOP)) in.throttle = 1;

  /* drift the sharp bends (an ace the medium ones too), and hold it while the line still bends that way */
  float drift_curv = d->skill >= 2 ? 0.008f : 0.012f;
  bool no_drift = (here.flags & (WW_TF_LOOP | WW_TF_GAP | WW_TF_RAMP)) != 0;
  if (d->skill >= 1 && curv > drift_curv && spd > 22 && fabsf(ang) > 0.12f && !no_drift) in.drift = true;
  if (d->skill >= 1 && k->drifting && spd > 16 && d->steer_smooth * (float)k->drift_dir > 0.22f && !no_drift) in.drift = true;

  /* facing the wrong way: back round toward the line */
  if (fabsf(ang) > 1.7f && !(here.flags & WW_TF_LOOP)) {
    if (k->grounded) in.throttle = -1;
    d->backing++;
  } else if (fabsf(ang) < 1.2f) d->backing = 0;
  /* stuck: back out, wheels turned the other way; backing got nowhere: forward round to the line */
  if (fabsf(spd) < 1.5f) d->stuck++;
  else d->stuck = 0;
  if (d->stuck > 90) d->unstick = in.throttle < 0 ? -150 : 60, d->stuck = 0;
  if (d->unstick != 0) d->backing = 0;
  else if (d->backing > 120) d->unstick = -150, d->backing = 0;
  if (d->unstick > 0) {
    d->unstick--;
    in.throttle = -1;
    in.steer = -in.steer;
  } else if (d->unstick < 0) {
    d->unstick = fabsf(ang) < 1.2f ? 0 : d->unstick + 1;
    in.throttle = spd < 10 ? 1 : 0;
  }
  return in;
}

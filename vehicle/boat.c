/* boat.c: the powered hull (boat.h). */
#include "boat.h"
#include "dmath.h"
#include <math.h>

const ww_boat_def WW_BOAT_RUNABOUT = {
  .size = { 1.8f, 0.7f, 4.5f },
  .mass = 600,
  .thrust = 5200,
  .top_speed = 16,
  .draft = 0.35f,
  .reverse = 0.4f,
  .boost = 1.6f,
  .rudder = 60,
  .yaw_damp = 2600,
  .keel = 2400,
  .stern_depth = 0.25f,
};

void ww_boat_init(ww_boat *b, const ww_boat_def *def, ww_v3 pos, float heading) {
  b->def = def;
  ww_body_box(&b->body, def->mass, def->size);
  b->body.pos = pos;
  float s, c;
  ww_sincos(heading * 0.5f, &s, &c);
  b->body.rot = (ww_quat){ 0, s, 0, c };
  ww_buoy_box(&b->buoy, def->size);
  /* the probes sit 5% of the hull's height above its bottom and run wet over its whole height, so at a waterline
   * draft up the hull the bottom four read draft - 0.05 and the top four nothing: the mean wet share at rest */
  b->rest_wet = (def->draft - 0.05f) * 0.5f;
  if (b->rest_wet < 0.02f) b->rest_wet = 0.02f;
  b->buoy.volume = def->mass / (1000.0f * b->rest_wet);
  b->buoy.probe_depth = def->size.y;
  /* heave and roll are damped by the water; along the surface the keel and the hull's drag take over */
  b->buoy.linear_drag = def->mass * 1.5f;
  b->buoy.flat_drag = 0;
  b->buoy.angular_drag = def->mass * 2.0f;
  b->prop_wet = 0;
  b->speed = 0;
}

ww_v3 ww_boat_forward(const ww_boat *b) {
  ww_v3 f = ww_quat_rotate(b->body.rot, ww_v3_(0, 0, 1));
  f.y = 0;
  return ww_v3_norm(f);
}

void ww_boat_step(ww_boat *b, ww_boat_input in, const ww_wave_eval *waves, ww_ripples *rip, float dt) {
  const ww_boat_def *d = b->def;
  ww_body *body = &b->body;
  ww_buoy_apply(&b->buoy, body, waves, 9.81f, rip, dt);

  ww_v3 fwd = ww_boat_forward(b);
  ww_v3 side = ww_v3_(fwd.z, 0, -fwd.x);
  ww_v3 stern = ww_body_to_world(body, ww_v3_(0, -d->size.y * 0.5f - d->stern_depth, -d->size.z * 0.5f));
  b->speed = ww_v3_dot(body->vel, fwd);

  ww_water_sample s;
  ww_waves_sample(waves, stern.x, stern.z, &s);
  b->prop_wet = s.height > stern.y;
  if (b->prop_wet) {
    float t = in.throttle > 1 ? 1 : in.throttle < -1 ? -1 : in.throttle;
    float push = t >= 0 ? t * d->thrust * (in.boost ? d->boost : 1) : t * d->thrust * d->reverse;
    ww_body_force_at(body, ww_v3_scale(fwd, push), stern);
    /* the rudder: side force at the stern, growing with the water flowing past it (astern turns the other way).
     * side is the boat's left; steering right swings the stern left, so the bow comes round to the right */
    float st = in.steer > 1 ? 1 : in.steer < -1 ? -1 : in.steer;
    ww_body_force_at(body, ww_v3_scale(side, st * d->rudder * b->speed), stern);
  }
  /* in the water: the keel resists sliding sideways, the hull's drag grows with speed squared
   * (so thrust and drag meet at top_speed), and the water damps spinning */
  float in_water = b->buoy.submerged / b->rest_wet > 1 ? 1 : b->buoy.submerged / b->rest_wet;
  if (in_water > 0) {
    float slip = ww_v3_dot(body->vel, side);
    ww_body_force(body, ww_v3_scale(side, -slip * d->keel * in_water));
    float drag = d->top_speed > 0 ? d->thrust / (d->top_speed * d->top_speed) : 0;
    ww_body_force(body, ww_v3_scale(fwd, -drag * b->speed * fabsf(b->speed) * in_water));
    ww_body_torque(body, ww_v3_(0, -body->angvel.y * d->yaw_damp * in_water, 0));
  }
  ww_body_step(body, ww_v3_(0, -9.81f, 0), dt);
}

/* car.c: the wheeled vehicle (car.h). Ported from cartwheel-engine
 * src/physics/vehicle3d.c (MIT, Luis Montes; see NOTICE): wheels cast first,
 * then suspension, then the tyres as a few sequential impulse iterations. */
#include "car.h"
#include "dmath.h"
#include "ww.h"
#include <string.h>

#define TYRE_ITERATIONS 4

static float clampf(float x, float lo, float hi) { return x < lo ? lo : x > hi ? hi : x; }

ww_wheel_def ww_wheel_default(ww_v3 anchor, int axle) {
  return (ww_wheel_def){ .anchor = anchor, .axle = axle, .radius = 0.35f, .travel = 0.25f, .hertz = 1.6f,
                         .damping_ratio = 0.5f, .grip = 1, .slide_grip = 0.85f, .lateral_stiffness = 1,
                         .handbrake_locks = true, .handbrake_grip = 0.35f };
}

ww_car_def ww_car_default(void) {
  return (ww_car_def){ .roll_influence = 1, .rolling_resistance = 0.015f, .drag = 0.0005f, .max_load = 4 };
}

int ww_car_def_wheel(ww_car_def *def, ww_v3 anchor, int axle) {
  if (def->wheel_count >= WW_CAR_WHEELS) return -1;
  def->wheels[def->wheel_count] = ww_wheel_default(anchor, axle);
  return def->wheel_count++;
}

void ww_car_init(ww_car *c, ww_body *body, const ww_car_def *def, ww_car_ground ground, void *user) {
  memset(c, 0, sizeof *c);
  c->body = body;
  c->def = *def;
  if (c->def.wheel_count < 0) c->def.wheel_count = 0;
  if (c->def.wheel_count > WW_CAR_WHEELS) {
    ww_log("car: %d wheels, %d at most; the rest are left off", c->def.wheel_count, WW_CAR_WHEELS);
    c->def.wheel_count = WW_CAR_WHEELS;
  }
  c->ground = ground;
  c->user = user;
  for (int i = 0; i < c->def.wheel_count; i++) {
    ww_wheel_def *w = &c->def.wheels[i];
    w->axle = w->axle < 0 ? 0 : w->axle >= WW_CAR_AXLES ? WW_CAR_AXLES - 1 : w->axle;
    if (w->radius <= 0) w->radius = 0.35f;
    if (w->travel < 0) w->travel = 0;
    w->lateral_stiffness = clampf(w->lateral_stiffness, 0, 1);
  }
  c->def.roll_influence = clampf(c->def.roll_influence, 0, 1);
}

void ww_car_set_axle(ww_car *c, int axle, float steer, float drive, float brake) {
  if (axle < 0 || axle >= WW_CAR_AXLES) return;
  c->axle[axle] = (ww_axle){ steer, drive, brake < 0 ? 0 : brake };
}

typedef struct {
  bool on, lock, clamped, clamped_l;
  ww_v3 p, pl, f, s;
  float ml, ms, limit, drive, brake, vs0, jl, js, jb;
} tyre_row;

void ww_car_update(ww_car *c, ww_v3 gravity, float dt) {
  ww_body *b = c->body;
  const ww_car_def *d = &c->def;
  int n = d->wheel_count;
  if (dt <= 0 || n < 1 || b->mass <= 0) return;
  ww_v3 up = ww_quat_rotate(b->rot, ww_v3_(0, 1, 0)), fwd = ww_quat_rotate(b->rot, ww_v3_(0, 0, 1));
  ww_v3 left = ww_v3_cross(up, fwd), down = ww_v3_scale(up, -1);
  float share = b->mass / (float)n;
  float g = ww_v3_len(gravity), g_ref = g > 0.5f ? g : 9.81f;
  float max_load = d->max_load > 0 ? d->max_load * share * g_ref : 1e30f;

  /* pass 1: cast every wheel */
  float raw[WW_CAR_WHEELS];
  int touching[WW_CAR_AXLES] = { 0 }, on_axle[WW_CAR_AXLES] = { 0 };
  c->contacts = 0;
  for (int i = 0; i < n; i++) {
    const ww_wheel_def *wd = &d->wheels[i];
    ww_wheel *w = &c->wheel[i];
    w->steer = c->axle[wd->axle].steer;
    w->locked = c->handbrake && wd->handbrake;
    on_axle[wd->axle]++;
    ww_v3 origin = ww_body_to_world(b, wd->anchor);
    float len = wd->travel + wd->radius, frac = 1;
    w->contact = c->ground && c->ground(c->user, origin, down, len, &w->point, &w->normal, &frac);
    if (!w->contact) {
      w->compression = w->load = w->slip_side = w->slip_long = 0;
      w->sliding = false;
      continue;
    }
    raw[i] = len - frac * len;
    w->compression = clampf(raw[i], 0, wd->travel);
    touching[wd->axle]++;
    c->contacts++;
  }

  /* pass 2: suspension (a force), a bump stop (an impulse), and each tyre's frame */
  tyre_row row[WW_CAR_WHEELS];
  for (int i = 0; i < n; i++) {
    const ww_wheel_def *wd = &d->wheels[i];
    ww_wheel *w = &c->wheel[i];
    tyre_row *t = &row[i];
    t->on = false;
    if (!w->contact) continue;
    ww_v3 vrel = ww_body_point_velocity(b, w->point);
    float omega = 2 * WW_PI * wd->hertz;
    float k = share * omega * omega, damp = 2 * share * wd->damping_ratio * omega;
    float rate = ww_v3_dot(vrel, down); /* > 0: compressing */
    float force = k * w->compression + damp * rate;
    if (force < 0) force = 0;
    float bump = 0;
    if (raw[i] >= wd->travel && rate > 0) {
      float kk = ww_body_inv_k(b, w->point, down);
      if (kk > 0) bump = rate / kk;
    }
    w->load = force + bump / dt;
    ww_body_force_at(b, ww_v3_scale(up, force), w->point);
    if (bump > 0) ww_body_impulse_at(b, ww_v3_scale(up, bump), w->point);
    /* the tyre's frame: the wheel's heading laid on the contact plane */
    float sn, cs;
    ww_sincos(w->steer, &sn, &cs);
    ww_v3 heading = ww_v3_add(ww_v3_scale(fwd, cs), ww_v3_scale(left, sn));
    ww_v3 f = ww_v3_sub(heading, ww_v3_scale(w->normal, ww_v3_dot(heading, w->normal)));
    float fl = ww_v3_len(f);
    if (fl < 1e-4f) continue;
    t->on = true;
    t->f = ww_v3_scale(f, 1 / fl);
    t->s = ww_v3_cross(w->normal, t->f);
    t->p = t->pl = w->point;
    if (d->roll_influence < 1)
      t->pl = ww_v3_mad(w->point, up, (1 - d->roll_influence) * ww_v3_dot(ww_v3_sub(b->pos, w->point), up));
    float kl = ww_body_inv_k(b, t->p, t->f), ks = ww_body_inv_k(b, t->pl, t->s);
    t->ml = kl > 0 ? 1 / kl : 0;
    t->ms = ks > 0 ? 1 / ks : 0;
    t->lock = w->locked && wd->handbrake_locks;
    float grip = wd->grip * (w->locked ? wd->handbrake_grip : 1) * (w->sliding ? wd->slide_grip : 1);
    float load = w->load < max_load ? w->load : max_load;
    t->limit = grip * load * dt;
    const ww_axle *ax = &c->axle[wd->axle];
    t->drive = t->lock || !touching[wd->axle] ? 0 : ax->drive / (float)touching[wd->axle] * dt;
    t->brake = t->lock ? t->limit : ax->brake / (float)on_axle[wd->axle] * dt;
    t->vs0 = ww_v3_dot(ww_body_point_velocity(b, t->pl), t->s);
    t->jl = t->js = t->jb = 0;
    t->clamped = t->clamped_l = false;
  }

  /* pass 3: the tyres share the work inside their friction circles */
  for (int it = 0; it < TYRE_ITERATIONS; it++)
    for (int i = 0; i < n; i++) {
      tyre_row *t = &row[i];
      if (!t->on) continue;
      const ww_wheel_def *wd = &d->wheels[i];
      float vl = ww_v3_dot(ww_body_point_velocity(b, t->p), t->f);
      float jb = t->brake > 0 ? clampf(t->jb - vl * t->ml, -t->brake, t->brake) : 0;
      float jl = clampf(t->drive + jb, -t->limit, t->limit);
      t->clamped_l = fabsf(t->drive + jb) > t->limit;
      float dl = jl - t->jl;
      t->jb = jb;
      t->jl = jl;
      if (dl != 0) ww_body_impulse_at(b, ww_v3_scale(t->f, dl), t->p);
      float vs = ww_v3_dot(ww_body_point_velocity(b, t->pl), t->s);
      float room = t->limit * t->limit - jl * jl;
      room = room > 0 ? sqrtf(room) : 0;
      float want = t->js - (vs - (1 - wd->lateral_stiffness) * t->vs0) * t->ms;
      float js = clampf(want, -room, room);
      t->clamped = fabsf(want) > room;
      float ds = js - t->js;
      t->js = js;
      if (ds != 0) ww_body_impulse_at(b, ww_v3_scale(t->s, ds), t->pl);
    }

  /* outputs, and the wheels' roll */
  for (int i = 0; i < n; i++) {
    const ww_wheel_def *wd = &d->wheels[i];
    ww_wheel *w = &c->wheel[i];
    const ww_axle *ax = &c->axle[wd->axle];
    tyre_row *t = &row[i];
    if (!w->contact) {
      bool lock = w->locked && wd->handbrake_locks;
      if (lock || ax->brake > 0) w->spin_rate *= lock ? 0 : 0.8f;
      else if (ax->drive != 0 && share > 0) w->spin_rate += ax->drive / (float)on_axle[wd->axle] / (share * wd->radius) * dt;
      w->spin_rate *= 1 - clampf(0.5f * dt, 0, 1);
    } else if (!t->on) {
      w->slip_side = w->slip_long = 0;
      w->sliding = false;
    } else {
      w->sliding = t->clamped;
      float vl = ww_v3_dot(ww_body_point_velocity(b, t->p), t->f);
      w->slip_side = fabsf(ww_v3_dot(ww_body_point_velocity(b, t->pl), t->s));
      float want_l = t->drive + t->jb;
      w->slip_long = t->lock ? fabsf(vl) : (t->ml > 0 && t->clamped_l ? fabsf(want_l - t->jl) / t->ml : 0);
      w->spin_rate = t->lock ? 0 : (vl + (want_l > t->jl ? w->slip_long : -w->slip_long)) / wd->radius;
    }
    w->spin += w->spin_rate * dt;
    w->spin -= floorf(w->spin / WW_TAU) * WW_TAU;
  }

  /* rolling resistance on the ground, air always, never past a stop */
  float sp = ww_v3_len(b->vel);
  if (sp > 1e-4f) {
    float dec = (c->contacts ? d->rolling_resistance * g_ref : 0) + d->drag * sp * sp;
    float dv = dec * dt < sp ? dec * dt : sp;
    if (dv > 0) b->vel = ww_v3_mad(b->vel, b->vel, -dv / sp);
  }
  c->speed = ww_v3_dot(b->vel, fwd);
}

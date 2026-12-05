/* kart.c: arcade kart handling (kart.h). Ported from cartwheel-examples
 * racer sim.c (MIT, Luis Montes; see NOTICE): drive, kart_control and
 * car_make, onto ww_car and ww_body. */
#include "kart.h"
#include "dmath.h"
#include <string.h>

#define RIDE 0.62f      /* the body origin's height above the road at rest */
#define TRAVEL 0.40f
#define HZ_SPRING 3.0f
#define TYRE_GRIP 2.6f
#define STICK 0.45f     /* extra downforce, a share of g, once moving */
#define DRIFT_MIN 13.0f /* m/s */
#define COM_DROP 0.25f  /* the centre of mass under the body's origin */

const ww_kart_def WW_KARTS[6] = {
  { "Scrapper", 38.0f, 11.0f, 1.00f, 1.00f, 200, 1.00f, 1.00f, 1.15f, 0.72f, 0.38f },
  { "Rhino", 36.0f, 8.5f, 0.85f, 1.05f, 300, 0.85f, 1.00f, 1.25f, 0.80f, 0.42f },
  { "Gnat", 36.0f, 13.5f, 1.20f, 0.95f, 140, 1.20f, 0.95f, 1.05f, 0.66f, 0.34f },
  { "Sidewinder", 37.0f, 10.5f, 1.10f, 0.92f, 190, 1.55f, 1.05f, 1.15f, 0.72f, 0.38f },
  { "Longhaul", 41.0f, 9.0f, 0.82f, 1.00f, 260, 0.90f, 1.10f, 1.30f, 0.78f, 0.42f },
  { "Pogo", 37.0f, 12.0f, 1.05f, 0.98f, 170, 1.05f, 1.25f, 1.10f, 0.68f, 0.36f },
};

static float clampf(float x, float lo, float hi) { return x < lo ? lo : x > hi ? hi : x; }

ww_v3 ww_kart_forward(const ww_kart *k) { return ww_quat_rotate(k->body.rot, ww_v3_(0, 0, 1)); }
ww_v3 ww_kart_up(const ww_kart *k) { return ww_quat_rotate(k->body.rot, ww_v3_(0, 1, 0)); }
static ww_v3 kart_right(const ww_kart *k) { return ww_quat_rotate(k->body.rot, ww_v3_(-1, 0, 0)); }
static ww_v3 flat(ww_v3 v, ww_v3 up) { return ww_v3_sub(v, ww_v3_scale(up, ww_v3_dot(v, up))); }

void ww_kart_init(ww_kart *k, const ww_kart_def *vd, ww_v3 pos, float heading, ww_car_ground ground, void *user) {
  memset(k, 0, sizeof *k);
  k->def = vd;
  /* racer's hull is a capsule along the kart (radius wid * 0.78) with its centre of mass set 0.25 m under the body's
   * origin, which keeps it planted; the body here sits at that centre, and the inertia is the capsule's box */
  float rr = vd->wid * 0.78f;
  ww_body_box(&k->body, vd->mass, ww_v3_(2 * rr, 2 * rr, 2 * vd->len));
  k->body.angular_damping = 0.4f;
  k->body.pos = ww_v3_(pos.x, pos.y + RIDE - COM_DROP, pos.z);
  float s, c;
  ww_sincos(heading * 0.5f, &s, &c);
  k->body.rot = (ww_quat){ 0, s, 0, c };
  ww_car_def d = ww_car_default();
  d.rolling_resistance = 0.01f;
  d.drag = 0;
  d.roll_influence = 0.25f;
  d.max_load = 3;
  float rest = WW_KART_GRAVITY / (4 * WW_PI * WW_PI * HZ_SPRING * HZ_SPRING);
  float ay = -RIDE + TRAVEL - rest + vd->wheel_r + COM_DROP, wb = vd->len * 0.72f, tw = vd->wid * 0.95f;
  for (int i = 0; i < 4; i++) {
    int w = ww_car_def_wheel(&d, ww_v3_(i & 1 ? -tw : tw, ay, i < 2 ? wb : -wb), i < 2 ? 0 : 1);
    ww_wheel_def *wd = &d.wheels[w];
    wd->radius = vd->wheel_r;
    wd->travel = TRAVEL;
    wd->hertz = HZ_SPRING;
    wd->damping_ratio = 0.75f;
    wd->grip = TYRE_GRIP * vd->grip;
    wd->slide_grip = 0.9f;
  }
  ww_car_init(&k->car, &k->body, &d, ground, user);
}

void ww_kart_boost(ww_kart *k, int ticks, float strength) {
  if (k->boost_ticks < ticks) k->boost_ticks = ticks;
  if (strength > k->boost_k || k->boost_ticks <= ticks) k->boost_k = strength;
  k->events |= WW_KART_EV_BOOST;
}

void ww_kart_countdown(ww_kart *k, bool gas, int ticks_to_go) {
  /* racer: the lights run 180 ticks; gas before tick 140 floods, from tick 160 launches, let go in time is forgiven */
  int t = 180 - ticks_to_go;
  if (gas && t < 140) k->launch = -1;
  else if (gas && t >= 160 && k->launch == 0) k->launch = 1;
  if (!gas && t < 160 && k->launch == -1) k->launch = 0;
}

void ww_kart_go(ww_kart *k) {
  if (k->launch == 1) ww_kart_boost(k, 60, 1.3f * k->def->boost);
  else if (k->launch == -1) k->start_stall = 40;
  k->launch = 0;
}

/* slipstream and close passes, then the axle forces for throttle and steer */
static void drive(ww_kart *k, float thr, float st, const ww_kart_near *near, int nnear) {
  const ww_kart_def *vd = k->def;
  float spd = k->speed;
  float top = vd->top * (k->boost_ticks > 0 ? 1.0f + 0.5f * k->boost_k : 1.0f);
  float rb = k->catch_up;
  top *= 1.0f + rb;
  if (k->draft_cool > 0) k->draft_cool--;
  bool towed = false;
  ww_v3 fw = ww_kart_forward(k), rt = kart_right(k), up = ww_kart_up(k);
  if (k->grounded && spd > vd->top * 0.6f)
    for (int j = 0; j < nnear && !towed; j++) {
      if (near[j].spinning) continue;
      ww_v3 d = ww_v3_sub(near[j].pos, k->body.pos);
      float ahead = ww_v3_dot(d, fw), side = ww_v3_dot(d, rt);
      towed = ahead > 3 && ahead < 18 && side < 2.0f && side > -2.0f && fabsf(ww_v3_dot(d, up)) < 3;
    }
  if (k->pass_cool > 0) k->pass_cool--;
  if (k->grounded && spd > vd->top * 0.55f && k->pass_cool == 0)
    for (int j = 0; j < nnear; j++) {
      if (near[j].spinning) continue;
      ww_v3 d = ww_v3_sub(near[j].pos, k->body.pos);
      float ahead = ww_v3_dot(d, fw), side = ww_v3_dot(d, rt), closing = spd - ww_v3_dot(near[j].vel, fw);
      if (ahead < -0.5f && ahead > -2.5f && fabsf(side) > 1.0f && fabsf(side) < 2.1f && closing > 4 && fabsf(ww_v3_dot(d, up)) < 2) {
        ww_kart_boost(k, 30, 0.7f * vd->boost);
        k->events |= WW_KART_EV_NEAR_MISS;
        k->pass_cool = 90;
        break;
      }
    }
  if (towed) {
    top *= 1.03f;
    if (++k->draft_ticks >= 100 && k->draft_cool == 0) {
      ww_kart_boost(k, 45, 0.9f * vd->boost);
      k->draft_ticks = 0;
      k->draft_cool = 240;
    }
  } else if (k->draft_ticks > 0) {
    k->draft_ticks = k->draft_ticks > 2 ? k->draft_ticks - 2 : 0;
  }
  float accel_k = 1.0f + 2.0f * rb, acc = 0, brake = 0;
  if (thr > 0.05f) {
    if (spd < -0.5f) brake = 40;
    else {
      float f = 1.0f - clampf(spd / top, 0, 1);
      acc = thr * vd->accel * accel_k * (0.12f + 0.88f * f * (2.0f - f));
      if (spd > top) acc = -(spd - top) * 2.0f;
    }
  } else if (thr < -0.05f) {
    if (spd > 0.5f) brake = 46;
    else if (spd > -12) acc = thr * 10.0f;
  } else brake = 4.0f;
  float boost_acc = k->boost_ticks > 0 ? 20.0f * k->boost_k * (1.0f - clampf(spd / (top + 2), 0, 1)) : 0;
  float m = vd->mass;
  /* the boost pushes along the nose at the middle, not through the tyres: through the rear wheels it ate their grip */
  if (boost_acc > 0 && k->car.contacts > 0) ww_body_force(&k->body, ww_v3_scale(fw, boost_acc * m));
  int front = k->car.wheel[0].contact + k->car.wheel[1].contact, back = k->car.wheel[2].contact + k->car.wheel[3].contact;
  float kf = front + back ? (float)front / (float)(front + back) : 0.5f;
  float kfront = 0.35f * kf, krear = 1.0f - kfront; /* rear biased: the nose points where it is steered */
  ww_car_set_axle(&k->car, 0, st, acc * m * kfront, brake * m * 0.5f);
  ww_car_set_axle(&k->car, 1, 0, acc * m * krear, brake * m * 0.5f);
}

void ww_kart_step(ww_kart *k, ww_kart_input in, ww_kart_road road, const ww_kart_near *near, int nnear, float dt) {
  const ww_kart_def *vd = k->def;
  ww_body *b = &k->body;
  float mass = vd->mass, g = WW_KART_GRAVITY;
  k->events = 0;
  bool pressed_drift = in.drift && !k->last_drift;
  float thr = clampf(in.throttle, -1, 1), steer = clampf(in.steer, -1, 1);
  if (k->start_stall > 0) k->start_stall--, thr = 0;
  ww_v3 f = ww_kart_forward(k), up = ww_kart_up(k);
  k->speed = ww_v3_dot(b->vel, f);
  bool touching = k->car.contacts > 0, grounded = k->car.contacts >= 2;
  bool loop = (road.flags & WW_KART_LOOP) != 0;
  if (grounded) {
    if (!k->grounded && k->air_ticks > 14) {
      k->events |= WW_KART_EV_LAND;
      k->land_hard = clampf(-ww_v3_dot(b->vel, up) / 22.0f, 0, 1);
    }
    if (!k->grounded && k->air_ticks > 6) k->land_grace = 24;
    k->air_ticks = 0;
  } else if (!touching) {
    k->air_ticks++;
  }
  k->grounded = grounded;

  /* track gravity: toward the road's own down, all the way in a loop, part way on a hill; downforce once moving.
   * Upside down to the road outside a loop, the road lets go */
  if (road.attach > 0 && !loop && ww_v3_dot(up, road.up) < 0) road.attach = 0;
  if (road.attach > 0) {
    float blend = loop ? 1.0f : 0.45f;
    ww_body_force(b, ww_v3_scale(ww_v3_sub(ww_v3_(0, 1, 0), road.up), g * mass * road.attach * blend));
    float press = STICK * clampf(fabsf(k->speed) / 14.0f, 0, 1) * g * mass;
    if (touching) ww_body_force(b, ww_v3_scale(road.up, -press * road.attach));
  }

  /* drift: a hop into it, three charge levels, a boost on release */
  float sp = k->speed;
  if (!k->drifting && grounded && in.drift && (pressed_drift || k->last_drift) && fabsf(steer) > 0.25f && sp > DRIFT_MIN &&
      !(road.flags & (WW_KART_LOOP | WW_KART_NODRIFT))) {
    k->drifting = true;
    k->drift_dir = steer > 0 ? 1 : -1;
    k->drift_ticks = 0;
    k->drift_level = 0;
    ww_body_impulse_at(b, ww_v3_scale(up, 2.0f * mass), b->pos);
  }
  if (k->drifting) {
    if (!in.drift || sp < DRIFT_MIN * 0.6f || !touching) {
      if (k->drift_level > 0 && sp > DRIFT_MIN * 0.6f) {
        static const int T[4] = { 0, 42, 66, 96 };
        static const float K[4] = { 0, 1.0f, 1.18f, 1.4f };
        ww_kart_boost(k, T[k->drift_level], K[k->drift_level] * vd->boost);
      }
      k->drifting = false;
      k->drift_ticks = 0;
      k->drift_level = 0;
    } else {
      float toward = steer * (float)k->drift_dir;
      k->drift_ticks += (int)((1.0f + 0.5f * clampf(toward, -0.5f, 1.0f)) * vd->drift * 100);
      static const int LV[3] = { 4500, 9000, 14500 };
      int lvl = k->drift_ticks >= LV[2] ? 3 : k->drift_ticks >= LV[1] ? 2 : k->drift_ticks >= LV[0] ? 1 : 0;
      if (lvl > k->drift_level) {
        k->drift_level = lvl;
        k->events |= WW_KART_EV_DRIFT_LEVEL;
      }
    }
  }

  /* steering: the wheel angle that gives the yaw rate the stick asks for at this speed; tight in a drift */
  float aspd = fabsf(sp), eff = steer;
  if (k->drifting) {
    float d = (float)k->drift_dir;
    eff = d * (0.55f + 0.45f * clampf(steer * d, -1.0f, 1.0f));
  }
  float rate = (2.35f - 1.35f * clampf(aspd / 40.0f, 0, 1)) * vd->turn * clampf(aspd / 3.0f + 0.15f, 0, 1);
  if (k->drifting) rate *= 1.34f;
  float ang = ww_atan2(rate * vd->len * 1.45f, aspd > 0.8f ? aspd : 0.8f);
  if (ang > 0.62f) ang = 0.62f;
  float st = -eff * ang;
  if (sp < -0.5f) st = -st;
  k->steer = st;

  /* the tyres: the surface, a drift letting the rear go, a boost holding the road */
  for (int w = 0; w < 4; w++) {
    float gr = TYRE_GRIP * vd->grip;
    if (road.flags & WW_KART_ICE) gr *= 0.42f;
    else if (road.flags & WW_KART_ROUGH) gr *= 0.8f;
    if (w >= 2 && k->drifting) gr *= 0.62f;
    if (k->boost_ticks > 0 && !k->drifting) gr *= 1.25f;
    k->car.def.wheels[w].grip = gr;
  }
  if ((road.flags & WW_KART_WATER) && touching && k->speed > 8)
    ww_body_force(b, ww_v3_scale(f, -k->speed * (k->boost_ticks > 0 ? 0.06f : 0.22f) * mass));
  if ((road.flags & WW_KART_SLOW) && touching && k->speed > 12 && k->boost_ticks <= 0)
    ww_body_force(b, ww_v3_scale(f, -(k->speed - 12) * 0.5f * mass));
  drive(k, thr, st, near, nnear);

  /* a drift carries its speed round the arc: travel turns toward the nose */
  if (k->drifting && touching) {
    float vn = ww_v3_dot(b->vel, up);
    ww_v3 vp = flat(b->vel, up), fp = flat(f, up);
    float sp2 = ww_v3_len(vp), fl = ww_v3_len(fp);
    if (sp2 > 4 && fl > 0.5f) {
      ww_v3 nd = ww_v3_norm(ww_v3_add(ww_v3_scale(vp, 0.92f / sp2), ww_v3_scale(fp, 0.08f / fl)));
      b->vel = ww_v3_add(ww_v3_scale(nd, sp2), ww_v3_scale(up, vn));
    }
  }
  /* arcade stability: a slide bleeds back into travel along the nose, and the nose never yaws faster than asked */
  if (touching && !k->drifting && !loop) {
    float vn = ww_v3_dot(b->vel, up);
    ww_v3 vp = flat(b->vel, up), fp = flat(f, up);
    float sp2 = ww_v3_len(vp), fl = ww_v3_len(fp);
    if (sp2 > 3 && fl > 0.5f) {
      fp = ww_v3_scale(fp, 1.0f / fl);
      float along = ww_v3_dot(vp, fp);
      if (along > 0) {
        float pull = k->land_grace > 0 ? 0.35f : k->boost_ticks > 0 ? 0.15f : 0.06f;
        ww_v3 lat = ww_v3_sub(vp, ww_v3_scale(fp, along));
        ww_v3 nvp = ww_v3_add(ww_v3_scale(fp, along), ww_v3_scale(lat, 1 - pull));
        float nl = ww_v3_len(nvp);
        if (nl > 1e-3f) nvp = ww_v3_scale(nvp, sp2 / nl);
        b->vel = ww_v3_add(nvp, ww_v3_scale(up, vn));
      }
    }
    float asked = rate * fabsf(eff), wy = ww_v3_dot(b->angvel, up);
    float cap = k->land_grace > 0 ? asked + 0.1f : asked * 1.2f + rate * 0.2f + 0.2f;
    if (k->boost_ticks > 0 && asked * 1.05f + 0.1f < cap) cap = asked * 1.05f + 0.1f;
    if (fabsf(wy) > cap) b->angvel = ww_v3_add(b->angvel, ww_v3_scale(up, (wy > 0 ? cap : -cap) - wy));
  }
  /* a drift keeps its arc but never whips round. racer caps it only under a boost; on ww_body's single step (Box3D
   * gave racer four substeps) a held drift spun out in half a second, so every drift is capped, a little looser
   * without a boost */
  if (touching && k->drifting && !loop) {
    float cap = k->boost_ticks > 0 ? rate * 1.1f + 0.2f : rate * 1.25f + 0.25f, wy = ww_v3_dot(b->angvel, up);
    if (fabsf(wy) > cap) b->angvel = ww_v3_add(b->angvel, ww_v3_scale(up, (wy > 0 ? cap : -cap) - wy));
  }
  if (k->land_grace > 0) k->land_grace--;
  if ((road.flags & WW_KART_BOOST) && touching && k->boost_ticks < 50) ww_kart_boost(k, 70, 1.1f);

  ww_v3 grav = ww_v3_(0, -g, 0);
  ww_car_update(&k->car, grav, dt);
  ww_body_step(b, grav, dt);
  if (k->boost_ticks > 0) k->boost_ticks--;
  k->last_drift = in.drift;
}

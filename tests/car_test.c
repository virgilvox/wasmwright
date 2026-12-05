// sources: core/dmath.c physics/body.c vehicle/car.c
#include "check.h"
#include "car.h"

/* flat ground at y = 0 */
static bool flat(void *u, ww_v3 from, ww_v3 dir, float len, ww_v3 *p, ww_v3 *nrm, float *frac) {
  (void)u;
  if (dir.y >= -1e-6f) return false;
  float t = -from.y / dir.y;
  if (t < 0 || t > len) return false;
  *p = ww_v3_mad(from, dir, t);
  *nrm = ww_v3_(0, 1, 0);
  *frac = t / len;
  return true;
}

typedef struct { ww_body body; ww_car car; } rig;

static void make(rig *r) {
  ww_body_box(&r->body, 1200, ww_v3_(1.8f, 0.6f, 4));
  r->body.pos = ww_v3_(0, 0.9f, 0);
  ww_car_def d = ww_car_default();
  for (int i = 0; i < 4; i++) {
    int w = ww_car_def_wheel(&d, ww_v3_(i & 1 ? 0.8f : -0.8f, -0.2f, i < 2 ? 1.4f : -1.4f), i < 2 ? 0 : 1);
    d.wheels[w].handbrake = i >= 2;
  }
  ww_car_init(&r->car, &r->body, &d, flat, NULL);
}

/* drive for seconds with fixed controls: front steer, rear drive, brakes, handbrake */
static void drive(rig *r, float seconds, float steer, float drive, float brake, bool handbrake) {
  ww_v3 g = ww_v3_(0, -9.81f, 0);
  for (int i = 0; i < (int)(seconds * 60); i++) {
    ww_car_set_axle(&r->car, 0, steer, 0, brake);
    ww_car_set_axle(&r->car, 1, 0, drive, brake);
    r->car.handbrake = handbrake;
    ww_car_update(&r->car, g, 1.0f / 60);
    ww_body_step(&r->body, g, 1.0f / 60);
  }
}

int main(void) {
  rig r;
  make(&r);
  drive(&r, 3, 0, 0, 0, false);
  CHECK(r.car.contacts == 4);
  CHECK(r.body.pos.y > 0.4f && r.body.pos.y < 1.0f); /* on its springs */
  CHECK(ww_v3_len(r.body.vel) < 0.05f);

  /* full drive: forward along +z, straight */
  drive(&r, 5, 0, 6000, 0, false);
  CHECK(r.car.speed > 15);
  CHECK(r.body.pos.z > 30);
  CHECK(r.body.pos.x * r.body.pos.x < 0.25f);
  /* brakes stop it */
  drive(&r, 6, 0, 0, 12000, false);
  CHECK(r.car.speed < 0.5f);

  /* steering left (positive) at speed turns it toward +x seen from above with +z forward... its heading changes */
  rig t;
  make(&t);
  drive(&t, 2, 0, 6000, 0, false);
  drive(&t, 2, 0.3f, 3000, 0, false);
  ww_v3 f = ww_quat_rotate(t.body.rot, ww_v3_(0, 0, 1));
  CHECK(f.x > 0.3f); /* left of +z is +x when up is +y: left = up x forward */
  ww_v3 up = ww_quat_rotate(t.body.rot, ww_v3_(0, 1, 0));
  CHECK(up.y > 0.9f); /* still on its wheels */

  /* the handbrake at speed with a little steer swings the rear out: the rear tyres slide */
  rig h;
  make(&h);
  drive(&h, 3, 0, 6000, 0, false);
  drive(&h, 0.5f, 0.25f, 0, 0, true);
  CHECK(h.car.wheel[2].sliding || h.car.wheel[3].sliding || h.car.wheel[2].slip_side > 1);

  /* a replay is bit for bit */
  rig a, b;
  make(&a), make(&b);
  drive(&a, 4, 0.2f, 5000, 0, false);
  drive(&b, 4, 0.2f, 5000, 0, false);
  CHECK(a.body.pos.x == b.body.pos.x && a.body.pos.z == b.body.pos.z && a.body.rot.w == b.body.rot.w);
  return check_done("car");
}

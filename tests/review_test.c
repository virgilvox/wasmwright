// sources: core/dmath.c core/rng.c physics/body.c vehicle/car.c water/waves.c juice/hit.c vehicle/track.c
#include "check.h"
#include "car.h"
#include "hit.h"
#include "track.h"
#include "waves.h"

/* the rotational energy of a body */
static float energy(const ww_body *b) {
  ww_v3 w = ww_quat_unrotate(b->rot, b->angvel);
  return 0.5f * (b->inertia.x * w.x * w.x + b->inertia.y * w.y * w.y + b->inertia.z * w.z * w.z);
}

static bool none(void *u, ww_v3 a, ww_v3 b, float c, ww_v3 *d, ww_v3 *e, float *f) {
  (void)u, (void)a, (void)b, (void)c, (void)d, (void)e, (void)f;
  return false;
}

int main(void) {
  /* a body tumbling free in space never spins up (the gyroscopic term stepped explicitly added 20 to 37% in 10 s) */
  for (int k = 0; k < 2; k++) {
    ww_body b;
    ww_body_box(&b, 600, k ? ww_v3_(1, 2, 3) : ww_v3_(1.8f, 0.7f, 4.5f));
    b.angvel = k ? ww_v3_(0.05f, 4, 0.05f) : ww_v3_(0.3f, 6, 0.3f);
    float e0 = energy(&b);
    for (int i = 0; i < 600; i++) ww_body_step(&b, ww_v3_(0, 0, 0), 1.0f / 60);
    CHECK(energy(&b) <= e0 * 1.001f);
    CHECK(energy(&b) > e0 * 0.5f);
  }

  /* a car def asking for more wheels than there are is cut to the most, not written past the end */
  ww_body cb;
  ww_body_box(&cb, 1000, ww_v3_(2, 1, 4));
  ww_car_def d = ww_car_default();
  for (int i = 0; i < WW_CAR_WHEELS; i++) ww_car_def_wheel(&d, ww_v3_(0, 0, (float)i), 0);
  d.wheel_count = 12;
  ww_car car;
  ww_car_init(&car, &cb, &d, none, NULL);
  CHECK(car.def.wheel_count == WW_CAR_WHEELS);
  ww_car_update(&car, ww_v3_(0, -9.81f, 0), 1.0f / 60);

  /* a shelter mask with no size reads as no mask, not as NaN */
  float m[4] = { 0.5f, 0.5f, 0.5f, 0.5f };
  ww_wave_eval e = { 0 };
  e.mask = m, e.mask_nx = 2, e.mask_nz = 2; /* mask_sx, mask_sz left 0 */
  e.shelter[0] = 3; /* out of range: clamped to 1 */
  ww_waves one = { .count = 1, .wave = { { 10, 0.5f, 0.3f, 0 } } };
  ww_waves_prepare(&one, 1.0, &e);
  float h = ww_waves_height(&e, 0, 0);
  CHECK(h == h && h > -0.6f && h < 0.6f);
  e.mask_nx = 0; /* too small to read: no mask */
  ww_waves_prepare(&one, 1.0, &e);
  CHECK(e.mask == NULL || e.mask_nx >= 1);

  /* shake off: a hit moves the camera not at all, punch included */
  ww_juice j;
  ww_juice_init(&j, NULL, 0, 1);
  j.comfort = (ww_comfort){ 0, 0, 0 };
  ww_juice_hit(&j, WW_BAND_HUGE, ww_v3_(0, 0, 0), ww_v3_(1, 0, 0), NULL, 0);
  ww_juice_step(&j, 1.0f / 60);
  CHECK(ww_v3_len(ww_juice_camera(&j)) == 0);

  /* a jump's arc follows the game's gravity: half the gravity, about twice the gap */
  static const ww_piece JUMPS[] = { WW_STRAIGHT(40), WW_SLOPE(30, 15), WW_JUMP(0, 30), WW_SLOPE(60, 0), WW_STRAIGHT(60), WW_END() };
  ww_track t20, t10;
  ww_track_spec s = { .name = "jump", .pieces = JUMPS, .npieces = sizeof JUMPS / sizeof JUMPS[0], .hw0 = 8, .circuit = false };
  CHECK(ww_track_build(&t20, &s));
  s.gravity = 10;
  CHECK(ww_track_build(&t10, &s));
  CHECK(t20.ngaps == 1 && t10.ngaps == 1);
  float g20 = t20.s[t20.gap_to[0]].s - t20.s[t20.gap_from[0]].s, g10 = t10.s[t10.gap_to[0]].s - t10.s[t10.gap_from[0]].s;
  CHECK(g10 > g20 * 1.7f && g10 < g20 * 2.3f);
  ww_track_free(&t20), ww_track_free(&t10);
  return check_done("review");
}

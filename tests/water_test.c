// sources: core/dmath.c water/waves.c water/ripples.c water/buoy.c physics/body.c
#include "check.h"
#include "buoy.h"
#include <math.h>
#include <string.h>

/* a crate of the given density floating on a sea, stepped for seconds; its height */
static float float_box(float density, const ww_waves *sea, float seconds, ww_ripples *rip, float *submerged) {
  ww_body b;
  ww_v3 size = ww_v3_(1, 1, 1);
  ww_body_box(&b, density * 1.0f, size);
  b.pos = ww_v3_(0, 2, 0);
  ww_buoy buoy;
  ww_buoy_box(&buoy, size);
  ww_wave_eval e = { 0 };
  float dt = 1.0f / 60;
  for (int i = 0; i < (int)(seconds * 60); i++) {
    ww_waves_prepare(sea, i * (double)dt, &e);
    ww_buoy_apply(&buoy, &b, &e, 9.81f, rip, dt);
    ww_body_step(&b, ww_v3_(0, -9.81f, 0), dt);
    if (rip) ww_ripples_step(rip, dt, (uint32_t)i);
  }
  if (submerged) *submerged = buoy.submerged;
  return b.pos.y;
}

/* a crate sliding at 5 m/s along calm water with only quadratic drag along the surface; its speed after a second */
static float slide(ww_v3 area, float *lowest) {
  ww_body b;
  ww_v3 size = ww_v3_(1, 1, 1);
  ww_body_box(&b, 400, size);
  b.pos = ww_v3_(0, 0.25f, 0);
  b.vel = ww_v3_(5, 0, 0);
  ww_buoy buoy;
  ww_buoy_box(&buoy, size);
  buoy.flat_drag = 0;
  buoy.drag_area = area;
  ww_waves calm = { 0 };
  ww_wave_eval e = { 0 };
  ww_waves_prepare(&calm, 0, &e);
  float dt = 1.0f / 60;
  *lowest = b.vel.x;
  for (int i = 0; i < 60; i++) {
    ww_buoy_apply(&buoy, &b, &e, 9.81f, NULL, dt);
    ww_body_step(&b, ww_v3_(0, -9.81f, 0), dt);
    if (b.vel.x < *lowest) *lowest = b.vel.x;
  }
  return b.vel.x;
}

int main(void) {
  ww_waves calm = { 0 };
  ww_waves sea = { .count = 2, .wave = { { 12, 0.4f, 0.5f, 0 }, { 7, 0.2f, 0.3f, 60 } } };
  ww_wave_eval e = { 0 };

  /* calm water is flat; a wave's crest and trough sit amplitude above and below */
  ww_waves_prepare(&calm, 3.0, &e);
  CHECK_NEAR(ww_waves_height(&e, 5, -2), 0, 1e-6);
  ww_waves one = { .count = 1, .wave = { { 10, 0.5f, 0, 0 } } };
  ww_waves_prepare(&one, 0, &e);
  float hi = -9, lo = 9;
  for (float x = 0; x < 10; x += 0.05f) { float h = ww_waves_height(&e, x, 0); hi = h > hi ? h : hi; lo = h < lo ? h : lo; }
  CHECK_NEAR(hi, 0.5, 0.01);
  CHECK_NEAR(lo, -0.5, 0.01);

  /* the sample finds the surface over a point even with steep crests: its displaced x lands there */
  ww_waves_prepare(&sea, 7.25, &e);
  ww_water_sample s;
  ww_waves_sample(&e, 3.3f, 1.7f, &s);
  CHECK(s.normal[1] > 0.5f);
  CHECK_NEAR(s.normal[0] * s.normal[0] + s.normal[1] * s.normal[1] + s.normal[2] * s.normal[2], 1, 1e-5);

  /* buoyancy: a light crate floats at its draft in calm water, a heavy one sinks. At density 400 the eight probes
   * (a quarter of the height deep) carry it with the bottom four 80% wet: the bottom probes 0.2 m under, its centre at
   * 0.45 - 0.2 = 0.25 */
  float sub;
  float light = float_box(400, &calm, 12, NULL, &sub);
  CHECK_NEAR(light, 0.25, 0.03);
  CHECK_NEAR(sub, 0.4, 0.03);
  CHECK(float_box(2000, &calm, 6, NULL, NULL) < -1.5f);

  /* on a swell it rides the waves, and one seed of time gives the same bits twice */
  float a = float_box(400, &sea, 10, NULL, NULL), b = float_box(400, &sea, 10, NULL, NULL);
  CHECK(a == b);
  CHECK(a > -1 && a < 1);

  /* a dropped crate splashes the ripple field, and the field settles back to sleep */
  ww_ripples rip;
  ww_ripples_defaults(&rip);
  rip.size_x = rip.size_z = 16;
  rip.cells = 64;
  CHECK(ww_ripples_init(&rip, 0, 0));
  float_box(500, &calm, 1, &rip, NULL);
  CHECK(rip.awake);
  float_box(500, &calm, 0, &rip, NULL);
  for (int i = 0; i < 60 * 30 && rip.awake; i++) ww_ripples_step(&rip, 1.0f / 60, (uint32_t)i);
  CHECK(!rip.awake);
  /* following the player in whole cells keeps a dent fixed to the world */
  ww_ripples_splash(&rip, 2, 0, 1, 0.5f, 1);
  float before = ww_ripples_height(&rip, 2, 0);
  ww_ripples_follow(&rip, 1, 0);
  CHECK_NEAR(ww_ripples_height(&rip, 2, 0), before, 1e-6);
  ww_ripples_free(&rip);

  /* quadratic drag holds a crate back at speed; a huge area stops it within a step instead of blowing up (the tip
   * the bottom probes give it leaves a few cm/s of rock, never a throw backwards) */
  float low;
  float free_slide = slide(ww_v3_(0, 0, 0), &low);
  float dragged = slide(ww_v3_(1, 1, 1), &low);
  CHECK_NEAR(free_slide, 5, 0.05);
  CHECK(dragged < 4.0f && dragged > 0);
  float stopped = slide(ww_v3_(1e6f, 1e6f, 1e6f), &low);
  CHECK(low > -0.1f);
  CHECK(fabsf(stopped) < 0.1f);

  /* a wind sea: no wind is calm; four bands whose heights add up to the significant height; more wind, taller */
  ww_waves still = ww_waves_wind(0, 0, 1e5f);
  CHECK(still.count == 0);
  ww_waves breeze = ww_waves_wind(8, 30, 1e5f), gale = ww_waves_wind(20, 30, 1e5f);
  CHECK(breeze.count == 4);
  float var = 0, hs_gale = 0;
  for (int i = 0; i < 4; i++) {
    CHECK(breeze.wave[i].wavelength > 0 && breeze.wave[i].amplitude > 0);
    var += breeze.wave[i].amplitude * breeze.wave[i].amplitude;
    hs_gale += gale.wave[i].amplitude * gale.wave[i].amplitude;
  }
  float scale = 8.0f * 8.0f / 9.81f, reach = 1e5f / scale;
  float hs = scale * (0.0016f * sqrtf(reach) < 0.21f ? 0.0016f * sqrtf(reach) : 0.21f);
  CHECK_NEAR(sqrtf(8 * var), hs, 1e-3);
  CHECK(hs_gale > var);
  CHECK(breeze.wave[0].direction_deg == 30 - 9);
  return check_done("water");
}

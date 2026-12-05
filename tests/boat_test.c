// sources: core/dmath.c water/waves.c water/ripples.c water/buoy.c physics/body.c vehicle/boat.c
#include "check.h"
#include "boat.h"

static ww_boat run(const ww_waves *sea, ww_boat_input in, float seconds) {
  ww_boat b;
  ww_boat_init(&b, &WW_BOAT_RUNABOUT, ww_v3_(0, 0.2f, 0), 0);
  ww_wave_eval e = { 0 };
  for (int i = 0; i < (int)(seconds * 60); i++) {
    ww_waves_prepare(sea, i / 60.0, &e);
    ww_boat_step(&b, in, &e, NULL, 1.0f / 60);
  }
  return b;
}

int main(void) {
  ww_waves calm = { 0 };
  ww_waves chop = { .count = 3, .wave = { { 14, 0.35f, 0.5f, 20 }, { 6, 0.15f, 0.4f, 110 }, { 3, 0.05f, 0.3f, 250 } } };

  /* idle: it floats where it was put */
  ww_boat idle = run(&calm, (ww_boat_input){ 0 }, 5);
  /* the runabout floats with 35% of its 0.7 m hull under: its centre 0.35 - 0.245 = 0.105 m above the water */
  CHECK_NEAR(idle.body.pos.y, 0.105, 0.03);
  CHECK(ww_v3_len(idle.body.vel) < 0.2f);

  /* full ahead: it gets up to racing speed along its heading, and boost is faster */
  ww_boat go = run(&calm, (ww_boat_input){ .throttle = 1 }, 8);
  CHECK(go.speed > 15.5f && go.speed < 16.5f); /* the runabout's 16 m/s top speed */
  CHECK(go.body.pos.z > 40);
  CHECK(go.body.pos.x * go.body.pos.x < 1);
  ww_boat fast = run(&calm, (ww_boat_input){ .throttle = 1, .boost = 1 }, 8);
  CHECK(fast.speed > go.speed + 2);

  /* steering right at speed turns it right and it carves: little sideways slip */
  ww_boat turn = run(&calm, (ww_boat_input){ .throttle = 1, .steer = 1 }, 4);
  ww_v3 f = ww_boat_forward(&turn);
  CHECK(f.x < -0.2f); /* right of +z is -x */
  ww_v3 side = ww_v3_(f.z, 0, -f.x);
  float slip = ww_v3_dot(turn.body.vel, side);
  CHECK(slip * slip < 0.0625f * turn.speed * turn.speed); /* under a quarter of the forward speed */

  /* astern backs it up, slower */
  ww_boat back = run(&calm, (ww_boat_input){ .throttle = -1 }, 5);
  CHECK(back.speed < -1 && back.speed > -go.speed);

  /* through chop it stays upright and afloat, and a replay is bit for bit */
  ww_boat c1 = run(&chop, (ww_boat_input){ .throttle = 1, .steer = 0.3f }, 15);
  ww_boat c2 = run(&chop, (ww_boat_input){ .throttle = 1, .steer = 0.3f }, 15);
  ww_v3 up = ww_quat_rotate(c1.body.rot, ww_v3_(0, 1, 0));
  CHECK(up.y > 0.7f);
  CHECK(c1.body.pos.y > -1 && c1.body.pos.y < 1.5f);
  CHECK(c1.body.pos.x == c2.body.pos.x && c1.body.pos.z == c2.body.pos.z && c1.body.rot.w == c2.body.rot.w);
  return check_done("boat");
}

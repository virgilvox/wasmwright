// sources: fight/push.c core/dmath.c
#include "check.h"
#include "push.h"
#include <string.h>

static const float DT = 1.0f / 60;
static const ww_push_input IDLE = { 0, 0, false, false, false };
static const ww_push_rules *R = &WW_PUSH_SUMO;

/* two wrestlers 2.2 m apart on the x axis, facing each other */
static void face_off(ww_pusher p[2]) {
  memset(p, 0, 2 * sizeof p[0]);
  p[0].x = -1.1f;
  p[0].fx = 1;
  p[1].x = 1.1f;
  p[1].fx = -1;
}

static void run(ww_pusher p[2], ww_push_input a, ww_push_input b, int steps, int ev[2]) {
  int acc[2] = { 0, 0 };
  for (int s = 0; s < steps; s++) {
    int e[2];
    acc[0] |= ww_pusher_act(R, p, 2, 0, s ? (ww_push_input){ a.mx, a.mz, a.brace, false, false } : a, DT, NULL);
    acc[1] |= ww_pusher_act(R, p, 2, 1, s ? (ww_push_input){ b.mx, b.mz, b.brace, false, false } : b, DT, NULL);
    ww_push_step(R, p, 2, DT, e);
    acc[0] |= e[0];
    acc[1] |= e[1];
  }
  if (ev) { ev[0] = acc[0]; ev[1] = acc[1]; }
}

int main(void) {
  ww_pusher p[2];
  int ev[2], hit;

  /* walking tops out, bracing walks slower */
  face_off(p);
  ww_push_input walk = { 1, 0, false, false, false };
  for (int i = 0; i < 30; i++) ww_pusher_act(R, p, 2, 0, walk, DT, NULL);
  CHECK_NEAR(p[0].vx, R->top, 1e-4);
  walk.brace = true;
  p[0].vx = 0;
  for (int i = 0; i < 60; i++) ww_pusher_act(R, p, 2, 0, walk, DT, NULL);
  CHECK(p[0].bracing);
  CHECK_NEAR(p[0].vx, R->brace_top, 1e-4);

  /* a shove lands on the body in front, not on one behind */
  face_off(p);
  ww_push_input shove = { 0, 0, false, true, false };
  CHECK(ww_pusher_act(R, p, 2, 0, shove, DT, &hit) & WW_PUSH_SHOVED);
  CHECK(hit == 1 && p[1].vx > 4 && p[1].stagger > 0);
  CHECK(!(ww_pusher_act(R, p, 2, 0, shove, DT, &hit) & WW_PUSH_SHOVED));   /* cooling down */
  face_off(p);
  p[0].fx = -1;
  CHECK(!(ww_pusher_act(R, p, 2, 0, shove, DT, &hit) & WW_PUSH_SHOVED) && hit == -1);

  /* a braced body takes a third of the shove and half the stagger */
  face_off(p);
  ww_push_input brace = { 0, 0, true, false, false };
  ww_pusher_act(R, p, 2, 1, brace, DT, NULL);
  ww_pusher_act(R, p, 2, 0, shove, DT, &hit);
  CHECK_NEAR(p[1].vx, R->shove / 3, 1e-4);
  CHECK_NEAR(p[1].stagger, R->shove_stagger / 2, 1e-5);

  /* bodies never stay overlapped */
  face_off(p);
  p[1].x = -0.5f;
  ww_push_step(R, p, 2, DT, NULL);
  CHECK(p[1].x - p[0].x >= R->radius * 2 - 1e-4f);

  /* a charge bumps an open body hard */
  face_off(p);
  ww_push_input charge = { 0, 0, false, false, true };
  run(p, charge, IDLE, 20, ev);
  CHECK(ev[0] & WW_PUSH_CHARGED);
  CHECK(ev[1] & WW_PUSH_BUMPED);
  CHECK(!(ev[0] & WW_PUSH_RECOILED));
  CHECK(p[1].x > 2 && p[0].charge_t <= 0);

  /* into a braced body the charger bounces back and reels */
  face_off(p);
  run(p, charge, brace, 20, ev);
  CHECK(ev[1] & WW_PUSH_BUMPED);
  CHECK(ev[0] & WW_PUSH_RECOILED);
  CHECK(p[0].stagger > 0 && p[0].x < -1.1f);
  float braced_slide = p[1].x;
  face_off(p);
  run(p, charge, IDLE, 20, NULL);
  CHECK(braced_slide < p[1].x);

  /* pushed past the rope is out, once */
  face_off(p);
  p[1].x = R->ring - 0.3f;
  p[1].vx = 6;
  run(p, IDLE, IDLE, 30, ev);
  CHECK(p[1].out && (ev[1] & WW_PUSH_OUT));
  CHECK(!p[0].out);
  run(p, IDLE, IDLE, 5, ev);
  CHECK(!(ev[1] & WW_PUSH_OUT));

  /* the same input replays the same bout */
  ww_pusher q[2];
  face_off(p);
  face_off(q);
  ww_push_input w0 = { 0.6f, 0.8f, false, false, true }, w1 = { -1, 0, false, true, false };
  run(p, w0, w1, 200, NULL);
  run(q, w0, w1, 200, NULL);
  CHECK(memcmp(p, q, sizeof p) == 0);

  return check_done("push");
}

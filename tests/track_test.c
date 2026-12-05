// sources: core/dmath.c vehicle/track.c
#include "check.h"
#include "track.h"
#include <stdlib.h>

/* racer's proving ground: every piece kind once, closed by the solve */
static const ww_piece PROVING[] = {
  WW_WALLS(2, 2), WW_ITEMS(), WW_STRAIGHT(140), WW_CHECK(), WW_BOOST(24), WW_BANKED(180, 200, 24), WW_STRAIGHT(50),
  WW_ITEMS(), WW_STRAIGHT(40), WW_BOOST(36), WW_SLOPE(40, 22), WW_SLOPE(24, 22), WW_JUMP(0, 30), WW_SLOPE(80, 0),
  WW_STRAIGHT(40), WW_CHECK(), WW_BANKED(-90, 120, -20), WW_STRAIGHT(30), WW_BOOST(30), WW_STRAIGHT(30),
  WW_LOOP(26, 1), WW_STRAIGHT(70), WW_BANKED(90, 120, 20), WW_WALLS(3, 3), WW_CORKSCREW(110, 1), WW_WALLS(2, 2),
  WW_STRAIGHT(40), WW_CHECK(), WW_TUNNEL(1), WW_STRAIGHT(90), WW_TUNNEL(0), WW_ITEMS(), WW_BANKED(120, 160, 22),
  WW_ASTRAIGHT(90), WW_ATURN(60, 100), WW_ASLOPE(80, -4), WW_ASTRAIGHT(100), WW_ATURN(40, 100), WW_SLOPE(60, 0),
  WW_STRAIGHT(100), WW_END(),
};

/* a plain oval, point to point first then closed */
static const ww_piece OVAL[] = {
  WW_STRAIGHT(100), WW_TURN(180, 120), WW_ASTRAIGHT(100), WW_ATURN(170, 120), WW_ASLOPE(10, 0), WW_ATURN(10, 10), WW_END(),
};

int main(void) {
  ww_track t;
  ww_track_spec spec = { .name = "proving", .pieces = PROVING, .npieces = sizeof PROVING / sizeof PROVING[0], .hw0 = 9,
                         .circuit = true };
  CHECK(ww_track_build(&t, &spec));
  CHECK(t.circuit);
  CHECK(t.closure_error < 0.5f); /* the solve closed the circuit */
  CHECK(t.n > 1000 && t.n < 3000); /* a sample a metre */
  CHECK_NEAR(t.length, t.n * WW_STEP_M, 2);
  CHECK(t.nchecks >= 3);
  CHECK(t.ngaps == 1 && t.nloops >= 1);
  /* every sample's frame is unit and square */
  int frames_ok = 1, flags_seen = 0;
  for (int i = 0; i < t.n; i++) {
    ww_tsample s = t.s[i];
    frames_ok &= fabsf(ww_v3_len(s.f) - 1) < 1e-3f && fabsf(ww_v3_len(s.u) - 1) < 1e-3f;
    frames_ok &= fabsf(ww_v3_dot(s.f, s.u)) < 1e-3f && fabsf(ww_v3_dot(s.f, s.r)) < 1e-3f;
    flags_seen |= (int)s.flags;
  }
  CHECK(frames_ok);
  CHECK(flags_seen & WW_TF_BOOST);
  CHECK(flags_seen & WW_TF_GAP);
  CHECK(flags_seen & WW_TF_LOOP);
  CHECK(flags_seen & WW_TF_TUNNEL);
  /* locating a point a little off the road at s = 300 finds s and its side */
  ww_v3 p = ww_track_point(&t, 300, 3.5f, 0.2f);
  ww_track_loc loc;
  ww_track_locate(&t, p, -1, &loc);
  CHECK_NEAR(loc.s, 300, 1.0);
  CHECK_NEAR(loc.lat, 3.5, 0.3);
  CHECK(loc.on_road);
  /* a circuit wraps: past the length comes back round */
  ww_tsample a = ww_track_at(&t, 10), b = ww_track_at(&t, 10 + t.length);
  CHECK_NEAR(a.p.x, b.p.x, 0.05);
  CHECK_NEAR(a.p.z, b.p.z, 0.05);
  /* the banked 180 degree left turn curves left */
  CHECK(ww_track_curvature(&t, 250, 20) > 0.005f);
  ww_track_free(&t);

  ww_track_spec oval = { .name = "oval", .pieces = OVAL, .npieces = sizeof OVAL / sizeof OVAL[0], .hw0 = 8, .circuit = true };
  CHECK(ww_track_build(&t, &oval));
  CHECK(t.closure_error < 0.5f);
  ww_track_free(&t);
  return check_done("track");
}

// sources: core/dmath.c physics/body.c vehicle/car.c vehicle/kart.c
#include "check.h"
#include "kart.h"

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

static const ww_kart_road ROAD = { 0, { 0, 1, 0 }, 1 };

static void run(ww_kart *k, ww_kart_input in, ww_kart_road road, float seconds, const ww_kart_near *near, int nnear, unsigned *seen) {
  for (int i = 0; i < (int)(seconds * 60); i++) {
    ww_kart_step(k, in, road, near, nnear, 1.0f / 60);
    if (seen) *seen |= k->events;
  }
}

static ww_kart fresh(void) {
  ww_kart k;
  ww_kart_init(&k, &WW_KARTS[0], ww_v3_(0, 0, 0), 0, flat, NULL);
  run(&k, (ww_kart_input){ 0 }, ROAD, 1, NULL, 0, NULL);
  return k;
}

int main(void) {
  ww_kart k = fresh();
  CHECK(k.car.contacts == 4);
  /* flat out it gets to the Scrapper's 38 m/s, straight along +z */
  run(&k, (ww_kart_input){ .throttle = 1 }, ROAD, 12, NULL, 0, NULL);
  CHECK(k.speed > 34 && k.speed < 40);
  CHECK(k.body.pos.x * k.body.pos.x < 1);
  ww_v3 up = ww_kart_up(&k);
  CHECK(up.y > 0.95f);

  /* steering right at speed turns it right: right of +z is -x */
  ww_kart t = fresh();
  run(&t, (ww_kart_input){ .throttle = 1 }, ROAD, 3, NULL, 0, NULL);
  run(&t, (ww_kart_input){ .throttle = 1, .steer = 1 }, ROAD, 1, NULL, 0, NULL);
  CHECK(ww_kart_forward(&t).x < -0.2f);

  /* a drift held through a bend charges to a level and a boost fires on release */
  ww_kart d = fresh();
  unsigned seen = 0;
  run(&d, (ww_kart_input){ .throttle = 1 }, ROAD, 3, NULL, 0, NULL);
  run(&d, (ww_kart_input){ .throttle = 1, .steer = 0.8f, .drift = true }, ROAD, 2, NULL, 0, &seen);
  CHECK(d.drifting);
  CHECK(d.drift_level == 3); /* purple, about 1.75 s into a held drift */
  CHECK(d.speed > 20);       /* a held drift keeps its arc and its pace: it does not spin out */
  CHECK(seen & WW_KART_EV_DRIFT_LEVEL);
  seen = 0;
  run(&d, (ww_kart_input){ .throttle = 1 }, ROAD, 1.0f / 60, NULL, 0, &seen);
  CHECK(!d.drifting && (seen & WW_KART_EV_BOOST) && d.boost_ticks > 0);

  /* a boost strip fires a boost; a boosted kart passes its normal top speed */
  ww_kart s = fresh();
  run(&s, (ww_kart_input){ .throttle = 1 }, ROAD, 10, NULL, 0, NULL);
  ww_kart_road strip = ROAD;
  strip.flags = WW_KART_BOOST;
  run(&s, (ww_kart_input){ .throttle = 1 }, strip, 1, NULL, 0, NULL);
  CHECK(s.speed > WW_KARTS[0].top + 1);

  /* the start: gas in the last third of a second launches, gas early floods */
  ww_kart good = fresh(), bad = fresh();
  for (int t2 = 180; t2 > 0; t2--) {
    ww_kart_countdown(&good, t2 <= 15, t2);
    ww_kart_countdown(&bad, true, t2);
  }
  ww_kart_go(&good), ww_kart_go(&bad);
  CHECK(good.boost_ticks == 60 && good.start_stall == 0);
  CHECK(bad.start_stall == 40 && bad.boost_ticks == 0);

  /* slipstream: close behind another kart for long enough pays a boost */
  ww_kart w = fresh();
  run(&w, (ww_kart_input){ .throttle = 1 }, ROAD, 10, NULL, 0, NULL);
  seen = 0;
  for (int i = 0; i < 200 && !(seen & WW_KART_EV_BOOST); i++) {
    ww_kart_near lead = { ww_v3_add(w.body.pos, ww_v3_(0, 0, 8)), w.body.vel, false };
    ww_kart_step(&w, (ww_kart_input){ .throttle = 1 }, ROAD, &lead, 1, 1.0f / 60);
    seen |= w.events;
  }
  CHECK(seen & WW_KART_EV_BOOST);

  /* ice: in the same turn the tyres slide where on tarmac they hold (the arcade stability still points the travel
   * along the nose, so the line is close; the slide is what the player feels and hears) */
  ww_kart dry = fresh(), ice = fresh();
  ww_kart_road icy = ROAD;
  icy.flags = WW_KART_ICE;
  run(&dry, (ww_kart_input){ .throttle = 1 }, ROAD, 3, NULL, 0, NULL);
  run(&ice, (ww_kart_input){ .throttle = 1 }, icy, 3, NULL, 0, NULL);
  float slide_dry = 0, slide_ice = 0;
  for (int i = 0; i < 60; i++) {
    ww_kart_step(&dry, (ww_kart_input){ .throttle = 1, .steer = 1 }, ROAD, NULL, 0, 1.0f / 60);
    ww_kart_step(&ice, (ww_kart_input){ .throttle = 1, .steer = 1 }, icy, NULL, 0, 1.0f / 60);
    for (int n = 0; n < 4; n++) slide_dry += dry.car.wheel[n].slip_side, slide_ice += ice.car.wheel[n].slip_side;
  }
  CHECK(slide_ice > slide_dry * 2);

  /* a replay is bit for bit */
  ww_kart a = fresh(), b2 = fresh();
  ww_kart_input mix = { .throttle = 1, .steer = 0.5f, .drift = true };
  run(&a, mix, ROAD, 4, NULL, 0, NULL);
  run(&b2, mix, ROAD, 4, NULL, 0, NULL);
  CHECK(a.body.pos.x == b2.body.pos.x && a.body.pos.z == b2.body.pos.z && a.body.rot.w == b2.body.rot.w);
  return check_done("kart");
}

// sources: core/dmath.c core/rng.c physics/body.c vehicle/car.c vehicle/kart.c vehicle/track.c vehicle/race.c ai/driver.c
#include "check.h"
#include "dmath.h"
#include "driver.h"
#include <string.h>

static const ww_piece CIRCUIT[] = {
  WW_STRAIGHT(150), WW_BANKED(180, 160, 14), WW_STRAIGHT(60), WW_SLOPE(40, 6), WW_SLOPE(40, 0),
  WW_ASTRAIGHT(80), WW_ABANKED(170, 160, 14), WW_ASLOPE(30, -3), WW_ATURN(10, 20), WW_END(),
};

#define N 4
typedef struct {
  ww_race race;
  ww_kart kart[N];
  ww_track_ground ground[N];
  ww_driver drv[N];
  float max_off; /* the furthest any kart got outside the road's edge */
} field;

static void race_run(field *f, const ww_track *t, int laps, uint32_t seed) {
  memset(f, 0, sizeof *f);
  ww_race_init(&f->race, t, laps);
  const int skill[N] = { WW_DRIVER_ACE, WW_DRIVER_PRO, WW_DRIVER_ROOKIE, WW_DRIVER_ROOKIE };
  for (int i = 0; i < N; i++) {
    ww_race_join(&f->race, false);
    f->ground[i] = (ww_track_ground){ t, -1 };
    /* a two by two grid behind the line */
    ww_v3 p = ww_track_point(t, t->length - 8.0f - 6.0f * (float)(i / 2), i & 1 ? 3 : -3, 0);
    ww_tsample s = ww_track_at(t, t->length - 8.0f);
    ww_kart_init(&f->kart[i], &WW_KARTS[i % 6], p, ww_atan2(s.f.x, s.f.z), ww_race_ground, &f->ground[i]);
    ww_driver_init(&f->drv[i], skill[i], seed, i);
  }
  const ww_kart *ks[WW_RACERS] = { &f->kart[0], &f->kart[1], &f->kart[2], &f->kart[3] };
  for (int tick = -180; tick < 60 * 240 && f->race.finished_count < N; tick++) {
    int to_go = tick < 0 ? -tick : 0;
    for (int i = 0; i < N; i++) {
      ww_race_update(&f->race, i, f->kart[i].body.pos, f->kart[i].grounded);
      ww_kart_input in = ww_driver_think(&f->drv[i], &f->race, i, ks, to_go);
      if (to_go) {
        ww_kart_countdown(&f->kart[i], in.throttle > 0.5f, to_go);
        if (to_go == 1) ww_kart_go(&f->kart[i]);
        in.throttle = 0;
      }
      f->kart[i].catch_up = ww_race_catch_up(&f->race, i);
      ww_kart_near near[N];
      int nn = 0;
      for (int j = 0; j < N; j++)
        if (j != i) near[nn++] = (ww_kart_near){ f->kart[j].body.pos, f->kart[j].body.vel, false };
      ww_kart_step(&f->kart[i], in, ww_race_road(&f->race, i), near, nn, 1.0f / 60);
      float off = fabsf(f->race.r[i].loc.lat) - t->s[f->race.r[i].loc.i].hw;
      if (off > f->max_off) f->max_off = off;
    }
    if (to_go == 0) ww_race_rank(&f->race);
  }
}

int main(void) {
  ww_track t;
  ww_track_spec spec = { .name = "circuit", .pieces = CIRCUIT, .npieces = sizeof CIRCUIT / sizeof CIRCUIT[0], .hw0 = 9,
                         .circuit = true };
  CHECK(ww_track_build(&t, &spec));
  static field a, b;
  race_run(&a, &t, 2, 99);
  CHECK(a.race.finished_count == N);
  int places = 0;
  for (int i = 0; i < N; i++) {
    places |= 1 << a.race.r[i].place;
    CHECK(a.race.r[i].lap == 2);
    CHECK(a.race.r[i].best_lap > 10 && a.race.r[i].best_lap < 120);
  }
  CHECK(places == 0x1e); /* 1, 2, 3 and 4, once each */
  CHECK(a.race.r[0].place < a.race.r[2].place && a.race.r[0].place < a.race.r[3].place); /* the ace beats the rookies */
  CHECK(a.max_off < 1.0f); /* nobody left the road */
  race_run(&b, &t, 2, 99);
  for (int i = 0; i < N; i++) CHECK(a.race.r[i].finish_tick == b.race.r[i].finish_tick && a.kart[i].body.pos.x == b.kart[i].body.pos.x);
  printf("race: finish ticks %d %d %d %d, places %d %d %d %d, best laps %.1f %.1f %.1f %.1f, off %.2f\n", a.race.r[0].finish_tick,
         a.race.r[1].finish_tick, a.race.r[2].finish_tick, a.race.r[3].finish_tick, a.race.r[0].place, a.race.r[1].place,
         a.race.r[2].place, a.race.r[3].place, a.race.r[0].best_lap, a.race.r[1].best_lap, a.race.r[2].best_lap,
         a.race.r[3].best_lap, a.max_off);
  /* many races, as cartwheel-examples' racer simulation runs them: on every seed every kart finishes and stays on
   * the road, and each seed replays to the same finish */
  int unfinished = 0;
  float worst_off = 0;
  for (uint32_t seed = 1; seed <= 12; seed++) {
    race_run(&b, &t, 1, seed);
    unfinished += N - b.race.finished_count;
    if (b.max_off > worst_off) worst_off = b.max_off;
    int tick0 = b.race.r[0].finish_tick;
    race_run(&b, &t, 1, seed);
    CHECK(b.race.r[0].finish_tick == tick0);
  }
  CHECK(unfinished == 0);
  CHECK(worst_off < 1.0f);
  printf("race: 12 seeds, %d unfinished, worst off road %.2f\n", unfinished, worst_off);
  ww_track_free(&t);
  return check_done("race");
}

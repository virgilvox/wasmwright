/* race.h: a race on a ww_track: each racer's progress, laps, best lap,
 * finish and place, the catch up that keeps a field together, and the road
 * a kart stands on (ww_kart_road) read from the track. From cartwheel-examples
 * racer (MIT, see NOTICE): progress, rank and kart_control's track gravity. */
#ifndef WW_RACE_H
#define WW_RACE_H
#include <stdbool.h>
#include "kart.h"
#include "track.h"

#define WW_RACERS 12

typedef struct {
  bool on, human;
  int hint;            /* the last sample found, to search near */
  ww_track_loc loc;
  float prev_ms;
  float prog;          /* metres raced: laps * length + where on the lap */
  int lap;             /* 0 before the line; laps begun once past it */
  int place;           /* 1 leads */
  bool finished;
  int finish_tick;
  int lap_start_tick;
  float best_lap;      /* seconds; 0 none yet */
  float last_safe_s;   /* where to put it back after a fall */
  int safe_hold;
  bool started;        /* first located */
} ww_racer;

/* what happened to a racer this tick */
enum { WW_RACE_EV_LAP = 1, WW_RACE_EV_FINISH = 2, WW_RACE_EV_PLACE = 4 };

typedef struct {
  const ww_track *track;
  int laps;
  int tick;            /* ticks since the start */
  ww_racer r[WW_RACERS];
  int finished_count;
  unsigned events[WW_RACERS];
} ww_race;

void ww_race_init(ww_race *race, const ww_track *track, int laps);
/* a racer joins; returns its index or -1 */
int ww_race_join(ww_race *race, bool human);
/* where racer i is now (its body's position); call once a tick for every racer, then ww_race_rank */
void ww_race_update(ww_race *race, int i, ww_v3 pos, bool grounded);
/* places from progress (finishers first, in finish order) */
void ww_race_rank(ww_race *race);
/* the catch up for racer i: humans behind the field get up to 6% more top speed (more by place from 6th),
 * CPUs behind the leading human up to 4% more, ahead of it up to 12% less. Set it on the kart's catch_up. */
float ww_race_catch_up(const ww_race *race, int i);
/* the road under racer i for its kart this tick: surface flags, the road's up, how firmly it holds */
ww_kart_road ww_race_road(const ww_race *race, int i);

/* the road as ground for a ww_car (a ww_car_ground): the road's plane at the nearest sample, within its width;
 * a jump's gap is open. Walls are the game's collision. user is a ww_track_ground, one per kart (it keeps a hint). */
typedef struct {
  const ww_track *track;
  int hint;
} ww_track_ground;
bool ww_race_ground(void *user, ww_v3 from, ww_v3 dir, float len, ww_v3 *point, ww_v3 *normal, float *frac);

#endif

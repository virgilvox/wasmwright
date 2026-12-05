/* driver.h: a CPU racer that drives a ww_kart round a ww_track and sends
 * the same input a person would, so it obeys every rule a person does.
 *
 * It holds a lane that drifts across the road from time to time (pulled in
 * from the walls, out of the way of the kart just ahead, aside for a person
 * closing from behind), steers at a point ahead that moves further out with
 * speed, and takes each bend at the speed the road's curvature allows,
 * braking early for a sharp one far ahead. The skilled drift the sharp bends
 * and get the start lights right; a rookie floods a start now and then and
 * takes corners slower. It backs out when stuck or facing the wrong way.
 * Ported from cartwheel-examples racer ai.c (MIT, see NOTICE), main road only. */
#ifndef WW_DRIVER_H
#define WW_DRIVER_H
#include "race.h"
#include "rng.h"

enum { WW_DRIVER_ROOKIE, WW_DRIVER_PRO, WW_DRIVER_ACE };

typedef struct {
  int skill;
  ww_rng rng;
  float lane, lane_want;
  int lane_ticks;
  float steer_smooth;
  int stuck, unstick, backing;
  int launch_at;       /* the countdown tick it presses the gas on */
} ww_driver;

void ww_driver_init(ww_driver *d, int skill, uint32_t seed, int id);
/* this tick's input for racer `me`, whose kart is karts[me]; karts[] holds every racer's kart (NULL for none).
 * During the countdown pass ticks_to_go (> 0), else 0. */
ww_kart_input ww_driver_think(ww_driver *d, const ww_race *race, int me, const ww_kart *const *karts, int ticks_to_go);

#endif

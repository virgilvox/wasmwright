/* kart.h: arcade kart handling on top of ww_car, the way a kart racer
 * feels: hold drift in a bend and the turbo charges through three levels
 * (blue, orange, purple), let go and it fires; sit in another kart's
 * slipstream and it pays a boost; shave past one at speed for another; time
 * the throttle with the start lights for a rocket start or flood it. A boost
 * holds the road instead of spinning the kart, and a bump or a crooked
 * landing is a wobble, not a spin out. In a loop the road's own down is the
 * kart's down. Every number is racer's (cartwheel-examples, MIT, see NOTICE);
 * the feel per vehicle is a ww_kart_def.
 *
 * The kart knows nothing of tracks: each step the game tells it about the road
 * under it (ww_kart_road: its surface flags, its up, how firmly it holds the
 * kart) and the karts around it. race.h fills that from a ww_track. */
#ifndef WW_KART_H
#define WW_KART_H
#include <stdbool.h>
#include <stdint.h>
#include "car.h"

#define WW_KART_GRAVITY 20.0f /* arcade gravity, m/s^2: karts feel light and land fast */

typedef struct {
  const char *name;
  float top;     /* m/s without a boost */
  float accel;   /* m/s^2 from rest */
  float turn;    /* steering, 1 the reference */
  float grip;    /* tyre grip, 1 the reference */
  float mass;    /* kg */
  float drift;   /* how fast a drift charges, 1 the reference */
  float boost;   /* boost strength, 1 the reference */
  float len, wid;/* body half extents */
  float wheel_r;
} ww_kart_def;

/* racer's six: Scrapper, Rhino, Gnat, Sidewinder, Longhaul, Pogo */
extern const ww_kart_def WW_KARTS[6];

/* surface flags, the same bits as track.h's WW_TF_* so a track sample's flags pass straight in */
enum {
  WW_KART_LOOP = 1u << 6,    /* the road is the kart's floor whatever way up */
  WW_KART_BOOST = 1u << 4,   /* a boost strip */
  WW_KART_WATER = 1u << 5,   /* a ford: drags, a boost skims it */
  WW_KART_ICE = 1u << 11,    /* slippery */
  WW_KART_ROUGH = 1u << 12,  /* dirt, gravel: less grip */
  WW_KART_SLOW = 1u << 19,   /* sand, mud: bleeds speed */
  WW_KART_NODRIFT = (1u << 0) | (1u << 14), /* a gap or a ramp: no drift starts here */
};

/* the road under the kart this step */
typedef struct {
  uint32_t flags;
  ww_v3 up;       /* the road's up (world) */
  float attach;   /* 0 .. 1: how firmly the road holds the kart (0 off the road or in the air far above it) */
} ww_kart_road;

/* another kart, for slipstream and close passes */
typedef struct {
  ww_v3 pos, vel;
  bool spinning;
} ww_kart_near;

typedef struct {
  float throttle; /* -1 brake and reverse .. 1 */
  float steer;    /* -1 left .. 1 right */
  bool drift;     /* the drift button, held */
} ww_kart_input;

/* what happened this step, for sound, juice and the HUD */
enum {
  WW_KART_EV_DRIFT_LEVEL = 1, /* a drift reached a new level (drift_level) */
  WW_KART_EV_BOOST = 2,       /* a boost started */
  WW_KART_EV_NEAR_MISS = 4,
  WW_KART_EV_LAND = 8,        /* a landing after a jump; land_hard 0..1 */
};

typedef struct {
  const ww_kart_def *def;
  ww_body body;
  ww_car car;
  float speed;          /* m/s along its nose */
  float steer;          /* front wheel angle, radians (+ left) */
  bool grounded;
  int air_ticks;
  bool drifting;
  int drift_dir;        /* +1 right, -1 left */
  int drift_ticks;      /* charge, in hundredths */
  int drift_level;      /* 0 none, 1 blue, 2 orange, 3 purple */
  int boost_ticks;
  float boost_k;
  int draft_ticks, draft_cool, pass_cool;
  int land_grace;
  int launch;           /* the start: 0 nothing yet, 1 a good launch, -1 flooded */
  int start_stall;
  bool last_drift;
  float catch_up;       /* the race's help: 0 none, up to 0.08 (race.h sets it) */
  unsigned events;      /* WW_KART_EV_* this step */
  float land_hard;
} ww_kart;

/* a kart at pos on the road, heading radians from +z toward +x; ground answers the wheels' casts */
void ww_kart_init(ww_kart *k, const ww_kart_def *def, ww_v3 pos, float heading, ww_car_ground ground, void *user);
/* the start lights: call each tick of the countdown with whether the throttle is held and the ticks
 * left before GO (racer: gas in the last third of a second launches, earlier floods); at GO call ww_kart_go */
void ww_kart_countdown(ww_kart *k, bool gas, int ticks_to_go);
void ww_kart_go(ww_kart *k);
/* start (or strengthen) a boost: ticks long, strength times the kart's boost */
void ww_kart_boost(ww_kart *k, int ticks, float strength);
/* one fixed step at dt (racer runs at 60 Hz); near may be NULL */
void ww_kart_step(ww_kart *k, ww_kart_input in, ww_kart_road road, const ww_kart_near *near, int nnear, float dt);
ww_v3 ww_kart_forward(const ww_kart *k);
ww_v3 ww_kart_up(const ww_kart *k);

#endif

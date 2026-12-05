/* car.h: a wheeled vehicle on a ww_body with raycast suspension and a
 * friction circle tyre: cars, karts, trucks, buggies.
 *
 * The wheels are not bodies. Each step every wheel asks the game where the
 * ground is below its anchor (ww_car_ground), along the chassis's own down,
 * so a kart in a loop still stands on its wheels. A touching wheel pushes
 * up through a spring and damper, and its tyre's drive, brake and sideways
 * grip share one friction circle of radius grip times load: inside it the
 * tyre holds, past it the tyre slides and keeps slide_grip of its grip until
 * it slows back inside, so a car carves at low speed and drifts when pushed.
 * The handbrake drops the rear's grip and locks it. All of it is + - * /
 * and sqrt, wheels in index order, so a replay is bit for bit.
 *
 * Ported from cartwheel-engine's vehicle3d (MIT, see NOTICE) onto ww_body;
 * the ground is the game's and static (no push back onto moving ground). */
#ifndef WW_CAR_H
#define WW_CAR_H
#include <stdbool.h>
#include "body.h"

#define WW_CAR_WHEELS 8
#define WW_CAR_AXLES 4

/* The ground under a wheel: cast from `from` along unit `dir` for up to `len` metres. On a hit, fill the hit
 * point, the surface normal and the fraction of len travelled, and return true. `user` is the car's. */
typedef bool (*ww_car_ground)(void *user, ww_v3 from, ww_v3 dir, float len, ww_v3 *point, ww_v3 *normal, float *frac);

typedef struct {
  ww_v3 anchor;            /* chassis space wheel centre at full compression (the top of its travel) */
  int axle;                /* 0 .. WW_CAR_AXLES - 1 */
  float radius;            /* m: 0.35 */
  float travel;            /* m of suspension: 0.25 */
  float hertz;             /* suspension frequency with its share of the mass: 1.6 */
  float damping_ratio;     /* 0.5 */
  float grip;              /* the tyre's friction: 1 */
  float slide_grip;        /* share of grip left while sliding: 0.85 */
  float lateral_stiffness; /* share of the sideways skid cancelled per step inside the circle: 1 */
  bool handbrake;          /* the handbrake acts on this wheel */
  bool handbrake_locks;    /* it locks the wheel (a skid); false: only lowers its grip (a powerslide) */
  float handbrake_grip;    /* share of grip under the handbrake: 0.35 */
} ww_wheel_def;

typedef struct {
  int wheel_count;
  ww_wheel_def wheels[WW_CAR_WHEELS];
  float roll_influence;     /* 0 .. 1: where sideways grip acts, from the centre of mass's height to the contact */
  float rolling_resistance; /* share of g while a wheel touches: 0.015 */
  float drag;               /* air, per (m/s)^2: 0.0005 */
  float max_load;           /* the most a wheel's grip counts, times its static share of the weight: 4 */
} ww_car_def;

typedef struct {
  bool contact;
  ww_v3 point, normal;
  float compression, load, slip_side, slip_long;
  bool sliding, locked;
  float steer, spin, spin_rate;
} ww_wheel;

typedef struct {
  float steer; /* radians, + toward the left */
  float drive; /* N at the contacts, shared by the axle's touching wheels; < 0 backs up */
  float brake; /* N of braking at most */
} ww_axle;

typedef struct {
  ww_body *body;
  ww_car_def def;
  ww_wheel wheel[WW_CAR_WHEELS];
  ww_axle axle[WW_CAR_AXLES];
  bool handbrake;
  ww_car_ground ground;
  void *user;
  int contacts;   /* wheels touching after the last step */
  float speed;    /* m/s along the chassis forward */
} ww_car;

/* a wheel with the defaults noted above */
ww_wheel_def ww_wheel_default(ww_v3 anchor, int axle);
/* the defaults noted above, no wheels; add them with ww_car_def_wheel */
ww_car_def ww_car_default(void);
int ww_car_def_wheel(ww_car_def *def, ww_v3 anchor, int axle);

void ww_car_init(ww_car *c, ww_body *body, const ww_car_def *def, ww_car_ground ground, void *user);
void ww_car_set_axle(ww_car *c, int axle, float steer, float drive, float brake);
/* one step before ww_body_step: wheels cast, suspension, tyres, rolling and air resistance */
void ww_car_update(ww_car *c, ww_v3 gravity, float dt);

#endif

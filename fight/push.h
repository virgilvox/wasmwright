/* push.h: shoving matches. Bodies are circles on the floor with mass: they
 * walk, shove, charge and brace, bounce off each other, and the one pushed
 * past the ring's edge is out. Bracing triples the mass and slows the feet; a
 * charge is a dash whose contact becomes a big shove, and a charge into a
 * braced body bounces the charger back and leaves it reeling. All in the
 * floor plane, x and z.
 * From YEEHAW YOKOZUNA's push, collide and ring_out (game.c). */
#ifndef WW_PUSH_H
#define WW_PUSH_H
#include <stdbool.h>

typedef struct {
  float radius;          /* a body's circle */
  float ring;            /* the ring's radius; a body whose centre passes it is out; 0 none */
  float accel, top;      /* walking, m/s2 and m/s */
  float brace_accel, brace_top, brace_mass; /* while bracing */
  float friction, charge_friction;           /* velocity decay per second (exponential) */
  float bounce;          /* restitution between bodies */
  float shove, shove_reach, shove_cone, shove_stagger, shove_cooldown;
  float charge_speed, charge_time, charge_cooldown;
  float bump, bump_braced, bump_stagger, bump_braced_stagger; /* a charge's contact, impulse and stagger */
  float recoil, recoil_stagger;  /* a charger bounced off a braced body */
} ww_push_rules;

/* YEEHAW YOKOZUNA's numbers */
extern const ww_push_rules WW_PUSH_SUMO;

typedef struct {
  float x, z, vx, vz;
  float fx, fz;          /* facing, unit: the game turns it */
  bool bracing, out;
  float stagger, charge_t, shove_cd, charge_cd;
} ww_pusher;

typedef struct {
  float mx, mz;          /* walk direction (world, length up to 1) */
  bool brace, shove, charge;
} ww_push_input;

enum { WW_PUSH_SHOVED = 1, WW_PUSH_BUMPED = 2, WW_PUSH_RECOILED = 4, WW_PUSH_OUT = 8, WW_PUSH_CHARGED = 16 };

/* walk, brace, start a charge; a shove lands on the nearest body in front within reach.
 * Returns WW_PUSH_* for this body; *hit is the shoved body's index or -1. */
int ww_pusher_act(const ww_push_rules *r, ww_pusher *all, int n, int self, ww_push_input in, float dt, int *hit);
/* move everyone, settle overlaps, turn charges into bumps, and mark ring outs.
 * events[i] gets WW_PUSH_* for body i (may be NULL). */
void ww_push_step(const ww_push_rules *r, ww_pusher *all, int n, float dt, int *events);
/* an impulse, divided by the body's mass, and a stagger (halved while bracing) */
void ww_push_impulse(const ww_push_rules *r, ww_pusher *p, float ix, float iz, float stagger);

#endif

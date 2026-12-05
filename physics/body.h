/* body.h: a rigid body in 3D with forces at points: enough to float a
 * boat, throw a crate or knock a bumper without a physics engine. Box
 * inertia, semi-implicit Euler on the fixed step, deterministic. Collisions
 * are the game's (or a physics engine's); this only moves things. */
#ifndef WW_BODY_H
#define WW_BODY_H
#include "v3.h"

typedef struct {
  float mass;
  ww_v3 inertia;     /* principal moments in the body's space (ww_body_box sets them) */
  ww_v3 pos, vel;    /* centre of mass, world */
  ww_quat rot;
  ww_v3 angvel;      /* world, rad/s */
  ww_v3 force, torque; /* gathered this step; cleared by ww_body_step */
  float linear_damping, angular_damping; /* per second, as Box3D: v /= 1 + dt * damping; 0 off */
} ww_body;

/* a solid box of the given mass and full size; at the origin, at rest */
void ww_body_box(ww_body *b, float mass, ww_v3 size);
/* force (N) through a world point: pushes and turns */
void ww_body_force_at(ww_body *b, ww_v3 force, ww_v3 point);
void ww_body_force(ww_body *b, ww_v3 force);
void ww_body_torque(ww_body *b, ww_v3 torque);
/* an impulse (N s) through a world point, applied to the velocities at once (a tyre solver's rows) */
void ww_body_impulse_at(ww_body *b, ww_v3 impulse, ww_v3 point);
/* how hard the body resists an impulse along unit d at a world point: 1 / effective mass */
float ww_body_inv_k(const ww_body *b, ww_v3 point, ww_v3 d);
/* the velocity of a world point on the body */
ww_v3 ww_body_point_velocity(const ww_body *b, ww_v3 point);
/* a body-space point in the world */
ww_v3 ww_body_to_world(const ww_body *b, ww_v3 local);
/* gravity (m/s^2, usually 9.81 down) then the gathered forces, over dt */
void ww_body_step(ww_body *b, ww_v3 gravity, float dt);

#endif

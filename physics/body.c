/* body.c: the rigid body (body.h). */
#include "body.h"
#include <string.h>

void ww_body_box(ww_body *b, float mass, ww_v3 s) {
  memset(b, 0, sizeof *b);
  b->mass = mass;
  b->inertia = ww_v3_(mass / 12 * (s.y * s.y + s.z * s.z), mass / 12 * (s.x * s.x + s.z * s.z),
                      mass / 12 * (s.x * s.x + s.y * s.y));
  b->rot = ww_quat_identity();
}

void ww_body_force(ww_body *b, ww_v3 f) { b->force = ww_v3_add(b->force, f); }
void ww_body_torque(ww_body *b, ww_v3 t) { b->torque = ww_v3_add(b->torque, t); }

void ww_body_force_at(ww_body *b, ww_v3 f, ww_v3 p) {
  b->force = ww_v3_add(b->force, f);
  b->torque = ww_v3_add(b->torque, ww_v3_cross(ww_v3_sub(p, b->pos), f));
}

/* the inverse inertia applied to a world vector: in the body's space the inertia is diagonal */
static ww_v3 inv_inertia(const ww_body *b, ww_v3 v) {
  ww_v3 l = ww_quat_unrotate(b->rot, v);
  l = ww_v3_(l.x / b->inertia.x, l.y / b->inertia.y, l.z / b->inertia.z);
  return ww_quat_rotate(b->rot, l);
}

void ww_body_impulse_at(ww_body *b, ww_v3 j, ww_v3 p) {
  if (b->mass <= 0) return;
  b->vel = ww_v3_mad(b->vel, j, 1.0f / b->mass);
  b->angvel = ww_v3_add(b->angvel, inv_inertia(b, ww_v3_cross(ww_v3_sub(p, b->pos), j)));
}

float ww_body_inv_k(const ww_body *b, ww_v3 p, ww_v3 d) {
  if (b->mass <= 0) return 0;
  ww_v3 rd = ww_v3_cross(ww_v3_sub(p, b->pos), d);
  return 1.0f / b->mass + ww_v3_dot(rd, inv_inertia(b, rd));
}

ww_v3 ww_body_point_velocity(const ww_body *b, ww_v3 p) {
  return ww_v3_add(b->vel, ww_v3_cross(b->angvel, ww_v3_sub(p, b->pos)));
}

ww_v3 ww_body_to_world(const ww_body *b, ww_v3 local) { return ww_v3_add(b->pos, ww_quat_rotate(b->rot, local)); }

void ww_body_step(ww_body *b, ww_v3 g, float dt) {
  if (b->mass <= 0) return;
  b->vel = ww_v3_add(b->vel, ww_v3_scale(ww_v3_add(g, ww_v3_scale(b->force, 1.0f / b->mass)), dt));
  /* the angular step in the body's space, where the inertia is diagonal */
  ww_v3 tl = ww_quat_unrotate(b->rot, b->torque), wl = ww_quat_unrotate(b->rot, b->angvel);
  ww_v3 iw = ww_v3_(b->inertia.x * wl.x, b->inertia.y * wl.y, b->inertia.z * wl.z);
  ww_v3 gyro = ww_v3_cross(wl, iw); /* w x Iw: a spinning body's own precession */
  wl.x += (tl.x - gyro.x) / b->inertia.x * dt;
  wl.y += (tl.y - gyro.y) / b->inertia.y * dt;
  wl.z += (tl.z - gyro.z) / b->inertia.z * dt;
  b->angvel = ww_quat_rotate(b->rot, wl);
  b->pos = ww_v3_mad(b->pos, b->vel, dt);
  ww_quat dq = { b->angvel.x * dt * 0.5f, b->angvel.y * dt * 0.5f, b->angvel.z * dt * 0.5f, 0 };
  ww_quat r = ww_quat_mul(dq, b->rot);
  b->rot = ww_quat_norm((ww_quat){ b->rot.x + r.x, b->rot.y + r.y, b->rot.z + r.z, b->rot.w + r.w });
  b->force = b->torque = ww_v3_(0, 0, 0);
}

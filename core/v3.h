/* v3.h: the small vector and quaternion math the sim modules share, inline,
 * + - * / and sqrt only (deterministic with -ffp-contract=off). A game on
 * three.c converts at the edge: {v.x, v.y, v.z}. */
#ifndef WW_V3_H
#define WW_V3_H
#include <math.h>

typedef struct { float x, y, z; } ww_v3;
typedef struct { float x, y, z, w; } ww_quat;

static inline ww_v3 ww_v3_(float x, float y, float z) { ww_v3 r = { x, y, z }; return r; }
static inline ww_v3 ww_v3_add(ww_v3 a, ww_v3 b) { return ww_v3_(a.x + b.x, a.y + b.y, a.z + b.z); }
static inline ww_v3 ww_v3_sub(ww_v3 a, ww_v3 b) { return ww_v3_(a.x - b.x, a.y - b.y, a.z - b.z); }
static inline ww_v3 ww_v3_scale(ww_v3 a, float s) { return ww_v3_(a.x * s, a.y * s, a.z * s); }
static inline ww_v3 ww_v3_mad(ww_v3 a, ww_v3 b, float s) { return ww_v3_(a.x + b.x * s, a.y + b.y * s, a.z + b.z * s); }
static inline float ww_v3_dot(ww_v3 a, ww_v3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline ww_v3 ww_v3_cross(ww_v3 a, ww_v3 b) {
  return ww_v3_(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
}
static inline float ww_v3_len(ww_v3 a) { return sqrtf(ww_v3_dot(a, a)); }
static inline ww_v3 ww_v3_norm(ww_v3 a) { float l = ww_v3_len(a); return l > 1e-12f ? ww_v3_scale(a, 1.0f / l) : ww_v3_(0, 0, 0); }

static inline ww_quat ww_quat_identity(void) { ww_quat q = { 0, 0, 0, 1 }; return q; }
static inline ww_quat ww_quat_mul(ww_quat a, ww_quat b) {
  ww_quat r = { a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
                a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z };
  return r;
}
static inline ww_quat ww_quat_norm(ww_quat q) {
  float l = sqrtf(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
  ww_quat r = { q.x / l, q.y / l, q.z / l, q.w / l };
  return r;
}
/* v rotated by q: v + 2w (u x v) + 2 u x (u x v) */
static inline ww_v3 ww_quat_rotate(ww_quat q, ww_v3 v) {
  ww_v3 u = { q.x, q.y, q.z };
  ww_v3 t = ww_v3_scale(ww_v3_cross(u, v), 2);
  return ww_v3_add(ww_v3_mad(v, t, q.w), ww_v3_cross(u, t));
}
/* v rotated by the inverse of q (into the body's space) */
static inline ww_v3 ww_quat_unrotate(ww_quat q, ww_v3 v) {
  ww_quat c = { -q.x, -q.y, -q.z, q.w };
  return ww_quat_rotate(c, v);
}

#endif

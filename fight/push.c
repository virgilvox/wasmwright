/* push.c: shoving matches (push.h). */
#include "push.h"
#include "dmath.h"
#include <stddef.h>
#include <math.h> /* sqrtf is exact under IEEE 754, so it replays the same everywhere */

const ww_push_rules WW_PUSH_SUMO = {
  .radius = 0.95f, .ring = 4.3f,
  .accel = 16, .top = 3.4f, .brace_accel = 5, .brace_top = 1, .brace_mass = 3,
  .friction = 5, .charge_friction = 0.6f, .bounce = 0.35f,
  .shove = 4.6f, .shove_reach = 2.5f, .shove_cone = 0.4f, .shove_stagger = 0.28f, .shove_cooldown = 0.38f,
  .charge_speed = 9.5f, .charge_time = 0.42f, .charge_cooldown = 1.25f,
  .bump = 8.5f, .bump_braced = 3.5f, .bump_stagger = 0.55f, .bump_braced_stagger = 0.2f,
  .recoil = 4, .recoil_stagger = 0.5f,
};

static float mass(const ww_push_rules *r, const ww_pusher *p) { return p->bracing ? r->brace_mass : 1; }

void ww_push_impulse(const ww_push_rules *r, ww_pusher *p, float ix, float iz, float stagger) {
  float m = mass(r, p);
  p->vx += ix / m;
  p->vz += iz / m;
  float s = p->bracing ? stagger / 2 : stagger;
  if (s > p->stagger) p->stagger = s;
}

int ww_pusher_act(const ww_push_rules *r, ww_pusher *all, int n, int self, ww_push_input in, float dt, int *hit) {
  ww_pusher *p = &all[self];
  int ev = 0;
  if (hit) *hit = -1;
  p->shove_cd -= dt;
  p->charge_cd -= dt;
  if (p->stagger > 0) p->stagger -= dt;
  bool busy = p->stagger > 0 || p->out;
  p->bracing = in.brace && !busy && p->charge_t <= 0;
  if (!busy && p->charge_t <= 0) {
    float acc = p->bracing ? r->brace_accel : r->accel, top = p->bracing ? r->brace_top : r->top;
    p->vx += in.mx * acc * dt;
    p->vz += in.mz * acc * dt;
    float sp = sqrtf(p->vx * p->vx + p->vz * p->vz);
    if (sp > top) {
      p->vx *= top / sp;
      p->vz *= top / sp;
    }
  }
  if (busy || p->bracing) return ev;
  if (in.shove && p->shove_cd <= 0) {
    p->shove_cd = r->shove_cooldown;
    int best = -1;
    float best_d = r->shove_reach;
    for (int i = 0; i < n; i++) {
      if (i == self || all[i].out) continue;
      float dx = all[i].x - p->x, dz = all[i].z - p->z, d = sqrtf(dx * dx + dz * dz);
      if (d < best_d && d > 1e-4f && (dx * p->fx + dz * p->fz) / d > r->shove_cone) {
        best = i;
        best_d = d;
      }
    }
    if (best >= 0) {
      float dx = all[best].x - p->x, dz = all[best].z - p->z;
      ww_push_impulse(r, &all[best], dx / best_d * r->shove, dz / best_d * r->shove, r->shove_stagger);
      if (hit) *hit = best;
      ev |= WW_PUSH_SHOVED;
    }
  }
  if (in.charge && p->charge_cd <= 0) {
    p->charge_cd = r->charge_cooldown;
    p->charge_t = r->charge_time;
    p->vx = p->fx * r->charge_speed;
    p->vz = p->fz * r->charge_speed;
    ev |= WW_PUSH_CHARGED;
  }
  return ev;
}

/* two bodies overlap: pull them apart by mass, bounce, and a charge in the pair bumps */
static void collide(const ww_push_rules *r, ww_pusher *a, ww_pusher *b, int *ea, int *eb) {
  float dx = b->x - a->x, dz = b->z - a->z, d = sqrtf(dx * dx + dz * dz), min = r->radius * 2;
  if (d >= min || d < 1e-4f) return;
  float nx = dx / d, nz = dz / d, ma = mass(r, a), mb = mass(r, b), over = min - d;
  a->x -= nx * over * mb / (ma + mb);
  a->z -= nz * over * mb / (ma + mb);
  b->x += nx * over * ma / (ma + mb);
  b->z += nz * over * ma / (ma + mb);
  float rv = (b->vx - a->vx) * nx + (b->vz - a->vz) * nz;
  if (rv >= 0) return;
  float j = -(1 + r->bounce) * rv / (1 / ma + 1 / mb);
  a->vx -= j * nx / ma;
  a->vz -= j * nz / ma;
  b->vx += j * nx / mb;
  b->vz += j * nz / mb;
  ww_pusher *ch = a->charge_t > 0 ? a : b->charge_t > 0 ? b : NULL;
  if (!ch) return;
  ww_pusher *vic = ch == a ? b : a;
  float s = ch == a ? 1 : -1;
  bool braced = vic->bracing;
  ww_push_impulse(r, vic, nx * s * (braced ? r->bump_braced : r->bump), nz * s * (braced ? r->bump_braced : r->bump),
                  braced ? r->bump_braced_stagger : r->bump_stagger);
  *(ch == a ? eb : ea) |= WW_PUSH_BUMPED;
  if (braced) {
    ch->vx = -nx * s * r->recoil;
    ch->vz = -nz * s * r->recoil;
    ch->stagger = r->recoil_stagger;
    *(ch == a ? ea : eb) |= WW_PUSH_RECOILED;
  }
  ch->charge_t = 0;
}

void ww_push_step(const ww_push_rules *r, ww_pusher *all, int n, float dt, int *events) {
  int none[1];
  for (int i = 0; events && i < n; i++) events[i] = 0;
  for (int i = 0; i < n; i++) {
    ww_pusher *p = &all[i];
    float fr = p->charge_t > 0 ? r->charge_friction : r->friction;
    float k = ww_exp(-fr * dt);
    p->vx *= k;
    p->vz *= k;
    p->x += p->vx * dt;
    p->z += p->vz * dt;
    if (p->charge_t > 0) p->charge_t -= dt;
  }
  for (int i = 0; i < n; i++)
    for (int j = i + 1; j < n; j++)
      if (!all[i].out && !all[j].out) collide(r, &all[i], &all[j], events ? &events[i] : none, events ? &events[j] : none);
  for (int i = 0; r->ring > 0 && i < n; i++) {
    ww_pusher *p = &all[i];
    if (!p->out && p->x * p->x + p->z * p->z > r->ring * r->ring) {
      p->out = true;
      p->charge_t = 0;
      if (events) events[i] |= WW_PUSH_OUT;
    }
  }
}

/* ripples.c: the ripple field (ripples.h). Lifted from cartwheel-engine
 * src/water/ripples.c (MIT, Luis Montes; see NOTICE): + - * and integer
 * hashes only, in a fixed order, so every host steps the same bits. */
#include "ripples.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define SPONGE 6

void ww_ripples_defaults(ww_ripples *r) {
  memset(r, 0, sizeof *r);
  r->cells = 128;
  r->size_x = r->size_z = 64;
  r->speed = 2.2f;
  r->damping = 1.5f;
  r->foam_fade = 0.9f;
  r->foam_spread = 0;
  r->rain_size = 0.5f;
  r->rain_strength = 0.03f;
}

bool ww_ripples_init(ww_ripples *r, float x, float z) {
  int n = r->cells < 8 ? 8 : r->cells > 512 ? 512 : r->cells;
  float sx = r->size_x > 0.01f ? r->size_x : 0.01f, sz = r->size_z > 0.01f ? r->size_z : 0.01f;
  r->nx = sx >= sz ? n : (int)ceilf((float)n * sx / sz);
  r->nz = sz >= sx ? n : (int)ceilf((float)n * sz / sx);
  if (r->nx < 4) r->nx = 4;
  if (r->nz < 4) r->nz = 4;
  r->size_x = sx, r->size_z = sz, r->cx = x, r->cz = z;
  size_t k = (size_t)r->nx * (size_t)r->nz;
  r->h = calloc(k, sizeof(float));
  r->v = calloc(k, sizeof(float));
  r->f = calloc(k, sizeof(float));
  if (!r->h || !r->v || !r->f) { ww_ripples_free(r); return false; }
  return true;
}

void ww_ripples_free(ww_ripples *r) {
  free(r->h), free(r->v), free(r->f);
  r->h = r->v = r->f = NULL;
  r->awake = false;
}

static void to_cell(const ww_ripples *r, float x, float z, float *cx, float *cz) {
  float u = (x - r->cx) / r->size_x + 0.5f, v = (z - r->cz) / r->size_z + 0.5f;
  *cx = u * (float)r->nx - 0.5f;
  *cz = v * (float)r->nz - 0.5f;
}

/* a smooth round dent, cell coordinates in, radius and depth in metres */
static void stamp(ww_ripples *r, float cx, float cz, float radius, float depth, float foam) {
  if (!r->h) return;
  float rx = radius / (r->size_x / (float)r->nx), rz = radius / (r->size_z / (float)r->nz);
  int nx = r->nx, nz = r->nz;
  int i0 = (int)floorf(cx - rx), i1 = (int)ceilf(cx + rx), j0 = (int)floorf(cz - rz), j1 = (int)ceilf(cz + rz);
  if (i1 < 0 || j1 < 0 || i0 >= nx || j0 >= nz) return;
  if (i0 < 1) i0 = 1;
  if (j0 < 1) j0 = 1;
  if (i1 > nx - 2) i1 = nx - 2;
  if (j1 > nz - 2) j1 = nz - 2;
  for (int j = j0; j <= j1; j++)
    for (int i = i0; i <= i1; i++) {
      float dx = ((float)i - cx) / rx, dz = ((float)j - cz) / rz;
      float q = dx * dx + dz * dz;
      if (q >= 1.0f) continue;
      float w = (1.0f - q) * (1.0f - q);
      size_t k = (size_t)j * (size_t)nx + (size_t)i;
      r->h[k] -= depth * w;
      float f = foam * w;
      if (f > r->f[k]) r->f[k] = f;
    }
  r->awake = true;
}

void ww_ripples_splash(ww_ripples *r, float x, float z, float radius, float depth, float foam) {
  float cx, cz;
  to_cell(r, x, z, &cx, &cz);
  stamp(r, cx, cz, radius > 0.05f ? radius : 0.05f, depth, foam);
}

void ww_ripples_wake(ww_ripples *r, float x, float z, float vx, float vz, float radius, float depth, float foam, float dt) {
  for (int k = 0; k < 2; k++) {
    float back = 0.5f * (float)k * dt, cx, cz;
    to_cell(r, x - vx * back, z - vz * back, &cx, &cz);
    stamp(r, cx, cz, radius > 0.05f ? radius : 0.05f, depth, foam);
  }
}

static void shift_field(float *f, int nx, int nz, int sx, int sz) {
  if (abs(sx) >= nx || abs(sz) >= nz) {
    memset(f, 0, (size_t)nx * (size_t)nz * sizeof(float));
    return;
  }
  int cols = nx - abs(sx);
  for (int jj = 0; jj < nz; jj++) {
    int j = sz >= 0 ? jj : nz - 1 - jj;
    float *dst = f + (size_t)j * (size_t)nx;
    int src_j = j + sz;
    if (src_j < 0 || src_j >= nz) {
      memset(dst, 0, (size_t)nx * sizeof(float));
      continue;
    }
    const float *src = f + (size_t)src_j * (size_t)nx;
    if (sx >= 0) {
      memmove(dst, src + sx, (size_t)cols * sizeof(float));
      memset(dst + cols, 0, (size_t)(nx - cols) * sizeof(float));
    } else {
      memmove(dst - sx, src, (size_t)cols * sizeof(float));
      memset(dst, 0, (size_t)(nx - cols) * sizeof(float));
    }
  }
}

void ww_ripples_follow(ww_ripples *r, float x, float z) {
  if (!r->h) return;
  float cell_x = r->size_x / (float)r->nx, cell_z = r->size_z / (float)r->nz;
  int sx = (int)floorf((x - r->cx) / cell_x + 0.5f), sz = (int)floorf((z - r->cz) / cell_z + 0.5f);
  if (!sx && !sz) return;
  shift_field(r->h, r->nx, r->nz, sx, sz);
  shift_field(r->v, r->nx, r->nz, sx, sz);
  shift_field(r->f, r->nx, r->nz, sx, sz);
  r->cx += (float)sx * cell_x;
  r->cz += (float)sz * cell_z;
}

static uint32_t hash(uint32_t v) {
  v = v * 747796405u + 2891336453u;
  uint32_t w = ((v >> ((v >> 28u) + 4u)) ^ v) * 277803737u;
  return (w >> 22u) ^ w;
}
static float unit(uint32_t h) { return (float)(h >> 8) * (1.0f / 16777216.0f); }

/* one step of the wave equation, foam spread and fade: the energy left */
static float step_field(ww_ripples *r, float dt) {
  float *h = r->h, *v = r->v, *f = r->f;
  int nx = r->nx, nz = r->nz;
  float cell = r->size_x / (float)nx;
  float kk = (r->speed * dt / cell) * (r->speed * dt / cell);
  if (kk > 0.4f) kk = 0.4f; /* the stability limit */
  float damp = 1.0f - r->damping * dt;
  if (damp < 0) damp = 0;
  float fdecay = 1.0f - r->foam_fade * dt;
  if (fdecay < 0) fdecay = 0;
  float energy = 0;
  if (r->foam_spread > 0) {
    /* foam widens as it fades: a wake's trail opens behind a boat */
    float sp = r->foam_spread * dt / cell;
    float kf = sp * sp + sp * 0.25f;
    if (kf > 0.2f) kf = 0.2f;
    for (int j = 1; j < nz - 1; j++)
      for (int i = 1; i < nx - 1; i++) {
        size_t k = (size_t)j * (size_t)nx + (size_t)i;
        f[k] += kf * (f[k - 1] + f[k + 1] + f[k - (size_t)nx] + f[k + (size_t)nx] - 4.0f * f[k]);
      }
  }
  for (int j = 1; j < nz - 1; j++)
    for (int i = 1; i < nx - 1; i++) {
      size_t k = (size_t)j * (size_t)nx + (size_t)i;
      float lap = h[k - 1] + h[k + 1] + h[k - (size_t)nx] + h[k + (size_t)nx] - 4.0f * h[k];
      v[k] = (v[k] + kk * lap) * damp;
    }
  for (int j = 0; j < nz; j++)
    for (int i = 0; i < nx; i++) {
      size_t k = (size_t)j * (size_t)nx + (size_t)i;
      int m = i < j ? i : j;
      int m2 = (nx - 1 - i) < (nz - 1 - j) ? (nx - 1 - i) : (nz - 1 - j);
      if (m2 < m) m = m2;
      float s = 1.0f; /* a sponge at the edge soaks waves up instead of bouncing them back */
      if (m < SPONGE) s = m == 0 ? 0.0f : 0.55f + 0.45f * ((float)m / (float)SPONGE);
      h[k] = (h[k] + v[k]) * s;
      v[k] *= s;
      f[k] *= fdecay;
      energy += fabsf(h[k]) + fabsf(v[k]) + f[k];
    }
  return energy;
}

void ww_ripples_step(ww_ripples *r, float dt, uint32_t tick) {
  if (!r->h) return;
  if (r->rain > 0) {
    r->rain_acc += r->rain * dt;
    for (uint32_t k = 0; r->rain_acc >= 1.0f && k < 64; k++) {
      r->rain_acc -= 1.0f;
      uint32_t h = hash(tick * 2654435761u + k * 40503u + 12345u);
      float cx = unit(h) * (float)r->nx, cz = unit(hash(h ^ 0x9e3779b9u)) * (float)r->nz;
      float amt = 0.5f + unit(hash(h + 77u));
      stamp(r, cx, cz, r->rain_size * amt, r->rain_strength * amt, 0.0f);
    }
  }
  if (!r->awake) return;
  /* asleep once flat, so a still lake costs nothing */
  if (step_field(r, dt) < 1e-6f * (float)(r->nx * r->nz)) {
    size_t n = (size_t)r->nx * (size_t)r->nz * sizeof(float);
    memset(r->h, 0, n), memset(r->v, 0, n), memset(r->f, 0, n);
    r->awake = false;
  }
}

static float bilinear(const ww_ripples *r, const float *field, float x, float z) {
  if (!field) return 0;
  float cx, cz;
  to_cell(r, x, z, &cx, &cz);
  int i = (int)floorf(cx), j = (int)floorf(cz);
  if (i < 0 || j < 0 || i >= r->nx - 1 || j >= r->nz - 1) return 0;
  float fx = cx - (float)i, fz = cz - (float)j;
  const float *p = field + (size_t)j * (size_t)r->nx + (size_t)i;
  int w = r->nx;
  float a = p[0] + (p[1] - p[0]) * fx, b = p[w] + (p[w + 1] - p[w]) * fx;
  return a + (b - a) * fz;
}

float ww_ripples_height(const ww_ripples *r, float x, float z) { return bilinear(r, r->h, x, z); }
float ww_ripples_foam(const ww_ripples *r, float x, float z) { return bilinear(r, r->f, x, z); }

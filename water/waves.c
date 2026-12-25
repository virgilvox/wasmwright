/* waves.c: Gerstner waves (waves.h). Lifted from cartwheel-engine
 * src/water/water.c (MIT, Luis Montes; see NOTICE). */
#include "waves.h"
#include "dmath.h"
#include <math.h>
#include <string.h>

#define TWO_PI 6.283185307179586
#define GRAVITY 9.81

void ww_waves_prepare(const ww_waves *w, double t, ww_wave_eval *e) {
  const float *mask = e->mask;
  int mnx = e->mask_nx, mnz = e->mask_nz;
  float msx = e->mask_sx, msz = e->mask_sz, shelter[WW_WAVES_MAX];
  memcpy(shelter, e->shelter, sizeof shelter);
  memset(e, 0, sizeof *e);
  /* the shelter mask is the caller's, kept across prepares; one too small to read is no mask */
  if (mask && mnx >= 1 && mnz >= 1) {
    e->mask = mask, e->mask_nx = mnx, e->mask_nz = mnz;
    e->mask_sx = msx > 0.01f ? msx : 0.01f, e->mask_sz = msz > 0.01f ? msz : 0.01f;
  }
  for (int i = 0; i < WW_WAVES_MAX; i++) e->shelter[i] = shelter[i] < 0 ? 0 : shelter[i] > 1 ? 1 : shelter[i];
  int n = 0;
  for (int i = 0; i < w->count && i < WW_WAVES_MAX; i++)
    if (w->wave[i].wavelength > 0 && w->wave[i].amplitude != 0) n++;
  e->n = WW_WAVES_MAX;
  for (int i = 0; i < WW_WAVES_MAX; i++) {
    const ww_wave *v = &w->wave[i];
    if (i >= w->count || !(v->wavelength > 0) || v->amplitude == 0) continue;
    float ang = v->direction_deg * (WW_PI / 180.0f);
    ww_sincos(ang, &e->dz[i], &e->dx[i]);
    double k = TWO_PI / (double)v->wavelength;
    double om = sqrt(GRAVITY * k) * (double)(w->speed > 0 ? w->speed : 1);
    e->k[i] = (float)k;
    e->a[i] = v->amplitude;
    e->om[i] = (float)om;
    /* GPU Gems: Q_i = steepness / (k_i A_i N), so sum Q k A <= 1 and crests never loop */
    float st = v->steepness < 0 ? 0 : v->steepness > 1 ? 1 : v->steepness;
    e->q[i] = st / (e->k[i] * fabsf(e->a[i]) * (float)n);
    /* fmod is exact; the product is one rounding, in double */
    e->ph[i] = (float)fmod(om * t, TWO_PI);
  }
}

/* the shelter mask at a rest point, bilinear over texel centres and clamped, as a GPU's linear filter reads it */
static float mask_at(const ww_wave_eval *e, float x0, float z0) {
  float tx = (x0 / e->mask_sx + 0.5f) * (float)e->mask_nx - 0.5f, tz = (z0 / e->mask_sz + 0.5f) * (float)e->mask_nz - 0.5f;
  float mx = (float)(e->mask_nx - 1), mz = (float)(e->mask_nz - 1);
  tx = tx < 0 ? 0 : tx > mx ? mx : tx;
  tz = tz < 0 ? 0 : tz > mz ? mz : tz;
  int i = (int)tx, j = (int)tz;
  float fx = tx - (float)i, fz = tz - (float)j;
  int i1 = i + 1 < e->mask_nx ? i + 1 : i, j1 = j + 1 < e->mask_nz ? j + 1 : j;
  const float *m = e->mask;
  float a = m[j * e->mask_nx + i] + (m[j * e->mask_nx + i1] - m[j * e->mask_nx + i]) * fx;
  float b = m[j1 * e->mask_nx + i] + (m[j1 * e->mask_nx + i1] - m[j1 * e->mask_nx + i]) * fx;
  return a + (b - a) * fz;
}

void ww_waves_displace(const ww_wave_eval *e, float x0, float z0, float out[3], float nrm[3], float vel[3]) {
  float x = x0, y = 0, z = z0;
  float nx = 0, ny = 1, nz = 0, vx = 0, vy = 0, vz = 0;
  float m = e->mask ? mask_at(e, x0, z0) : 1.0f;
  for (int i = 0; i < e->n; i++) {
    if (e->a[i] == 0) continue;
    float th = e->k[i] * (e->dx[i] * x0 + e->dz[i] * z0) - e->ph[i];
    float s, c;
    ww_sincos(th, &s, &c);
    float a = e->a[i] * (1.0f + (m - 1.0f) * e->shelter[i]);
    float qa = e->q[i] * a;
    x += qa * e->dx[i] * c;
    y += a * s;
    z += qa * e->dz[i] * c;
    float wa = e->k[i] * a;
    nx -= e->dx[i] * wa * c;
    ny -= e->q[i] * wa * s;
    nz -= e->dz[i] * wa * c;
    /* d/dt of the displacement: theta falls at omega */
    vx += qa * e->dx[i] * e->om[i] * s;
    vy -= a * e->om[i] * c;
    vz += qa * e->dz[i] * e->om[i] * s;
  }
  out[0] = x, out[1] = y, out[2] = z;
  if (nrm) {
    float l = sqrtf(nx * nx + ny * ny + nz * nz);
    nrm[0] = nx / l, nrm[1] = ny / l, nrm[2] = nz / l;
  }
  if (vel) vel[0] = vx, vel[1] = vy, vel[2] = vz;
}

/* the rest point whose displaced position lands on (x, z): four fixed point steps */
static void rest_point(const ww_wave_eval *e, float x, float z, float *rx, float *rz) {
  float px = x, pz = z, d[3];
  for (int it = 0; it < 4; it++) {
    ww_waves_displace(e, px, pz, d, NULL, NULL);
    px -= d[0] - x;
    pz -= d[2] - z;
  }
  *rx = px, *rz = pz;
}

void ww_waves_sample(const ww_wave_eval *e, float x, float z, ww_water_sample *out) {
  float rx, rz, p[3];
  rest_point(e, x, z, &rx, &rz);
  ww_waves_displace(e, rx, rz, p, out->normal, out->velocity);
  out->height = p[1];
}

float ww_waves_height(const ww_wave_eval *e, float x, float z) {
  ww_water_sample s;
  ww_waves_sample(e, x, z, &s);
  return s.height;
}

ww_waves ww_waves_wind(float wind, float heading_deg, float fetch) {
  ww_waves w;
  memset(&w, 0, sizeof w);
  w.speed = 1;
  if (!(wind > 0 && wind <= 100 && fetch > 0 && fetch <= 1e7f && isfinite(heading_deg))) return w;
  /* fetch limited significant height and peak length; a k^-3 spectrum integrated over log bands keeps the total
   * variance, so the four waves together are as tall as the sea they stand for */
  float scale = wind * wind / 9.81f;
  if (scale < 1e-5f) return w;
  float reach = fetch / scale;
  float hs = scale * fminf(0.21f, 0.0016f * sqrtf(reach));
  float peak = scale * fminf(8, 0.012f * ww_pow(reach, 0.66f));
  static const float spread[4] = { -9, 14, -27, 39 };
  float energy[4] = { 0 }, sum = 0;
  for (int i = 0; i < 4; i++) {
    float moment = 0;
    for (int j = 0; j < 12; j++) {
      float k = 0.55f * ww_pow(2, (float)i + ((float)j + 0.5f) / 12);
      float e = ww_exp(-1.25f / (k * k)) / (k * k);
      energy[i] += e;
      moment += k * e;
    }
    sum += energy[i];
    w.wave[i].direction_deg = heading_deg + spread[i];
    w.wave[i].wavelength = peak * energy[i] / moment;
    w.wave[i].steepness = 0.46f;
  }
  for (int i = 0; i < 4; i++) w.wave[i].amplitude = hs * sqrtf(energy[i] / (8 * sum));
  w.count = 4;
  return w;
}

/* waves.h: an ocean surface as a sum of up to four Gerstner waves, with
 * the height, normal and the water's own velocity at any point, at any time.
 *
 * Gameplay floats on this function, never on the drawn mesh, so a boat bobs
 * the same at every quality setting and on every host (every step is + - * /,
 * sqrt and ww_sincos). Draw the surface by displacing a grid with
 * ww_waves_displace, or with the same sums in a vertex shader.
 * Lifted from cartwheel-engine's water (MIT, see NOTICE). */
#ifndef WW_WAVES_H
#define WW_WAVES_H

#define WW_WAVES_MAX 4

typedef struct {
  float wavelength;    /* metres crest to crest; 0: off */
  float amplitude;     /* metres */
  float steepness;     /* 0 (round swell) .. 1 (sharp crests); shared out so crests never loop */
  float direction_deg; /* the way the wave travels, degrees from +x toward +z */
} ww_wave;

typedef struct {
  ww_wave wave[WW_WAVES_MAX];
  int count;
  float speed; /* time scale; 0 or 1: real deep water speed */
} ww_waves;

/* the waves at one time, ready to evaluate many points */
typedef struct {
  int n;
  float dx[WW_WAVES_MAX], dz[WW_WAVES_MAX], k[WW_WAVES_MAX], a[WW_WAVES_MAX];
  float q[WW_WAVES_MAX], ph[WW_WAVES_MAX], om[WW_WAVES_MAX];
  /* optional shelter: a grid over the water (mask_nx x mask_nz across mask_sx x mask_sz metres,
   * centred on the origin) scaling each wave by 1 + (mask - 1) * shelter[i]; NULL: full height */
  const float *mask;
  int mask_nx, mask_nz;
  float mask_sx, mask_sz;
  float shelter[WW_WAVES_MAX];
} ww_wave_eval;

typedef struct {
  float height;      /* metres above the rest level */
  float normal[3];   /* unit, up is +y */
  float velocity[3]; /* the water's own motion there, m/s: what drag and buoyancy push against */
} ww_water_sample;

/* prepare the waves at time t (seconds); the phases are reduced in double, so a long session stays
 * exact. Zero e once before the first prepare (ww_wave_eval e = {0}); the shelter mask set on it
 * stays across prepares. */
/* a sea raised by the wind: four bands of a fetch limited spectrum, so a game sets its water from one wind speed
 * (m/s, up to 100), the way it blows (degrees, as direction_deg) and the open water it has crossed (metres).
 * No wind or a value out of range gives calm water. Ported from cartwheel-engine's cw_water_wind_spectrum (MIT) */
ww_waves ww_waves_wind(float wind, float heading_deg, float fetch);
void ww_waves_prepare(const ww_waves *w, double t, ww_wave_eval *e);
/* where the surface point that rests at (x0, z0) has moved to, its normal and velocity (either may be NULL) */
void ww_waves_displace(const ww_wave_eval *e, float x0, float z0, float out[3], float normal[3], float velocity[3]);
/* the surface over the world point (x, z): finds the rest point that lands there, then samples it */
void ww_waves_sample(const ww_wave_eval *e, float x, float z, ww_water_sample *out);
/* the surface height over (x, z) */
float ww_waves_height(const ww_wave_eval *e, float x, float z);

#endif

/* ripples.h: wakes, splashes and rain on the water, a height field stepped
 * on the fixed clock that follows the player. It is for looks: bodies float
 * on the waves (waves.h), so play never depends on the grid's resolution.
 * Draw it as a texture (red: height in metres, green: foam 0..1) added to
 * the surface. Lifted from cartwheel-engine's water (MIT, see NOTICE). */
#ifndef WW_RIPPLES_H
#define WW_RIPPLES_H
#include <stdbool.h>
#include <stdint.h>

typedef struct {
  /* set before ww_ripples_init (ww_ripples_defaults fills them) */
  int cells;               /* across the longer side, 8 .. 512 */
  float size_x, size_z;    /* metres the grid covers */
  float speed;             /* wave speed, m/s */
  float damping;           /* per second */
  float foam_fade;         /* per second */
  float foam_spread;       /* m/s: how fast a wake's foam widens as it fades; 0: never */
  float rain;              /* drops a second over the whole grid */
  float rain_size, rain_strength;
  /* kept by ripples.c */
  int nx, nz;
  float cx, cz;            /* the grid's centre in world x, z */
  float *h, *v, *f;        /* height, velocity, foam: nx * nz, row z */
  float rain_acc;
  bool awake;
} ww_ripples;

void ww_ripples_defaults(ww_ripples *r);
/* allocate the grid centred at (x, z); false when out of memory */
bool ww_ripples_init(ww_ripples *r, float x, float z);
void ww_ripples_free(ww_ripples *r);
/* a round dent: depth metres at the centre, radius metres, foam 0..1 */
void ww_ripples_splash(ww_ripples *r, float x, float z, float radius, float depth, float foam);
/* a moving body's trough: two dents along the path it swept this step */
void ww_ripples_wake(ww_ripples *r, float x, float z, float vx, float vz, float radius, float depth, float foam, float dt);
/* keep the grid around a point, in whole cells so it stays fixed to the world */
void ww_ripples_follow(ww_ripples *r, float x, float z);
/* one fixed step; tick seeds the rain, so a replay rains the same drops */
void ww_ripples_step(ww_ripples *r, float dt, uint32_t tick);
/* the ripple height and foam at a world point (0 off the grid) */
float ww_ripples_height(const ww_ripples *r, float x, float z);
float ww_ripples_foam(const ww_ripples *r, float x, float z);

#endif

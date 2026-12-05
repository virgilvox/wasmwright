/* dmath.h: deterministic transcendentals and easing. Built from + - * / and
 * sqrt only, which IEEE makes exact on every target (compile with
 * -ffp-contract=off), so a sim that uses these instead of libm's sinf or expf
 * gives identical results in a browser, on desktop and on the station.
 * sin, cos, exp, ln and atan are within about 2.5 ulp; pow, built on exp and ln,
 * within about 20. Lifted from cartwheel-engine (MIT, see NOTICE). */
#ifndef WW_DMATH_H
#define WW_DMATH_H

#define WW_PI 3.14159265358979323846f
#define WW_TAU 6.28318530717958647692f

float ww_sin(float x);
float ww_cos(float x);
void ww_sincos(float x, float *s, float *c); /* both for the cost of one */
float ww_atan(float x);                      /* (-pi/2, pi/2) */
float ww_atan2(float y, float x);            /* (-pi, pi], 0 for (0, 0) */
float ww_asin(float x);
float ww_acos(float x);
float ww_exp(float x);                       /* +inf above 88.72, 0 below -103.97 */
float ww_ln(float x);
float ww_pow(float x, float y);              /* x < 0 needs an integral y, else NaN */
float ww_wrap_angle(float a);                /* to [-pi, pi) */

typedef enum {
  WW_EASE_LINEAR, WW_EASE_IN_QUAD, WW_EASE_OUT_QUAD, WW_EASE_IN_OUT_QUAD, WW_EASE_IN_CUBIC, WW_EASE_OUT_CUBIC,
  WW_EASE_IN_OUT_CUBIC, WW_EASE_IN_SINE, WW_EASE_OUT_SINE, WW_EASE_IN_OUT_SINE, WW_EASE_OUT_BACK, WW_EASE_OUT_ELASTIC,
  WW_EASE_OUT_BOUNCE, WW_EASE_COUNT
} ww_ease;
float ww_ease_apply(ww_ease e, float t); /* t clamped to [0, 1]; an unknown e is linear */

#endif

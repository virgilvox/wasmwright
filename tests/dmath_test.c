// sources: core/dmath.c
#include "check.h"
#include "dmath.h"

int main(void) {
  /* against libm, across a wide range: a few ulp is the promise */
  for (float x = -50.0f; x < 50.0f; x += 0.137f) {
    CHECK_NEAR(ww_sin(x), sin(x), 2e-6);
    CHECK_NEAR(ww_cos(x), cos(x), 2e-6);
  }
  for (float y = -3; y < 3; y += 0.21f)
    for (float x = -3; x < 3; x += 0.23f) CHECK_NEAR(ww_atan2(y, x), atan2(y, x), 3e-6);
  for (float x = -20; x < 20; x += 0.31f) CHECK_NEAR(ww_exp(x) / exp(x), 1.0, 2e-6);
  for (float x = 0.01f; x < 1000; x *= 1.37f) CHECK_NEAR(ww_ln(x), log(x), 2e-6);
  CHECK_NEAR(ww_pow(2, 10), 1024, 1e-3);
  CHECK(ww_pow(-2, 0.5f) != ww_pow(-2, 0.5f)); /* NaN */
  CHECK(ww_atan2(0, 0) == 0);
  CHECK_NEAR(ww_wrap_angle(7.0f), 7.0 - 2 * M_PI, 1e-5);
  /* easing: ends fixed, clamped outside [0, 1] */
  for (int e = 0; e < WW_EASE_COUNT; e++) {
    CHECK_NEAR(ww_ease_apply((ww_ease)e, 0), 0, 1e-6);
    CHECK_NEAR(ww_ease_apply((ww_ease)e, 1), 1, 1e-5);
    CHECK_NEAR(ww_ease_apply((ww_ease)e, 2), 1, 1e-5);
  }
  return check_done("dmath");
}

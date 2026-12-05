// sources: core/rng.c core/step.c
#include "check.h"
#include "rng.h"
#include "step.h"

static int fired[8], nfired;
static void mark(void *u) { fired[nfired++] = (int)(long)u; }
static int updates;
static void count(float dt, void *u) { (void)u; CHECK_NEAR(dt, 1.0 / 60, 1e-6); updates++; }

int main(void) {
  /* one seed and name gives one stream; another name gives another */
  ww_rng a = ww_rng_make(7, "play"), b = ww_rng_make(7, "play"), c = ww_rng_make(7, "looks");
  int same = 1, differ = 0;
  for (int i = 0; i < 100; i++) {
    uint32_t x = ww_rng_u32(&a), y = ww_rng_u32(&b), z = ww_rng_u32(&c);
    same &= x == y;
    differ |= x != z;
  }
  CHECK(same);
  CHECK(differ);
  /* mulberry32 from seed 1 with no name: the same first number as sim.js's mulberry32(1) */
  ww_rng m = ww_rng_make(1, NULL);
  CHECK(ww_rng_u32(&m) == 2693262067u);
  CHECK(ww_rng_u32(&m) == 11749833u);
  ww_rng r = ww_rng_make(3, "range");
  for (int i = 0; i < 1000; i++) {
    float f = ww_rng_f(&r);
    CHECK(f >= 0 && f < 1);
    int k = ww_rng_int(&r, 6);
    CHECK(k >= 0 && k < 6);
  }

  /* timers fire on their step, in the order set; the update follows them */
  ww_clock clk;
  ww_clock_init(&clk);
  ww_after(&clk, 0.5f, mark, (void *)1L);
  ww_after(&clk, 0.25f, mark, (void *)2L);
  ww_after(&clk, 0.5f, mark, (void *)3L);
  for (int i = 0; i < 15; i++) ww_step_once(&clk, count, NULL);
  CHECK(nfired == 1 && fired[0] == 2);
  for (int i = 0; i < 15; i++) ww_step_once(&clk, count, NULL);
  CHECK(nfired == 3 && fired[1] == 1 && fired[2] == 3);
  CHECK(updates == 30);
  CHECK_NEAR(ww_clock_time(&clk), 0.5, 1e-5);

  /* real seconds become whole steps; a long stall runs at most max_steps */
  ww_clock_init(&clk);
  updates = 0;
  CHECK(ww_step_advance(&clk, 1.0f / 120, count, NULL) == 0);
  CHECK(ww_step_advance(&clk, 1.0f / 120, count, NULL) == 1);
  CHECK(ww_step_advance(&clk, 5.0f, count, NULL) == 6);
  return check_done("core");
}

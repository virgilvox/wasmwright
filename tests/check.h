/* check.h: the smallest test harness. CHECK(cond) counts a failure and says
 * where; a test file's main returns check_done(). */
#ifndef WW_CHECK_H
#define WW_CHECK_H
#include <stdio.h>
#include <math.h>

static int check_failed, check_count;

#define CHECK(cond) do { check_count++; if (!(cond)) { check_failed++; \
  fprintf(stderr, "%s:%d: CHECK(%s) failed\n", __FILE__, __LINE__, #cond); } } while (0)
#define CHECK_NEAR(a, b, eps) CHECK(fabs((double)(a) - (double)(b)) <= (eps))

static int check_done(const char *name) {
  printf("%-20s %d checks, %d failed\n", name, check_count, check_failed);
  return check_failed ? 1 : 0;
}

#endif

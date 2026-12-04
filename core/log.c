/* log.c: ww_log over wasmcart's wc_log. */
#include "ww.h"
#include <stdarg.h>
#include <stdio.h>
#include "wasmcart.h"

void ww_log(const char *fmt, ...) {
  char b[1024];
  va_list ap;
  va_start(ap, fmt);
  int n = vsnprintf(b, sizeof b, fmt, ap);
  va_end(ap);
  if (n < 0) return;
  if (n >= (int)sizeof b) n = sizeof b - 1;
  wc_log(b, (unsigned)n);
}

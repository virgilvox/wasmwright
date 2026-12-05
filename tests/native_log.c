/* native_log.c: ww_log for tests run natively, to stderr. */
#include "ww.h"
#include <stdarg.h>
#include <stdio.h>

void ww_log(const char *fmt, ...) {
  va_list ap;
  va_start(ap, fmt);
  vfprintf(stderr, fmt, ap);
  va_end(ap);
  fputc('\n', stderr);
}

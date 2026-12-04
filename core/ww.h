/* ww.h: what every wasmwright module shares. Kept small: a module includes
 * this and its own header, never a game's. */
#ifndef WW_H
#define WW_H

/* printf-style line to the host's log (wasmcart's wc_log), cut at 1023 bytes */
void ww_log(const char *fmt, ...) __attribute__((format(printf, 1, 2)));

#endif

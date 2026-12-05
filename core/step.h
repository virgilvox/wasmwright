/* step.h: a fixed step clock with timers in step time.
 *
 * Play moves in whole steps of 1/60 s, whatever the display's rate: a frame
 * turns its real seconds into steps (ww_step_advance), and timers count
 * steps, never wall time, so the same input plays the same game anywhere. */
#ifndef WW_STEP_H
#define WW_STEP_H
#include <stdint.h>

#define WW_STEP_HZ 60
#define WW_STEP_DT (1.0f / WW_STEP_HZ)
#define WW_TIMERS 64

typedef void (*ww_timer_fn)(void *user);

typedef struct {
  uint32_t frame;  /* steps run so far */
  float carry;     /* real seconds not yet turned into a step */
  int max_steps;   /* most steps one frame may run (a stalled tab runs a few, not hundreds) */
  struct { uint32_t at, order; ww_timer_fn fn; void *user; } timers[WW_TIMERS];
  int ntimers;
  uint32_t order;
} ww_clock;

void ww_clock_init(ww_clock *c);
/* seconds of step time so far */
float ww_clock_time(const ww_clock *c);
/* run fn on the step that reaches seconds from now (at least the next step); 0 when the table is full */
int ww_after(ww_clock *c, float seconds, ww_timer_fn fn, void *user);
/* one step: due timers fire (in the order they were set), then update(dt, user) */
void ww_step_once(ww_clock *c, void (*update)(float dt, void *user), void *user);
/* turn real seconds into whole steps; returns how many ran */
int ww_step_advance(ww_clock *c, float seconds, void (*update)(float dt, void *user), void *user);

#endif

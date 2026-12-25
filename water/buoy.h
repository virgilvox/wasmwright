/* buoy.h: floats a body on the waves. Each step, every probe point on the
 * body is compared with the water over it: a wet probe gets its share of
 * the displaced water's weight, upward at the probe, and a drag against its
 * velocity relative to the water's own; so a hull rides the swell, tips on
 * a crest and settles at its draft. With a ripple field it also leaves a
 * splash where it lands and a wake while it moves. Lifted from
 * cartwheel-engine's Buoyancy3D (MIT, see NOTICE). */
#ifndef WW_BUOY_H
#define WW_BUOY_H
#include "body.h"
#include "ripples.h"
#include "waves.h"

#define WW_BUOY_PROBES 32

typedef struct {
  ww_v3 probe[WW_BUOY_PROBES]; /* body space */
  int count;
  float volume;        /* m^3 displaced fully under */
  float probe_depth;   /* metres from dry to fully wet, per probe */
  float density;       /* kg/m^3; 1000 is water */
  float linear_drag;   /* N per m/s per fully wet probe */
  float flat_drag;     /* share of that drag along the surface (x, z), 0..1; 1: the same every way (ww_buoy_box
                        * sets 1; a ww_buoy filled by hand with it zero has no drag along the surface). A powered
                        * hull sets it 0 and brings its own keel and hull drag. */
  ww_v3 drag_area;     /* quadratic drag: coefficient times projected area, m^2, per body axis, shared by all probes,
                        * against the flow through the water (cartwheel's drag_area); zero or less turns an axis off.
                        * A hull's linear drag damps it at rest; this is what holds it back at speed */
  float angular_drag;  /* N m per rad/s, times the wet share */
  float splash, wake;  /* how much of each the body makes; 0: none */
  float submerged;     /* the wet share last step, 0..1 (read only) */
} ww_buoy;

/* probes at a box's eight corners pulled in to 90%, with its volume and a quarter of its height as depth. With
 * those, the bottom four are fully wet before the top four touch the water, so a body that floats on exactly half
 * its probes' share (a box of half water's density) rests anywhere across that band; give such a body more probes
 * or a deeper probe_depth. Drag scales with the volume, so a crate a metre across settles in a few seconds. */
void ww_buoy_box(ww_buoy *b, ww_v3 size);
/* add the water's forces to the body for this step (before ww_body_step); ripples may be NULL */
void ww_buoy_apply(ww_buoy *b, ww_body *body, const ww_wave_eval *waves, float gravity, ww_ripples *ripples, float dt);

#endif

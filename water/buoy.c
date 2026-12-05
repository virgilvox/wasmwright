/* buoy.c: buoyancy probes (buoy.h). Lifted from cartwheel-engine
 * src/water/buoyancy.c (MIT, Luis Montes; see NOTICE). */
#include "buoy.h"
#include <string.h>

void ww_buoy_box(ww_buoy *b, ww_v3 s) {
  memset(b, 0, sizeof *b);
  for (int k = 0; k < 8; k++)
    b->probe[b->count++] = ww_v3_((k & 1 ? 0.45f : -0.45f) * s.x, (k & 2 ? 0.45f : -0.45f) * s.y,
                                  (k & 4 ? 0.45f : -0.45f) * s.z);
  b->volume = s.x * s.y * s.z;
  b->probe_depth = s.y * 0.25f > 0.01f ? s.y * 0.25f : 0.01f;
  b->density = 1000;
  /* cartwheel's 60 and 40 suit small props; scaled with the volume, a crate a metre across settles in a few
   * seconds instead of bobbing for twenty */
  float v = b->volume > 0.25f ? b->volume : 0.25f;
  b->linear_drag = 240 * v;
  b->flat_drag = 1;
  b->angular_drag = 160 * v;
  b->splash = b->wake = 1;
}

void ww_buoy_apply(ww_buoy *b, ww_body *body, const ww_wave_eval *waves, float gravity, ww_ripples *rip, float dt) {
  float was = b->submerged;
  b->submerged = 0;
  if (!b->count) return;
  float share = b->density * gravity * b->volume / (float)b->count;
  float wet_sum = 0;
  for (int i = 0; i < b->count; i++) {
    ww_v3 p = ww_body_to_world(body, b->probe[i]);
    ww_water_sample s;
    ww_waves_sample(waves, p.x, p.z, &s);
    float wet = (s.height - p.y) / b->probe_depth;
    if (wet <= 0) continue;
    if (wet > 1) wet = 1;
    wet_sum += wet;
    /* the probe's velocity relative to the water's */
    ww_v3 pv = ww_v3_sub(ww_body_point_velocity(body, p), ww_v3_(s.velocity[0], s.velocity[1], s.velocity[2]));
    float k = b->linear_drag * wet;
    float kf = k * b->flat_drag;
    ww_body_force_at(body, ww_v3_(-pv.x * kf, share * wet - pv.y * k, -pv.z * kf), p);
  }
  b->submerged = wet_sum / (float)b->count;
  if (b->submerged > 0) ww_body_torque(body, ww_v3_scale(body->angvel, -b->angular_drag * b->submerged));
  if (!rip) return;
  ww_v3 v = body->vel;
  float hs = sqrtf(v.x * v.x + v.z * v.z), vs = -v.y;
  float extent = sqrtf(b->volume) * 0.8f;
  if (extent < 0.2f) extent = 0.2f;
  if (b->splash > 0 && was < 0.02f && b->submerged >= 0.02f && (vs > 1.0f || hs > 3.0f)) {
    float sp = vs > hs ? vs : hs;
    float depth = b->splash * 0.05f * sp * (extent > 1.5f ? 1.5f : extent);
    ww_ripples_splash(rip, body->pos.x, body->pos.z, extent * 1.2f + 0.3f, depth > 0.9f ? 0.9f : depth, 1.0f);
  }
  if (b->wake > 0 && b->submerged > 0.05f && hs > 0.4f) {
    float depth = b->wake * 0.012f * hs * b->submerged;
    ww_ripples_wake(rip, body->pos.x, body->pos.z, v.x, v.z, extent * 0.9f + 0.2f, depth > 0.25f ? 0.25f : depth,
                    hs > 1.5f ? 0.8f : 0.4f, dt);
  }
}

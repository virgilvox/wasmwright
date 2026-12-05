// sources: core/dmath.c core/rng.c juice/hit.c ai/skill.c
#include "check.h"
#include "hit.h"
#include "skill.h"

int main(void) {
  ww_juice j;
  ww_juice_init(&j, NULL, 0, 1);
  int pair[2] = { 3, 7 };
  ww_hit_fx fx = ww_juice_hit(&j, WW_BAND_HEAVY, ww_v3_(0, 1, 0), ww_v3_(1, 0, 0), pair, 2);
  CHECK(fx.sparks == 20 && fx.rumble_ms == 120);
  /* scoped hit stop: the two who touched freeze, the defender longer, nobody else */
  CHECK(ww_juice_frozen(&j, 3) && ww_juice_frozen(&j, 7) && !ww_juice_frozen(&j, 0));
  for (int i = 0; i < 4; i++) ww_juice_step(&j, 1.0f / 60);
  CHECK(!ww_juice_frozen(&j, 3) && ww_juice_frozen(&j, 7));
  ww_juice_step(&j, 1.0f / 60);
  CHECK(!ww_juice_frozen(&j, 7));
  /* the camera kicks along the hit and settles */
  CHECK(ww_v3_len(ww_juice_camera(&j)) > 0.01f);
  for (int i = 0; i < 60; i++) ww_juice_step(&j, 1.0f / 60);
  CHECK(ww_v3_len(ww_juice_camera(&j)) < 0.002f);
  /* comfort: shake and rumble off */
  j.comfort = (ww_comfort){ 0, 1, 0 };
  fx = ww_juice_hit(&j, WW_BAND_HUGE, ww_v3_(0, 0, 0), ww_v3_(0, 0, 0), NULL, 0);
  CHECK(j.shake_amp == 0 && fx.rumble_ms == 0 && fx.rumble_lo == 0);
  CHECK(ww_juice_frozen(&j, 12)); /* nobody named: a global freeze */
  /* slow motion holds, then eases back to 1 */
  ww_juice_slowmo(&j, 0.2f, 10, 20);
  CHECK_NEAR(ww_juice_timescale(&j), 0.2, 1e-6);
  for (int i = 0; i < 15; i++) ww_juice_step(&j, 1.0f / 60);
  CHECK(ww_juice_timescale(&j) > 0.2f && ww_juice_timescale(&j) < 1);
  for (int i = 0; i < 20; i++) ww_juice_step(&j, 1.0f / 60);
  CHECK(ww_juice_timescale(&j) == 1);

  /* skill: harder levels see sooner and guard more; a blend sits between */
  CHECK(WW_SKILLS[WW_SKILL_EXTREME].react < WW_SKILLS[WW_SKILL_ROOKIE].react);
  ww_skill mid = ww_skill_lerp(&WW_SKILLS[0], &WW_SKILLS[2], 0.5f);
  CHECK(mid.block > WW_SKILLS[0].block && mid.block < WW_SKILLS[2].block);
  /* the perception ring: a brain reading 5 frames late sees frame n - 5 */
  int store[WW_SEEN_FRAMES];
  ww_seen seen;
  ww_seen_init(&seen, store, sizeof(int), WW_SEEN_FRAMES);
  CHECK(ww_seen_at(&seen, 0) == NULL);
  for (int f = 0; f < 100; f++) ww_seen_push(&seen, &f);
  CHECK(*(const int *)ww_seen_at(&seen, 0) == 99);
  CHECK(*(const int *)ww_seen_at(&seen, 5) == 94);
  CHECK(*(const int *)ww_seen_at(&seen, 1000) == 100 - WW_SEEN_FRAMES);
  return check_done("juice and skill");
}

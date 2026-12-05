/* skill.c: CPU skill (skill.h). */
#include "skill.h"
#include <string.h>

/* react frames from the levels' reaction seconds at 60 Hz (0.55, 0.32, 0.16 s) */
const ww_skill WW_SKILLS[WW_SKILL_LEVELS] = {
  { "ROOKIE", 33, 0.22f, 0.06f, 0.55f, 0.35f, 0.40f, 0.20f },
  { "JOURNEYMAN", 19, 0.48f, 0.16f, 0.85f, 0.60f, 0.70f, 0.10f },
  { "EXTREME", 10, 0.70f, 0.28f, 1.20f, 0.85f, 0.95f, 0.03f },
};

ww_skill ww_skill_lerp(const ww_skill *a, const ww_skill *b, float t) {
  t = t < 0 ? 0 : t > 1 ? 1 : t;
#define L(f) (a->f + (b->f - a->f) * t)
  ww_skill s = { t < 0.5f ? a->name : b->name, (int)(L(react) + 0.5f), L(block), L(dodge), L(aggression), L(combo), L(punish), L(aim) };
#undef L
  return s;
}

void ww_seen_init(ww_seen *s, void *storage, size_t size, int frames) {
  s->buf = storage;
  s->size = size;
  s->frames = frames > 0 ? frames : 1;
  s->head = s->count = 0;
}

void ww_seen_push(ww_seen *s, const void *snap) {
  memcpy(s->buf + (size_t)s->head * s->size, snap, s->size);
  s->head = (s->head + 1) % s->frames;
  if (s->count < s->frames) s->count++;
}

const void *ww_seen_at(const ww_seen *s, int late) {
  if (s->count == 0) return NULL;
  if (late < 0) late = 0;
  if (late > s->count - 1) late = s->count - 1;
  int i = (s->head - 1 - late + s->frames * 2) % s->frames;
  return s->buf + (size_t)i * s->size;
}

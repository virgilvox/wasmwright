/* race.c: the race (race.h). */
#include "race.h"
#include <math.h>
#include <string.h>

static float clampf(float x, float lo, float hi) { return x < lo ? lo : x > hi ? hi : x; }

void ww_race_init(ww_race *race, const ww_track *track, int laps) {
  memset(race, 0, sizeof *race);
  race->track = track;
  race->laps = laps > 0 ? laps : 1;
}

int ww_race_join(ww_race *race, bool human) {
  for (int i = 0; i < WW_RACERS; i++)
    if (!race->r[i].on) {
      memset(&race->r[i], 0, sizeof race->r[i]);
      race->r[i].on = true;
      race->r[i].human = human;
      race->r[i].hint = -1;
      race->r[i].place = i + 1;
      return i;
    }
  return -1;
}

void ww_race_update(ww_race *race, int i, ww_v3 pos, bool grounded) {
  ww_racer *k = &race->r[i];
  const ww_track *t = race->track;
  float L = t->length;
  race->events[i] = 0;
  ww_track_locate(t, pos, k->hint, &k->loc);
  k->hint = k->loc.i;
  if (!k->started) {
    /* the grid sits before the line: a start behind s = 0 counts from below zero */
    k->prev_ms = k->loc.ms;
    k->prog = t->circuit && k->loc.ms > L * 0.5f ? k->loc.ms - L : k->loc.ms;
    k->started = true;
  }
  float ds = k->loc.ms - k->prev_ms;
  if (t->circuit) {
    if (ds > L * 0.5f) ds -= L;
    if (ds < -L * 0.5f) ds += L;
  }
  if (fabsf(ds) < 40.0f) k->prog += ds; /* a jump moves forty metres a tick at most; more is a re-locate */
  k->prev_ms = k->loc.ms;
  if (!k->finished && k->prog >= (float)race->laps * L - 0.5f) {
    k->finished = true;
    k->finish_tick = race->tick;
    race->finished_count++;
    float last = (float)(race->tick - k->lap_start_tick) / 60.0f;
    if (race->laps > 1 && (k->best_lap == 0 || last < k->best_lap)) k->best_lap = last;
    race->events[i] |= WW_RACE_EV_FINISH;
  }
  int lap_now = k->prog < 0 ? 0 : (int)(k->prog / L) + 1;
  if (lap_now > race->laps) lap_now = race->laps;
  if (lap_now > k->lap) {
    float secs = (float)(race->tick - k->lap_start_tick) / 60.0f;
    if (lap_now > 1 && (k->best_lap == 0 || secs < k->best_lap)) k->best_lap = secs;
    k->lap = lap_now;
    k->lap_start_tick = race->tick;
    if (lap_now > 1) race->events[i] |= WW_RACE_EV_LAP;
  }
  /* a safe place to come back to: on the road, in its width, not at a jump, held a moment */
  const ww_tsample *ts = &t->s[k->loc.i];
  if (grounded && k->loc.br < 0 && k->loc.on_road && fabsf(k->loc.lat) < ts->hw - 0.5f && !(ts->flags & (WW_TF_GAP | WW_TF_RAMP))) {
    if (++k->safe_hold >= 24) {
      k->last_safe_s = k->loc.s;
      k->safe_hold = 0;
    }
  } else k->safe_hold = 0;
}

void ww_race_rank(ww_race *race) {
  int idx[WW_RACERS], n = 0;
  for (int i = 0; i < WW_RACERS; i++)
    if (race->r[i].on) idx[n++] = i;
  /* finishers first in finish order, then by progress; an insertion sort keeps ties in index order */
  for (int a = 1; a < n; a++) {
    int x = idx[a], b = a - 1;
    while (b >= 0) {
      const ww_racer *p = &race->r[idx[b]], *q = &race->r[x];
      bool later;
      if (p->finished && q->finished) later = q->finish_tick < p->finish_tick;
      else if (p->finished) later = false;
      else if (q->finished) later = true;
      else later = q->prog > p->prog;
      if (!later) break;
      idx[b + 1] = idx[b];
      b--;
    }
    idx[b + 1] = x;
  }
  for (int a = 0; a < n; a++) {
    ww_racer *k = &race->r[idx[a]];
    if (k->place != a + 1) race->events[idx[a]] |= WW_RACE_EV_PLACE;
    k->place = a + 1;
  }
  race->tick++;
}

float ww_race_catch_up(const ww_race *race, int i) {
  const ww_racer *k = &race->r[i];
  if (k->human) {
    /* a human behind the pack gets up to 6% more top speed (full at 40 m back), and by place from 6th */
    float lead = k->prog;
    for (int j = 0; j < WW_RACERS; j++)
      if (race->r[j].on && race->r[j].prog > lead) lead = race->r[j].prog;
    float rb = clampf((lead - k->prog) / 660.0f, 0, 0.06f);
    if (k->place >= 6 && 0.02f * (float)(k->place - 4) > rb) rb = 0.02f * (float)(k->place - 4);
    return rb;
  }
  /* a CPU behind the leading human gets up to 4% more, ahead of it up to 12% less (full at 60 m clear) */
  float lead = -1e9f;
  for (int j = 0; j < WW_RACERS; j++)
    if (race->r[j].on && race->r[j].human && race->r[j].prog > lead) lead = race->r[j].prog;
  if (lead < -1e8f) return 0;
  float d = lead - k->prog;
  return d >= 0 ? (d / 900.0f < 0.04f ? d / 900.0f : 0.04f) : -(-d / 500.0f < 0.12f ? -d / 500.0f : 0.12f);
}

ww_kart_road ww_race_road(const ww_race *race, int i) {
  const ww_racer *k = &race->r[i];
  const ww_track *t = race->track;
  const ww_tsample *ts = &t->s[k->loc.i];
  ww_tsample m = ww_track_at_loc(t, &k->loc, 0);
  ww_kart_road road = { ts->flags, m.u, 0 };
  bool gap = (ts->flags & WW_TF_GAP) || (t->s[ww_track_next(t, k->loc.i)].flags & WW_TF_GAP);
  bool loop = (ts->flags & (WW_TF_LOOP | WW_TF_WALLTURN)) != 0;
  float lat_over = fabsf(k->loc.lat) - m.hw;
  if (!gap && lat_over < (loop ? 6.0f : 2.5f) && k->loc.height > -1.0f) {
    float reach = loop ? 7.0f : 3.0f;
    road.attach = clampf((reach - k->loc.height) / 0.9f, 0, 1);
  }
  if (loop) road.flags |= WW_KART_LOOP;
  return road;
}

bool ww_race_ground(void *user, ww_v3 from, ww_v3 dir, float len, ww_v3 *point, ww_v3 *normal, float *frac) {
  ww_track_ground *g = user;
  ww_track_loc l;
  ww_track_locate(g->track, from, g->hint, &l);
  g->hint = l.i;
  if (g->track->s[l.i].flags & WW_TF_GAP) return false;
  ww_tsample s = ww_track_at_loc(g->track, &l, 0);
  float denom = ww_v3_dot(dir, s.u);
  if (denom > -1e-4f) return false;
  float d = ww_v3_dot(ww_v3_sub(s.p, from), s.u) / denom;
  if (d < 0 || d > len) return false;
  ww_v3 hit = ww_v3_mad(from, dir, d);
  if (fabsf(ww_v3_dot(ww_v3_sub(hit, s.p), s.r)) > s.hw + 0.5f) return false;
  *point = hit;
  *normal = s.u;
  *frac = d / len;
  return true;
}

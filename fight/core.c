/* core.c: the fighting core (core.h). Hit resolution follows KEYHOLDER's
 * land_blow and hurt (fight.c) and COFFEE & KILL's fighter_take_hit. */
#include "core.h"
#include "dmath.h"
#include <string.h>

/* KEYHOLDER: a wide front guard, a parry on a fresh guard, a guard pool that breaks, flinch armour, perfect dodges */
const ww_fight_rules WW_FIGHT_KEYHOLDER = {
  .front = -0.25f, .chip = 0.12f, .parry_window = 0.2f, .parry_stagger = 1.05f,
  .guard_pool = 30, .guard_light = 1.3f, .guard_heavy = 2.2f, .break_hurt = 0.35f, .break_stagger = 0.95f,
  .flinch_limit = 3, .flinch_armour = 1.1f,
  .meter_max = 100, .meter_take = 0.35f, .meter_block = 0, .meter_parry = 24,
  .dodge_time = 0.45f, .dodge_iframes = 0.38f, .dodge_cooldown = 0.3f, .dodge_speed = 7.2f,
  .perfect_window = 0.34f, .meter_perfect = 14,
  .buffer = 0.36f, .combo_timeout = 2.2f, .hurt_iframes = 0.22f,
};

/* COFFEE & KILL: a narrower guard that only chips, a kick that breaks it, blows in a row that hurt less */
const ww_fight_rules WW_FIGHT_COFFEE = {
  .front = 0.15f, .chip = 0.12f, .break_hurt = 0.7f, .break_stagger = 0.5f,
  .chain_decay = 0.14f, .chain_floor = 0.45f,
  .meter_max = 100, .meter_take = 0.8f, .meter_block = 4,
  .dodge_time = 0.46f, .dodge_iframes = 0.4f, .dodge_cooldown = 0.7f, .dodge_speed = 6.2f,
  .buffer = 0.3f, .combo_timeout = 2.2f,
};

static float clampf(float x, float lo, float hi) { return x < lo ? lo : x > hi ? hi : x; }

void ww_fighter_init(ww_fighter *f, const ww_moveset *set, const ww_fight_rules *rules, float hp) {
  memset(f, 0, sizeof *f);
  f->set = set;
  f->rules = rules;
  f->hp = f->hp_max = hp;
  f->guard_hp = rules->guard_pool;
  f->move = -1;
  f->facing = ww_v3_(0, 0, 1);
}

const ww_move *ww_fighter_move(const ww_fighter *f) { return f->move >= 0 ? &f->set->moves[f->move] : NULL; }

static void set_state(ww_fighter *f, int s) {
  f->state = s;
  f->t = 0;
}

static void start_move(ww_fighter *f, int mv) {
  f->move = mv;
  f->clip = f->set->moves[mv].from;
  f->landed = false;
  f->buffered = 0;
  set_state(f, WW_F_ATTACK);
}

/* the chain a press starts from rest */
static int opener(const ww_fighter *f, int press) {
  return press & WW_PRESS_HEAVY ? f->set->heavy : press & WW_PRESS_KICK ? f->set->kick : press & WW_PRESS_LIGHT ? f->set->light : -1;
}

/* the chain a move belongs to, by the opener at or before it: the chains sit in the set one after another */
static int chain_of(const ww_moveset *s, int mv) {
  int best = -1, starts[3] = { s->light, s->heavy, s->kick };
  for (int i = 0; i < 3; i++)
    if (starts[i] >= 0 && starts[i] <= mv && (best < 0 || starts[i] > best)) best = starts[i];
  return best;
}

/* the move a press leads to at the cancel point: the next link of the same chain, a fresh
 * opener of another chain, or -1 when the chain is spent (the finisher plays out and the
 * press waits in the buffer) */
static int follow_up(const ww_fighter *f, int press) {
  int start = opener(f, press);
  if (start < 0) return -1;
  if (chain_of(f->set, f->move) != start) return start;
  return f->set->moves[f->move].next;
}

static bool can_act(const ww_fighter *f) {
  return f->state == WW_F_IDLE || f->state == WW_F_GUARD;
}

void ww_fighter_step(ww_fighter *f, ww_fighter_input in, float dt) {
  const ww_fight_rules *r = f->rules;
  f->t += dt;
  if (f->inv > 0) f->inv -= dt;
  if (f->armour > 0) f->armour -= dt;
  if (f->parry_t > 0) f->parry_t -= dt;
  if (f->dodge_cd > 0) f->dodge_cd -= dt;
  if (f->flinch_t > 0 && (f->flinch_t -= dt) <= 0) f->flinch = 0;
  if (f->combo_t > 0 && (f->combo_t -= dt) <= 0) f->combo = 0;
  if (f->buffered && (f->buffer_t -= dt) <= 0) f->buffered = 0;
  /* the push dies away; the game moves the body by it */
  float k = 1 - clampf(dt * 6, 0, 1);
  f->push = ww_v3_scale(f->push, k);
  if (f->state == WW_F_KO) return;

  int press = in.press & (WW_PRESS_LIGHT | WW_PRESS_HEAVY | WW_PRESS_KICK);
  if (in.press & WW_PRESS_DODGE && f->dodge_cd <= 0 && (can_act(f) || f->state == WW_F_ATTACK)) {
    ww_v3 d = ww_v3_len(in.dodge_dir) > 0.1f ? ww_v3_norm(in.dodge_dir) : ww_v3_scale(f->facing, -1);
    f->push = ww_v3_scale(d, r->dodge_speed);
    f->inv = r->dodge_iframes;
    f->dodge_cd = r->dodge_cooldown;
    f->move = -1;
    f->buffered = 0;
    set_state(f, WW_F_DODGE);
    return;
  }
  if (press) {
    f->buffered = press;
    f->buffer_t = r->buffer;
  }
  switch (f->state) {
  case WW_F_IDLE:
  case WW_F_GUARD:
    if (f->buffered) {
      int mv = opener(f, f->buffered);
      if (mv >= 0) start_move(f, mv);
      break;
    }
    if (in.guard && f->state == WW_F_IDLE) {
      set_state(f, WW_F_GUARD);
      if (r->parry_window > 0) f->parry_t = r->parry_window;
    } else if (!in.guard && f->state == WW_F_GUARD) {
      set_state(f, WW_F_IDLE);
    }
    break;
  case WW_F_ATTACK: {
    const ww_move *m = ww_fighter_move(f);
    f->clip += dt * (f->set->rate > 0 ? f->set->rate : 1);
    if (f->clip < m->hit1) f->push = ww_v3_scale(f->facing, m->lunge);
    if (f->buffered && f->clip >= m->cancel) {
      int mv = follow_up(f, f->buffered);
      if (mv >= 0) {
        start_move(f, mv);
        break;
      }
    }
    if (f->clip >= m->to) {
      f->move = -1;
      set_state(f, in.guard ? WW_F_GUARD : WW_F_IDLE);
    }
    break;
  }
  case WW_F_DODGE:
    if (f->t >= r->dodge_time) set_state(f, WW_F_IDLE);
    break;
  case WW_F_HIT:
  case WW_F_STAGGER:
  case WW_F_DOWN:
    if (f->t >= f->stun) set_state(f, WW_F_IDLE);
    break;
  }
}

bool ww_fighter_striking(const ww_fighter *f) {
  const ww_move *m = ww_fighter_move(f);
  return f->state == WW_F_ATTACK && m && !f->landed && f->clip >= m->hit0 && f->clip <= m->hit1;
}

bool ww_fight_in_reach(const ww_fighter *att, ww_v3 ap, ww_v3 dp) {
  const ww_move *m = ww_fighter_move(att);
  if (!m) return false;
  ww_v3 d = ww_v3_sub(dp, ap);
  d.y = 0;
  float dist = ww_v3_len(d), reach = m->reach > 0 ? m->reach : att->set->reach;
  if (dist > reach) return false;
  if (dist < 1e-3f) return true;
  return ww_v3_dot(ww_v3_scale(d, 1 / dist), att->facing) >= ww_cos(m->arc);
}

static void meter(ww_fighter *f, float add) {
  f->meter = clampf(f->meter + add, 0, f->rules->meter_max);
}

/* stagger: reeling, open, no i-frames */
static void stagger(ww_fighter *f, float secs) {
  f->move = -1;
  f->buffered = 0;
  f->stun = secs;
  f->inv = 0;
  set_state(f, WW_F_STAGGER);
}

ww_hit_result ww_fight_hit(ww_fighter *att, ww_fighter *def) {
  ww_hit_result out = { WW_HIT_NONE, 0, false, false };
  const ww_move *m = ww_fighter_move(att);
  if (!m || def->state == WW_F_KO) return out;
  att->landed = !(m->flags & WW_MOVE_MULTI);
  const ww_fight_rules *r = def->rules;
  float dmg = m->dmg * (att->set->dmg > 0 ? att->set->dmg : 1);
  ww_v3 dir = ww_v3_norm(ww_v3_(att->facing.x, 0, att->facing.z)); /* the blow travels along the attacker's facing */

  /* i-frames: a clean dodge; early in a dodge, a perfect one */
  if (def->inv > 0) {
    out.result = WW_HIT_DODGED;
    if (def->state == WW_F_DODGE && r->perfect_window > 0 && def->t < r->perfect_window) {
      out.perfect = true;
      meter(def, r->meter_perfect);
    }
    return out;
  }
  /* the guard: the blow must come from the front half */
  bool front = ww_v3_dot(def->facing, ww_v3_scale(dir, -1)) > r->front;
  if (def->state == WW_F_GUARD && front && !(m->flags & WW_MOVE_UNBLOCK)) {
    if (def->parry_t > 0) {
      def->parry_t = 0;
      stagger(att, r->parry_stagger);
      att->push = ww_v3_scale(dir, -3);
      meter(def, r->meter_parry);
      out.result = WW_HIT_PARRIED;
      return out;
    }
    bool breaks = (m->flags & WW_MOVE_BREAK) != 0;
    if (r->guard_pool > 0) def->guard_hp -= dmg * (m->flags & WW_MOVE_HEAVY ? r->guard_heavy : r->guard_light);
    def->push = ww_v3_scale(dir, m->kb * 0.6f);
    if (breaks || (r->guard_pool > 0 && def->guard_hp <= 0)) {
      float through = dmg * r->break_hurt;
      def->hp -= through;
      out.dmg = through;
      if (r->guard_pool > 0) def->guard_hp = r->guard_pool;
      if (def->hp <= 0) {
        def->hp = 0;
        def->move = -1;
        set_state(def, WW_F_KO);
        out.result = WW_HIT_KO;
        return out;
      }
      stagger(def, r->break_stagger);
      out.result = WW_HIT_BROKE;
      return out;
    }
    /* chip: never the blow that ends it */
    float chip = dmg * r->chip;
    if (chip > def->hp - 1) chip = def->hp - 1 > 0 ? def->hp - 1 : 0;
    def->hp -= chip;
    out.dmg = chip;
    meter(def, r->meter_block);
    out.result = WW_HIT_BLOCKED;
    return out;
  }

  /* the hit: blows in a row hurt less */
  if (r->chain_decay > 0) {
    float k = 1 - r->chain_decay * (float)def->chain;
    dmg *= k > r->chain_floor ? k : r->chain_floor;
  }
  def->chain++;
  def->hp -= dmg;
  out.dmg = dmg;
  meter(def, dmg * r->meter_take);
  meter(att, m->meter > 0 ? m->meter : att->set->meter);
  att->combo++;
  att->combo_t = att->rules->combo_timeout;
  def->combo = 0;
  def->push = ww_v3_scale(dir, m->kb);
  def->react = m->react;
  if (def->hp <= 0) {
    def->hp = 0;
    def->move = -1;
    set_state(def, WW_F_KO);
    out.result = WW_HIT_KO;
    return out;
  }
  out.result = WW_HIT_LANDED;
  /* armour: hurt, not stopped */
  if (def->armour > 0) {
    out.armoured = true;
    return out;
  }
  if (m->flags & WW_MOVE_KNOCK || m->react == WW_REACT_DOWN) {
    def->move = -1;
    def->buffered = 0;
    def->stun = m->stun;
    set_state(def, WW_F_DOWN);
    return out;
  }
  /* nobody is stun locked: past the limit a moment of armour, and the next blows only hurt */
  if (r->flinch_limit > 0) {
    def->flinch++;
    def->flinch_t = 1.3f;
    if (def->flinch > r->flinch_limit) {
      def->armour = r->flinch_armour;
      def->flinch = 0;
      out.armoured = true;
      return out;
    }
  }
  def->move = -1;
  def->buffered = 0;
  def->stun = m->stun;
  def->inv = r->hurt_iframes;
  set_state(def, WW_F_HIT);
  return out;
}

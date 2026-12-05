/* core.h: the fighting core. A fighter attacks, guards, dodges and takes
 * hits; this runs its clock and decides every blow, and the game draws it.
 *
 * Each step the game passes what was pressed (ww_fighter_input) and reads back
 * the state, the move and how far into it the fighter is (to play the clip), and
 * whether a blow is live (ww_fighter_striking). When a live blow reaches someone
 * (the game's geometry; ww_fight_in_reach helps), ww_fight_hit resolves it in a
 * fixed order: i-frames (and a perfect dodge), a guard over the front half with
 * chip that never ends the fight, a parry window that staggers the attacker, a
 * guard pool that breaks, then the hit with its damage, stun, knockback and the
 * victim's reaction. Nobody is stun locked: past a few flinches a fighter gets a
 * moment of armour (KEYHOLDER), and blows in a row hurt less (COFFEE & KILL).
 * Meter fills from landing blows, from blocking and parrying, and from taking
 * damage, a quiet comeback. All of that is a ww_fight_rules a game picks. */
#ifndef WW_FIGHT_CORE_H
#define WW_FIGHT_CORE_H
#include <stdbool.h>
#include "move.h"
#include "v3.h"

typedef struct {
  float front;          /* a guard covers a blow when dot(facing, toward the attacker) > this */
  float chip;           /* share of damage through a guard */
  float parry_window;   /* seconds after the guard goes up that a blow is parried; 0 none */
  float parry_stagger;  /* seconds the parried attacker reels */
  float guard_pool;     /* guard health; 0 none (a guard only chips) */
  float guard_light, guard_heavy; /* how much a blow drains the pool, times its damage */
  float break_hurt;     /* share of damage that goes through when a guard breaks */
  float break_stagger;  /* seconds a broken guard reels */
  int flinch_limit;     /* flinches before a moment of armour; 0 never */
  float flinch_armour;  /* seconds of that armour */
  float chain_decay;    /* each blow taken in a row hurts this much less; 0 none */
  float chain_floor;    /* the least a blow in a row still does, a share */
  float meter_max;
  float meter_take;     /* meter per point of damage taken */
  float meter_block, meter_parry;
  float dodge_time, dodge_iframes, dodge_cooldown, dodge_speed;
  float perfect_window; /* a blow that meets a dodge this early in it is a perfect dodge; 0 none */
  float meter_perfect;
  float buffer;         /* seconds a press waits for the cancel point */
  float combo_timeout;  /* seconds after the last landed blow the combo count resets */
  float hurt_iframes;   /* seconds of i-frames after taking a hit */
} ww_fight_rules;

/* KEYHOLDER's street fights and COFFEE & KILL's duels */
extern const ww_fight_rules WW_FIGHT_KEYHOLDER, WW_FIGHT_COFFEE;

enum { WW_F_IDLE, WW_F_ATTACK, WW_F_GUARD, WW_F_DODGE, WW_F_HIT, WW_F_STAGGER, WW_F_DOWN, WW_F_KO };
enum { WW_PRESS_LIGHT = 1, WW_PRESS_HEAVY = 2, WW_PRESS_KICK = 4, WW_PRESS_DODGE = 8 };

typedef struct {
  int press;        /* WW_PRESS_* that went down this step */
  bool guard;       /* the guard button held */
  ww_v3 dodge_dir;  /* where a dodge goes (world, flat); zero: straight back */
} ww_fighter_input;

typedef struct {
  const ww_moveset *set;
  const ww_fight_rules *rules;
  float hp, hp_max, meter, guard_hp;
  int state;
  float t;           /* seconds in this state */
  int move;          /* the move playing, -1 none */
  float clip;        /* where in its clip, seconds */
  bool landed;       /* this swing already connected */
  int buffered;      /* a WW_PRESS_* waiting for the cancel point */
  float buffer_t;
  float stun, inv, armour, parry_t, dodge_cd;
  int react;         /* WW_REACT_* of the last hit taken, for the game's clip */
  int flinch;
  float flinch_t;
  int chain;         /* blows taken in a row */
  int combo;         /* blows landed in a row */
  float combo_t;
  ww_v3 facing;      /* the game sets it each step (flat, unit) */
  ww_v3 push;        /* velocity from knockback, a lunge or a dodge: the game moves the body by it */
} ww_fighter;

void ww_fighter_init(ww_fighter *f, const ww_moveset *set, const ww_fight_rules *rules, float hp);
void ww_fighter_step(ww_fighter *f, ww_fighter_input in, float dt);
/* the move playing is in its hit window and has not connected yet */
bool ww_fighter_striking(const ww_fighter *f);
const ww_move *ww_fighter_move(const ww_fighter *f);

enum { WW_HIT_NONE, WW_HIT_DODGED, WW_HIT_PARRIED, WW_HIT_BLOCKED, WW_HIT_BROKE, WW_HIT_LANDED, WW_HIT_KO };
typedef struct {
  int result;        /* WW_HIT_* */
  float dmg;         /* what the defender lost */
  bool perfect;      /* a perfect dodge: the game may slow time */
  bool armoured;     /* it hurt but did not stop them */
} ww_hit_result;

/* att's live blow reaches def. Marks the swing as connected. */
ww_hit_result ww_fight_hit(ww_fighter *att, ww_fighter *def);
/* is def within the blow: in reach and inside the move's arc about att's facing */
bool ww_fight_in_reach(const ww_fighter *att, ww_v3 att_pos, ww_v3 def_pos);

#endif

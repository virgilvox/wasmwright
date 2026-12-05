// sources: fight/core.c fight/move.c core/dmath.c
#include "check.h"
#include "core.h"

static const float DT = 1.0f / 60;
static const ww_fighter_input NONE = { 0, false, { 0, 0, 0 } };

/* att at the origin facing +z, def a metre ahead facing back at it */
static void pair(ww_fighter *att, ww_fighter *def, const ww_fight_rules *r) {
  ww_fighter_init(att, &WW_MOVES_SWORD, r, 100);
  ww_fighter_init(def, &WW_MOVES_SWORD, r, 100);
  def->facing = ww_v3_(0, 0, -1);
}

static void press(ww_fighter *f, int p) {
  ww_fighter_input in = NONE;
  in.press = p;
  ww_fighter_step(f, in, DT);
}

/* steps until the swing is live; false if it never is */
static bool swing(ww_fighter *f, int p) {
  press(f, p);
  for (int i = 0; i < 120 && !ww_fighter_striking(f); i++) ww_fighter_step(f, NONE, DT);
  return ww_fighter_striking(f);
}

static void hold_guard(ww_fighter *f, float secs) {
  ww_fighter_input in = NONE;
  in.guard = true;
  for (float t = 0; t < secs; t += DT) ww_fighter_step(f, in, DT);
}

int main(void) {
  ww_fighter a, d;

  /* names resolve, typos do not */
  CHECK(ww_move_find(&WW_MOVES_SWORD, "H2") == 4);
  CHECK(ww_move_find(&WW_MOVES_SWORD, "H9") == -1);

  /* a light press opens the light chain; presses at the cancel point walk it L1, L2, L3 */
  pair(&a, &d, &WW_FIGHT_COFFEE);
  press(&a, WW_PRESS_LIGHT);
  CHECK(a.state == WW_F_ATTACK && a.move == 0);
  int seen[3] = { 0, 0, 0 }, n = 0;
  for (int i = 0; i < 400 && a.state == WW_F_ATTACK; i++) {
    if (n < 3 && (n == 0 || seen[n - 1] != a.move)) seen[n++] = a.move;
    press(&a, n < 3 && a.clip > ww_fighter_move(&a)->hit0 ? WW_PRESS_LIGHT : 0);
  }
  CHECK(n == 3 && seen[0] == 0 && seen[1] == 1 && seen[2] == 2);
  CHECK(a.state == WW_F_IDLE);

  /* a press during the finisher waits: L3 plays out, then the buffer opens L1 again */
  pair(&a, &d, &WW_FIGHT_COFFEE);
  a.move = 2;
  a.state = WW_F_ATTACK;
  a.clip = WW_MOVES_SWORD.moves[2].cancel + 0.05f;
  press(&a, WW_PRESS_LIGHT);
  CHECK(a.move == 2);
  for (int i = 0; i < 60 && a.move == 2; i++) ww_fighter_step(&a, NONE, DT);
  ww_fighter_step(&a, NONE, DT);
  CHECK(a.move == 0 && a.state == WW_F_ATTACK);

  /* a heavy press mid light chain starts the heavy chain, not the next light */
  pair(&a, &d, &WW_FIGHT_COFFEE);
  press(&a, WW_PRESS_LIGHT);
  press(&a, WW_PRESS_HEAVY);
  for (int i = 0; i < 120 && a.move == 0; i++) ww_fighter_step(&a, NONE, DT);
  CHECK(a.move == WW_MOVES_SWORD.heavy);

  /* the blow is live only in its window, and only once */
  pair(&a, &d, &WW_FIGHT_COFFEE);
  CHECK(swing(&a, WW_PRESS_LIGHT));
  CHECK(a.clip >= WW_MOVES_SWORD.moves[0].hit0 && a.clip <= WW_MOVES_SWORD.moves[0].hit1);
  CHECK(ww_fight_in_reach(&a, ww_v3_(0, 0, 0), ww_v3_(0, 0, 1)));
  CHECK(!ww_fight_in_reach(&a, ww_v3_(0, 0, 0), ww_v3_(0, 0, 3)));
  CHECK(!ww_fight_in_reach(&a, ww_v3_(0, 0, 0), ww_v3_(0, 0, -1)));
  ww_hit_result h = ww_fight_hit(&a, &d);
  CHECK(h.result == WW_HIT_LANDED);
  CHECK_NEAR(h.dmg, 4, 1e-5);
  CHECK_NEAR(d.hp, 96, 1e-5);
  CHECK_NEAR(d.meter, 4 * 0.8f, 1e-5);
  CHECK_NEAR(a.meter, 5, 1e-5);
  CHECK(d.state == WW_F_HIT && a.combo == 1);
  CHECK(!ww_fighter_striking(&a));

  /* COFFEE & KILL: the second blow in a row does 14 percent less */
  d.state = WW_F_IDLE;
  a.landed = false;
  h = ww_fight_hit(&a, &d);
  CHECK_NEAR(h.dmg, 4 * 0.86f, 1e-5);
  CHECK(a.combo == 2);

  /* a guard over the front takes chip; from behind it does not cover */
  pair(&a, &d, &WW_FIGHT_COFFEE);
  hold_guard(&d, 0.1f);
  CHECK(d.state == WW_F_GUARD);
  swing(&a, WW_PRESS_HEAVY);
  h = ww_fight_hit(&a, &d);
  CHECK(h.result == WW_HIT_BLOCKED);
  CHECK_NEAR(h.dmg, 11 * 0.12f, 1e-5);
  CHECK_NEAR(d.meter, 4, 1e-5);
  d.facing = ww_v3_(0, 0, 1);
  a.landed = false;
  CHECK(ww_fight_hit(&a, &d).result == WW_HIT_LANDED);

  /* chip is never the blow that ends it */
  pair(&a, &d, &WW_FIGHT_COFFEE);
  hold_guard(&d, 0.1f);
  d.hp = 1;
  swing(&a, WW_PRESS_HEAVY);
  CHECK(ww_fight_hit(&a, &d).result == WW_HIT_BLOCKED);
  CHECK_NEAR(d.hp, 1, 1e-6);

  /* the kick breaks a guard: 70 percent through and a stagger */
  pair(&a, &d, &WW_FIGHT_COFFEE);
  hold_guard(&d, 0.1f);
  swing(&a, WW_PRESS_KICK);
  CHECK(a.move == WW_MOVES_SWORD.kick);
  h = ww_fight_hit(&a, &d);
  CHECK(h.result == WW_HIT_BROKE && d.state == WW_F_STAGGER);
  CHECK_NEAR(h.dmg, 6 * 0.7f, 1e-5);

  /* KEYHOLDER: a guard that just went up parries, and the attacker reels open */
  pair(&a, &d, &WW_FIGHT_KEYHOLDER);
  swing(&a, WW_PRESS_LIGHT);
  hold_guard(&d, 0.05f);
  h = ww_fight_hit(&a, &d);
  CHECK(h.result == WW_HIT_PARRIED && h.dmg == 0);
  CHECK(a.state == WW_F_STAGGER && a.move == -1);
  CHECK_NEAR(d.meter, 24, 1e-5);

  /* a held guard drains its pool and breaks under heavy blows */
  pair(&a, &d, &WW_FIGHT_KEYHOLDER);
  hold_guard(&d, 0.3f);
  int blocks = 0;
  for (;;) {
    ww_fighter_init(&a, &WW_MOVES_SWORD, &WW_FIGHT_KEYHOLDER, 100);
    swing(&a, WW_PRESS_HEAVY);
    h = ww_fight_hit(&a, &d);
    if (h.result != WW_HIT_BLOCKED) break;
    blocks++;
  }
  CHECK(h.result == WW_HIT_BROKE && blocks == 1);  /* 11 x 2.2 = 24.2 of 30, then over */
  CHECK_NEAR(d.guard_hp, 30, 1e-5);

  /* a dodge has i-frames, and a blow early in it is a perfect dodge */
  pair(&a, &d, &WW_FIGHT_KEYHOLDER);
  swing(&a, WW_PRESS_LIGHT);
  press(&d, WW_PRESS_DODGE);
  CHECK(d.state == WW_F_DODGE && d.inv > 0);
  CHECK(ww_v3_dot(d.push, ww_v3_(0, 0, 1)) > 7);  /* straight back, away from the attacker */
  h = ww_fight_hit(&a, &d);
  CHECK(h.result == WW_HIT_DODGED && h.perfect);
  CHECK_NEAR(d.meter, 14, 1e-5);
  CHECK(d.dodge_cd > 0);

  /* nobody is stun locked: KEYHOLDER's fourth flinch in a row brings armour */
  pair(&a, &d, &WW_FIGHT_KEYHOLDER);
  int armoured = -1;
  for (int i = 0; i < 5; i++) {
    swing(&a, WW_PRESS_LIGHT);
    d.inv = 0;
    h = ww_fight_hit(&a, &d);
    if (h.armoured && armoured < 0) armoured = i;
    ww_fighter_init(&a, &WW_MOVES_SWORD, &WW_FIGHT_KEYHOLDER, 100);
  }
  CHECK(armoured == 3);
  CHECK(d.armour > 0);

  /* a knockdown move puts them down; a last blow knocks out */
  pair(&a, &d, &WW_FIGHT_COFFEE);
  a.move = 5;
  a.state = WW_F_ATTACK;
  a.clip = WW_MOVES_SWORD.moves[5].hit0;
  CHECK(ww_fight_hit(&a, &d).result == WW_HIT_LANDED && d.state == WW_F_DOWN);
  d.hp = 2;
  d.state = WW_F_IDLE;
  a.landed = false;
  CHECK(ww_fight_hit(&a, &d).result == WW_HIT_KO && d.state == WW_F_KO && d.hp == 0);
  CHECK(ww_fight_hit(&a, &d).result == WW_HIT_NONE);

  /* the stun wears off */
  pair(&a, &d, &WW_FIGHT_COFFEE);
  swing(&a, WW_PRESS_LIGHT);
  ww_fight_hit(&a, &d);
  for (int i = 0; i < 60; i++) ww_fighter_step(&d, NONE, DT);
  CHECK(d.state == WW_F_IDLE);

  return check_done("fight");
}

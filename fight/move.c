/* move.c: movesets (move.h). */
#include "move.h"
#include <string.h>

int ww_move_find(const ww_moveset *s, const char *name) {
  for (int i = 0; name && i < s->count; i++)
    if (s->moves[i].name && !strcmp(s->moves[i].name, name)) return i;
  return -1;
}

/* COFFEE & KILL's sword (fighter.c MOVES): clip seconds, damage, stun, knockback, lunge, meter. CK reads each
 * move's end from its clip's length; `to` here sits a little past the cancel point to stand in for it */
static const ww_move SWORD[] = {
  { "L1", "Sword_Light_A", 0, 0.55f, 0.10f, 0.27f, 0.26f, 4, 0.30f, 1.4f, 0, 0.9f, 1.8f, 5, 0, WW_REACT_LIGHT, 1 },
  { "L2", "Sword_Light_B", 0, 0.60f, 0.15f, 0.33f, 0.32f, 4, 0.30f, 1.4f, 0, 0.9f, 1.8f, 5, 0, WW_REACT_LIGHT, 2 },
  { "L3", "Sword_Light_C", 0, 1.00f, 0.36f, 0.56f, 0.70f, 7, 0.55f, 4.5f, 0, 0.9f, 2.2f, 8, 0, WW_REACT_HEAVY, -1 },
  { "H1", "Sword_Heavy_A", 0, 0.95f, 0.31f, 0.47f, 0.60f, 11, 0.60f, 5.2f, 0, 0.9f, 3.0f, 11, WW_MOVE_HEAVY, WW_REACT_HEAVY, 4 },
  { "H2", "Sword_Heavy_B", 0, 0.90f, 0.33f, 0.50f, 0.50f, 11, 0.60f, 5.2f, 0, 0.9f, 2.6f, 11, WW_MOVE_HEAVY, WW_REACT_HEAVY, 5 },
  { "H3", "Sword_Heavy_C", 0, 1.10f, 0.43f, 0.62f, 0.70f, 15, 0.95f, 8.0f, 0, 0.9f, 3.0f, 14, WW_MOVE_HEAVY | WW_MOVE_KNOCK, WW_REACT_DOWN, -1 },
  { "KICK", "Kick", 0, 0.60f, 0.22f, 0.37f, 0.37f, 6, 0.50f, 5.5f, 0, 0.9f, 1.2f, 6, WW_MOVE_BREAK, WW_REACT_HEAVY, -1 },
};

const ww_moveset WW_MOVES_SWORD = { "sword", SWORD, sizeof SWORD / sizeof SWORD[0], 0, 3, 6, 1, 1, 1.6f, 6 };

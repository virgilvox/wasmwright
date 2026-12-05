/* move.h: attacks as data. A move is a stretch of an animation clip: when
 * it starts and ends, when the blade can hit (hit0..hit1), from when the
 * next press may cut into the follow up (cancel), and what a landed blow
 * does (damage, stun, knockback, reach and arc, a lunge, meter). Moves chain
 * through `next`. A moveset is one weapon or fighting style: its moves, where
 * its light, heavy and kick chains start, and its pace, reach and damage.
 * The game plays the clip; the fight core (core.h) runs the clock.
 * From KEYHOLDER's move_t and weapon_t and COFFEE & KILL's move_def. */
#ifndef WW_MOVE_H
#define WW_MOVE_H

enum {
  WW_MOVE_HEAVY = 1,    /* drains a guard harder, can stop a committed foe */
  WW_MOVE_KNOCK = 2,    /* knocks down */
  WW_MOVE_BREAK = 4,    /* breaks a guard outright */
  WW_MOVE_UNBLOCK = 8,  /* a guard does not stop it */
  WW_MOVE_SWEEP = 16,   /* hits everyone in its arc */
  WW_MOVE_MULTI = 32,   /* hits more than once in its window */
};

enum { WW_REACT_LIGHT, WW_REACT_HEAVY, WW_REACT_DOWN };

typedef struct {
  const char *name;
  const char *clip;     /* the game's animation */
  float from, to;       /* the clip's seconds the move plays */
  float hit0, hit1;     /* clip seconds the blow can land */
  float cancel;         /* clip second from which a buffered press starts the next link */
  float dmg, stun, kb;  /* damage (times the set's dmg), stun seconds, knockback m/s */
  float reach, arc;     /* metres (0: the set's reach) and the half angle it covers, radians */
  float lunge;          /* m/s forward while it swings */
  float meter;          /* meter the attacker gains on a landed blow (0: the set's) */
  int flags;            /* WW_MOVE_* */
  int react;            /* WW_REACT_* the victim plays */
  int next;             /* the chain's next move, an index in the set, -1 the end */
} ww_move;

typedef struct {
  const char *name;
  const ww_move *moves;
  int count;
  int light, heavy, kick; /* where each chain starts, -1 none */
  float rate;             /* clip speed: 1 the clips' own */
  float dmg;              /* damage scale */
  float reach;            /* metres a blow carries when a move sets none */
  float meter;            /* meter per landed blow when a move sets none */
} ww_moveset;

/* a move's index by name, -1 none: resolve names once at load so a typo fails at boot */
int ww_move_find(const ww_moveset *s, const char *name);

/* COFFEE & KILL's sword: three lights, three heavies, a kick that breaks guards */
extern const ww_moveset WW_MOVES_SWORD;

#endif

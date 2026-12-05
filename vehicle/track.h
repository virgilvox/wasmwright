/* track.h: a course as a path through space made of pieces, sampled every metre.
 *
 * A track is a list of pieces (a map's spec[]). Building it walks a turtle
 * along them. The turtle's pose is three angles, not a rotation it keeps
 * multiplying: heading (about the world's up), pitch (nose up) and bank (about
 * the road's own forward), so a vertical loop is a pitch of 2 pi, a corkscrew is
 * a bank of 2 pi, and neither drifts or locks. Position moves by the forward
 * axis each metre. Every metre becomes a ww_tsample: centre, the road's frame
 * (right, up, forward), half width and flags. Everything else reads those:
 * the road and wall meshes (the game builds them), the karts' progress
 * and lateral place (ww_track_locate), the AI's racing line, the items.
 *
 * Gaps (jumps) are ballistic: the frame follows the arc a kart thrown off the
 * lip at the design speed would, the road resumes at the far end.
 *
 * A circuit closes with a solve: pieces marked ADJ (a length or an angle) are
 * nudged by Newton's method until the end meets the start in position and
 * heading. Pieces after the first ADJ run repeat nothing; mark at least four
 * (two turns and two straights, one of them with a slope) in the closing run.
 *
 * Lifted from cartwheel-examples racer (MIT, Luis Montes; see NOTICE). The meshes stay with the game. */
#ifndef WW_TRACK_H
#define WW_TRACK_H

#include <stdbool.h>
#include <stdint.h>

#include "v3.h"

#define WW_STEP_M 1.0f /* the sample spacing, metres */
#define WW_KEEP 9999.0f

/* where a sample sits and what it is */
enum {
  WW_TF_GAP = 1u << 0,      /* no road: a jump's flight */
  WW_TF_WALL_L = 1u << 1,   /* guard wall on the left */
  WW_TF_WALL_R = 1u << 2,
  WW_TF_TUNNEL = 1u << 3,   /* a roof over the road */
  WW_TF_BOOST = 1u << 4,    /* a boost strip lies here */
  WW_TF_WATER = 1u << 5,    /* standing water over the road (a ford): drag and spray */
  WW_TF_LOOP = 1u << 6,     /* inside a loop or corkscrew: the road is the kart's floor whatever way up it is */
  WW_TF_CHECK = 1u << 7,    /* a checkpoint line */
  WW_TF_ITEMS = 1u << 8,    /* a row of item boxes */
  WW_TF_OPEN = 1u << 9,     /* an unwalled edge: you can fall off here */
  WW_TF_PLATE = 1u << 10,   /* a clear plate over the road (a glass tube) rather than a stone roof */
  WW_TF_DRIFTY = 1u << 11,  /* slippery: ice, oil, wet */
  WW_TF_ROUGH = 1u << 12,   /* dirt, sand, gravel: slower, bumpier */
  WW_TF_FINISH = 1u << 13,  /* the start/finish line */
  WW_TF_RAMP = 1u << 14,    /* a jump's take-off: the AI wants speed here */
  WW_TF_FORK_L = 1u << 15,  /* the other road is right there on the left: on the main road a branch's mouth (the wall gives way
                            to it), on a branch the main road it leaves or rejoins. Roadside dressing keeps off that side */
  WW_TF_FORK_R = 1u << 16,
  WW_TF_BRANCH = 1u << 17,  /* a sample of a branch (an alternate route), not of the main road */
  WW_TF_JOIN = 1u << 18,    /* a branch sample still overlapping the main road: its road is drawn only beyond the main edge (cut) */
  WW_TF_SLOW = 1u << 19,    /* deep sand, mud, loose snow: drags the speed down */
  WW_TF_WALLTURN = 1u << 20, /* up a wall and back down (WW_P_WALLU), always with WW_TF_LOOP: the road is the kart's floor while its up is level */
};

/* road surface kinds (the material the road mesh wears and the tyres feel) */
enum { WW_SURF_ROAD, WW_SURF_DIRT, WW_SURF_ICE, WW_SURF_METAL, WW_SURF_GLASS, WW_SURF_WOOD, WW_SURF_KINDS };

typedef struct ww_tsample {
  ww_v3 p;       /* centre of the road */
  ww_v3 r, u, f; /* right, up, forward (unit, orthogonal) */
  float hw;        /* half width of the road */
  float s;         /* metres from the start */
  float bank;      /* roll about f, radians (for the camera and the HUD) */
  uint32_t flags;
  uint8_t surf;
  uint8_t walls;   /* wall height class 0 none, 1 low, 2 high, 3 tall */
  uint16_t seg;    /* index of the piece that made it */
  float cut;       /* WW_TF_JOIN: where the main road's edge crosses this sample, metres to its right (the branch's road is
                      drawn on the far side of it only) */
  float ms;        /* a branch sample: the main-road metres past the mouth it stands for (where it runs beside the main
                      road, the main road's own; between, spread evenly) */
} ww_tsample;

/* ── the piece list ─────────────────────────────────────────────────── */

typedef enum {
  WW_P_MOVE,    /* a: length   b: heading change (deg, + left)  c: pitch to (deg)  d: bank to (deg)  e: half width to */
  WW_P_LOOP,    /* a: radius   b: side the loop steps to (+1 right, -1 left)  c: pitch the lead-in has */
  WW_P_CORK,    /* a: length   b: turns (+ rolls to the left over the top)  */
  WW_P_WALLU,   /* up a wall and back down: a: length of each ramp between ground and wall  b: side the U arcs to (+1 left, -1 right)
             c: straight climb before the arc  d: length of each quarter of the arc  e: the run along the wall between them */
  WW_P_JUMP,    /* a: horizontal distance of the gap (0: where the arc lands level with the lip)   b: design speed m/s, the SLOWEST
             a kart is expected to take off at: faster ones fly further and land on the slope after the gap */
  WW_P_SURF,    /* a: surface kind from here on */
  WW_P_WALLS,   /* a: left class  b: right class  (0 none, 1 low, 2 high, 3 tall) */
  WW_P_TUNNEL,  /* a: 1 roof on, 0 off, 2 glass plate on */
  WW_P_BOOST,   /* a: length of the boost strip that starts here */
  WW_P_WATER,   /* a: length of the ford that starts here */
  WW_P_CHECK,   /* a checkpoint line at this point */
  WW_P_ITEMS,   /* a row of item boxes here */
  WW_P_FLAG,    /* a: TF_* flags to set on the next b metres (b = 0: from here on) */
  WW_P_CLEAR,   /* a: TF_* flags to clear from here on */
  WW_P_END
} ww_piece_kind;

typedef struct ww_piece {
  ww_piece_kind kind;
  float a, b, c, d, e;
  bool adj;  /* the closing solve may nudge a (and b, c for WW_P_MOVE) */
  bool peak; /* WW_P_MOVE: the bank rises to d and falls back to where it began, instead of easing to d */
  const char *note;
} ww_piece;

/* shorthand for map specs */
#define WW_PC(k, ...) { .kind = (k), __VA_ARGS__ }
#define WW_STRAIGHT(len) WW_PC(WW_P_MOVE, .a = (len), .b = 0, .c = WW_KEEP, .d = WW_KEEP, .e = WW_KEEP)
#define WW_TURN(deg, len) WW_PC(WW_P_MOVE, .a = (len), .b = (deg), .c = WW_KEEP, .d = WW_KEEP, .e = WW_KEEP)
/* a banked turn: bank peaks at `bank` degrees (signed like the turn) */
#define WW_BANKED(deg, len, bank) WW_PC(WW_P_MOVE, .a = (len), .b = (deg), .c = WW_KEEP, .d = (bank), .e = WW_KEEP, .peak = true)
#define WW_SLOPE(len, pitch) WW_PC(WW_P_MOVE, .a = (len), .b = 0, .c = (pitch), .d = WW_KEEP, .e = WW_KEEP)
#define WW_HILL(len, deg, pitch) WW_PC(WW_P_MOVE, .a = (len), .b = (deg), .c = (pitch), .d = WW_KEEP, .e = WW_KEEP)
#define WW_MOVE(len, deg, pitch, bank, hw) WW_PC(WW_P_MOVE, .a = (len), .b = (deg), .c = (pitch), .d = (bank), .e = (hw))
#define WW_WIDTH(len, hw) WW_PC(WW_P_MOVE, .a = (len), .b = 0, .c = WW_KEEP, .d = WW_KEEP, .e = (hw))
#define WW_LOOP(radius, side) WW_PC(WW_P_LOOP, .a = (radius), .b = (side))
#define WW_CORKSCREW(len, turns) WW_PC(WW_P_CORK, .a = (len), .b = (turns))
#define WW_WALLU(ramp, side, climb, arc, run) WW_PC(WW_P_WALLU, .a = (ramp), .b = (side), .c = (climb), .d = (arc), .e = (run))
#define WW_JUMP(gap, speed) WW_PC(WW_P_JUMP, .a = (gap), .b = (speed))
#define WW_SURFACE(k) WW_PC(WW_P_SURF, .a = (k))
#define WW_WALLS(l, r) WW_PC(WW_P_WALLS, .a = (l), .b = (r))
#define WW_TUNNEL(on) WW_PC(WW_P_TUNNEL, .a = (on))
#define WW_BOOST(len) WW_PC(WW_P_BOOST, .a = (len))
#define WW_WATER(len) WW_PC(WW_P_WATER, .a = (len))
#define WW_CHECK() WW_PC(WW_P_CHECK)
#define WW_ITEMS() WW_PC(WW_P_ITEMS)
#define WW_FLAG(f, len) WW_PC(WW_P_FLAG, .a = (float)(f), .b = (len))
#define WW_CLEAR(f) WW_PC(WW_P_CLEAR, .a = (float)(f))
/* the closing run: the same pieces with their length (and angle, pitch) free for the solve */
#define WW_ASTRAIGHT(len) WW_PC(WW_P_MOVE, .a = (len), .b = 0, .c = WW_KEEP, .d = WW_KEEP, .e = WW_KEEP, .adj = true)
#define WW_ATURN(deg, len) WW_PC(WW_P_MOVE, .a = (len), .b = (deg), .c = WW_KEEP, .d = WW_KEEP, .e = WW_KEEP, .adj = true)
#define WW_ABANKED(deg, len, bank) WW_PC(WW_P_MOVE, .a = (len), .b = (deg), .c = WW_KEEP, .d = (bank), .e = WW_KEEP, .peak = true, .adj = true)
#define WW_ASLOPE(len, pitch) WW_PC(WW_P_MOVE, .a = (len), .b = 0, .c = (pitch), .d = WW_KEEP, .e = WW_KEEP, .adj = true)
#define WW_END() WW_PC(WW_P_END)

/* A branch: an alternate route that leaves the main road and rejoins it (a shortcut, a risk line). It is a piece list
 * walked like the main road's, starting from the main road's pose at s0 with its centre lat0 to the right of the main
 * centre line; its ADJ pieces are solved so it ends at s1, lat1, heading along the road (mark at least four, as for a
 * circuit). Where it overlaps the main road its surface is clipped to the main road's edge and the main road's wall
 * gives way on that side (WW_TF_FORK_*), so the mouth is a gap in the barrier. Progress on a branch maps to the main road's
 * distance linearly, so laps, places, checkpoints and wrong-way all hold; a fall goes back to the main road before it.
 * Checkpoints and item rows inside a branch are ignored. */
typedef struct ww_branch_spec {
  const char *name;
  float s0, lat0;          /* where it leaves: main-road metres, and its centre's offset to the right */
  float s1, lat1;          /* where it rejoins */
  const ww_piece *pieces;
  int npieces;
  float hw0;               /* half width at the mouth */
  uint8_t walls_l, walls_r;/* wall classes at the mouth (pieces may change them) */
  float ai_speed;          /* the slowest a CPU driver takes it at (a jump's design speed); 0: any speed */
  float ai_take[3];        /* the chance a rookie, pro, ace takes it on a lap (0..1) */
} ww_branch_spec;

typedef struct ww_track_spec {
  const char *name;
  const ww_piece *pieces;
  int npieces;
  float hw0;       /* half width at the start */
  bool circuit;    /* closes on itself (laps) */
  float gravity;   /* m/s^2 the game's karts fall at, for a jump's arc: 0 is 20, kart.h's WW_KART_GRAVITY */
  float start_len; /* the straight the grid sits on is the first piece; unused */
  const ww_branch_spec *branches;
  int nbranches;
} ww_track_spec;

/* ── the built track ─────────────────────────────────────────────────── */

typedef struct ww_track {
  int n;
  ww_tsample *s;
  float length;
  bool circuit;
  float closure_error; /* metres the solve left between the end and the start (0 for a point to point) */
  int nchecks, check_at[32];  /* sample index of each checkpoint, the finish first (index 0 = the line) */
  int nitem_rows, item_row_at[48];
  int ngaps, gap_from[24], gap_to[24];  /* sample ranges of the jumps */
  float gap_v[24];                      /* each jump's design speed (m/s): the slowest take-off its landing is built for */
  int nloops, loop_from[16], loop_to[16];
  /* branches: their samples follow the main road's in s[] (s[n .. nall)); a branch sample's .s is metres along the
   * branch from its mouth. The main road's own queries (track_at, the n samples) never see them. */
  int nall;
  int nbranch;
  struct ww_track_branch {
    int first, n;            /* its samples: s[first .. first + n) */
    float s0, s1;            /* main-road metres at the mouth and the rejoin */
    float span;              /* main-road metres it stands for (s1 - s0, wrapped) */
    float length;            /* its own length */
    int side;                /* -1 it leaves to the left of the main road, +1 to the right */
    float ai_speed, ai_take[3];
    ww_v3 lo, hi;          /* bounds (for the locate) */
    int ngaps, gap_from[2], gap_to[2]; /* its jumps (global sample indices) */
  } br[4];
} ww_track;
typedef struct ww_track_branch ww_track_branch;

/* Builds the path from a spec (no meshes). False and a log line when the
 * spec is empty or the closing solve fails. */
bool ww_track_build(ww_track *t, const ww_track_spec *spec);
void ww_track_free(ww_track *t);

/* the sample at a distance along the track (wraps on a circuit), linearly
 * blended between the two samples round it */
ww_tsample ww_track_at(const ww_track *t, float s);

/* where a world point is against the ww_track */
typedef struct ww_track_loc {
  int i;           /* nearest sample (not a gap sample unless nothing else is near); on a branch an index past n */
  float frac;      /* 0..1 towards sample i+1 */
  float s;         /* metres along the path it is on (the main road, or the branch from its mouth) */
  float ms;        /* metres along the main road (on a branch: mapped from its mouth to its rejoin); the race's order */
  int br;          /* -1 on the main road, else the branch it is on */
  float lat;       /* metres to the right of the centre line */
  float height;    /* metres above the road plane along its up */
  float dist;      /* straight distance to the centre line point */
  bool on_road;    /* within the road's width and a little above/below it, not in a gap */
} ww_track_loc;
/* hint: a sample index to search near (the last answer); -1 searches the whole track. Branches are searched too when
 * the point is near one: the answer is the path whose road the point is on (the nearer centre when on both). */
void ww_track_locate(const ww_track *t, ww_v3 p, int hint, ww_track_loc *out);
/* the lowest road height of the loop or corkscrew sample i is in (i's own height when in none): ground stays under it */
float ww_track_loop_floor(const ww_track *t, int i);
/* the same against the main road alone, or branch b alone */
void ww_track_locate_main(const ww_track *t, ww_v3 p, int hint, ww_track_loc *out);
void ww_track_locate_branch(const ww_track *t, int b, ww_v3 p, ww_track_loc *out);

/* the sample `ahead` metres along the path a location is on (negative: behind). Off a branch's ends it carries on
 * along the main road (before the mouth, after the rejoin). */
ww_tsample ww_track_at_loc(const ww_track *t, const ww_track_loc *l, float ahead);
/* a branch's sample at metres bs from its mouth (past its ends: the main road's) */
ww_tsample ww_track_branch_at(const ww_track *t, int b, float bs);
/* main-road metres for metres bs along branch b */
float ww_track_branch_ms(const ww_track *t, int b, float bs);
/* the sample after i on its own path (wraps on a circuit's main road, stops at a branch's end) */
int ww_track_next(const ww_track *t, int i);
/* a view of branch b as a track of its own (shares the samples; free nothing) */
ww_track ww_track_branch_view(const ww_track *t, int b);

/* the world point at metres s along the track, lat to the right, height above the road */
ww_v3 ww_track_point(const ww_track *t, float s, float lat, float height);

/* signed turn rate (radians per metre, + left) seen from above along the road at s, over `span` metres */
float ww_track_curvature(const ww_track *t, float s, float span);

#endif

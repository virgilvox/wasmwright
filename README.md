# wasmwright

The shared kit our wasmcart games are built on: C99 on three.c, built with emscripten, packed as wasmcarts. A wright is a maker, so this is the workshop the carts come out of.

Each game adds it as a git submodule at `third_party/wasmwright`, pinned to a tag, and builds its modules beside its own. A game extends it by registering things at init, never by editing a wasmwright header. The plan and the order of work are in `docs/plan.md`; the mechanics a game can pull in, where each comes from and what is built, are in `docs/mechanics.md`.

## What is in it

| Path | What | Lifted from |
| --- | --- | --- |
| `core/rng.h`, `core/rng.c` | seeded random streams by name (mulberry32: with no name, the same 32 bit words as the jsgame templates' `sim.js`) | new |
| `core/step.h`, `core/step.c` | a fixed 1/60 s step clock with timers in step time | new |
| `core/dmath.h`, `core/dmath.c` | deterministic sin, cos, atan2, exp, log, pow and easing: identical results on every host | cartwheel-engine |
| `core/v3.h` | the small vector and quaternion math the sim modules share | new |
| `physics/body.h`, `physics/body.c` | a rigid body with forces at points, box inertia, on the fixed step | new |
| `water/waves.h`, `water/waves.c` | up to four Gerstner waves: height, normal and the water's own velocity anywhere, any time; `ww_waves_wind` raises them from one wind speed, heading and fetch | cartwheel-engine |
| `water/buoy.h`, `water/buoy.c` | buoyancy probes: a body rides the swell, tips on crests, settles at its draft; quadratic drag per body axis (`drag_area`); splashes and wakes | cartwheel-engine |
| `water/ripples.h`, `water/ripples.c` | wakes, splashes and rain on a height field that follows the player, asleep when flat | cartwheel-engine |
| `vehicle/track.h`, `vehicle/track.c` | a course from a piece list (straights, banked turns, loops, corkscrews, jumps, forks), a sample a metre, circuits closed by a solve; locate a point, curvature for AI | cartwheel racer |
| `vehicle/car.h`, `vehicle/car.c` | wheeled vehicles on a `ww_body`: raycast suspension, a friction circle tyre that carves and drifts, handbrake; the ground is the game's | cartwheel vehicle3d |
| `juice/hit.h`, `juice/hit.c` | hit feel from one band table: scoped hit stop, camera punch and shake, flash, sparks and rumble counts, slow motion; scaled by comfort settings | RED TAG RUMBLE, KEYHOLDER, COFFEE & KILL |
| `ai/skill.h`, `ai/skill.c` | CPU difficulty as numbers (react, block, dodge, aggression, combo, punish, aim) with blends, and a perception ring so a bot sees the world late | COFFEE & KILL, RED TAG RUMBLE |
| `ai/utility.h`, `ai/utility.c` | a brain that scores every goal and picks the best, with stickiness, job reservation and staggered thinks | RED TAG RUMBLE, DO-OCRACY |
| `ai/token.h`, `ai/token.c` | attack tokens: a crowd takes turns, a few swinging at once | KEYHOLDER |
| `vehicle/kart.h`, `vehicle/kart.c` | arcade kart handling on `car`: drift charge levels and release boosts, slipstream, close pass boosts, rocket starts, surface grip, road gravity through loops, arcade stability; six karts as data | cartwheel racer |
| `vehicle/race.h`, `vehicle/race.c` | a race on a track: progress, laps, best lap, finish, places, catch up, the road under each kart, the road as ground | cartwheel racer |
| `ai/driver.h`, `ai/driver.c` | CPU racers that send a person's input: a drifting lane, look ahead steering, corner speed from curvature, drifting by skill, start lights, stuck recovery | cartwheel racer |
| `fight/move.h`, `fight/move.c` | attacks as data: clip windows (hit, cancel), damage, stun, knockback, reach and arc, lunge, meter, chains by `next`; movesets with light, heavy and kick openers; COFFEE & KILL's sword | KEYHOLDER, COFFEE & KILL |
| `fight/core.h`, `fight/core.c` | a fighter's clock and every blow: buffered presses into chains, a front guard with chip that never kills, parry, a guard pool that breaks, dodges with i-frames and perfect dodges, flinch armour and blows in a row that hurt less, meter, combos; two rule presets | KEYHOLDER, COFFEE & KILL |
| `fight/match.h`, `fight/match.c` | rounds for two to four sides: intro, a clock, knockouts and time up decisions, draws, sudden death, events for the bell and the banners | COFFEE & KILL, YEEHAW YOKOZUNA |
| `fight/push.h`, `fight/push.c` | shoving matches: circle bodies with mass, walking, shoves, charges that bump and recoil off a brace, ring outs | YEEHAW YOKOZUNA |
| `vehicle/boat.h`, `vehicle/boat.c` | a powered hull: propeller that only pushes in the water, rudder by flow, keel, hull drag set from a top speed | new |
| `core/ww.h`, `core/log.c` | `ww_log`, printf-style lines to the host's `wc_log` | SMALL PARTS `ds_log` |
| `hud/cv.h`, `hud/cv.cpp` | an HTML canvas 2D context in C over canvas_ity, blending in sRGB as browsers do | identical in five games |
| `gfx/batch.h`, `gfx/batch.c` | static batching: static opaque meshes that share a material merge into one draw | identical in three games |
| `gfx/present.h`, `gfx/present.c` | the finished frame at the screen's size: the 16:9 output a host asks for (the station's 1920x1080), drawn up with a Catmull-Rom filter | identical in five games |
| `gfx/look.h`, `gfx/look.c` | a game's own last pass (a PS1 dither, a PS2 bloom): the game gives the fragment shader, wasmwright draws it | SMALL PARTS and KEYHOLDER `present_retro` |
| `three/three.c.patch`, `three/three.c-0.187.patch` | the three.c patch: 16 lights per type, hex light counts in state names. `three.c.patch` is against v0.186.4 (bd2f28c), which the games pin; `three.c-0.187.patch` is the same change against v0.187.94 | identical in three games |
| `web/host-bundle.js` | wasmcart's web host, bundled for the one-file player page; its first line names the wasmcart version (0.47.3) | identical in four games |
| `third_party/canvas_ity/` | canvas_ity 1.00 by Andrew Kensler (ISC) | |
| `tools/shot.mjs` | the headless rig: plays a cart in wasmcart's Node host on native GL with a seeded input script (pads, keys, mouse) and writes PNG frames, WAVs and saves; run from the game's folder | six copies merged; SMALL PARTS plus KEYHOLDER's mouse codes and COFFEE & KILL's pointer input |
| `tools/lint.mjs` | the house writing rules: no em dashes, no double hyphen as a dash, no emoji | new |
| `tools/host-bundle.mjs` | builds `web/host-bundle.js` from the wasmcart npm package at a version: `node tools/host-bundle.mjs 0.47.3` | new |

## Using it in a game's build

```sh
WW="$ROOT/third_party/wasmwright"
em++ -c "$WW/hud/cv.cpp" -o "$GOBJ/cv.o" $OPT -std=c++17 -fno-exceptions -fno-rtti -ffp-contract=off \
  -I "$WW/hud" -I "$WW/third_party/canvas_ity" -I "$WASMCART/include"
emcc ... -I "$WW/core" -I "$WW/hud" -I "$WW/gfx" "$WW/core/log.c" "$WW/gfx/batch.c" \
  "$WW/gfx/present.c" "$WW/gfx/look.c" ...
git -C "$THREE" apply "$WW/three/three.c.patch"
```

`node third_party/wasmwright/tools/lint.mjs src README.md` checks a game's words.

## Tests

`tests/run.sh` builds each `tests/*_test.c` natively with the system C compiler (address and undefined behaviour sanitizers on) and runs it. Pure modules (simulation, rules, AI) are tested there; anything that draws is checked with the shot rig in a game.

## How a step is checked

A game moved onto a wasmwright module builds into its own folder beside its old build, and the shot rig plays both with the same seed and input script. The frames must match pixel for pixel before the old copy is deleted.

## Licence

MIT (`LICENSE`). canvas_ity keeps its own ISC licence, in its header.

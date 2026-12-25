# Mechanics

wasmwright's mechanics are modules a game pulls in when it needs them: water and boats, karts and tracks, a fighting core, bots with a skill profile, hit feel, a hex board. Each one is plain C99 with its state in structs, its feel in data, and its randomness and time passed in, so the same input replays the same match on every host and a rollback can copy the state.

They come from three places:

- **Our games** (KEYHOLDER, COFFEE & KILL, RED TAG RUMBLE, DO-OCRACY, YEEHAW YOKOZUNA, DROPSHOT, SMALL PARTS, RED WAKE, LOVE STORY), where a system was built more than once (hit feel, device prompts, mood music, objectives, seats and bot fill, a character mover, scores and ranks each exist in six or seven of them) or once and well (KEYHOLDER's director and attack tokens, SMALL PARTS' squads).
- **cartwheel-engine** (MIT, Luis Montes): water (waves and buoyancy, and since v0.104 rivers with current probes, waterfalls, propeller jets and an FFT ocean), vehicle physics, a racer's handling, AI drivers and track builder, a bomber's rules, hex grids, a 2D platformer, rollback.
- **The wasmcart Rust examples** (MIT, art CC0): Bumper Floe's ice and cracking floe, Lantern Links' putting, Hillfold's flock, Tetherline's rope, Zemeroth's tactics.

## Rules for a mechanic module

- **State in a struct, no hidden globals.** Two matches can run side by side, and a rollback copies a struct.
- **dt and randomness come in.** A module takes the fixed step's dt and a `ww_rng` stream; it never reads a clock or calls `rand`.
- **Feel is data.** Numbers a designer tunes live in a `_def` struct a game declares (`ww_boat_def`), not in `#define`s.
- **It reports, the game draws.** A hit returns its strength and position; the game maps that to sparks, shake and rumble through `juice/`.
- **Tested natively.** Every module has a `tests/*_test.c` that runs it headless: it floats, it turns, it wins, and a replay matches bit for bit.

## The map

State: built, next, or later.

| Area | Module | What | From | State |
| --- | --- | --- | --- | --- |
| core | `dmath`, `rng`, `step`, `v3` | deterministic math, seeded streams, the fixed step clock, vectors | cartwheel, new | built |
| physics | `body` | a rigid body with forces at points | new | built |
| water | `waves`, `buoy`, `ripples` | Gerstner waves and a wind sea, buoyancy probes with quadratic drag, wakes and splashes | cartwheel | built |
| vehicle | `boat` | a powered hull: propeller, rudder, keel, hull drag | new | built |
| vehicle | `track` | a course from a piece list: one sample per metre, closed circuits, branches, jumps | cartwheel racer | built |
| vehicle | `car` | wheeled vehicles: raycast suspension, friction circle tyres, handbrake | cartwheel vehicle3d | built |
| vehicle | `kart` | arcade handling: drift charge, boost, slipstream, rocket start, surface grip | cartwheel racer | built |
| vehicle | `race` | laps, ranks, catch up, the road as ground | cartwheel racer | built |
| vehicle | `ghost` | best lap ghosts | cartwheel racer | later |
| ai | `driver` | AI racers: corner speed from curvature, skill levels, the same input a person gives (main road; branches later) | cartwheel racer | built |
| juice | `hit` | hit stop, punch, shake, sparks and rumble scaled by impact; slow motion | our games | built |
| ai | `skill` | a skill profile with reaction delay (a perception ring) | our games | built |
| ai | `utility`, `token` | a utility scorer with stickiness and job reservation, attack tokens | our games | built |
| fight | `move`, `core`, `match` (in); `special` (later) | move tables, hits, guard, parry, dodge, combos, meter, rounds; specials next | KEYHOLDER, COFFEE & KILL, YEEHAW YOKOZUNA | `move`, `core`, `match` built; `special` later |
| fight | `push` | shoving matches: mass, shoves, charges, bracing, ring outs | YEEHAW YOKOZUNA | built |
| meta | `roster`, `bracket`, `ladder`, `rank` | rosters, tournaments, ladders, scores and records | our games | later |
| play | `seats`, `mover`, `minigame` | drop in seats with bot fill, a character mover, a minigame interface | our games | later |
| quest | `objective`, `wayfinder`, `checkpoint` | objectives, a marker that follows the route, retry | KEYHOLDER, SMALL PARTS | later |
| camera | `follow`, `duel`, `director` | follow, two fighter framing, automatic coverage | KEYHOLDER | later |
| shoot | `proj`, `weapon` | projectile pools, weapons as data | DROPSHOT, SMALL PARTS | later |
| arena | `slide`, `radial` | ice momentum and bumper knockback, a floe that cracks to a core | Bumper Floe | later |
| board | `hex`, `turns`, `search` | hex grids, a turn pipeline with reactions, a CPU search | cartwheel, Zemeroth | later |
| sport | `roll`, `aimcharge` | putting physics, aim and charge | Lantern Links | later |
| ai | `flock`, `field` | a flock that panics together, distance field steering | Hillfold | later |
| motion | `tether`, `plat2d` | rope swing, a 2D platformer mover with coyote time | Tetherline, cartwheel | later |
| audio | `mood`, `bark` | mood music in layers, rationed chatter | our games | later |
| hud | `prompt` | device aware prompts from wasmcart's action glyphs | our games, HOPPER | later |
| net | `rollback` | rollback over wasmcart peers | cartwheel | later |

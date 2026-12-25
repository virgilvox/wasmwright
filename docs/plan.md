# The wasmwright plan

Our wasmcart games are C99 on three.c, built with emscripten. Each was started by copying the one before it, so the same files live in every repo and drift apart: the HUD canvas, the station's 1080p output, the input layer, the synth, the effects, the screenshot rig and the web page. A fix lands in one game and stays there, and the same problems (device-aware button prompts, an audio limiter, loudness tools, shader warmup, text fit) get solved again in each.

wasmwright is the one copy. Each game takes it as a git submodule pinned to a tag.

## Rules

- **Register, never edit.** A game adds its stages, models, sounds, moods, minigames, story ops and looks at init. Adding one never touches a wasmwright header, so closed enums and the `switch`es over them become string-keyed registries.
- **Prefix and pair.** Every module is a `.c/.h` pair with the `ww_` prefix and includes only `core/ww.h` and its own header, never a game's.
- **Shaped like cartwheel.** monteslu's cartwheel-engine (MIT, on three.c) already has a game shell, named input actions with `{jump}` prompts, shaped text and deterministic tests. It builds carts with wasi-sdk (on Linux, macOS and Windows since v0.259) and moves fast, so wasmwright stays on emscripten and our patched three.c, but takes cartwheel's shape: named actions, `{action}` prompts, `init/update/draw` hooks, an engine-owned shell and save. Moving a game to cartwheel later is then a port, not a rewrite.
- **Upstream first.** What belongs in three.c or wasmcart goes there (the animation mixer's fades and LoopOnce, a light count option in place of `three/three.c.patch`).

## Where it is going

```
core/     ww.h, log.c; then app.c (frame loop, fixed step, rng), mode.c (a mode stack),
          save.c (versioned chunks a module registers), reg.c (string-keyed registries)
gfx/      present.c, look.c, batch.c; then fx.c (particle pools), propkit.c, warmup.c
hud/      cv.cpp; then layer.c, text.c (fit to a box), prompt.c ("{LIGHT} hit" as the glyph
          of the device in hand), menu.c, vn.c (dialogue, choices, backlog)
input/    input.c (pads, keyboard, pointer), actions.c (one table: bindings, glyphs,
          the web page's controls panel)
actor/    actor.c, anim.c, dress.c; models registered from a cast file
camera/   follow.c, director.c
world/    stage.c ({build, enter, leave, ground_at, collide, anchor(name)}), collide.c
fight/    core.c (moves and fighters as data), ai.c, roster.c
story/    vm.c (an opcode registry), roles.c, talk.c
audio/    bus.c (limiter, duck, volumes), synth.c, arranger.c
tools/    lint.mjs; then build.mjs, shot.mjs (one headless rig), programs (a missing shader
          state fails the run instead of drawing black), ship.mjs
web/      host-bundle.js; then one page shell configured per game
template/ a playable starter and `wasmwright new <name>`
```

## Order of work

Each step ships on its own. A game moved onto a module builds into its own folder beside its old build, and the shot rig plays both with the same seed and input script; the frames must match pixel for pixel before the old copy goes.

| Step | Work |
| --- | --- |
| 0 | Lift the identical and near identical files: cv, canvas_ity, batch, present, the three.c patch, the web host, the shot rig, the page tools; add `lint.mjs` and `ship.mjs` |
| 1 | The input layer, `actions.c` and the prompt painter; the web page's controls written from the same table |
| 2 | The audio bus with its limiter, the synth and arranger |
| 3 | The mode stack, chunked saves, shell menus |
| 4 | Registries, the stage interface, the director, runtime actor models |
| 5 | The story VM with an opcode registry; the script compiler's core with each game's ops as a plugin |
| 6 | The fight core as data |
| 7 | `template/` and `wasmwright new` |
| 8 | Every game moves as it is next touched, until no file lives in two game repos |

## Progress

- 2026-12-04, step 0 (part): v0.1.0 lifts cv, canvas_ity, batch, the three.c patch and the web host, with `ww_log` and `tools/lint.mjs`. v0.2.0 lifts present and adds looks (`gfx/look.h`): a game's last pass is a fragment shader it hands over, with an optional hook for its own uniforms. SMALL PARTS (a PS1 look) and KEYHOLDER (a PS2 look and a flashback grade) build from it on their `wasmwright` branches; each played the same seeded script as its `main` and matched it pixel for pixel on six frames at 1280x720 and three at 1920x1080.
- Still in step 0: the shot rig (six versions today), the page tools, `hud_gl.c`, `ship.mjs`.
- 2026-12-24, v0.12.0: caught up with upstream. The web host bundle is wasmcart 0.47.3, built by `tools/host-bundle.mjs`; the three.c patch has a v0.187.94 twin; `ww_buoy` takes cartwheel's quadratic `drag_area` and `ww_waves_wind` raises a sea from the wind; the race test runs twelve seeds. Games keep three.c v0.186.4 and their own host copies until each moves.

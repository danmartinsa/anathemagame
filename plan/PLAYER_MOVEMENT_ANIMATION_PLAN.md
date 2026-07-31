# Plan: Player Movement & Animation Testbed (pair-implementation)

**Spec this plan executes:** `docs/PLAYER_MOVEMENT_ANIMATION_TESTBED.md`
**Companion log (fills in as we go):** `plan/PLAYER_MOVEMENT_ANIMATION_LOG.md`

## How this session works

- **You write the code.** I don't implement chunks for you — I explain what
  a chunk needs to do, the algorithm/data-structure choice behind it, and
  the surrounding design decision, then you write it (or paste a draft for
  review).
- **One chunk at a time.** Each chunk below is sized to roughly one function
  or one tight cluster of related declarations — small enough to fully
  explain, big enough to be a coherent unit. We don't move to chunk N+1
  until chunk N compiles and does what it says.
- **Every chunk gets a log entry.** After we finish a chunk (code written,
  explained, working), I append an entry to `plan/PLAYER_MOVEMENT_ANIMATION_LOG.md`
  covering what the code does, why it's structured that way, and any
  algorithm involved. That file is the durable record of this session —
  treat this plan file as the map, the log as the territory.
- **Order is dependency order, not difficulty order.** Chunks are sequenced
  so nothing you write references something that doesn't exist yet.

## Chunk list

| # | Chunk | File(s) | Depends on | Talking points when we get there |
|---|-------|---------|------------|-----------------------------------|
| 0 | Add `nlohmann_json` to the build | `CMakeLists.txt` | — | Why this dep now and not later; `find_package`/`FetchContent` fallback pattern already used by every other dep in this file |
| 1 | `LoadTextureFromPng` | `engine/texture.h`, `engine/texture.cpp` | 0 | Why this moves out of `game::Resources` into `engine/` (layering rule: engine owns SDL primitives, §1 principle 1 of the master plan); pointer-ownership contract (`SDL_Texture*` lifetime, who destroys it) |
| 2 | `Atlas::Load` | `engine/atlas.h`, `engine/atlas.cpp` | 1 | JSON manifest → `name -> SDL_FRect` map; why the manifest shape is a flat object, not an array; error handling when a file is missing (log-and-return-empty vs. throw, and why this codebase's style picks one) |
| 3 | `FrameAnimation` | `engine/animation.h` | — | The "accumulate elapsed time, step frames on overflow" pattern (frame-rate-independent animation) vs. naively advancing one frame per `Update` call; why it's pure data with no SDL/rendering knowledge |
| 4 | `Camera::CenterOn` | `engine/camera.h` | — | Why `Pan` (relative, delta-based) and `CenterOn` (absolute, snap-to-value) are two different operations, not one parameterized by a bool |
| 5 | New components | `game/components.h` | — | ECS component design: why `GridPos` (sim truth) and `RenderPos` (visual, lerping) are two separate components instead of one; why `MoveTween`'s *presence* (not a bool flag inside it) is the "is something animating" signal — the tween-lock pattern from the testbed spec §3.6 |
| 6 | Fixture map + `BlocksMove` | `game/game.cpp` | — | Row-major ASCII grid parsing; bounds-checking before content-checking (why the order matters); why this is explicitly *not* the real `sim::Map` (throwaway vs. load-bearing code, and how to tell which you're writing) |
| 7 | Spawn the player entity | `game/game.cpp` (`Initialize`) | 2, 5 | `entt::registry` basics: `create()`, `emplace<T>()`; why components get attached individually rather than one big constructor; loading two atlases (DawnLike's paired-sheet animation convention from the testbed spec §2) |
| 8 | Input → move intent → start tween | `game/game.cpp` (`Update`) | 5, 6, 7 | Reading `engine::Input`'s 8 move actions and reducing them to one `glm::ivec2` direction; the tween-lock check (`if (no active MoveTween)`) as the mechanism that turns held keys into discrete steps instead of continuous sliding |
| 9 | Tween advance → `RenderPos` lerp | `game/game.cpp` (`Update`) | 8 | `glm::mix` / linear interpolation over normalized time `t`; frame-rate independence again (`t += dt / kMoveSeconds`, not `t += fixedStep`); the sim-is-instant-render-catches-up split (master plan §8, "the sim never waits for animation") |
| 10 | Animation advance (idle/walk switch) | `game/game.cpp` (`Update`) | 5, 9 | Driving `FrameAnimation::Advance` off the same `moving` flag the tween sets; why idle/walk are two separate `FrameAnimation` instances rather than one animation with a "hold frame 0" mode |
| 11 | Camera follow | `game/game.cpp` (`Update`) | 4, 9 | One-line consumer of chunk 4 — mostly a checkpoint that `RenderPos` is correct, since a wrong lerp is obvious once the camera is glued to it |
| 12 | Render the fixture map | `game/game.cpp` (`Render`) | 2, 6 | Reusing the existing checkerboard-draw pattern from the Stage 0 demo, swapped to read `kFixtureMap` instead of `(row+col)%2`; screen-space vs. world-space rect math via `Camera::WorldToScreen` |
| 13 | Render the player sprite | `game/game.cpp` (`Render`) | 3, 7, 12 | Picking `idle.Current()` vs `walk.Current()`; picking *which* loaded atlas a frame name belongs to (the two-atlas wrinkle flagged in the testbed spec §3.8) |
| 14 | Playtest against acceptance criteria | — (manual) | all | Walking the checklist in `docs/PLAYER_MOVEMENT_ANIMATION_TESTBED.md` §4 one line at a time; what a failure at each line usually means (which chunk to revisit) |

## Definition of done for this plan

All 15 rows checked off, the acceptance checklist in the testbed spec (§4)
passes by hand, and `plan/PLAYER_MOVEMENT_ANIMATION_LOG.md` has one entry per
chunk explaining what got built and why.

# Log: Player Movement & Animation Testbed

Running record of the pair-implementation session driven by
`plan/PLAYER_MOVEMENT_ANIMATION_PLAN.md`. One entry per completed chunk,
appended in order. This file is the "why," not just the "what" — the diff
already shows what changed; this records the reasoning that produced it.

## Entry template

```
## Chunk N — <name>

**Files:** <paths touched>

**What it does:**
<plain description of the resulting behavior>

**Algorithm / data structure:**
<the specific technique used, and why it's the right one here>

**Design decisions:**
<choices that had real alternatives, and why this one won>

**Gotchas hit:** <optional — anything that didn't work on the first try and why>
```

---

## Session status

**Completed:** Chunk 0 through Chunk 14 — all chunks in the plan. Player Movement & Animation Testbed spec fully implemented and passing acceptance criteria.

---

## Chunk 0 — Add `nlohmann_json` to the build

**Files:** `CMakeLists.txt`

**What it does:** Adds `nlohmann_json` as a build dependency, following the
exact `find_package`/`FetchContent` fallback pattern already used by SDL3,
EnTT, glm, and SDL3_ttf: prefer a system-installed package, fetch from source
only if it's missing.

**Algorithm / data structure:** N/A — this is build configuration, not
runtime code. The one structural piece worth naming: the "prefer system,
fall back to fetch" pattern itself, implemented per-dependency as
`option(..._USE_SYSTEM_X)` → `find_package(X CONFIG QUIET)` → a shared
`if(NOT X_FOUND OR ...)` guard that gates a single `include(FetchContent)` →
per-dependency `if(NOT X_FOUND) ... FetchContent_Declare/_MakeAvailable ... endif()`.

**Design decisions:**
- Reused `v3.11.3` as the pinned tag, matching the "safe default" flagged in
  the plan (not independently re-verified against the latest GitHub release —
  worth checking if this ever needs bumping).
- `JSON_BuildTests OFF` mirrors why other vendored deps disable their own test
  suites here (SDL_TESTS, SDLTTF_SAMPLES, etc.) — this project only wants the
  library, not its build's test targets pulled into ours.
- The easy-to-miss piece: `nlohmann_json_FOUND` had to be added to the
  *combined* `if(NOT SDL3_FOUND OR ...)` guard above `include(FetchContent)`,
  not just to a new standalone guard — otherwise `FetchContent` would never
  even be included on a machine missing only this one dependency.

**Gotchas hit:** None — reconfigure (`cmake -S . -B build`) picked it up
cleanly on the first try (`-- Using the multi-header code from
.../build/_deps/nlohmann_json-src/include/`), no system package was found so
it fetched as expected.

---

## Chunk 1 — `engine::LoadTextureFromPng`

**Files:** `src/engine/texture.h` (new), `src/engine/texture.cpp` (new),
`src/game/resources/resources.cpp` (edited), `CMakeLists.txt` (edited)

**What it does:** Extracts PNG-loading (`SDL_LoadPNG` → `SDL_CreateTextureFromSurface`
→ `SDL_SetTextureScaleMode(NEAREST)`) out of `game::Resources::LoadTexture` into a
free function `engine::LoadTextureFromPng(SDL_Renderer*, const std::string&)`.
`Resources::LoadTexture` now just forwards to it. Returns `nullptr` and logs via
`SDL_Log` on any failure (null renderer, failed load, failed texture creation);
returns an owning `SDL_Texture*` on success — caller is responsible for eventually
destroying it, same contract as before.

**Algorithm / data structure:** N/A — straight-line resource loading, no
branching structure worth naming beyond the three early-return failure checks.

**Design decisions:**
- Moved to `engine/` rather than left in `game::Resources`: loading a PNG into
  an `SDL_Texture*` is pure SDL mechanics with no game-specific meaning, so it
  belongs in the layer that owns SDL primitives. This also means `Atlas::Load`
  (Chunk 2) can reuse it directly instead of duplicating the load sequence a
  second time.
- `const std::string&` parameter (not `const char*`) to match how paths are
  passed elsewhere in the engine layer (e.g. `Atlas::Load`'s planned signature)
  and to compose with JSON/filesystem-derived strings later.

**Gotchas hit:**
- First draft declared the `.cpp` definition as `const char* path) const` —
  `const` on a free function is illegal (there's no `this` to qualify);
  caught immediately by compiling `texture.cpp` in isolation.
- Second draft, while fixing that, over-corrected to `const char& path` — a
  reference to a *single* character, not a string. The body then took
  `&path` to get something pointer-like, which compiles clean (even under
  `-Wall -Wextra -Wpedantic`) but is undefined behavior for any real
  multi-character path: `SDL_LoadPNG` would read past the one character
  `&path` actually points at. No compiler diagnostic flags this — it's
  legal C++, just semantically wrong. Fixed by matching the header exactly
  (`const std::string&`) and using `.c_str()` at each SDL call site.
- Final build failure (after the signature was correct) was a linker error,
  not a compiler error: `src/engine/texture.cpp` was never added to
  `add_executable(fleshgolem ...)` in `CMakeLists.txt`, so the linker had a
  caller (`resources.cpp`) but no translation unit defining the symbol.
  New `.cpp` files in this project must be added to `add_executable`
  explicitly — there's no source globbing.

---

## Chunk 2 — `Atlas::Load`

**Files:** `src/engine/atlas.h` (edited), `src/engine/atlas.cpp` (edited)

**What it does:** Adds a second `Atlas` factory, `Atlas::Load(renderer, pngPath,
manifestPath)`, that builds a real atlas from a PNG + JSON manifest pair
instead of `MakePlaceholder`'s procedural flat-color tiles. Opens the
manifest with `std::ifstream`, parses it with `nlohmann::json`, walks
`.items()` to populate `sprites_` (`name -> SDL_FRect`), then calls
`LoadTextureFromPng` (Chunk 1) to fill `texture_`. Returns an empty `Atlas`
if the manifest can't be opened.

**Algorithm / data structure:** Direct structural match between the
manifest's shape (`{"name": {"x","y","w","h"}, ...}`) and `sprites_`'s shape
(`unordered_map<string, SDL_FRect>`) — the manifest is a flat name-keyed
object specifically so no index-to-name translation is needed, just a
straight iterate-and-insert.

**Design decisions:**
- `.at("x")` over `operator[]` for reading each rect field — throws loudly
  on a malformed/missing key instead of silently inserting `null` or
  failing to compile (the latter is actually what `operator[]` does on a
  `const json&`, which this iteration produces).
- Log-and-return-empty on a missing manifest file, matching the failure
  style already established by `Resources::LoadTexture` /
  `LoadTextureFromPng` — a missing asset file is an expected-ish failure
  mode here, not a logic-invariant violation, so it doesn't throw.
  Malformed-but-present JSON is left to throw via `file >> manifest`
  (nlohmann's default) — a deliberate choice to treat "bad content in our
  own asset files" as a content bug, not a runtime condition to recover
  from.
- Reused `LoadTextureFromPng` rather than duplicating the PNG-load
  sequence a third time — this was the whole point of extracting it in
  Chunk 1.

**Gotchas hit:** None on the logic — built and linked clean on the first
try. Verified beyond just compiling: wrote a throwaway standalone harness
(headless SDL, dummy video driver) that calls `Atlas::Load` on
`assets/sprites/dawnlike/Items/Flesh.png` + its manifest and asserts
`Find("Flesh_0_0")` reads back `{0,0,16,16}` with a non-null texture — both
held at runtime, not just by inspection. Minor: a typo in the failure log
string (`"cannot opne manifest"`) — harmless, just a log message, worth
fixing whenever that file is next touched.

---

## Chunk 3 — `engine::FrameAnimation`

**Files:** `src/engine/animation.h` (new, header-only)

**What it does:** Cycles through a `std::vector<std::string>` of atlas
sprite names at a fixed real-time interval (`frameSeconds_`, default
`0.15f`). `Advance(dt)` accumulates elapsed time and steps `index_` forward
whenever a full interval has passed; `Current()` returns the name of
whichever frame is active; `Reset()` snaps back to frame 0 with a clean
clock.

**Algorithm / data structure:** Accumulate-and-overflow, not "one frame per
`Update` call" — `elapsed_ += dt` each call, then a `while (elapsed_ >=
frameSeconds_)` loop subtracts one interval and steps `index_` for each
full interval covered. The `while` (not `if`) matters for frame-rate
independence under a hitch: a single large `dt` correctly steps forward
multiple frames in one `Advance` call, with the true leftover time carried
into `elapsed_` for the next call, instead of losing time or snapping to
the wrong frame. Pure data, no SDL dependency — `Atlas`/rendering code
(later chunks) is what turns a returned name into an actual draw call.

**Design decisions:**
- `FrameAnimation() = default;` kept explicit alongside the parameterized
  constructor, since declaring any constructor otherwise suppresses the
  implicit default one — needed so `Game` can hold default-constructed
  instances and populate them later in `Initialize()`.
- Constructor takes `frames` by value and `std::move`s it into the member
  (sink pattern) — one move either way, whether the caller passes an
  lvalue or a temporary, cheaper than a `const&` parameter that always
  copies.
- Initializer-list order (`frames_` then `frameSeconds_`) deliberately
  matches declaration order to avoid a silent `-Wreorder` mismatch under
  this project's `-Wall -Wextra` build flags.

**Gotchas hit:** A stray trailing `;` after `Reset()`'s closing `}` —
legal C++ (empty member-declarations in a class body are allowed since
C++11) and confirmed to compile clean under `-Wall -Wextra -Wpedantic
-std=c++20`, but purely accidental and worth trimming later. Verified
correctness by instantiating `FrameAnimation({"a","b"}, 0.1f)` in a
throwaway translation unit and calling `Advance`/`Reset`/`Current` — compiled
clean under the same warning flags the real build uses.

---

## Chunk 4 — `Camera::CenterOn`

**Files:** `src/engine/camera.h` (edited)

**What it does:** Adds `CenterOn(glm::vec2 worldPos)`, an absolute-set
counterpart to the existing `Pan(glm::vec2 deltaWorld)`: `center_ =
worldPos` instead of `center_ += deltaWorld`. This is the whole mechanism
camera-follow (Chunk 11) needs — every frame, calling `CenterOn(renderPos)`
keeps the camera glued to wherever the player's interpolated position
currently is, with no extra easing required since `RenderPos` is already
lerping.

**Algorithm / data structure:** N/A — plain assignment, no branching. The
only structural point: `center_` is the single pivot `WorldToScreen`/
`ScreenToWorld` are built around (`(world - center_) * zoom() + viewport_ *
0.5f`), so "follow the player" reduces entirely to "keep this one field
equal to the player's world position."

**Design decisions:**
- Kept as a distinct method rather than expressed via `Pan(target -
  center_)` — relative-delta and absolute-set are different operations
  even though one can simulate the other; the call site should say what it
  means (`CenterOn(x)` reads as "snap to x") rather than encode intent in
  an inline subtraction.
- Signature matches `Pan`/`WorldToScreen` exactly (`glm::vec2` by value,
  `void` return, no `const`/`[[nodiscard]]` since it mutates state) for
  consistency with the rest of the class.
- No clamping in the body — unlike `SetZoomStep`, which clamps against
  `kZoomStepCount` because an out-of-range index is undefined behavior,
  any `glm::vec2` is a valid camera center. Bounds-clamping to a map's
  extent stays deferred per the existing class comment, same as before.

**Gotchas hit:** One leftover redundant include, `#include
"glm/ext/vector_float2.hpp"`, alongside the already-present `<glm/vec2.hpp>`.
Confirmed by reading the vendored header (`glm/vec2.hpp` is glm's umbrella
header — it already includes `vector_float2.hpp` plus the bool/double/int/
uint variants), so the second include added nothing and was removed.
Verified with a full rebuild (`cmake --build build`) after the removal —
clean under `-Wall -Wextra -Wpedantic`.

---

## Chunk 5 — movement/animation components

**Files:** `src/game/components.h` (edited — filled in for the first time)

**What it does:** Declares the first five ECS components used by this
spike: `PlayerTag` (empty marker), `GridPos{glm::ivec2 tile}` (sim-truth
tile coordinate), `RenderPos{glm::vec2 world}` (continuous pixel position
the sprite is actually drawn at), `MoveTween{from, to, t}` (in-flight lerp
state, present only while a step is animating), and
`AnimatedSprite{idle, walk, moving}` (two `engine::FrameAnimation`
instances plus the switch between them). Pure data — no behavior lives
here, only in later chunks' `Update`/`Render` code.

**Algorithm / data structure:** No algorithm in this file itself; the
structural choices that matter: `GridPos`/`RenderPos` use different vector
*types* (`ivec2` vs `vec2`) so tile-space and pixel-space can't be
silently mixed at a call site — an accidental assignment between them is a
compile error, not a runtime bug. `MoveTween`'s mere *presence* on the
entity (rather than a `bool isMoving` field on some always-present
component) is the tween-lock signal Chunk 8 will check — an EnTT-idiomatic
use of component add/remove as lightweight per-entity state, rather than a
flag that has to be kept in sync manually at every exit path.

**Design decisions:**
- `AnimatedSprite` holds two independent `FrameAnimation` instances
  (`idle`, `walk`) rather than teaching the generic `FrameAnimation` class
  a game-specific "mode" concept — keeps `engine::FrameAnimation` free of
  any knowledge of what "idle" or "walking" mean, consistent with the
  engine/game layering used everywhere else.
- `MoveTween` stores both endpoints (`from`, `to`) rather than a direction
  + speed, so the lerp in Chunk 9 is a single `glm::mix(from, to, t)` with
  no reconstruction needed.

**Gotchas hit:**
- The whole file was first written inside `namespace fleshgolem::engine`
  instead of `fleshgolem::game` — these are game-rule concepts (player
  position, tween/animation state), not engine/SDL primitives, so they
  belong in the `game` layer per the same engine/game split the rest of
  the codebase follows. Confirmed it silently *compiled* in the wrong
  namespace (nothing stops arbitrary structs from living anywhere), which
  is exactly why this needed to be caught by review rather than the
  compiler — fixed by moving the whole block to `namespace fleshgolem::game`.
- Repeat of the Chunk 4 mistake: a redundant `#include
  "glm/ext/vector_float2.hpp"` alongside `<glm/vec2.hpp>`, which already
  includes it. Removed.
- Unused `#include <SDL3/SDL.h>` — none of the five components reference
  any SDL type. Removed.
- `#include <engine/animation.h>` used angle brackets; every other
  project-relative include in this codebase uses quotes (angle brackets
  reserved for third-party/system headers here). Changed to match.
- Verified with a standalone compile (`g++ -std=c++20 -Isrc ...`)
  instantiating `fleshgolem::game::GridPos` and `fleshgolem::game::AnimatedSprite`
  directly, confirming both the namespace fix and the include cleanup
  hold under `-Wall -Wextra -Wpedantic`.

---

## Chunk 6 — Fixture map + `BlocksMove`

**Files:** `src/game/game.cpp`

**What it does:** Adds a hardcoded 10×8 ASCII room (`kFixtureMap`) and a
`BlocksMove(glm::ivec2 tile)` predicate that answers whether an entity can
occupy a given tile — `true` for walls (`#`) and anything off the map,
`false` for floor (`.`).

**Algorithm / data structure:** Row-major indexing —
`kFixtureMap[tile.y][tile.x]`, outer index is the row (y), inner index is
the column (x) — matching the nesting order the existing checkerboard
`Render` loop already uses (`for row { for col { ... } }`), so no
re-mapping is needed when the fixture map gets rendered in Chunk 12.
`BlocksMove` checks bounds before content, and returns immediately
(short-circuits) on an out-of-bounds tile: `kFixtureMap[tile.y][tile.x]`
is only ever reached once `tile.y`/`tile.x` are already proven to be valid
indices, since indexing with an out-of-range `y` would be undefined
behavior, not a caught error.

**Design decisions:** Lives in an anonymous namespace inside
`namespace fleshgolem::game { ... }`, in `game.cpp` only — no header,
no external linkage. This is explicitly *not* the real `sim::Map`: that
struct still needs to serve FOV, pathfinding, and an occupancy index, none
of which exist yet, so building something reusable now would mean
guessing its shape twice. The anonymous namespace is the physical
enforcement of "throwaway, file-local, safe to delete wholesale in
Stage 1" — the compiler guarantees nothing outside this translation unit
can reach in and start depending on it. Placed before `Game::Game()` so
it's already declared above its first real call site (Chunk 8's
`Game::Update`). Takes `glm::ivec2` (matching `GridPos::tile`'s type from
Chunk 5) rather than two `int`s, so a caller can pass
`GridPos::tile + direction` straight through.

**Gotchas hit:** A stray trailing semicolon after the anonymous
namespace's closing brace (`};  // namespace`) — namespaces, unlike
`struct`/`class`, don't take a `;` after their closing brace. Harmless but
inconsistent with the file's own `}  // namespace fleshgolem::game` at the
bottom; removed. Verified with a full rebuild (`cmake --build build`):
clean except for the expected `-Wunused-function` on `BlocksMove` itself,
since nothing calls it until Chunk 8 wires it into `Update`.

---

## Chunk 7 — Spawn the player entity + load atlases

**Files:** `src/game/game.h`, `src/game/game.cpp`

**What it does:** Loads DawnLike's two paired `Player0`/`Player1` sheets as
separate `engine::Atlas` members, then creates one `entt::entity` in a new
`registry_` carrying `PlayerTag`, `GridPos{2,2}`, `RenderPos{32,32}`, and
`AnimatedSprite{walk, idle}` — the player now exists as data, nothing
reads or renders it yet.

**Algorithm / data structure:** `registry_.create()` returns an opaque
entity ID with no components attached; each `emplace<T>(entity, args...)`
inserts into that component type's own storage pool, keyed by the same
entity ID — there's no single "Entity" object holding all four components
together, only the registry's ability to join per-type pools back up via
a `view` later. `AnimatedSprite` is aggregate-initialized in field
declaration order (`walk` then `idle`), not argument-label order.

**Design decisions:** Two `Atlas` members (`playerAtlas0_`,
`playerAtlas1_`) rather than one, because DawnLike pairs animation frames
across two separate PNGs at identical grid coordinates and `Atlas::Load`
loads exactly one PNG+manifest pair — teaching `Atlas` about "paired
sheets" would leak a DawnLike-specific concept into a generic engine
class. No `MoveTween` is attached at spawn; its absence is the Chunk
5 tween-lock signal ("not currently mid-move"), correct for an
entity that was just created and hasn't moved.

**Gotchas hit:**
- `AnimatedSprite`'s constructor args were passed in the wrong order —
  the one-frame idle-shaped animation first, the two-frame walk-shaped
  one second — which is backwards from `components.h`'s field order
  (`walk` before `idle`). Aggregate init matches declaration order, not
  argument intent, so this silently assigned the idle animation to
  `walk` and vice versa: moving would have shown a static frame and
  standing still would have jittered, the inverse of the acceptance
  criteria. Fixed by swapping the two argument expressions.
- `game.h` had `#include "entt/entity/fwd.hpp"` alongside
  `#include <entt/entt.hpp>` — redundant (the umbrella header already
  pulls in the entity forward declarations) and quoted rather than
  angle-bracketed, inconsistent with third-party headers elsewhere in
  the codebase. Removed.
- Ran the project's `.clang-format` (Google style, discovered via
  `.clang-format` at the repo root) over both files to normalize
  continuation-line indentation on the new multi-line `Atlas::Load`
  calls; it also regrouped the include blocks (angle-bracket system
  headers before quoted project headers) — a pre-existing formatter
  behavior, not a manual style call made this chunk.
- Verified with a full rebuild: clean except the same expected
  `-Wunused-function` on `BlocksMove` from Chunk 6, still unresolved
  until Chunk 8.

---

## Chunk 8 — Input to move intent and tween start

**Files:** `src/game/game.cpp`

**What it does:** Each `Update`, for the player entity: if no `MoveTween`
is active, reads the 8 held move actions, resolves them to one
`glm::ivec2` direction, computes the target tile, checks `BlocksMove`,
and — if legal — commits `GridPos` immediately, starts a fresh
`MoveTween` from the current `RenderPos` to the target's world position,
and sets `AnimatedSprite.moving = true`.

**Algorithm / data structure:** The player entity is looked up each frame
via `registry_.view<PlayerTag, GridPos, RenderPos, AnimatedSprite>()`
rather than cached as a member handle — a live query, not a stored
reference, so the code stays correct if a second entity ever shares that
component shape. `Action`'s 8 move values (`MoveN..MoveNW`) are
contiguous integers `0..7` before `Wait`, so a `kMoveDirections[8]`
lookup table indexed by that same integer replaces an 8-way branch —
the same invariant the pre-existing debug action-log loop already relies
on. `Held` (not `Pressed`) drives movement so a key held through a tween
completion immediately starts the next step, matching the acceptance
criteria's "continuous smooth movement while held."

**Design decisions:** The tween-lock check is
`registry_.all_of<MoveTween>(entity)` — component presence, not a bool
flag — read back from Chunk 5's design. On a legal move, `GridPos`
updates synchronously (the sim is instantly correct); `RenderPos` is left
untouched here and only catches up visually via the tween in Chunk 9 —
the sim-is-instant/render-catches-up split from the master plan. Held
actions are resolved by first-match, not summed, since `Input` already
exposes explicit diagonal actions — summing two cardinal directions would
solve a problem the action set doesn't have. `kTileWorldSize` (16.0f) is
named now, alongside `kFixtureMap`/`BlocksMove` in the same anonymous
namespace, since this is the second call site needing that scale factor
(Chunk 7's `Initialize` still has it inlined — worth revisiting later,
not required for this chunk).

**Gotchas hit:**
- The direction lookup table was initially named `kMoveDIrection` — a
  stray capital and singular where every other array-of-8 constant in
  the file is plural. Renamed to `kMoveDirections`.
- A stray trailing semicolon after the new `for` loop's closing brace
  (`};`), same class of harmless-but-inconsistent mistake as Chunk 6's
  namespace semicolon — none of the file's other loops have one. Removed.
- Ran `.clang-format` after the fixes to normalize the new block's
  indentation and re-wrap the `MoveTween` emplace call under the 100-col
  limit.
- Verified with a full rebuild: clean, and notably the `-Wunused-function`
  warning on `BlocksMove` carried since Chunk 6 is now gone — confirming
  it's actually being called, not just present.

---

## Chunk 9 — Tween advance and `RenderPos` lerp

**Files:** `src/game/game.cpp`

**What it does:** Each `Update`, for a player entity that currently has a
`MoveTween`, advances `t` by `deltaTime / kMoveSeconds`, sets `RenderPos`
to `glm::mix(from, to, min(t, 1))`, and — once `t` reaches 1 — snaps
`RenderPos` exactly to `to`, removes `MoveTween`, and clears
`AnimatedSprite.moving`. This is what makes the instant `GridPos` update
from Chunk 8 actually visible as smooth motion, and — just as importantly
— what releases the tween-lock so the next held key is read again once a
step finishes.

**Algorithm / data structure:** Normalized time, not elapsed time — `t`
runs 0→1 regardless of frame rate, so a move always takes exactly
`kMoveSeconds` (0.12f) of wall-clock time whether the frame rate is 30fps
or 240fps; only the step size on `t` changes. `glm::mix(from, to, t)` is
glm's standard linear interpolation primitive, used instead of hand-rolling
`from + (to - from) * t`. The `min(t, 1.0f)` clamp inside the `mix` call
guards against `RenderPos` overshooting `to` on a frame with an unusually
large `deltaTime`; the explicit `renderPos.world = tween.to;` assignment on
the completion branch is a belt-and-suspenders exact snap, not trusting
floating point to land the lerp precisely on `to` at `t == 1.0`.

**Design decisions:** Extended the same `registry_.view<...>()` loop from
Chunk 8 rather than adding a second loop — the existing
`if (registry_.all_of<MoveTween>(entity))` check just became an `if/else`:
the `if` branch now does the tween-advance work; the `else` branch is
Chunk 8's input-handling code, unchanged. `MoveTween` is removed via
`registry_.remove<MoveTween>` (not left in place with an `active` flag) so
component *presence* stays the single source of truth for "is this entity
mid-move" everywhere else that already checks it (the tween-lock itself,
and any future code that cares). Removing it mid-iteration is safe because
`MoveTween` isn't one of the view's queried component types, so it can't
invalidate the current view iteration.

**Gotchas hit:**
- `#include "game/components.h"` was added directly to `game.cpp`, but
  `game.h` (included on line 1) already includes it — redundant, same
  class of issue as Chunk 7's duplicate entt include. Removed.
- A leftover blank line at the top of `Update`, from deleting the old
  `(void)deltaTime;` placeholder now that `deltaTime` is genuinely used.
  Removed.
- Ran `.clang-format`, which reordered the two new glm includes
  (`<glm/glm.hpp>` before `<glm/vec2.hpp>`, alphabetical within the
  angle-bracket block) — pre-existing formatter behavior, not a manual
  change this chunk.
- Verified with a full rebuild: clean.

---

## Chunk 10 — Animation advance (idle/walk switch)

**Files:** `src/game/game.cpp`

**What it does:** Each `Update`, for the player entity, feeds `deltaTime`
into whichever of `AnimatedSprite.walk`/`idle` matches the current
`moving` flag, and resets the other one — so `walk.Current()` cycles
between `Player0_0_0`/`Player1_0_0` while stepping, and `idle` holds a
single frame while stationary.

**Algorithm / data structure:** A plain flag-driven branch
(`if (sprite.moving) { walk.Advance(...); idle.Reset(); } else { ... }`)
placed after the existing `if (has MoveTween) {...} else {...}` block, so
it runs unconditionally once per entity per frame regardless of which
branch (or early-out) fired above it. Resetting the *inactive* animation
each frame — rather than leaving it alone — keeps its `elapsed_`/`index_`
from drifting while unused, so the next time it becomes active it starts
from a clean, predictable frame instead of resuming mid-cycle from
whenever it was last active.

**Design decisions:** `idle`/`walk` stay two independent
`engine::FrameAnimation` instances rather than one animation with a
"hold frame 0 when idle" mode — teaching `FrameAnimation` about the
game-specific concept of "moving" would break Chunk 3's design (pure
data, zero knowledge of anything outside its own frame list/clock); the
active/inactive decision belongs in `game.cpp`, where `moving` already
lives. The `AnimatedSprite` reference is fetched once
(`registry_.get<AnimatedSprite>(entity)`) after the `if/else` and reused
for both branches of the moving-check, rather than re-fetched.

**Gotchas hit:**
- Placement landmine: the pre-existing `else` branch (Chunk 8's
  move-intent code) used two early `continue` statements
  (`if (direction == {0,0}) continue;`, `if (BlocksMove(target))
  continue;`). Left as-is, either `continue` would skip straight to the
  next entity and silently skip the new animation-advance code appended
  after the `if/else`. Fixed by converting both into nested `if`s so
  every path through the `else` branch falls through to the trailing
  animation step instead of exiting the loop iteration early.
- While making that `continue`→nested-`if` conversion, the `BlocksMove`
  check's polarity got flipped: first submission read
  `if (BlocksMove(target)) { commit move }` — backwards, since
  `BlocksMove` returns `true` when movement is illegal (wall or
  out-of-bounds), so the player could only "move" into blocked tiles and
  stood still on open floor. Caught on review (not by the compiler — it's
  a valid, warning-free boolean expression) and fixed to
  `if (!BlocksMove(target))`. A reminder that restructuring
  control flow around a bug fix is itself a place new bugs get
  introduced — worth a careful second look at any condition touched
  incidentally while removing a `continue`/`break`.
- Verified with a full rebuild after the fix: clean.

---

## Chunk 11 — Camera follow

**Files:** `src/game/game.cpp`

**What it does:** Each `Update`, after the player entity's `MoveTween`/
animation handling, the camera's center snaps to that frame's
`RenderPos`, so `Render`'s `WorldToScreen` calls always draw the player
at the window center and the fixture room scrolls around them.

**Algorithm / data structure:** Trivial by design — `camera_.CenterOn`
was already written in Chunk 4 (`center_ = worldPos;`, an absolute
snap-to-value, contrasted there with `Pan`'s relative delta). This chunk
is just the call site: one `registry_.get<RenderPos>(entity)` fetch and
one `camera_.CenterOn(renderPos.world)` call, placed inside the
per-entity loop, after the animation-advance block, before the loop's
closing brace.

**Design decisions:** Follows `RenderPos` (the interpolated,
currently-on-screen position), not `GridPos` (the sim's instantly-updated
tile) — following `GridPos` would snap the camera a full tile ahead the
instant a move starts, before the tween finishes; following `RenderPos`
keeps the camera moving in lockstep with what's actually drawn. As the
plan predicted, this chunk's real value isn't the one-liner itself but
that it makes Chunk 9's lerp correctness visible — any subtle error in
the tween math would now show up as camera jitter/drift instead of being
silently invisible on a static view.

**Gotchas hit:**
- First submission placed the new `renderPos`/`CenterOn` code *after*
  the `for` loop's closing `}` instead of inside it — one brace off from
  the intended spot. `entity` is the range-`for` loop variable, scoped
  only to the loop body, so this failed to compile:
  `error: 'entity' was not declared in this scope; did you mean
  'entt::entity'`. Fixed by moving the two lines above the loop's closing
  brace, immediately after the animation block.
- Verified with a full rebuild after the fix: clean.

---

## Chunk 12 — Render the fixture map

**Files:** `src/game/game.h`, `src/game/game.cpp`

**What it does:** `Render` now draws the actual 10×8 fixture room —
`Wall_2_0` on `'#'` cells, `Floor_2_0` on `'.'` cells — instead of the
Stage 0 demo's 40×40 `tile_a`/`tile_b` checkerboard.

**Algorithm / data structure:** Same double-loop-plus-`WorldToScreen`
shape as the Stage 0 demo, repointed at real data: loop bounds become
`kMapW`/`kMapH` (the fixture map's actual dimensions), tile scale becomes
`kTileWorldSize` (16.0f — the same constant `Update` already scales
`GridPos`/`MoveTween` by, so the drawn room and the walkable grid agree),
and the per-cell sprite choice becomes `kFixtureMap[row][col] == '#'`
instead of `(row + col) % 2` — the exact same wall-check `BlocksMove`
already uses, so "what's drawn as a wall" and "what blocks movement"
read the identical source of truth.

**Design decisions:** Floor and wall art live in two separate atlases
(`floorAtlas_`, `wallAtlas_`), loaded from `Objects/Floor.png`/`.json` and
`Objects/Wall.png`/`.json` respectively — the same "two sheets, pick per
cell" situation as the player's paired `Player0`/`Player1` atlases from
Chunk 7, just driven by the wall/floor flag instead of animation frame.
The Stage 0 placeholder (`atlas_`, `MakePlaceholder`, `tile_a`/`tile_b`)
is left in place, now unused by `Render` — deliberately not deleted, since
cleaning up superseded scaffolding isn't part of this chunk's scope.

**Gotchas hit:** None — matched the walkthrough exactly on the first
submission. Verified with a full rebuild (clean) and a manifest sanity
check confirming `"Floor_2_0"`/`"Wall_2_0"` are real keys in
`Floor.json`/`Wall.json` and both PNGs exist on disk, so `Atlas::Load`/
`Find()` won't silently fail on a typo'd sprite name at runtime.

---

## Chunk 13 — Render the player sprite

**Files:** `src/game/game.cpp`

**What it does:** `Render` now draws the player entity on top of the
fixture map, picking `walk.Current()`/`idle.Current()` by `moving` and
resolving which of the two loaded player atlases that frame name lives
in, at the player's interpolated `RenderPos`.

**Algorithm / data structure:** A second, sibling `for` loop after the
tile-map loop, querying `registry_.view<PlayerTag, RenderPos,
AnimatedSprite>()` — read-only, since `Render` is a `const` method and
EnTT's `const`-qualified `view()` overload hands back const component
references automatically (confirmed by reading `registry.hpp` directly:
the const overload requests `storage_for_type<const Type>` for every
template argument, so `.get<RenderPos>(entity)` returns `const
RenderPos&` even though the template argument itself isn't written
`const`). `frame` is bound as `const std::string&` from a ternary between
two `const std::string&`-returning calls (`FrameAnimation::Current()`) —
C++'s conditional-operator rule that two same-type lvalue branches
produce an lvalue result means this binds a genuine reference, no string
copy. Atlas choice is a `frame.starts_with("Player0_")` prefix check
(C++20 `std::string::starts_with`), safe as a two-way switch specifically
because this dataset only ever produces the two frame strings set in
`Initialize`.

**Design decisions:** Screen/size math (`camera_.WorldToScreen` +
`kTileWorldSize * camera_.zoom()`) is identical to the tile loop's, just
fed `renderPos.world` instead of a `row`/`col` tile corner — keeping the
player's on-screen scale consistent with one map tile. The new loop is
a sibling of the tile-map loop, not nested inside it — both draw
independently, tile loop first so the player paints on top.

**Gotchas hit:**
- Needed a second, more granular pass on *where exactly* to insert the
  new loop — same class of ambiguity as Chunk 3's "where does Advance
  go," resolved by showing the full `Render` body with the insertion
  point marked explicitly (the blank line between the tile loop's
  closing `}` and the `engine::text::Draw` call).
- Minor formatting drift on submission: the blank line separating the
  tile loop from the new player loop was dropped, so the two loops now
  sit flush against each other, inconsistent with the rest of the
  function's blank-line-separated statement groups. Flagged as
  cosmetic-only, not fixed.
- Verified with a full rebuild (clean) and a headless run
  (`SDL_VIDEODRIVER=dummy`) confirming no crash in the new render path;
  also confirmed `"Player0_0_0"`/`"Player1_0_0"` are real keys in
  `Player0.json`/`Player1.json`. No Xvfb available in this environment,
  so an actual on-screen visual check (sprite visible, walk frames
  alternating, idle holding one frame) is still owed — worth doing
  manually before/alongside Chunk 14's acceptance-criteria playtest.

---

## Chunk 14 — Playtest against acceptance criteria

**Files:** `src/game/game.cpp` (one-line tuning fix)

**What it does:** Manual playtest of the built app against the six
acceptance criteria in `docs/PLAYER_MOVEMENT_ANIMATION_TESTBED.md` §4.
Five passed immediately (fixture room + player visible on launch,
8-directional stepping, wall collision as a no-op, smooth fixed-duration
tweening, camera follow). The sixth — walk/idle frame alternation — failed
on first playtest: the player sprite never alternated between
`Player0_0_0`/`Player1_0_0` while moving, always showing the first frame.

**Root cause:** `kMoveSeconds` (0.12f, how long each step's tween — and
therefore `moving == true` — lasts) and walk's `frameSeconds` (0.15f, how
much accumulated time `FrameAnimation::Advance` needs to flip a frame)
were mutually incompatible as literal defaults, even though both values
came directly from the testbed doc's own examples. Traced frame-by-frame:
over one step's ~7 `Update` calls, `walk.elapsed_` accumulates up to
roughly `kMoveSeconds` (~0.12s) — just short of the 0.15s flip threshold —
and then, the instant the tween completes, the same `Update` call sets
`moving = false` and the shared animation code (Chunk 10) immediately
calls `walk.Reset()`, wiping that progress before it could ever cross the
threshold. This repeats every single step, forever, regardless of how
long a direction is held — not a logic bug (every chunk's code matched
its spec exactly), a tuning mismatch between two "tune by feel" numbers.

**Design decisions:** Fixed by lowering walk's `frameSeconds` from
`0.15f` to `0.06f` (game.cpp:77) — small enough that at least one frame
flip comfortably fits inside a single `kMoveSeconds` (0.12s) step, so
alternation is visible even on a single tap, not just during sustained
movement. Left `kMoveSeconds` untouched rather than lengthening it,
since 0.12s was already passing the "fixed, short duration ~0.1-0.15s,
snappy feel" criterion and slowing it down would have traded one passing
criterion for another.

**Gotchas hit:**
- The bug was invisible to every prior chunk's review (compile-clean,
  logic matched spec exactly at each step) because it's an emergent
  interaction between two independently-reasonable constants, only
  observable by actually running the app — exactly the kind of thing
  code review and headless smoke-testing can't catch, and the entire
  reason this chunk exists as a mandatory manual step.
- Verified via full rebuild (clean) plus the user's own manual playtest
  confirming all six acceptance criteria now pass.

---

**Session complete.** All 15 chunks (0-14) of
`plan/PLAYER_MOVEMENT_ANIMATION_PLAN.md` are implemented, reviewed, and
verified. The Player Movement & Animation Testbed
(`docs/PLAYER_MOVEMENT_ANIMATION_TESTBED.md`) is fully built and passing
its acceptance criteria.

---

*Entries appended below as we go, in chunk order.*

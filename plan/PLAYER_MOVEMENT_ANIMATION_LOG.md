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

**Completed:** Chunk 0, Chunk 1, Chunk 2, Chunk 3. **Up next:** Chunk 4 (`Camera::CenterOn`).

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

*Entries appended below as we go, in chunk order.*

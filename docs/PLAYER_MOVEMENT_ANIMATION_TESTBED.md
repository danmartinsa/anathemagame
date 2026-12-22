# Player Movement & Animation Testbed

> **Status: complete.** This describes the spike as it was planned, when the project
> followed GDD v0.1. Stage 1 of the master plan replaces its map and movement code.

**Companion to:** `docs/TECHNICAL_MASTER_PLAN.md`
**Purpose:** a minimal, runnable scene that proves out three things end-to-end —
real sprite-sheet loading, 8-directional grid movement with a tweened render
position, and frame-based animation — using the imported DawnLike assets
(`assets/sprites/dawnlike/`). This is a **spike**, not Stage 1: it deliberately
pulls forward just enough of Stage 0.5/0.6 and Stage 1.1/1.2/1.5 to get a
character moving and animating on screen, and just as deliberately skips
everything Stage 1 needs that movement/animation doesn't (AP economy, FOV,
pathfinding, the real `Map`/`Tile` struct, doors). See
[§20 Stage 1 — Grid World & Turn Loop](TECHNICAL_MASTER_PLAN.md#20-stage-1--grid-world--turn-loop)
for the real thing this gets superseded by.

**Why a separate document:** the master plan sequences the *whole* Stage 1
build. This is a narrower, immediately-executable slice of it, scoped to
answer one question fast — "does a DawnLike sprite move and animate
correctly on this engine?" — before sinking time into `Map`, FOV, and the
turn machine.

---

## 1. What already exists (verified against the current tree)

| Piece | State |
|-------|-------|
| `engine::Application` / `GameInterface` | Working — owns the SDL window/renderer/event loop, calls `Initialize`/`HandleEvent`/`Update`/`Render`. |
| `engine::Input` | Working. `Action` enum already has `MoveN/NE/E/SE/S/SW/W/NW`, edge-detected `Pressed`/`Held`, mouse position/delta/wheel. Nothing reads the move actions yet. |
| `engine::Camera` | Working: `WorldToScreen`/`ScreenToWorld`, `Pan` (relative), stepped zoom. **No absolute "center on" setter** — needed for camera-follows-player. |
| `engine::Atlas` | Only `MakePlaceholder` (procedural flat-color tiles) + `Find` + `DrawSprite`. **No PNG+manifest loader** — this is the comment in `atlas.h` marking the swap-in point. |
| `engine::text`, `engine::draw` | Working (font loading/draw, FillRect/StrokeRect/Line). |
| `game::Resources::LoadTexture` | Already loads a PNG from disk via `SDL_LoadPNG` + `SDL_CreateTextureFromSurface`, nearest-neighbor scale mode set. This is exactly the texture half of what `Atlas::Load` needs — reuse it, don't reimplement. |
| `game::components.h` | **Empty.** No ECS components exist yet. |
| EnTT | Linked in `CMakeLists.txt`, **not used anywhere in `src/`** yet. This spike is the first thing to touch `entt::registry`. |
| `nlohmann_json` | **Not in `CMakeLists.txt` yet** (master plan §19.1 lists it as pending Stage 0.1 work). Required here to parse the DawnLike atlas manifests. |
| `assets/sprites/dawnlike/` | Imported, grid-sliced into per-sheet `.json` manifests. See its `SOURCE.md`. |

Net gap: a JSON dependency, a real atlas loader, a handful of components, one
`Camera` method, and the movement/animation logic itself in `Game`.

---

## 2. Assets selected for this test (verified by inspection, not guessed)

DawnLike's manifest names are positional (`<Sheet>_<row>_<col>`,
`assets/sprites/dawnlike/SOURCE.md`). These specific cells were opened and
visually confirmed to be sane, matching-palette picks:

| Role | Sheet(s) | Manifest name(s) | What it looks like |
|------|----------|-------------------|---------------------|
| Player, frame A | `Characters/Player0.png` | `Player0_0_0` | Humanoid in light robe/armor, top-down, single facing |
| Player, frame B | `Characters/Player1.png` | `Player1_0_0` | Same character, same cell position, alternate animation pose (DawnLike's convention: `Sheet0`/`Sheet1` are paired animation frames at identical grid coordinates, not different characters) |
| Floor tile | `Objects/Floor.png` | `Floor_2_0` | Solid teal/cyan stone floor, flat and tileable — rows 0–1 of `Floor.png` are a legend/palette key, not art; real tiles start at row 2 |
| Wall tile | `Objects/Wall.png` | `Wall_2_0` | Solid teal stone wall, same color family as `Floor_2_0` — rows 0–1 of `Wall.png` are likewise a legend, not art |

`Wall.png` is a 16-way blob-autotile sheet (per
[§6.1](TECHNICAL_MASTER_PLAN.md#61-walls-tile-based)); `Wall_2_0` is just the
"fully solid" cell, picked because it reads correctly as an isolated block
without needing the neighbor-mask logic that real wall rendering needs later.
Don't build autotiling for this spike — that's `render/raid_renderer.cpp`
territory in Stage 1.5, not this test.

---

## 3. Build order

### 3.1 — `nlohmann_json` dependency

Add exactly like the other fetched deps in `CMakeLists.txt` (`find_package`
with a `fleshgolem_USE_SYSTEM_NLOHMANN_JSON` option, `FetchContent` fallback),
link `nlohmann_json::nlohmann_json` into the `fleshgolem` target. This is
Stage 0.1 work anyway — doing it now instead of later isn't scope creep, it's
just doing it when the first thing that needs it shows up.

### 3.2 — Shared texture loading (small refactor, avoids duplication)

`Resources::LoadTexture` and the new `Atlas::Load` both need "PNG path →
`SDL_Texture*`, nearest-neighbor scaling." Pull that into one free function
so `Atlas` (engine layer) doesn't reach into `Resources` (game layer) and
`Resources` doesn't duplicate it:

```cpp
// engine/texture.h
namespace fleshgolem::engine {
SDL_Texture* LoadTextureFromPng(SDL_Renderer* renderer, const std::string& path);
}
```

Move the existing `SDL_LoadPNG` + `SDL_CreateTextureFromSurface` +
`SDL_SetTextureScaleMode` body from `resources.cpp` here verbatim; have
`Resources::LoadTexture` call it.

### 3.3 — `Atlas::Load` (the real loader)

```cpp
// engine/atlas.h — add alongside MakePlaceholder
static Atlas Load(SDL_Renderer* renderer, const std::string& pngPath,
                   const std::string& manifestPath);
```

```cpp
// engine/atlas.cpp
Atlas Atlas::Load(SDL_Renderer* renderer, const std::string& pngPath,
                   const std::string& manifestPath) {
    Atlas atlas;
    std::ifstream file(manifestPath);
    if (!file) {
        SDL_Log("Atlas::Load: cannot open manifest %s", manifestPath.c_str());
        return atlas;
    }
    nlohmann::json manifest;
    file >> manifest;
    for (const auto& [name, rect] : manifest.items()) {
        atlas.sprites_[name] = SDL_FRect{rect.at("x").get<float>(), rect.at("y").get<float>(),
                                          rect.at("w").get<float>(), rect.at("h").get<float>()};
    }
    atlas.texture_ = LoadTextureFromPng(renderer, pngPath);
    return atlas;
}
```

Doctest-shaped check (even ahead of the real `tests/` target landing): load
`assets/sprites/dawnlike/Items/Flesh.png` + its manifest, assert
`Find("Flesh_0_0")` is non-null and its rect is `{0,0,16,16}`.

### 3.4 — Frame animation helper

A pure-data frame-cycler, no SDL dependency — engine-owned per principle 3
(engine drives animation/interpolation, sim stays instant):

```cpp
// engine/animation.h
#pragma once
#include <string>
#include <vector>

namespace fleshgolem::engine {

// Cycles through named atlas sprites at a fixed interval. Two frames named
// once here covers DawnLike's Sheet0/Sheet1 walk-cycle convention (§2 above);
// nothing stops a longer sequence later.
class FrameAnimation {
   public:
    FrameAnimation() = default;
    FrameAnimation(std::vector<std::string> frames, float frameSeconds)
        : frames_(std::move(frames)), frameSeconds_(frameSeconds) {}

    void Advance(float dt) {
        if (frames_.size() < 2) return;
        elapsed_ += dt;
        while (elapsed_ >= frameSeconds_) {
            elapsed_ -= frameSeconds_;
            index_ = (index_ + 1) % frames_.size();
        }
    }
    void Reset() { elapsed_ = 0.0f; index_ = 0; }
    [[nodiscard]] const std::string& Current() const { return frames_[index_]; }

   private:
    std::vector<std::string> frames_;
    float frameSeconds_ = 0.15f;
    float elapsed_ = 0.0f;
    size_t index_ = 0;
};

}  // namespace fleshgolem::engine
```

### 3.5 — Camera: absolute center

`Pan` is relative (mouse-drag friendly); following an entity needs an
absolute setter:

```cpp
// engine/camera.h — add
void CenterOn(glm::vec2 world) { center_ = world; }
```

### 3.6 — Components (first real ones)

```cpp
// game/components.h
#pragma once
#include "engine/animation.h"
#include <glm/vec2.hpp>

namespace fleshgolem::game {

struct PlayerTag {};

struct GridPos { glm::ivec2 tile{0, 0}; };          // sim-authoritative position
struct RenderPos { glm::vec2 world{0.0f, 0.0f}; };  // lerps toward GridPos * kTileSize

// Present only while a step is animating; absence = input-ready. This is the
// tween-lock from TECHNICAL_MASTER_PLAN §12.3/§12.6 in miniature: sim moves
// instantly (GridPos updates on input), render position catches up over
// kMoveSeconds, and a new move isn't accepted mid-tween.
struct MoveTween {
    glm::vec2 from{0.0f, 0.0f};
    glm::vec2 to{0.0f, 0.0f};
    float t = 0.0f;  // 0..1
};

struct AnimatedSprite {
    engine::FrameAnimation idle;
    engine::FrameAnimation walk;
    bool moving = false;
};

}  // namespace fleshgolem::game
```

This is intentionally *not* `GridPos {ivec2}` / `Renderable {spriteId, layer}`
/ `Facing` exactly as listed in
[§20.2](TECHNICAL_MASTER_PLAN.md#20-stage-1--grid-world--turn-loop) — this spike
only needs what movement+animation needs. Stage 1.2 will reconcile this file
with the full component set (adding `Facing`, `Renderable`, `BlocksTile`,
folding `MoveTween` into the general tween/effects system) rather than this
spike trying to guess Stage 1's final shape.

### 3.7 — The test map (throwaway, not `sim::Map`)

A hardcoded ASCII fixture directly in `game.cpp`, deliberately *not* the real
`sim::Map`/`Tile`/`TileFlags` struct from
[§5.2](TECHNICAL_MASTER_PLAN.md#52-the-map-struct) — that struct's job is
serving FOV, pathfinding, and the occupancy index, none of which exist yet.
Building it now against a single hardcoded room would mean guessing its
shape twice. Keep this map as the dumbest thing that works:

```cpp
// game/game.cpp, file-local
constexpr int kMapW = 10, kMapH = 8;
constexpr const char* kFixtureMap[kMapH] = {
    "##########",
    "#........#",
    "#..####..#",
    "#..#..#..#",
    "#........#",
    "#..####..#",
    "#........#",
    "##########",
};
bool BlocksMove(glm::ivec2 tile) {
    if (tile.x < 0 || tile.y < 0 || tile.x >= kMapW || tile.y >= kMapH) return true;
    return kFixtureMap[tile.y][tile.x] == '#';
}
```

Render it as a flat double loop drawing `Wall_2_0` / `Floor_2_0` by cell
value — same pattern as the current Stage 0 checkerboard demo, just reading
`kFixtureMap` instead of `(row+col)%2`.

### 3.8 — Wiring it up in `Game`

- Add `entt::registry registry_;` to `Game`. Spawn one entity at
  `Initialize` time: `PlayerTag`, `GridPos{2,2}`, `RenderPos{2*16, 2*16}`,
  `AnimatedSprite{ idle = {{"Player0_0_0"}, 1.0f}, walk = {{"Player0_0_0","Player1_0_0"}, 0.15f} }`.
- Load the real atlas in `Initialize`, replacing (or alongside, for the
  checkerboard) the placeholder:
  ```cpp
  playerAtlas_ = engine::Atlas::Load(renderer, "assets/sprites/dawnlike/Characters/Player0.png", ...);
  ```
  Note DawnLike splits animation frames across *two separate PNGs*
  (`Player0.png`/`Player1.png`), each needing its own texture + manifest —
  `AnimatedSprite` frame names must therefore resolve against whichever
  atlas holds them, i.e. you need two loaded atlases (`playerAtlas0_`,
  `playerAtlas1_`) and pick the texture by which sheet the current frame
  name came from. Simplest correct approach: prefix-match the frame name
  (`"Player0_"` → atlas0, `"Player1_"` → atlas1) in the render step, or just
  store frames as `(Atlas*, name)` pairs in `FrameAnimation` instead of bare
  strings if that reads cleaner once you're writing it — this doc specifies
  behavior, not the exact micro-shape of that call site.
- `Update(dt)`:
  1. If no `MoveTween` on the player: read the 8 move actions from
     `input_`, resolve to a `glm::ivec2` direction, compute target tile,
     check `BlocksMove` (§3.7); if legal, update `GridPos`, add a
     `MoveTween{from=oldRenderPos, to=newTile*16}`, set `AnimatedSprite.moving = true`.
  2. If a `MoveTween` exists: `t += dt / kMoveSeconds` (`kMoveSeconds ≈ 0.12f`,
     matching §12.6's "<50ms to visible response, snappy" feel guarantee —
     tune by feel); `RenderPos = mix(from, to, min(t,1))`; on `t >= 1`,
     remove the tween, clear `moving`.
  3. Advance `AnimatedSprite.walk` if `moving`, else reset it — feed
     `dt` into whichever of `idle`/`walk` is active.
  4. `camera_.CenterOn(playerRenderPos)`.
- `Render`: draw the fixture map (§3.7), then draw the player at
  `camera_.WorldToScreen(RenderPos)` using
  `AnimatedSprite.moving ? walk.Current() : idle.Current()`.

---

## 4. Acceptance criteria

- [ ] Launching the app shows the 10×8 fixture room (teal floor/walls) with
      the player sprite standing in it.
- [ ] Arrow/vi-key/numpad input (whatever `Input` already maps to the 8 move
      actions) steps the player one tile at a time, diagonals included.
- [ ] Movement into a `#` tile is a no-op — the player does not clip through
      walls or get stuck.
- [ ] Each step is visibly tweened (smooth slide, not a teleport) and takes
      a fixed, short duration (~0.1–0.15s) regardless of how long the key is
      held.
- [ ] While moving, the sprite visibly alternates between `Player0_0_0` and
      `Player1_0_0`; while stationary, it holds a single frame (no jitter).
- [ ] The camera stays centered on the player as they move around the room.
- [ ] Holding a direction key produces continuous smooth movement, not one
      step per keypress only (respect the tween-lock: a new step starts the
      instant the previous tween completes if the key is still held).

## 5. Explicit non-goals (don't build these here)

AP costs, turn phases, FOV/fog, A* pathfinding, click-to-move, doors,
multiple entities/enemies, the real `sim::Map`, save/load, any `Action`
variant/`Apply()` plumbing. All of that is Stage 1 proper
([§20](TECHNICAL_MASTER_PLAN.md#20-stage-1--grid-world--turn-loop)) and
depends on decisions (occupancy index, `Legal()`/`Apply()` boundary) this
spike has no reason to prejudge. When Stage 1 starts, this spike's fixture
map and ad hoc components get replaced, not extended.

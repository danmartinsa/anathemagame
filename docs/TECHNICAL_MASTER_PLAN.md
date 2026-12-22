# FLESHGOLEM: ANATHEMA — Technical Master Plan

**Companion to:** `docs/GDD.md` (v0.3), `docs/LEVELS.md`, `docs/ENEMIES.md`, `docs/COMBAT_FLOW.md`. If this document and the GDD disagree about a
rule, the GDD wins. This document decides how rules are built, and in what order.
**Supersedes:** `docs/IMPLEMENTATION_PLAN.md` and `docs/TECH_CORE_SYSTEMS.md`, kept for
history only.
**Codebase:** C++20, SDL3 3.4.x, EnTT 3.16, glm 1.0, SDL3_ttf 3.2 — CMake, system-first
with FetchContent fallback.
**Current state:** a movement testbed. A player sprite walks a hardcoded 10×8 room with
tweening, animation, and a follow camera. There is no `sim/` layer, no `data/`, and no
`tests/` target yet. See [§19](#19-stage-0--engine-foundations) for what Stage 0 still owes.

---

## How to read this document

- **Part I — Foundations** is the constitution: principles that don't change per-stage.
- **Part II — Core Systems Reference** is the *how*: complete technical designs for
  scene representation, movement, the player, enemies, AI, combat, the body/flesh
  simulation, and items — written as living reference material, not a changelog. When
  you're implementing a system, read its Part II section first.
- **Part III — Staged Implementation Roadmap** is the *when*: the ordered build plan,
  stage by stage, each with acceptance criteria. Each stage links back to the Part II
  sections it depends on rather than re-deriving them.

If a Part III step and a Part II section ever disagree, **Part II is authoritative for
mechanics, Part III is authoritative for sequencing** — file a doc-fix rather than
picking one arbitrarily.

### Prototype first

Stages 1–4 build the GDD §17 prototype and end at a decision point. **Nothing past
Stage 4 is committed work until the playtest passes.** Part II describes the full 1.0
systems, so check this table before building one:

| Part II section | In the prototype (Stages 1–3) | Waits for Stage 5+ |
|-----------------|-------------------------------|--------------------|
| §5 Scene, §10 Movement | `Map`, occupancy, one floor, A*, bump | Multi-floor |
| §6 Obstacles | Walls only | Props, doors, pushing |
| §7 Generation | — (one authored map) | Not in 1.0. Kept as an after-1.0 design |
| §8 Rendering | Terrain, actors, corpses, floaters | Fog, remembered props |
| §9 Field of view | — (whole map visible) | All of it |
| §12 Player control | Step, attack, zone targeting, harvest, end turn | Throwing, modal inventory |
| §14 Enemy AI | `rusher` and the three bleeding responses | Perception, awareness, other behaviors |
| §15 Combat | All melee rules | Ranged, thrown, armor items |
| §16 Body | 8 slots, 3 flesh types, 1 resonance | 16 slots, 6 resonances |
| §17 Harvest & items | Harvest, haul weight, spoilage, one kit | Inventory, equipment, containers |

**The engine gets a feature only when the next playable build needs it.**

---

## Table of Contents

**Part I — Foundations**
- [1. Architecture Principles](#1-architecture-principles)
- [2. Conventions & Coordinate Systems](#2-conventions--coordinate-systems)
- [3. Target Directory Layout](#3-target-directory-layout)
- [4. Cross-Cutting Decisions](#4-cross-cutting-decisions)

**Part II — Core Systems Reference**
- [5. Scene Representation](#5-scene-representation)
- [6. Obstacles: Walls, Boxes, Doors](#6-obstacles-walls-boxes-doors)
- [7. Efficient Scene Generation](#7-efficient-scene-generation)
- [8. Efficient Scene Rendering](#8-efficient-scene-rendering)
- [9. Field of View](#9-field-of-view)
- [10. Grid Movement & Pathfinding](#10-grid-movement--pathfinding)
- [11. The Player](#11-the-player)
- [12. Player Control](#12-player-control)
- [13. Enemies](#13-enemies)
- [14. Enemy AI](#14-enemy-ai)
- [15. Combat & Damage Resolution](#15-combat--damage-resolution)
- [16. Body Schema & Derived Stats](#16-body-schema--derived-stats)
- [17. Items, Harvesting & Extraction](#17-items-harvesting--extraction)
- [18. Determinism, Testing & Performance Budgets](#18-determinism-testing--performance-budgets)

**Part III — Staged Implementation Roadmap**
- [19. Stage 0 — Engine Foundations](#19-stage-0--engine-foundations)
- [20. Stage 1 — Grid World & Turn Loop](#20-stage-1--grid-world--turn-loop)
- [21. Stage 2 — Combat & Harvest ★ Milestone A](#21-stage-2--combat--harvest--milestone-a)
- [22. Stage 3 — The Closed Loop ★ Milestone B](#22-stage-3--the-closed-loop--milestone-b)
- [23. Stage 4 — Playtest & Decision ★ Gate](#23-stage-4--playtest--decision--gate)
- [24. Stage 5 — Full Body, Items & Lair](#24-stage-5--full-body-items--lair)
- [25. Stage 6 — Levels & Exploration](#25-stage-6--levels--exploration)
- [26. Stage 7 — AI, Stealth & Alarms ★ Milestone C](#26-stage-7--ai-stealth--alarms--milestone-c)
- [27. Stage 8 — Meta Layer](#27-stage-8--meta-layer)
- [28. Stage 9 — Content Fill & Balancing](#28-stage-9--content-fill--balancing)
- [29. Stage 10 — Polish, Audio, Release](#29-stage-10--polish-audio-release)
- [30. Milestone Summary](#30-milestone-summary)

---

# Part I — Foundations

## 1. Architecture Principles

1. **Engine/game split stays.** `fleshgolem::engine` owns SDL lifecycle, rendering
   primitives, input, audio, and asset loading. `fleshgolem::game` owns all rules.
   Nothing in `engine/` may include from `game/`.

2. **Simulation is headless.** All game rules live in plain systems operating on an
   `entt::registry` + a `World` context struct. No system that mutates game state may
   touch `SDL_Renderer`. Rendering reads state; it never writes it. This makes the
   sim unit-testable and keeps the door open for replays/determinism checks.

3. **Turn-based means event-driven, not frame-driven.** The sim advances only when an
   *intent* is applied (player action, AI action, calendar tick). `Update(dt)` drives
   animation/interpolation and the UI only. There is a strict boundary:

   ```cpp
   // sim/actions.h
   using Action = std::variant<
       MoveAction, PathAction, WaitAction,
       OpenDoorAction, CloseDoorAction, PickLockAction, ForceAction, PushAction,
       AttackAction, SpecialMoveAction, ShoveAction, AimAction, GuardAction,
       BandageAction, TransfuseAction, GrappleAction, TakeBloodAction, HarvestAction, FinishAction,
       EndTurnAction /* grows per stage; see Part III */>;

   struct ApplyResult {
       bool consumed;                     // did this actually happen (false = illegal/no-op)
       Ap   apCost;                       // quarter points, §2.3
       std::vector<SimEvent> events;      // for render/audio/log consumption
   };

   ApplyResult Apply(World& world, const Action& action);
   bool        Legal(const World& world, const Action& action); // first half of Apply, exposed (see §12.3)
   ```

   `sim/events.h` mirrors this with the output side:

   ```cpp
   using SimEvent = std::variant<
       MoveEvent, BumpEvent, HitEvent, MissEvent, ZoneDestroyedEvent, BleedEvent,
       DownedEvent, DeathEvent, BrokenEvent,
       DoorToggledEvent, PropDamagedEvent, NoiseEvent,
       GraftCompletedEvent, RejectionThresholdEvent, PartNecrosisEvent,
       ItemPickedUpEvent, HarvestCompletedEvent,
       AwarenessChangedEvent, DisturbanceStageEvent, CorpseFoundEvent /* … */>;
   ```

4. **Determinism.** One seeded RNG stream per concern (`rngGen`, `rngCombat`, `rngAi`),
   stored in the save. Identical seed + identical action list ⇒ identical world.
   Never call `std::random_device` inside the sim after world creation. See
   [§18 Determinism, Testing & Performance Budgets](#18-determinism-testing--performance-budgets)
   for the full ruleset and test matrix.

5. **Data-driven content.** All content (flesh types, parts, items, enemies, room
   templates, recipes, research) lives in JSON under `data/`, loaded at startup into
   immutable registries. Code defines *mechanics*; data defines *content*. Balancing
   never requires recompiling.

   ```cpp
   // game/data/registry.h — one instantiation per content type, IDs over pointers (principle 7)
   template <typename Def>
   class Registry {
   public:
       DefId<Def> Intern(const std::string& stringId);          // load-time only
       const Def& Get(DefId<Def> id) const { return defs_[id.index]; }
       std::optional<DefId<Def>> Find(std::string_view stringId) const;
   private:
       std::vector<Def> defs_;
       std::unordered_map<std::string, uint32_t> lookup_;
   };

   struct ContentRegistry {
       Registry<FleshTypeDef> fleshTypes;
       Registry<PartDef>      parts;
       Registry<ItemDef>      items;
       Registry<EnemyDef>     enemies;
       Registry<FluidDef>     fluids;
       Registry<RecipeDef>    recipes;
       Registry<ResearchDef>  research;
       Registry<ResonanceDef> resonances;
       Registry<PropDef>      props;
       Registry<TerrainDef>   terrain;
       // Validation pass at load: unknown ids, slot mismatches, dangling refs -> hard
       // startup error listing every problem found (not just the first).
   };
   ```

6. **Derived stats are computed, never stored** (GDD §4.4). One function,
   `DeriveStats(const Body&, const ResearchState&) -> DerivedStats`, is the single
   source of truth, called whenever the body changes. Cached on a component,
   invalidated by a dirty flag. Full struct and rejection-tick formulas in
   [§16 Body Schema & Derived Stats](#16-body-schema--derived-stats).

7. **IDs over pointers.** Content is referenced by interned string IDs
   (`PartDefId`, `ItemDefId`, …) wrapping a `uint32_t` index into the loaded
   registry:

   ```cpp
   template <typename Tag>
   struct DefId {
       uint32_t index = kInvalid;
       static constexpr uint32_t kInvalid = 0xFFFFFFFFu;
       bool Valid() const { return index != kInvalid; }
       auto operator<=>(const DefId&) const = default;
   };
   using PartDefId  = DefId<struct PartDefTag>;
   using ItemDefId  = DefId<struct ItemDefTag>;
   using EnemyDefId = DefId<struct EnemyDefTag>;
   // ... one tag per content type. Zero runtime cost, compile-time type safety
   // (a PartDefId can never be passed where an ItemDefId is expected).
   ```

   Entities reference each other by `entt::entity`.

8. **UI is immediate-mode over engine primitives.** No external UI lib in v1.0. A
   small internal `ui::` toolkit (panel, label, button, list, tooltip) drawn with
   SDL3 rects + SDL3_ttf text, driven per-frame from game state.

---

## 2. Conventions & Coordinate Systems

### 2.1 Units

| Space | Type | Meaning |
|-------|------|---------|
| **Tile space** | `glm::ivec2` | Integer tile coordinates. `(0,0)` = top-left of map. +x east, +y south. All sim logic lives here. |
| **World space** | `glm::vec2` | Pixels. `world = tile * kTileSize` (top-left corner of tile). Only render/tween code uses this. |
| **Screen space** | `glm::vec2` | World space after camera transform. Only the renderer uses this. |

```cpp
// sim/gridmath.h
inline constexpr int kTileSize  = 16;   // px, render-side constant (DawnLike's native size)
inline constexpr Ap  kDiagExtra = 2;    // +0.5 AP for a diagonal, in quarter points

inline int TileIndex(glm::ivec2 p, int mapWidth) { return p.y * mapWidth + p.x; }

// The canonical 8 neighbors, cardinal first — order matters for tie-breaking
// determinism in A* and AI target selection.
inline constexpr std::array<glm::ivec2, 8> kNeighbors = {{
    { 0,-1}, { 1, 0}, { 0, 1}, {-1, 0},          // N E S W
    { 1,-1}, { 1, 1}, {-1, 1}, {-1,-1},          // NE SE SW NW
}};
inline bool IsDiagonal(glm::ivec2 d) { return d.x != 0 && d.y != 0; }
```

### 2.2 Sizing reality check

Generated raid maps are **40×40 to 80×80 tiles per floor** (GDD locations, 2–3 floors).
That is at most 6,400 tiles and **< 40 actors** per floor. Every design decision below
should be read against that scale: we optimize for *predictability and simplicity*,
not for millions of cells. Flat arrays and per-agent A* are entirely sufficient;
anything fancier (chunking, flow fields, nav meshes) is unjustified complexity.

### 2.3 Determinism rules (bind everything below)

- All sim randomness from seeded PCG32 streams on `World` (`rngGen`, `rngCombat`, `rngAi`).

  ```cpp
  // engine/rng.h — exists
  class Rng {
  public:
      explicit Rng(Uint64 seed = 0, Uint64 stream = 1);
      Uint32 Next();                                      // PCG XSH-RR core
      int    Range(int lo, int hi);                       // inclusive
      bool   Chance(float probability);
      template <typename T> const T& Pick(std::span<const T> items);
  };
  // Move RngSelfTest() into tests/test_rng.cpp when the test target lands (§19.1).
  // The class needs its state exposed to the save code (§20.6).
  ```

- Iteration over actors always in a **stable order** (see [§14.7](#147-stable-actor-ordering)) — never raw
  `registry.view` order, which EnTT does not guarantee across mutations.
- No floats in *rules decisions* where avoidable. AP is an integer count of quarter
  points (`using Ap = int;`, 1 AP = 4), so costs compare exactly. Positions, HP,
  Vitality, and hit chances are ints. The calendar counts half-days as ints. Rejection
  and condition are floats, compared only against thresholds.

---

## 3. Target Directory Layout

```
fleshgolem/
├── CMakeLists.txt
├── data/                        # all game content, JSON
│   ├── flesh_types.json
│   ├── parts.json
│   ├── items.json
│   ├── enemies.json
│   ├── weapons.json
│   ├── rules.json               # † balance values: AP costs, bleed cap, rejection, spoilage
│   ├── fluids.json
│   ├── recipes.json
│   ├── research.json
│   ├── resonances.json
│   ├── props.json
│   ├── terrain.json
│   ├── bindings.json
│   ├── escalation.json
│   ├── lair_upgrades.json
│   └── levels/                  # one file per authored level (§25.2)
├── assets/                      # png, ttf, wav/ogg — see assets/README.md
│   ├── fonts/
│   └── sprites/
│       └── dawnlike/            # imported top-down tileset; see its SOURCE.md
├── docs/
│   ├── GDD.md
│   ├── IMPLEMENTATION_PLAN.md   # superseded by this document; kept for history
│   ├── TECH_CORE_SYSTEMS.md     # superseded by this document; kept for history
│   └── TECHNICAL_MASTER_PLAN.md # this document
├── tests/                       # doctest unit tests (sim only)
│   ├── test_map.cpp
│   ├── test_fov.cpp
│   ├── test_path.cpp
│   ├── test_body.cpp
│   ├── test_combat.cpp
│   ├── test_balance.cpp        # reproduces the GDD §7.4 and §5.4 tables
│   ├── test_save.cpp
│   ├── test_levels.cpp
│   ├── test_ai.cpp
│   ├── test_turns.cpp
│   └── ...
└── src/
    ├── main.cpp
    ├── engine/
    │   ├── application.h/.cpp   # exists
    │   ├── input.h/.cpp         # action mapping, edge detection
    │   ├── camera.h/.cpp        # world<->screen transform, pan/zoom
    │   ├── text.h/.cpp          # SDL3_ttf wrapper, cached glyph atlas
    │   ├── atlas.h/.cpp         # sprite sheet + named sprite lookup
    │   ├── draw.h/.cpp          # FillRect/Stroke/Line/Sprite helpers
    │   ├── audio.h/.cpp         # (stage 10) SDL3 audio streams
    │   └── rng.h                # seeded PCG32 streams
    └── game/
        ├── game.h/.cpp          # exists — becomes a thin state-machine host
        ├── states/              # AppState machine: MainMenu, Raid, Lair, WorldMap
        ├── sim/                 # headless simulation (no SDL includes)
        │   ├── world.h          # World: registry + map + calendar + rng + refs
        │   ├── gridmath.h       # §2.1 constants + neighbor table
        │   ├── actions.h        # Action variant + Apply()
        │   ├── events.h         # SimEvent variant (for UI/audio/log)
        │   ├── map.h/.cpp       # grid, tiles, occupancy index
        │   ├── fov.h/.cpp       # shadowcasting
        │   ├── path.h/.cpp      # A*
        │   ├── body.h/.cpp      # Body, Part, DeriveStats
        │   ├── combat.h/.cpp
        │   ├── turns.h/.cpp
        │   ├── ai.h/.cpp        # Brain::Decide + ai_util.h behaviors
        │   ├── stealth.h/.cpp   # perception, awareness, alarm
        │   ├── inventory.h/.cpp
        │   ├── harvest.h/.cpp   # quality, spoilage, harvest progress
        │   ├── lair.h/.cpp
        │   ├── calendar.h/.cpp
        │   ├── heat.h/.cpp
        │   ├── research.h/.cpp
        │   ├── location_rules.h # LocationRules interface (§7, §25.4)
        │   └── spawner.h/.cpp   # level file + condition + escalation -> entities
        ├── data/                # content loading
        │   ├── registry.h/.cpp  # typed content registries + id interning
        │   └── loaders.cpp      # JSON -> defs
        ├── render/              # draws sim state; never mutates it
        │   ├── raid_renderer.h/.cpp
        │   ├── lair_renderer.h/.cpp
        │   └── effects.h/.cpp   # tweens, floating text, screen shake
        ├── ui/                  # immediate-mode widgets + screens
        │   ├── ui.h/.cpp        # core widgets
        │   ├── body_screen.h/.cpp
        │   ├── inventory_screen.h/.cpp
        │   └── ...
        ├── save/
        │   └── save.h/.cpp      # (de)serialization
        └── components.h         # exists — ECS components (split later if large)
```

---

## 4. Cross-Cutting Decisions

| Topic | Decision | Rationale |
|-------|----------|-----------|
| JSON | `nlohmann/json` via find_package/FetchContent (same pattern as existing deps) | De-facto standard, header-only |
| Tests | `doctest` via FetchContent, `fleshgolem_tests` target, sim-code only | Sim is headless by design — cheap to test; combat/body math *must* be tested |
| RNG | PCG32, own 30-line implementation in `engine/rng.h` (§2.3) | Determinism, seedable streams, no heavy dep |
| Fixed-point vs float | `float` ok in sim (no cross-machine lockstep needed); all *rules* integer/percent based | Simplicity; determinism within one platform is enough |
| Coordinates | `glm::ivec2` for tiles, `glm::vec2` for render positions (§2.1) | glm already linked |
| Content IDs | Interned `DefId<Tag>` wrapping `uint32_t` (§1, principle 7) | Type-safe, cache-friendly, no pointer churn across save/load |
| Save format | Versioned JSON from **Stage 1**; consider compressing it in Stage 8 | Saving is cheap while the state is small and painful to retrofit |
| Strings shown to player | All UI strings via one `strings.json` from Stage 5 onward | Localization door stays open |
| CI | GitHub Actions from Stage 1: Linux **and Windows** build + tests | Most players will be on Windows; find breakage while the codebase is small |
| Balance values | GDD numbers marked † live in `data/`, never in code | Tuning is expected to change all of them |

**Definition of Done applies to every step:** compiles clean (`-Wall -Wextra`),
clang-format clean, new sim logic has at least one doctest case, feature demonstrably
works in-game (or in test) before moving on.

---

# Part II — Core Systems Reference

*(Engine-side rendering notes are included where the design decision belongs with the
scene design, but rendering itself is not sim code and never mutates game state —
principle 2.)*

## 5. Scene Representation

### 5.1 Two-layer model: **tiles** for the static world, **entities** for everything else

The single most important structural decision:

- **Tile layer** (dense array): terrain, walls, and anything that never moves and is
  per-cell unique — floor material, wall segments, static light, explored/visible flags.
- **Entity layer** (EnTT): the player, enemies, corpses, items on the ground, **boxes,
  barrels, furniture, doors** — anything that can move, be destroyed, be opened, be
  picked up, or carry per-instance state.

Rule of thumb: *if it can ever change independently of its neighbors, it's an entity.*
Walls are tiles (they change rarely and only "exist/destroyed"); boxes are entities
(HP, loot, pushability).

### 5.2 The `Map` struct

```cpp
// sim/map.h
enum class TerrainId : uint8_t;   // indexes data/terrain.json registry

struct Tile {
    TerrainId terrain      = TerrainId::Void;
    uint8_t   flags        = 0;    // bitfield below
    uint8_t   lightLevel   = 0;    // 0..255, baked + dynamic pass
    uint8_t   noiseMat     = 0;    // surface material -> footstep noise table
};
enum TileFlags : uint8_t {
    kBlocksMove  = 1 << 0,
    kBlocksSight = 1 << 1,
    kExplored    = 1 << 2,   // player memory
    kVisible     = 1 << 3,   // recomputed each player FOV pass
};

struct Map {
    glm::ivec2 size{};
    std::vector<Tile>         tiles;      // size.x * size.y, row-major
    std::vector<entt::entity> occupant;   // same indexing; entt::null if free
    std::vector<entt::entity> blocker;    // static blocking entity (box, door)

    Tile&       At(glm::ivec2 p)       { return tiles[TileIndex(p, size.x)]; }
    const Tile& At(glm::ivec2 p) const { return tiles[TileIndex(p, size.x)]; }
    bool InBounds(glm::ivec2 p) const {
        return p.x >= 0 && p.y >= 0 && p.x < size.x && p.y < size.y;
    }
};
```

**Why three parallel arrays and not one struct-of-everything:**

- `tiles` is read constantly (FOV, pathfinding, rendering) — keeping it 4 bytes per
  cell keeps a whole 80×80 floor at 25 KB, fully cache-resident.
- `occupant` (actors) and `blocker` (static entities) are the **occupancy index** —
  the O(1) answer to "what is standing on / blocking this tile," which pathfinding
  and bump-attack resolution ask thousands of times per turn. Without it, every query
  is an O(actors) registry scan.

### 5.3 Occupancy index maintenance — the one invariant that must never break

All position changes go through two functions; nothing else may write `GridPos` or
the occupancy arrays:

```cpp
// sim/map.cpp
void PlaceActor (World& w, entt::entity e, glm::ivec2 to);   // asserts tile free
void RemoveActor(World& w, entt::entity e);                  // on death/despawn

// MoveActor = Remove + Place with the same entity; also updates Facing.
```

`PlaceActor` sets `occupant[to]`, writes the `GridPos` component, and asserts (debug)
that the destination was free and that `occupant[from]` really was `e`. A doctest
fuzz (random legal moves for 10k steps, then full cross-check of occupancy vs
registry) guards this invariant forever. Position desync bugs are the classic
roguelike heisenbug; we buy immunity up front.

### 5.4 Composite blocking queries

The questions every system asks, answered in one place, in order of cheapness:

```cpp
// sim/map.cpp
bool BlocksMove (const World& w, glm::ivec2 p);
// = !InBounds || (tile flags & kBlocksMove)
//   || (blocker[p] != null && that entity has BlocksMove component)
//   || occupant[p] != null                       (actors block movement)

bool BlocksSight(const World& w, glm::ivec2 p);
// = !InBounds || (tile flags & kBlocksSight)
//   || (blocker[p] != null && it has BlocksSight)  (closed door, tall crate)
// NOTE: actors never block sight (gameplay clarity > realism).
```

Doors and destructibles toggle their `BlocksMove`/`BlocksSight` components; the
`blocker` array entry persists so lookup stays O(1) — the component check gives the
current answer.

### 5.5 Multi-floor

Each floor is an independent `Map` + its own entity population. Only one floor is
*active* (simulated) at a time; stair transit serializes nothing — inactive floors'
entities simply don't get turns (frozen world, Quasimorph-style). `World` holds
`std::vector<Floor>` and an `activeFloor` index. Cross-floor sound/alarm is handled
at the location-rules level (a raised alarm sets faction alertness on all floors),
not by simulating inactive floors. See [§6.3 Doors](#63-doors) and
[§25.4](#25-stage-6--levels--exploration).

---

## 6. Obstacles: Walls, Boxes, Doors

### 6.1 Walls (tile-based)

- A wall is a tile whose terrain sets `kBlocksMove | kBlocksSight`.
- Wall *variants* (which sprite: corner, T-junction, horizontal run) are **not stored**
  — the renderer computes a 4-bit neighbor mask (`N|E|S|W` walls present) per visible
  wall tile each frame and picks from a 16-entry sprite table. 80×80 worst case is
  trivial, and generation code stays free of cosmetic concerns.
- Destructible walls (rare; fire flask): swap terrain to `rubble` (move cost
  2.0, no sight block), emit a big noise event. Terrain swap is legal at runtime; FOV
  and paths recompute naturally since nothing caches terrain across turns (§14.6).

### 6.2 Boxes, crates, barrels, furniture (entity-based)

One archetype, data-driven per `data/props.json`:

```cpp
struct Prop { PropDefId def; };            // tag + definition
struct BlocksMove {};                      // presence = blocking
struct BlocksSight {};                     // tall props only; a low crate has BlocksMove but NOT BlocksSight
struct Destructible { int hp; };           // breaking emits DebrisEvent + drops loot
struct Pushable { int weight; };           // see push rules below
struct Container { LootTableId loot; bool opened; bool searched; };
```

Prop definition examples:

| Prop | BlocksMove | BlocksSight | HP | Pushable | Notes |
|------|-----------|-------------|----|----------|-------|
| Wooden crate | yes | no (low) | 12 | yes (40) | Container. Low: shoot/see over, can't walk through |
| Stacked crates | yes | yes | 20 | no | The "tall" variant generation uses along walls |
| Barrel | yes | no | 8 | yes (25) | May be `Container(oil)` → Burn interaction |
| Table | yes | no | 15 | yes (60) | Flip action (1 AP): becomes directional low cover* |
| Bookshelf | yes | yes | 25 | no | Container (monastery loot) |
| Rubble pile | no (cost 2.0) | no | — | no | Terrain, not a prop — listed for contrast |

\* "Cover" in v1 is deliberately shallow: attacking a target adjacent-behind a
`BlocksMove && !BlocksSight` prop from the far side costs the attacker 15% accuracy.
One rule, no cover system. (GDD has no overwatch/cover core; this is flavor.)

**Push rules** (`PushAction`, 1 AP): pusher's carry capacity must be ≥ the prop's weight
(derived stat); target tile must be free (`!BlocksMove`); the prop moves 1 tile in
the push direction, emits noise (weight-scaled). Pushing into an enemy is not
allowed in v1 (no crush mechanics — cut-list candidate that stays cut).

**Why entities, not tiles:** every one of these has per-instance state (HP, loot,
opened, moved-from-spawn), all of which the tile array would have to grow fields
for. As entities they also participate in the same damage pipeline as actors
(a stray maul swing breaks the crate — no special casing; see
[§15 Combat & Damage Resolution](#15-combat--damage-resolution)).

### 6.3 Doors

```cpp
struct Door { bool open; bool locked; int lockTier; bool jammed; };
```

- Closed: entity has `BlocksMove + BlocksSight`. Open: neither (components removed/
  added on toggle — EnTT add/remove is cheap and keeps the §5.4 queries branchless).
- `OpenDoorAction` (1 AP), `CloseDoorAction` (1 AP), `PickLockAction` (2 AP, needs
  lockpicks, success = lockpick tier + Hands fine-work vs lockTier, failure emits
  noise), `ForceAction` (2 AP, melee-bonus check, always loud, may jam the door permanently
  open/broken).
- Doors are placed only where a level's grid has `+` or `L`; `test_levels` checks that they
  always sit in a 1-wide wall gap — no orphan-door validation needed at runtime.

---

## 7. Efficient Scene Generation

> **Not in 1.0.** GDD v0.3 uses ten authored levels ([LEVELS.md](LEVELS.md)). This section is
> kept in case a generator is worth building later. Three parts still apply to authored
> levels: population (§7.6, spawning only), finalize (§7.7), and `LocationRules` (§7.8).

Generation runs once at raid start. Budget: **< 50 ms** for the largest location
(measured, not guessed — see [§18.2](#182-performance-budgets-assert-in-ci-where-possible)). At our scale the challenge is *quality and
determinism*, not speed; the algorithm below is deterministic given a seed and
retry-bounded at every stochastic step.

### 7.1 Pipeline overview

```
seed ──► 1. pick floor plan     (rooms from template pool per archetype grammar)
         2. place rooms         (socket matching on a canvas)
         3. connect             (corridors for unmatched required links)
         4. carve               (stamp templates into the tile array)
         5. validate            (flood-fill connectivity; retry from 1 if broken)
         6. decorate            (obstacle scatter, wall variants are render-side)
         7. populate            (spawns, patrols, loot, opportunities)
         8. finalize            (entry/extraction zone, stairs, baked light)
```

Steps 1–5 loop on failure with `seed' = hash(seed, attempt)`, hard cap 32 attempts
(never observed above 3 in practice once the grammar is sane; the cap turns an
authoring bug into a loud error instead of a hang).

### 7.2 Room templates (authored content)

ASCII grid + JSON legend, one file per template (`data/rooms/village/barn_01.json`):

```json
{
  "id": "village.barn_01",
  "tags": ["barn", "prize_ok"],
  "grid": [
    "##D##",
    "#...#",
    "#.c.#",
    "#b..#",
    "##D##"
  ],
  "legend": {
    "#": {"terrain": "wall_wood"},
    ".": {"terrain": "floor_dirt"},
    "D": {"socket": true},
    "c": {"terrain": "floor_dirt", "prop": "crate", "loot": "village_common"},
    "b": {"terrain": "floor_dirt", "spawn": "beast_small"}
  }
}
```

- `D` sockets are the **only** legal connection points. A socket stores its facing
  (computed from which edge it sits on).
- Markers are *classes*, not instances (`spawn: "guard"` not `spawn: "militiaman_3"`)
  — the spawner resolves classes against difficulty-scaled tables (§7.6), so one
  template serves every difficulty.
- Templates may be **mirrored/rotated** at placement (flags in the file; default:
  mirror allowed, rotation allowed for square-ish rooms). This multiplies effective
  pool size ~4–6× for free — the single biggest content-efficiency lever.

### 7.3 Floor plan selection (grammar)

Per-archetype grammar (`data/locations/village.json`):

```json
{
  "floors": 1,
  "rooms": {
    "required": [{"tag": "entry"}, {"tag": "prize_ok", "count": 1}],
    "counts":   {"house": [4, 7], "barn": [1, 2], "shrine": [0, 1]},
    "adjacency": {"entry": ["street"], "house": ["street"], "barn": ["street", "house"]}
  },
  "corridor_terrain": "street_mud",
  "decor_density": 0.35
}
```

Selection: draw counts from ranges (rngGen), pick concrete templates per tag
uniformly *without replacement until pool exhausted* (repeats allowed after — but a
repeated template must use a different mirror/rotation, which kills most visible
repetition cheaply).

### 7.4 Placement — socket matching on a canvas

Greedy incremental placement; simple and fully adequate at ≤ 12 rooms/floor:

1. Place the entry room at canvas center.
2. Maintain a list of **open sockets** (placed but unconnected).
3. For each remaining room (ordered: required first, then by area descending —
   big rooms first fail fastest, which is what you want):
   a. Shuffle open sockets (rngGen).
   b. For each open socket × each socket of the candidate room × each allowed
      mirror/rotation: compute placement translation, test **AABB overlap** against
      all placed rooms (allow exact wall-line sharing: overlap test uses interiors).
   c. First fit wins (first-fit + shuffled order = variety without a cost function).
4. Any room that fits nowhere → placement failure → retry pipeline.
5. Adjacency constraints checked at fit time (candidate's tag must be allowed
   against the socket owner's tag).

Rooms that the grammar *requires* to be connected but which ended up unlinked get
**corridors**: L-shaped (one bend) carved between their nearest socket pair,
1 tile wide, walls auto-added alongside. Corridor collision with room interiors is
rejected (try the other L orientation, then a 2-bend Z; give up → retry pipeline).

**Complexity honesty:** worst case is rooms × sockets × orientations × AABB checks
≈ 12 × 30 × 6 × 12 ≈ 26k rectangle tests per floor. Microseconds. Do not build a
constraint solver.

### 7.5 Carving & validation

- Stamp templates into `Map::tiles` at their placements (legend → terrain + flags).
  Overlapping shared walls are idempotent (same terrain).
- Sockets that got matched become door tiles → spawn Door entities (locked % by
  archetype and depth-from-entry). Unmatched sockets become wall.
- **Validation:** flood fill (BFS over `!kBlocksMove`, doors count as passable) from
  the entry tile. Every walkable tile must be reached **and** every required marker
  (prize, stairs) must sit on a reached tile. Isolated decorative pockets are
  auto-sealed (turned to wall) rather than failing — only unreachable *required*
  content triggers a retry.

### 7.6 Decoration & population

**Obstacle scatter** (the boxes-and-clutter pass) — runs after carving, before spawns:

1. Collect candidate tiles: floor tiles with ≥ 1 wall-adjacent side (props hug
   walls; open-floor clutter looks random and blocks tactics), excluding door-adjacent
   tiles (never trap a door), corridor tiles, and marker tiles.
2. Score candidates: wall-adjacency count + room-tag bonus (barns love crates,
   shrines don't). Roll count = `decor_density × room_area`, pick by weighted
   sampling without replacement (rngGen).
3. **Guarantee rule:** after each placement, verify the room's sockets still
   reach each other locally (mini-BFS inside the room). Skip the placement if not.
   This is what keeps generation from ever producing a blocked doorway, at the cost
   of a ~100-tile BFS per prop — nothing.
4. Tall-variant promotion: a crate placed adjacent to another crate becomes
   `crate_stacked` (BlocksSight) with 30% chance — makes warehouses feel stacked
   without authoring it.

**Spawning:**

- Resolve each template spawn marker class through the archetype spawn table,
  scaled by difficulty inputs (heat, escalation step, fortification count):
  tables map class → weighted list of enemy defs + count modifiers.
- **Patrol routes:** for each spawned patroller, build a waypoint loop: its own
  room's socket tiles + the sockets of 1–2 adjacent rooms (walk the room graph, not
  the tile map — routes come out sensible by construction). Store as
  `Patrol { std::vector<glm::ivec2> waypoints; int current; }`.
- Loot markers roll their tables into `Container` inventories now (generation time),
  so save files and determinism don't depend on open-time rolls.
- Opportunities (GDD §10.2): 0–1 rolls, each claims a compatible marker
  (caged beast needs a `cage` marker, etc.). Templates advertise what they support.

### 7.7 Finalize

- Entry zone = entry room's socket-adjacent exterior tiles; flagged on the map;
  extraction check is `player on entry-zone tile` ([§17.6](#176-haul-and-extraction)).
- Baked light pass: light sources (torch props from templates, windows by archetype
  daylight rule) → additive falloff into `Tile::lightLevel`. Dynamic lights (carried
  lantern) are a render/stealth-time overlay, not re-baking.
- Emit `GenReport` (seed, attempts, room list, timings) to the log — every
  generation bug report starts with a seed.

### 7.8 Location signature rules hook

Per-archetype special rules attach at finalize time, one small interface implemented
per archetype (Stage 6.4 in the roadmap, [§25.4](#25-stage-6--levels--exploration)):

```cpp
// sim/location_rules.h
enum class DisturbanceStage { Quiet, Uneasy, Searching, Hunted };   // GDD §8.1

struct LocationRules {
    virtual ~LocationRules() = default;
    virtual void OnStage(World&, DisturbanceStage stage) {} // e.g. Hunted seals the crypt's main exit
    virtual void OnTurnStart(World&) {}                     // e.g. village muster countdown
    virtual void OnCorpseFound(World&, entt::entity corpse, entt::entity finder) {}
};

// RaidState owns std::unique_ptr<LocationRules>, constructed from the archetype id
// at finalize; the default implementation is a no-op (camp has none, per GDD).
std::unique_ptr<LocationRules> MakeLocationRules(ArchetypeId);
```

---

## 8. Efficient Scene Rendering

(Engine-side, but decisions belong with the scene design.)

- **One atlas** for all terrain/props/actors → every `SDL_RenderTexture` call hits
  the same texture; SDL3's renderer batches these internally. Do nothing clever
  until a frame profile says otherwise.
- **Camera culling:** visible tile rect = camera AABB / tileSize, ±1 tile margin.
  Only iterate that rect (≈ 40×25 at 1080p zoom 1 — ~1,000 tiles), never the map.
- **Draw order:** terrain → decals (blood) → items → props → actors → effects →
  fog → UI. Within actors: sort by `y` then `entt::entity` id (stable).
- **Fog:** unexplored = skip draw (black); explored-not-visible = draw terrain +
  *remembered* static props at 40% brightness (remembered = last-seen snapshot
  component, updated when visible), never actors; visible = full. The remembered-
  props snapshot is what makes "the crate was here when I last looked" work.
- **Tweens:** sim is instant; `render/effects` keeps per-entity `RenderPos` lerping
  toward `GridPos × tileSize` (~100 ms). Attack lunges, damage floaters, and death
  fades are pure render-side reactions to `SimEvent`s pulled from the event queue.
  **The sim never waits for animation** — input is simply not applied to the sim
  while the *player's own* action tween runs (feel; §12.6).

---

## 9. Field of View

**Algorithm:** recursive symmetric shadowcasting, 8 octants, integer slope
arithmetic (no floats — determinism), radius from derived Perception.

```cpp
// sim/fov.h
void ComputeFov(const World& w, glm::ivec2 origin, int radius,
                const std::function<void(glm::ivec2)>& reveal);
```

- **Player pass** (each time player position/blockers change): clears `kVisible` on
  the previously-visible list (kept as a vector — cheaper than scanning the map),
  sets `kVisible | kExplored` via `reveal`, updates remembered-prop snapshots.
- **Enemy checks** are *not* full FOV passes. An enemy asks "can I see tile T?" —
  answered by a single **Bresenham line walk** with `BlocksSight` tests, gated first
  by radius check and vision cone ([§14.2](#142-perception-update)). Cost: ≤ range tiles per query, a handful
  of queries per enemy per turn. Symmetry with player shadowcasting is imperfect at
  a few corner cases; acceptable (enemies are also cone-limited, and asymmetric
  edge cases favor the *player*, which is the right direction for a stealth game).
- Light: a tile must be visible **and** `lightLevel ≥ threshold` (or within
  self-light radius) to *identify* actors; shapes in visible-but-dark tiles render
  as silhouettes. One rule powers the whole night-raid fantasy.

---

## 10. Grid Movement & Pathfinding

### 10.1 Movement rules (sim)

- 8-directional. Costs add, matching GDD §4.4:
  `terrain + legs + encumbrance + sprint + (diagonal ? 0.5 : 0)`, rounded to the nearest
  0.25 AP, minimum 0.5.
- **No corner cutting:** a diagonal step `(dx,dy)` is legal only if *both*
  orthogonal neighbors `(dx,0)` and `(0,dy)` are `!BlocksMove`. (Prevents slipping
  between a wall corner and a crate — the classic grid exploit.)
- Bump semantics — a move action into an occupied/blocked tile is *reinterpreted*,
  never an error:
  - enemy actor → melee attack (default zone),
  - closed door → open (or begin lockpick prompt if locked),
  - pushable prop and enough carry capacity → push,
  - otherwise → no-op, 0 AP, UI nudge.

```cpp
struct MoveAction { glm::ivec2 dir; };            // one step
struct PathAction { std::vector<glm::ivec2> steps; };  // pre-validated path, walked stepwise
```

`PathAction` re-validates every step at execution time (the world moves between
planning and walking) and **interrupts** on: newly visible enemy, damage taken,
noise heard above threshold, or step became illegal. Interruption returns remaining
AP to the player with a log line — never silently continue into danger.

### 10.2 A*

```cpp
// sim/path.h
struct PathQuery {
    glm::ivec2 from, to;
    bool ignoreActors   = false;  // planning through allies: false for player,
                                  // true for AI planning (see §14.6)
    int  maxCost        = 200;    // abort guard
};
std::optional<std::vector<glm::ivec2>> FindPath(const World& w, const PathQuery& q);
```

Implementation notes:

- **Open list:** `std::priority_queue` over f-cost with g-cost tiebreak, then the
  §2.1 neighbor order for full determinism.
- **Node storage:** flat arrays sized to the map (`gCost`, `parent`, `generation`
  stamp) reused across queries — zero allocation per query after warmup. A
  `generation` counter avoids clearing arrays between queries.
- **Heuristic:** `minStep * max(dx,dy) + kDiagExtra * min(dx,dy)`, where `minStep` is the
  cheapest cardinal step this mover can take. Admissible because the diagonal surcharge
  is a flat addition.
- **Costs:** g-cost uses real terrain costs so paths prefer roads over rubble.
  Closed *unlocked* doors cost +1 (the open action) rather than blocking — paths
  route through doors naturally. Locked doors block for AI, cost +3 for the player
  path *preview* (shows the intent; execution stops at the door with the lockpick
  prompt).
- **Budget:** worst-case 6,400 nodes ≈ well under 0.1 ms. Per-agent A* every AI
  turn is fine at 40 agents ([§14.6](#146-ai-pathfinding-economics--the-faction-blackboard) caches anyway). No hierarchical anything.

### 10.3 Path preview (UI contract)

Hovering a tile shows the path with per-step AP ticks and a cut marker where this
turn's AP runs out; unreachable → red X with reason (blocked / too far / unexplored
tiles are *assumed walkable* — planning into fog uses explored knowledge only,
never true map data. The preview must not leak information).

---

## 11. The Player

### 11.1 Entity composition

```cpp
// Player = the same components enemies use, plus:
PlayerTag        {}
Body             { ... }        // graft slots (§16); enemies use ZonedHealth (§15.1)
Vitality         { ... }        // shared with enemies (§15.1); max comes from Body
Inventory        { ... }
Equipped         { ... }
SerumState       { active[2]; }
Visibility       { std::vector<glm::ivec2> visibleNow; }   // FOV result cache
Explored         // lives on Map, listed here for the mental model
// Shared with enemies:
GridPos, Facing, Actor{apMax, ap, initiative, faction}, Renderable, Name, Noise{perStep}
```

One entity, no special cases in movement/combat/FOV code paths — systems check for
`Body` vs `ZonedHealth` only inside damage application, behind one function
(`ApplyHit(World&, entt::entity, const AttackProfile&, ZoneId)`, [§15.2](#152-damage-model)).

### 11.2 Derived stats plumbing

`DerivedStats` is a component cached on the player, rebuilt when a `BodyDirty` tag
appears (set by graft/damage/serum/equip code). Systems read the cache; nothing
recomputes ad hoc. The rebuild also refreshes: `Actor::apMax`, `Noise::perStep`,
carry state, granted-action list (§11.3), and FOV radius — one choke point, so a
wolf-leg graft *provably* affects everything it should. Full struct in
[§16.2](#162-derivedstats-and-its-breakdown).

### 11.3 Granted actions

The player's action menu = base actions + weapon actions + `grantedActions` from
every functional body part (GDD §7.7). Materialized as a small vector of
`ActionDefId` on rebuild; UI renders from it; hotkeys 1–4 bind to it. An action
whose source part is impaired shows disabled-with-reason (Pillar P5).

---

## 12. Player Control

### 12.1 Input contexts (a stack, not a mode enum)

```
BaseRaid            movement, bump, end turn, open screens
 └─ Targeting       direction/tile picker for an action (attack zone, throw, push)
 └─ ScreenModal     body screen / inventory / log (sim frozen, raid input off)
 └─ PathConfirm     transient: path preview shown, click again = commit
```

Contexts push/pop; each consumes the input it understands and passes the rest down.
This kills the "walked while inventory open" class of bug by construction.

### 12.2 Bindings (defaults)

| Input | Action |
|-------|--------|
| Arrows / numpad / vi-keys | 8-dir step (bump-to-act) |
| `.` / numpad-5 | Wait 1 AP |
| Enter / Space | End turn |
| LMB visible tile | Path preview → LMB again commit (`PathConfirm`) |
| LMB enemy | Attack default zone (if adjacent/armed) else path-to-range preview |
| RMB enemy | Zone-targeting radial (`Targeting` context) |
| `g` | Pickup / interact prompt on current tile |
| `h` | Harvest menu on an adjacent Dying or Dead enemy |
| `1–4` | Quick slots / granted actions |
| `Tab` | Cycle visible enemies (keyboard target lock) |
| `b` / `i` / `l` | Body screen / inventory / message log |
| Hold `Alt` | Info overlay: threat ranges, noise radius preview, harvest tints |

Everything rebindable via `data/bindings.json` ([§19.3](#19-stage-0--engine-foundations)). Full keyboard-only
play is a hard requirement — mouse is sugar.

### 12.3 The turn-input loop (how input becomes sim)

```
frame:
  input.Poll()
  if (playerActionTweenActive) → buffer at most ONE directional input, else drop
  else if (context stack top wants input) → context handles
  else:
      intent = MapInputToAction(input, world)        // pure function
      if (intent && Legal(intent)):
          events = sim::Apply(world, intent)
          renderFx.Enqueue(events)
          if (player.ap <= 0 or intent == EndTurn) → RunEnemyPhases()
```

- `Legal()` runs the same validation `Apply` would — the UI never shows an
  affordance `Apply` would reject (single source of truth: `Legal` *is* the first
  half of `Apply`, exposed; see principle 3).
- **One-step input buffer** during the player tween gives responsive corridor
  running without letting a held key queue a death march.

### 12.4 Enemy phase pacing

`RunEnemyPhases()` computes all enemy actions **instantly in the sim**, but the
resulting events are *metered out* to the renderer: each enemy's events play over
~80 ms, enemies acting outside player FOV play silently in 0 ms (their events are
tagged with visibility at emission time). A "skip" input (any key) flushes the
queue. Result: snappy turns, no watching invisible enemies think.

### 12.5 Targeting context

Entering zone-targeting or a ranged/thrown action:

- Highlights legal targets/tiles (from the action's range/LOS spec).
- Shows the full hit-chance breakdown panel for the hovered zone *before* commit
  (accuracy − zone penalty + aim − pain...; every term listed —
  see [§15.3](#153-attacks--hit-chance) for the exact formula).
- Esc/RMB cancels with no AP spent. Commit applies and pops.

### 12.6 Feel guarantees (testable)

- Input → visible response < 50 ms always (tween starts same frame).
- No action without its cost and outcome previewable first.
- Interruptions (path, enemy phase) always end with the camera on the cause.

---

## 13. Enemies

### 13.1 Entity composition

```cpp
GridPos, Facing, Renderable, Name
Actor        { apMax, ap, initiative, faction }
ZonedHealth  { head, torso, arms, legs }      // §15.1
Vitality     { current, max, bleed }          // §15.1
Life         { Alive | Dying | Dead }         // §15.1
EnemyDef     { EnemyDefId def; }              // -> stats, sprites, parts manifest
Awareness    { float meter; AwareState state; glm::ivec2 lastStimulus; }
Perception   { visionRange, fovDeg, hearingRadius, smellRadius? }
Brain        { BehaviorId behavior; Blackboard bb; }
Patrol       { waypoints, current }           // patrollers only
MeleeProfile / RangedProfile                  // from def
Morale       { fleeThresholdPct }             // humans mostly
```

### 13.2 Definitions (`data/enemies.json`)

```json
{
  "id": "militiaman",
  "name": "Militiaman",
  "faction": "village",
  "flesh": "human_common",
  "ap": 5, "initiative": 3,
  "vitality": 16, "bleeds": true, "armor": 1,
  "zones": { "head": 8, "torso": 18, "arms": 10, "legs": 12 },
  "attack": {"weapon": "spear", "accuracy": 60},
  "behavior": "rusher",
  "bleedResponse": "bandage",
  "fleeAtPct": 0,
  "parts": [
    {"part": "human_arm",    "zone": "arms",  "count": 2},
    {"part": "human_torso",  "zone": "torso"},
    {"part": "human_heart",  "zone": "torso", "organ": true},
    {"part": "human_spleen", "zone": "torso", "organ": true}
  ]
}
```

Stage 7 adds a `perception` block. Prototype values for all three enemies are in GDD §11.2.

The **parts manifest binds harvest to zones**: a part's quality depends on the HP left
in its zone, and a destroyed zone yields nothing. This is the data link that makes
"kill carefully" real — see [§17.2](#172-harvest-quality).

The loader rejects a flesh type supplied by fewer than two enemies (GDD §5.1). The
prototype, with one enemy per type, downgrades that to a warning.

### 13.3 Spawning

`Spawn(World&, EnemyDefId, glm::ivec2)` builds the component set from the def.
All numbers flow from JSON; there is no per-enemy C++ except behaviors ([§14.4](#144-behaviors--utility-selector-not-a-bt-framework))
and the two scripted bosses ([§28.1](#28-stage-9--content-fill--balancing)).

---

## 14. Enemy AI

Philosophy: **legible over clever** (Pillar P5). The player must be able to predict
"if I make noise here, the guard walks there." All AI decisions derive from three
inputs the player can reason about: *sight, sound, and faction alarm state*.

### 14.1 The AI turn (faction phase)

```
for each faction (fixed order):
  for each living actor of faction (stable order, §14.7):
    PerceptionUpdate(actor)          // senses -> awareness meter
    StateTransition(actor)           // meter thresholds -> Unaware/Suspicious/Alerted
    while (actor.ap >= minActionCost):
        action = Brain.Decide(world, actor)   // pure w.r.t. rngAi
        if (action == Done) break
        Apply(world, action)                  // same entry point as the player!
```

Enemies act through the **same `Apply()`** as the player — no privileged mutations,
which means AI can never cheat costs and every enemy capability is automatically a
rules-legal capability.

### 14.2 Perception update

Per enemy, per its turn (not per frame — turn-based):

1. **Vision:** player within `visionRange`? within cone (`Facing` ± fovDeg/2)?
   line clear (Bresenham, §9)? → stimulus strength = f(distance, lightLevel at
   player tile, player Conspicuousness multiplier, player sprinting).
2. **Hearing:** consume the **noise event queue** for this turn: events within
   `hearingRadius × surface attenuation` → stimulus at the event tile (strength by
   loudness − distance). Noise events carry no *identity* — a heard guard
   investigates; he doesn't magically know it's you.
3. **Smell** (beasts only): radius test vs player smell score (undead grafts ×2);
   gives direction-only stimulus (biases patrol/investigation toward the player's
   side of the room, never an exact tile — dogs feel eerie, not psychic).
4. Awareness meter: `meter = clamp(meter + strongestStimulus − decay)`.

### 14.3 Awareness states

| State | Threshold | Behavior overlay |
|-------|-----------|------------------|
| **Unaware** | meter < 40 | Base behavior (patrol/post/prowl). An unaimed first strike always hits, at normal AP cost (GDD §8) |
| **Suspicious** | 40–99 | Move to investigate `lastStimulus` tile; look around (facing sweeps); decay back after N turns without stimulus |
| **Alerted** | ≥ 100 | Combat behavior; **shout** — every same-faction actor within shout radius gains +60 meter and the stimulus tile; may trigger location alarm (per LocationRules, §7.8) |

Corpse discovery: a corpse in an Unaware/Suspicious enemy's FOV forces
Suspicious→Alerted escalation (harvested corpses: instant Alerted + alarm eligibility,
GDD §8). Discovered-corpse memory is a per-corpse flag, so one body doesn't
re-alert forever.

### 14.4 Behaviors — utility selector, not a BT framework

Each `BehaviorId` is a hand-written C++ function ~30–80 lines:
`Action Decide(const World&, entt::entity self)`. Shared building blocks
(`StepToward`, `StepAway`, `BestAdjacentAttack`, `SeekLastStimulus`, `AtWaypoint`)
live in `ai_util.h`. No generic tree/utility framework in v1 — seven behaviors do
not justify one; the plan's "~500 line" budget is for these functions *total*.

Concrete shape of the simplest one, `guard_post`, to make the interface unambiguous
before the others are written against it:

```cpp
// sim/ai_util.h — shared building blocks
std::optional<Action> BestAdjacentAttack(const World&, entt::entity self, entt::entity target);
Action StepToward(const World&, entt::entity self, glm::ivec2 target);
Action StepAway(const World&, entt::entity self, glm::ivec2 threat);
Action SeekLastStimulus(const World&, entt::entity self);
Action SweepFacing(const World&, entt::entity self);       // idle look-around at a post
bool   AtWaypoint(const World&, entt::entity self);

// sim/ai.cpp
Action Decide_GuardPost(const World& w, entt::entity self) {
    const auto& aw = w.reg.get<Awareness>(self);
    if (aw.state == AwareState::Alerted) {
        if (auto target = FindEngagedTarget(w, self))
            return BestAdjacentAttack(w, self, *target).value_or(StepToward(w, self, *target));
        return SeekLastStimulus(w, self);
    }
    if (aw.state == AwareState::Suspicious) return SeekLastStimulus(w, self);
    return SweepFacing(w, self);   // Unaware: hold post, sweep facing 90 deg / 2 turns
}
```

| Behavior | Unaware | Alerted |
|----------|---------|---------|
| `guard_post` | Stand at post tile, sweep facing 90° every 2 turns | Melee approach + attack; returns to post when calm |
| `guard_patrol` | Walk `Patrol` loop; pause 1 turn at waypoints | As above; resumes patrol from nearest waypoint |
| `pack_hunter` | Prowl (random walk biased to den) | **Flank:** steer to the side slot (§14.5); attack when ≥2 packmates adjacent-capable or self is blocked from waiting |
| `slinger` | Post behavior | Keep `[3, visionRange−1]` band: step away if closer, shoot if LOS, reposition if no LOS (never spends last AP stepping into melee ring) |
| `coward` | Flee work/idle | Run toward map-edge flee target or alarm point; **reaching the edge = witness report** (heat hook, §27.2) |
| `zealot` | Post/patrol | Rusher, +damage while the crypt bell rings, never morale-breaks |
| `boss_*` | scripted per boss ([§28.1](#28-stage-9--content-fill--balancing)) | scripted |

Morale: humans check when their arms zone is destroyed and at `< fleeAtPct` Vitality →
swap to `coward` permanently. Brigands use 30; zealots never flee.

**Bleeding responses** (GDD §7.4) run before the behavior and are needed in the
prototype, because without them hit-and-retreat wins every fight:

| `bleedResponse` | Rule |
|-----------------|------|
| `bandage` | Bleeding and no threat adjacent → `BandageAction` (2 AP) |
| `frenzy` | Bleeding and below half Vitality → rush, +1 damage, never retreats |
| `none` | Undead. They don't bleed |

### 14.5 Pack flanking (the one nontrivial group maneuver)

Cheap slot assignment, no reservations system:

- The pack's blackboard (per-faction, §14.6) holds `engagedTarget`.
- The 8 tiles around the target are **approach slots**. Each acting wolf picks the
  nearest *free, reachable* slot not already claimed this turn (claims recorded in
  the faction blackboard, cleared each faction phase), preferring slots ≥ 90° away
  from the average of already-claimed slot directions.
- Effect: wolves visibly spread around you rather than queueing — emergent
  surround-feel from ~20 lines of slot math.

### 14.6 AI pathfinding economics & the faction blackboard

- AI A* uses `ignoreActors = true` for *planning* (allies are transient), then the
  executed step is bump-checked; blocked step → wait or sidestep (pick the free
  neighbor closest to the path direction). This avoids conga-line deadlocks without
  cooperative pathfinding.
- Path cache per enemy: keep the tail of the last path; recompute only when the
  target tile changed by > 1, the next step is blocked, or 4 turns elapsed. With
  ≤ 40 actors this is already overkill — it exists to keep worst-case turn time flat.
- **Faction blackboard** (`per-faction struct on World`): alarm level, engaged
  target(s), claimed approach slots (this phase), last known player position
  (updated only by actual perception events — the blackboard cannot know what no
  member saw; this rule is what keeps stealth honest), shout cooldown.

  ```cpp
  // sim/ai.h
  struct FactionBlackboard {
      int alarmLevel = 0;                                       // §7.8 LocationRules reads this
      std::optional<glm::ivec2> lastKnownPlayerPos;
      std::unordered_set<entt::entity> engagedTargets;
      std::unordered_map<glm::ivec2, entt::entity, Ivec2Hash> claimedApproachSlots; // cleared each faction phase
      int shoutCooldown = 0;
  };
  ```

### 14.7 Stable actor ordering

The turn system iterates a **sorted snapshot**: `std::vector<entt::entity>` of the
faction's actors, sorted by (initiative desc, entity id asc), captured at phase
start. Death during the phase marks entities skipped (registry validity check at
their slot); spawns during a phase (reinforcements) act next phase. This single convention
removes the entire class of "AI order changed after registry churn" determinism bugs.

### 14.8 AI cheating policy (explicit)

AI never reads: player position without a perception event, the real map through
fog (AI paths use true map data *only* for terrain it could plausibly know — its
own patrol areas; investigation paths toward stimuli are allowed full pathing as a
deliberate simplification), player inventory, or RNG intent. AI may read: everything
about itself and its faction blackboard. Violations are bugs, not tuning.

---

## 15. Combat & Damage Resolution

*(Implements GDD §7. Built in Stage 2, [§21](#21-stage-2--combat--harvest--milestone-a).)*

### 15.1 Zones, Vitality, and life state

Zone HP and life are separate (GDD §7.4). Destroying a zone never kills by itself, and
killing never requires destroying a zone.

```cpp
// sim/combat.h
enum class DamageType { Pierce, Slash, Blunt, Burn, Toxin };
enum class ZoneId     { Head, Torso, Arms, Legs };
enum class LifeState  { Alive, Dying, Dead };

struct Zone {
    int  hp = 0, hpMax = 0, armor = 0;
    int  bluntTaken = 0, totalTaken = 0;   // decides the harvest "cause" factor, §17.2
    bool burned = false;
};
struct Vitality { int current = 0, max = 0, bleed = 0; };
struct Life     { LifeState state = LifeState::Alive; int turnsLeft = 0; int downedOnTurn = -1; };
struct ZonedHealth { std::array<Zone, 4> zones; };
```

`Vitality` and `Life` are on enemies and the player. Enemies pair them with
`ZonedHealth`; the player pairs them with `Body` ([§16](#16-body-schema--derived-stats)).

| Zone at 0 HP | Effect |
|--------------|--------|
| Head | Stunned 1 turn |
| Torso | Cannot Guard or sprint |
| Arms | Drops weapon, morale check |
| Legs | Moves 1 tile per turn |

**Life timer.** At 0 Vitality an enemy becomes `Dying` with `turnsLeft = 3`. The timer
drops at the end of each player phase, except the phase it went down in, so the player
always gets three full turns. At 0 it becomes `Dead`, and `turnsLeft = 2` then counts
the Liver/Kidneys window the same way. `Dying` actors take no turn and don't block sight;
they still occupy their tile.

The player at 0 Vitality emits `BrokenEvent` instead. The raid ends; [§16.7](#167-broken-and-threadbare) decides the rest.

### 15.2 Damage model

```cpp
// sim/combat.h
struct AttackProfile { DamageType type; int damage; int bleed; int shock; };
struct HitResult     { int zoneLoss; int vitalityLoss; bool zoneDestroyed; bool downed; };

inline constexpr int kMaxBleed = 6;

// Vitality multiplier in halves, so the math stays in ints: head x2, torso x1, limbs x0.5.
constexpr int VitalityHalves(ZoneId z) {
    return z == ZoneId::Head ? 4 : z == ZoneId::Torso ? 2 : 1;
}

inline HitResult ResolveHit(Zone& zone, Vitality& vit, const AttackProfile& atk,
                            ZoneId id, bool canBleed, bool guarding) {
    int loss = atk.type == DamageType::Toxin ? 0 : std::max(1, atk.damage - zone.armor);
    int vitLoss = atk.type == DamageType::Toxin
                      ? atk.damage
                      : (loss * VitalityHalves(id) + 1) / 2 + atk.shock;   // rounds up
    if (guarding) {
        loss    = (loss + 1) / 2;
        vitLoss = (vitLoss + 1) / 2;
    }
    const bool wasUp = zone.hp > 0, wasAlive = vit.current > 0;
    zone.hp = std::max(0, zone.hp - loss);
    zone.totalTaken += loss;
    if (atk.type == DamageType::Blunt) zone.bluntTaken += loss;
    if (atk.type == DamageType::Burn) zone.burned = true;
    vit.current = std::max(0, vit.current - vitLoss);
    if (canBleed) vit.bleed = std::min(kMaxBleed, vit.bleed + atk.bleed);
    return {loss, vitLoss, wasUp && zone.hp == 0, wasAlive && vit.current == 0};
}

// Start of the bleeding actor's own turn. Never touches a zone.
inline bool TickBleed(Vitality& vit) {
    const bool wasAlive = vit.current > 0;
    vit.current = std::max(0, vit.current - vit.bleed);
    return wasAlive && vit.current == 0;   // true = went down this tick
}
```

`ApplyHit(World&, target, profile, zone)` wraps this. It picks `ZonedHealth` or `Body`,
applies the zone effects, and emits `HitEvent`, `ZoneDestroyedEvent`, and `DownedEvent`.
Nothing else may change `Vitality` or `Zone` during a raid.

### 15.3 Attacks & hit chance

```cpp
struct AttackAction { entt::entity target; std::optional<ZoneId> zone; ActionDefId source; };

struct HitChance {
    int accuracy, zonePenalty, aimBonus, painPenalty, coverPenalty;
    int  total;        // clamped [5, 95]
    bool guaranteed;   // unaimed strike on an Unaware target (GDD §8)
};
```

- Unaimed attacks hit the torso. Choosing a zone costs +1 AP: head −40, arms −25, legs −20.
- `guaranteed` requires no chosen zone. AP cost never changes.
- Aim gives +15% on the next attack and doesn't stack. Guard halves the next hit.
- There is no evasion stat. Every term above appears in the preview (§12.5).

**Enemy attack limit.** `Actor` has `attacksPerTurn` (1; uniques 2) and `attacksLeft`, reset
at the start of its phase. `Legal()` rejects further attacks. The player's is unlimited.

**Shove, special moves, Knockdown** (GDD §7.2, §7.5). `ShoveAction` moves the target one
tile directly away; if `BlocksMove` is true there, it applies Knockdown instead. Special
moves are data in `weapons.json`: a normal attack profile plus one effect (`pin`,
`legs_no_penalty`, `stagger`).

**Announced attacks.** An enemy stores `Announced { tiles, attack }` at the end of its turn
and resolves it at the start of its next one, hitting whoever stands there. Stagger, Stun,
and Knockdown clear it. It is sim state, so it is saved.

**Threat overlay.** `ThreatenedTiles(world, enemy)` runs the same movement and reach rules
the AI uses, so the overlay can't promise something the AI won't respect.

**Enemies hitting the player** don't choose a zone. After a successful roll, `rngCombat`
picks torso 60%, arm 15%, leg 15%, head 10% (`rules.json`), then left or right.

### 15.4 Enemies for Stage 2

**Militiaman**, **Wolf**, and **Revenant**, one per flesh type, with stats from GDD §11.2.
All use the `rusher` behavior: A* to the player, attack when adjacent. The bleeding
responses in [§14.4](#144-behaviors--utility-selector-not-a-bt-framework) run first.
`rusher` is replaced in Stage 7 by changing each enemy's `behavior` field.

### 15.5 Combat feedback

Floating damage text (zone damage and Vitality in different colors and shapes), bleed
drops, a Dying counter over downed enemies, a six-line event log, and an attack preview
with the hit-chance breakdown and the predicted quality of wanted parts in that zone.

---

## 16. Body Schema & Derived Stats

*(Implements GDD §4–§5. Prototype subset in Stage 3, the rest in Stage 5.)*

### 16.1 Content & body model

`data/flesh_types.json`: id, rejection rate per day, `bleeds`, `regenerates`,
Conspicuousness per external part, traits (`rage_instinct`, `no_regen`…).

`data/parts.json`: id, flesh type, slot kind, HP, weight, stat modifiers, granted
actions. About 20 entries in the prototype, about 45 in 1.0.

```cpp
// sim/body.h
enum class BodySlot : uint8_t {
    Head, Torso, ArmL, ArmR, HandL, HandR, LegL, LegR,                 // 8 external
    Heart, Lungs, Liver, Kidneys, Spleen, Spine, Eyes, Ears,           // 8 internal
    Count
};
inline constexpr size_t kSlotCount = static_cast<size_t>(BodySlot::Count);   // 16

struct PartInstance {
    PartDefId def;
    int   hp = 0, hpMax = 0;
    float condition = 100.0f;   // 0..100
    float rejection = 0.0f;     // 0..100, stays 0 for native parts
    bool  native = true;
};
struct Body {
    std::array<std::optional<PartInstance>, kSlotCount> slots;   // nullopt = scarred stump
};
```

The enum has all 16 slots from the start. `rules.json` lists which are active; the
prototype enables Head, Torso, arms, legs, Heart, and Spleen. Inactive slots hold a
native part and are hidden in the UI, so enabling them later doesn't break saves.

### 16.2 `DerivedStats` and its breakdown

`DeriveStats(const Body&, const ResearchState&) -> DerivedStats` is *the* test target of
Stage 3. Stat = human baseline + Σ (part modifier × band). Nothing multiplies anything
else, so the breakdown is a list the UI can print as-is.

```cpp
// sim/body.h
enum class Band { Sound, Worn, Impaired, Necrotic };

constexpr Band BandOf(float condition, float rejection) {
    const Band byCondition = condition >= 60.0f   ? Band::Sound
                             : condition >= 30.0f ? Band::Worn
                             : condition >= 10.0f ? Band::Impaired
                                                  : Band::Necrotic;
    if (rejection >= 100.0f) return Band::Necrotic;
    if (rejection >= 50.0f && byCondition < Band::Impaired) return Band::Impaired;
    return byCondition;
}
constexpr float BandFactor(Band b) {
    return b == Band::Sound ? 1.0f : b == Band::Worn ? 0.75f : b == Band::Impaired ? 0.5f : 0.0f;
}

struct StatContribution { std::string source; float amount; };   // {"wolf arm (left)", +2.0}
struct StatBreakdown    { float total; std::vector<StatContribution> contributions; };

struct DerivedStats {
    StatBreakdown vitality, apPerTurn, carry, moveCost, melee, accuracy, vision,
                  hearing, noise, conspicuousness, regen;
    std::vector<ActionDefId> grantedActions;   // §11.3
};
```

Penalties are contributions too: a slot below Sound adds a negative line for the
function it lost, and fever adds one line per stat (−5% of baseline per feverish part,
−25% at most). `apPerTurn` and `moveCost` are rounded to quarter points once, at the end.

Cached on a component and invalidated by `BodyDirty` (§11.2).

### 16.3 Time-based part processes

`sim/calendar.h`: `AdvanceHalfDays(World&, int halfDays)` runs one tick at a time, in
this order: rejection → its effects → spoilage of stored parts → healing → job completion.

```cpp
// sim/body.h
inline void TickRejection(PartInstance& p, float ratePerDay, float rateModifier) {
    if (p.native) return;
    p.rejection = std::min(100.0f, p.rejection + ratePerDay * rateModifier * 0.5f);
    if (p.rejection >= 75.0f) p.condition = std::max(0.0f, p.condition - 5.0f);   // 10 per day
}
```

`rateModifier` starts at 1.0 and adds the Spleen's and any resonance's modifier. Parts
heal their regen rate per day at the lair, Vitality 10 per day; parts whose flesh type
has `no_regen` heal only by stitching (materials, Rest Chamber).

### 16.4 Grafting

```cpp
// sim/body.h
struct GraftPlan { int halfDays; int failPct; std::vector<Requirement> missing; };

GraftPlan PlanGraft(const World&, BodySlot slot, StoredPartId part);     // pure; the UI shows it
std::vector<SimEvent> ExecuteGraft(World&, BodySlot slot, StoredPartId part);
```

- Requires one Binding Ichor. A new graft starts at 0 rejection.
- The part's stored quality becomes its condition, −15 if the slot was a stump.
- Failure: the new part is destroyed, the slot becomes a stump, and an infection starts on the Torso.
- Removal, purging, and toughening use the same Plan/Execute shape.

Surgery rolls use `rngCombat` and happen at confirm time, so reloading the save can't
change a result.

### 16.5 Resonances

`data/resonances.json`: required (slot, flesh type) sets → modifiers and granted
actions. `ActiveResonances(const Body&)` feeds `DeriveStats`. The prototype has Pack Gait.
Discovery is stored in `profile.json` from Stage 8, in the run save until then.

### 16.6 The Body Screen

`ui/body_screen.h/.cpp`: anatomy layout, a cell per active slot with condition, HP, and
rejection, a detail panel, and derived stats with their breakdowns. Build it plainly in
Stage 3. It gets original art before a store page goes up (GDD §15).

A debug key grafts any part instantly.

### 16.7 Broken and Threadbare

`sim/raid.h`: `ResolveBroken(World&)` implements GDD §14.2–14.3 in one place.

1. If `run.threadbareHalfDays > 0`, or permadeath is on → the run ends.
2. Drop everything carried and equipped.
3. Remove the external limb with the lowest `hp / hpMax` (ties: slot order). Never the Head or Torso.
4. If no working arm or no working leg remains, fill one stump with a common human part at 40% condition.
5. Advance 4 half-days (with normal lair recovery), then set `threadbareHalfDays = 6`.

The counter drops with every half-day spent at the lair, not while traveling or raiding.
Starting a raid with it above 0 needs `StartRaidAction{.acceptThreadbare = true}`, so the
confirmation can't be skipped by any UI path.

---

## 17. Items, Harvesting & Extraction

*(Harvest in Stage 2, spoilage in Stage 3, everything else in Stage 5.)*

### 17.1 Items (Stage 5)

`data/weapons.json` exists from Stage 2 with three weapons. Stage 5 adds
`data/items.json` for armor, tools, materials, and quality tiers.

```cpp
struct Item     { ItemDefId defId; int durability; int stack; };
struct Equipped { std::optional<Item> main, off; std::array<std::optional<Item>, 4> armor, quick; };
```

Equip rules read the body: two-handed weapons need both arms working and neither
predator; standard armor doesn't fit predator parts.

### 17.2 Harvest quality

```cpp
// sim/harvest.h
struct HarvestFactors { float kit; float fineWork; };   // tier 1 kit = 0.85, human hands = 1.0

// Percent, 0..100. Returns nullopt when the zone is destroyed.
inline std::optional<float> HarvestQuality(const Zone& z, bool organ, HarvestFactors f) {
    if (z.hp <= 0) return std::nullopt;
    float cause = 1.0f;
    if (z.burned) cause = 0.3f;
    else if (organ && z.bluntTaken * 2 > z.totalTaken) cause = 0.7f;
    const float remaining = static_cast<float>(z.hp) / static_cast<float>(z.hpMax);
    return (40.0f + 60.0f * remaining) * f.kit * f.fineWork * cause;
}
```

The attack preview calls this on a copy of the zone after the predicted hit, so preview
and result can't disagree.

### 17.3 Harvest actions

- `HarvestAction { target, manifestIndex }`: 3 AP external (Dying or Dead), 5 AP organ (Dying; Liver and Kidneys also shortly after death).
- Progress is stored on the target: `HarvestProgress { manifestIndex, apSpent }`. An action spends what AP is available and finishes when the total is reached. Moving out of adjacency or choosing another part clears it.
- `TakeBloodAction` (1 AP): one vial per Dying enemy that bleeds. `TransfuseAction` (2 AP) uses one for +8 Vitality, twice per raid.
- `FinishAction` (2 AP): Dying → Dead.
- Quick harvest (1 AP, −40% quality) sits behind a flag in `rules.json` for the playtest.

### 17.4 Spoilage

`StoredPart { def, condition, halfDaysOld, coldHalfDays }`. External parts are safe for 4
half-days, then lose 5 condition per half-day. Organs are safe for 2, then lose 12.5.
Cold storage slows aging by its tier factor.

### 17.5 Weight

Carry capacity comes from `DerivedStats::carry`. Strained adds 0.25 AP per move,
overloaded 0.75 AP and no sprint. The current band is always on the HUD.

### 17.6 Haul and extraction

Standing on the entry zone + confirm ends the raid. Carried parts and items move to lair
storage. Containers and loot tables arrive with the levels in Stage 6.

---

## 18. Determinism, Testing & Performance Budgets

### 18.1 Test matrix (doctest, headless — runs in CI)

| Suite | Covers | From |
|-------|--------|------|
| `test_rng` | same seed → same sequence; range bounds | Stage 1 |
| `test_map` | occupancy fuzz (10k random legal moves → full cross-check), blocking queries | Stage 1 |
| `test_path` | corridor, blocked, corner-cut denial, same world → identical path | Stage 1 |
| `test_turns` | AP accounting in quarter points, bump table, phase order, Dying timer | Stage 1–2 |
| `test_save` | save → load → identical world hash, then identical results for the same next 100 actions | Stage 1, extended every stage |
| `test_combat` | hit-chance table, `ResolveHit` per damage type, bleed never damages a zone, guard | Stage 2 |
| `test_balance` | reproduces the GDD §7.4 kill table (Monte Carlo, ±3 points), the group-fight table in COMBAT_FLOW.md §5, and the §5.4 Ichor table | Stage 2–3 |
| `test_levels` | every level: rectangular, one entry, every marker reachable, first enemy ≥ 9 steps from the entry, groups ≥ 7 steps apart | Stage 1, for each new level |
| `test_body` | `DeriveStats` table, bands, rejection timeline, graft outcomes, Broken and Threadbare | Stage 3 |
| `test_fov` | shadowcast fixtures | Stage 6 |
| `test_ai` | perception truth table, awareness thresholds, flank slots, coward reaches the edge | Stage 7 |

When a balance value changes on purpose, update the GDD table and `test_balance` in the
same commit.

### 18.2 Performance budgets (assert-in-CI where possible)

| Operation | Budget | Expected actual |
|-----------|--------|-----------------|
| Load the largest level | 50 ms | < 10 ms |
| Player FOV pass (r=12, 80×80) | 0.5 ms | < 0.1 ms |
| Single A* (80×80 worst case) | 0.5 ms | < 0.1 ms |
| Full enemy faction phase, 40 actors | 5 ms | < 1 ms |
| Render frame, 1080p, full visible scene | 3 ms | — |

Budgets are generous on purpose: exceeding one means a *bug*, not a scaling wall.

### 18.3 Debug tooling (build alongside, not after)

- `F1`: tile grid, occupancy, blockers. `F2`: AI paths and, from Stage 7, senses. `F3`: level markers, groups, and routes.
- Debug keys: graft any part, advance half a day, set Vitality, spawn an enemy.
- Sim log: every `Apply` appends `(turn, actor, action, AP before/after, events)` to a ring buffer, dumped on crash and exportable by testers in Stage 4.

---

# Part III — Staged Implementation Roadmap

**Sequencing rules:**
- Never start a stage with the previous stage's acceptance criteria unmet.
- Stages 1–4 are the prototype. Stages 5–10 are a plan for 1.0 that begins only if Stage 4 passes.
- Write down how long each prototype stage took. That is the only honest basis for estimating Stages 5–10.

| GDD §17.1 step | Stage here |
|----------------|------------|
| 1. Turns | 1 |
| 2. Combat and harvest | 2 |
| 3. Closed loop | 3 |
| 4. Test | 4 |
| 5. Only if it passes | 5–10 |

---

## 19. Stage 0 — Engine Foundations

**Status: mostly done.** Input, text, atlas loading, animation, camera, and PCG32 work.
Finish 19.1 and 19.6 as the first part of Stage 1.

**19.1 — Build hygiene (open)**
- Add the `tests/` target with doctest (`fleshgolem_USE_SYSTEM_DOCTEST`, same pattern as the other deps) and wire `ctest`. Move `RngSelfTest()` into it.
- `-Wall -Wextra -Wpedantic` is passed to every compiler. Use `/W4` for MSVC so the Windows build works.
- Add GitHub Actions: Linux and Windows, build and test.

**19.2 — RNG (done)** — `engine/rng.h`.

**19.3 — Input mapping (done)** — logical actions in `engine/input.h`. Loading bindings from `data/bindings.json` waits for Stage 5.

**19.4 — Text rendering (done)** — cache only if a profile says so.

**19.5 — Sprite atlas & draw helpers (done)** — `Atlas::Load` reads a sheet and its JSON manifest. Add `FillRect`/`StrokeRect`/`Line` when the first HUD needs them.

**19.6 — Camera (one bug open)**
- `Game::Update` centers the camera on the player every frame, which cancels middle-drag panning. Follow only when the player moves; let panning hold until then.
- Clamping to map bounds arrives with the real `Map`.

---

## 20. Stage 1 — Grid World & Turn Loop

**Goal:** a controllable player and one enemy on a real tilemap, with a turn structure
and working save/load. No combat.
**Core systems used:** [§5](#5-scene-representation), [§10](#10-grid-movement--pathfinding), [§12](#12-player-control).

### Steps

**20.1 — Map**
- `sim/map.h/.cpp` per [§5.2](#52-the-map-struct), with the occupancy functions ([§5.3](#53-occupancy-index-maintenance--the-one-invariant-that-must-never-break)) and blocking queries ([§5.4](#54-composite-blocking-queries)).
- One authored map in `data/levels/quarantine_barn.json`: the ASCII grid and enemy table of the prototype level in [LEVELS.md](LEVELS.md#prototype-the-quarantine-barn). This replaces `kFixtureMap` in `game.cpp`. `test_levels` starts here.

**20.2 — World & core components**
- `sim/world.h`: `World { registry, map, rngGen, rngCombat, rngAi, turns, log, content }`.
- Reconcile `components.h`: `GridPos` moves to the sim; `RenderPos`, `MoveTween`, `MoveCooldown`, and `AnimatedSprite` stay on the render side.

**20.3 — Pathfinding**
- A* per [§10.2](#102-a). No field of view: the prototype map is fully visible.

**20.4 — Actions & the turn machine**
- `Action`, `Legal()`, and `Apply()` per [§1 principle 3](#1-architecture-principles), with AP in quarter points.
- `PlayerPhase → FactionPhase (each) → PlayerPhase`. `Apply()` is the only way to change the sim.

**20.5 — Rendering & input**
- Move drawing out of `Game` into `render/raid_renderer`. Movement tweens react to `MoveEvent`.
- Keyboard steps, click-to-path preview, AP pips, End Turn.

**20.6 — Save/load**
- `save/save.h`: versioned JSON of the map, entities, RNG streams, and turn state. Components are serialized explicitly, not through an EnTT snapshot, so the format survives refactors.
- `test_save` is extended by every later stage.

**Acceptance:** move by keyboard and mouse, AP runs out and resets, one enemy paths
toward you in its phase, saving mid-turn and reloading continues identically. Tests pass
on Linux and Windows.

---

## 21. Stage 2 — Combat & Harvest ★ Milestone A

**Goal:** fighting three enemies where *how* you kill decides what you can take.
**Core systems used:** [§15](#15-combat--damage-resolution), [§17.2](#172-harvest-quality)–[§17.3](#173-harvest-actions), [§14.4](#144-behaviors--utility-selector-not-a-bt-framework) bleeding responses.

### Steps

**21.1 — Content loading** — typed registries ([§1 principle 5](#1-architecture-principles)) for enemies, weapons, parts, and `rules.json`, with a validation pass that lists every problem.

**21.2 — Zones, Vitality, bleeding, Dying** — per [§15.1](#151-zones-vitality-and-life-state)–[§15.2](#152-damage-model). The player uses a temporary `Body` of native human parts.

**21.3 — Attacks** — hit chance, zone targeting, Aim, Guard, Bandage per [§15.3](#153-attacks--hit-chance). Spear, falchion, club, each with its special move; Shove and Knockdown; the enemy attack limit; the threat overlay. Grapple waits for Stage 5.

**21.4 — Enemies** — Militiaman, Wolf, Revenant, with `rusher` and their bleeding responses.

**21.5 — Harvest** — external, organ, and blood; quality; progress across turns; Transfuse; wolves feeding on bodies.

**21.6 — Extraction** — leave by the entry zone; show a haul summary.

**21.7 — Feedback** — [§15.5](#155-combat-feedback), including predicted harvest quality.

**21.8 — Balance test** — `test_balance` reproduces the GDD §7.4 table and the group-fight table in [COMBAT_FLOW.md](COMBAT_FLOW.md#5-what-the-numbers-say).

**Acceptance (Milestone A):** a player can explain why an attack hit or missed, take one
organ while another enemy is still fighting, and see a careful kill give a better part
than a rushed one. **Check here:** the questions in [COMBAT_FLOW.md §7](COMBAT_FLOW.md#7-what-to-test-in-the-prototype). Above all, does hitting once and retreating win every fight? If
so, fix it before Stage 3 (GDD §18, risk 3).

---

## 22. Stage 3 — The Closed Loop ★ Milestone B

**Goal:** raid → harvest → graft → raid again as a different creature.
**Core systems used:** [§16](#16-body-schema--derived-stats), [§17.4](#174-spoilage)–[§17.5](#175-weight).

### Steps

**22.1 — Body** — 8 active slots, about 20 parts, `DeriveStats` with breakdowns, player hits landing on parts.

**22.2 — Granted actions** — Bite and Claw, plus the predator, undead, and conditioned modifiers from GDD §5.1. Pack Gait.

**22.3 — Calendar** — half-day ticks: rejection, spoilage, healing.

**22.4 — Menu lair** — a list of actions, each showing its time and consequences before confirming: graft (with the exact failure chance), brew Ichor or Iron Salt, rest, start a raid.

**22.5 — Body Screen** — functional, not pretty.

**22.6 — Broken and Threadbare** — per [§16.7](#167-broken-and-threadbare).

**22.7 — Run frame** — new run, 3–4 raids on the Quarantine Barn, adding enemies as its *On return* entry says, end screen with a summary of the body you built.

**22.8 — Ichor test** — `test_balance` reproduces the GDD §5.4 table.

**Acceptance (Milestone B):** without debug keys, graft a wolf arm you harvested, keep
it alive with Ichor, and raid again with a new attack. A full prototype run takes under
an hour and can be won and lost.

---

## 23. Stage 4 — Playtest & Decision ★ Gate

**Goal:** find out whether the loop is fun before building 1.0.

**23.1 — Prepare** — Windows and Linux builds, first-time hints for harvesting, rejection, and Threadbare, sim log export, a five-question form.

**23.2 — Test** — 5–10 people who don't know the developer. Don't explain anything. Watch at least three of them play.

**23.3 — Decide** — using the GDD §17.1 criteria:

| Result | Next |
|--------|------|
| Most testers pass all four | Start Stage 5; begin looking for an artist |
| They want another raid but don't fight for parts | Rework harvest rules, retest |
| They fight for parts but don't want another raid | Rework rejection and grafting, retest |
| Neither | Stop and rethink the loop. Do not add content |

---

*Everything below is planned, not committed.*

## 24. Stage 5 — Full Body, Items & Lair

**Goal:** the systems around the loop at 1.0 size.

- **24.1 — 16 slots**, about 45 parts, six resonances, full granted-action set.
- **24.2 — Items** per [§17.1](#171-items-stage-5): ~12 weapons including ranged and thrown, ~8 armor pieces, tools, durability, Grapple, rebindable keys.
- **24.3 — Lair screen**: one illustrated screen with six stations and upgrade tiers (`data/lair_upgrades.json`).
- **24.4 — Six fluids** and the two-serum limit.
- **24.5 — Strings** move to `strings.json`.

**Acceptance:** a 10-loop run on the prototype map offers at least three clearly
different bodies, and no station goes unused.

---

## 25. Stage 6 — Levels & Exploration

**Goal:** the first three real levels, explored under fog.
**Core systems used:** [LEVELS.md](LEVELS.md), [§9](#9-field-of-view), [§6](#6-obstacles-walls-boxes-doors), [§7.8](#78-location-signature-rules-hook).

**25.1 — Field of view, fog, and sound markers**, then doors, containers, and water. The prototype map didn't need them; these levels do.

**25.2 — Level format and viewer** — `data/levels/*.json`: grid, legend, enemy groups with jobs and patrol points, loot, conditions, return change. Hot reload in dev builds. `F3` shows groups and routes. If editing ASCII gets slow, import from Tiled before writing an editor.

**25.3 — Build three levels** — Marsh End, Gallows Crossing, and The Thornmother: one each of village, camp, and warren.

**25.4 — Location signature mechanics** — through `LocationRules`: fleeing farmers, tunnel darkness, drops, traps, and the bell.

**25.5 — Conditions and return changes** — per [LEVELS.md §4](LEVELS.md#4-what-changes-between-visits).

**Acceptance:** each level passes the checklist in [LEVELS.md §7](LEVELS.md#7-checklist-for-a-new-level). A second visit to the same level plays differently, and testers can describe two routes through each.

---

## 26. Stage 7 — AI, Stealth & Alarms ★ Milestone C

**Goal:** enemies worth sneaking past.
**Core systems used:** [§14](#14-enemy-ai).

**26.1 — Perception** — cones, light, noise, and Conspicuousness per [§14.2](#142-perception-update).

**26.2 — Awareness** — per [§14.3](#143-awareness-states). An unaimed first strike on an Unaware target always hits at normal AP cost.

**26.3 — Behaviors** — replace `rusher` with the [§14.4](#144-behaviors--utility-selector-not-a-bt-framework) set.

**26.4 — Disturbance and evidence** — the GDD §8.1 clock, corpse discovery, dragging, hiding, bells, and each level's stage events through `LocationRules`.

**26.5 — Smell** — war dogs and wolves; undead parts double the range.

**Acceptance (Milestone C):** a human-looking body can raid a village, take one organ,
and leave unseen. A predator body fails the same attempt for reasons the player can name.

---

## 27. Stage 8 — Meta Layer

**Goal:** the run becomes a campaign of 10–14 loops.

**27.1 — World map** — ten levels in four locations, their conditions, travel time, escalation step, Heat.

**27.2 — Heat** — one track: `AddHeat(source, amount)`, `DecayHeat(halfDays)`, `Heat()`. Sources are witnesses and evidence. At maximum, the lair is found (GDD §12). No interface for a second track until there is one.

**27.3 — Escalation** — six steps, one every 6 days, all effects in `data/escalation.json`.

**27.4 — Research** — ~15 nodes. Resonances and bestiary anatomy persist in `profile.json`.

**27.5 — The fence** — materials and Heat bribes for coin; refuses above 40 Conspicuousness.

**27.6 — Save migration** — one function per content version bump.

**Acceptance:** a complete run without the finale takes 3–5 hours, and escalation and Heat
visibly change decisions.

---

## 28. Stage 9 — Content Fill & Balancing

**28.1 — Remaining locations and bosses** — the remaining seven levels in LEVELS.md order, the Warren Alpha, and the Lower Crypt with the Unfinished One.
**28.2 — Full roster** — all 12 enemies with parts manifests. The loader's two-donor rule becomes an error.
**28.3 — Balancing** — extend `test_balance` into a headless run simulator: Ichor per loop, kill times, escalation versus body growth. Soak test 1,000 raids across all levels and conditions with random legal actions, zero crashes or dead ends.
**28.4 — First-time hints** for everything added since Stage 4.
**28.5 — Second playtest** with new testers and full runs.

**Acceptance:** the GDD §17 table for 1.0 is complete, and a run can be won and lost.

---

## 29. Stage 10 — Polish, Audio, Release

**29.1 — Audio** — `engine/audio.h/.cpp` on SDL3 audio streams, driven by `SimEvent`s: combat, the graft sound, flesh-type idle layers, location alarms, the lair theme (GDD §16).
**29.2 — Original art** — body screen first, then lair, then sprites. If DawnLike is replaced entirely, remove its credit and files. If any of it ships, follow `assets/sprites/dawnlike/LICENSE.txt`.
**29.3 — UX** — keyboard-only pass, rebinding screen, status icons that don't rely on color, text scaling.
**29.4 — Stability** — check the budgets in [§18.2](#182-performance-budgets-assert-in-ci-where-possible); crash log export.
**29.5 — Release** — itch and Steam packaging, settings file, version stamp, and a demo limited to levels 1 and 4.

---

## 30. Milestone Summary

| Milestone | After stage | Proves |
|-----------|-------------|--------|
| **A — Combat & harvest** | 2 | Killing carefully is a real decision |
| **B — Closed loop** | 3 | Grafting changes how the next raid plays |
| **Gate — Playtest** | 4 | Strangers want another raid. Decides whether 1.0 happens |
| **C — Full raid** | 7 | Fighting, sneaking, and harvesting hold up across different levels |
| **1.0** | 10 | Complete 3–5 hour run, four locations and a finale |

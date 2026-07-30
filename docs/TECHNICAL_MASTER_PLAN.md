# FLESHGOLEM: ANATHEMA — Technical Master Plan

**Companion to:** `docs/GDD.md` (v0.1)
**Merges:** `docs/IMPLEMENTATION_PLAN.md` (staged roadmap) and `docs/TECH_CORE_SYSTEMS.md`
(scene/movement/player/enemy/AI deep dive) into one reference, enriched with additional
code, formulas, and cross-links between "what to build, in what order" and "exactly how
it works." The two source documents remain in the repo for history; **this is the
document to keep current going forward.**
**Codebase:** C++20, SDL3 3.4.x, EnTT 3.16, glm 1.0, SDL3_ttf 3.2 — CMake, system-first
with FetchContent fallback.
**Current state:** engine/game scaffold in place (`Application` shell, `GameInterface`,
`Resources`, empty `components.h`).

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
- [17. Items, Inventory & Harvesting](#17-items-inventory--harvesting)
- [18. Determinism, Testing & Performance Budgets](#18-determinism-testing--performance-budgets)

**Part III — Staged Implementation Roadmap**
- [19. Stage 0 — Engine Foundations](#19-stage-0--engine-foundations)
- [20. Stage 1 — Grid World & Turn Loop](#20-stage-1--grid-world--turn-loop)
- [21. Stage 2 — Combat Vertical Slice ★ Milestone A](#21-stage-2--combat-vertical-slice--milestone-a)
- [22. Stage 3 — Body Schema & Flesh Simulation](#22-stage-3--body-schema--flesh-simulation)
- [23. Stage 4 — Items, Inventory & Harvesting](#23-stage-4--items-inventory--harvesting)
- [24. Stage 5 — The Lair & the Calendar ★ Milestone B](#24-stage-5--the-lair--the-calendar--milestone-b)
- [25. Stage 6 — Procedural Raid Generation](#25-stage-6--procedural-raid-generation)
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
       MeleeAttackAction, AimAction, GuardAction, TargetZoneAction,
       HarvestExternalAction, HarvestOrganAction,
       EndTurnAction /* grows per stage; see §21, §23 */>;

   struct ApplyResult {
       bool consumed;                     // did this actually happen (false = illegal/no-op)
       float apCost;
       std::vector<SimEvent> events;      // for render/audio/log consumption
   };

   ApplyResult Apply(World& world, const Action& action);
   bool        Legal(const World& world, const Action& action); // first half of Apply, exposed (see §12.3)
   ```

   `sim/events.h` mirrors this with the output side:

   ```cpp
   using SimEvent = std::variant<
       MoveEvent, BumpEvent, HitEvent, MissEvent, ZoneDestroyedEvent, DeathEvent,
       DoorToggledEvent, PropDamagedEvent, NoiseEvent,
       GraftCompletedEvent, RejectionThresholdEvent, PartNecrosisEvent,
       ItemPickedUpEvent, HarvestCompletedEvent,
       AwarenessChangedEvent, AlarmRaisedEvent, CorpseFoundEvent /* … */>;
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
inline constexpr int   kTileSize   = 32;          // px, render-side constant
inline constexpr float kDiagCost   = 1.5f;        // AP multiplier for diagonals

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
  // engine/rng.h — ~30-line PCG32, own implementation (no heavy dep, seedable streams)
  struct Rng {
      uint64_t state = 0, inc = 1;
      explicit Rng(uint64_t seed, uint64_t stream = 1);   // advances state once
      uint32_t NextU32();                                 // PCG XSH-RR core
      int      Range(int loInclusive, int hiInclusive);
      bool     Chance(float p01);
      template <typename T>
      const T& Pick(std::span<const T> items) { return items[Range(0, (int)items.size() - 1)]; }
  };
  // Doctest: Rng(seed).NextU32() sequence is identical across two independently
  // constructed instances with the same seed — this is the load-bearing test for
  // every "same seed -> same result" claim elsewhere in this document.
  ```

- Iteration over actors always in a **stable order** (see [§14.7](#147-stable-actor-ordering)) — never raw
  `registry.view` order, which EnTT does not guarantee across mutations.
- No floats in *rules decisions* where avoidable: AP is `float` but only ever sums
  multiples of 0.25; positions are ints; hit chances are int percent.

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
│   ├── fluids.json
│   ├── recipes.json
│   ├── research.json
│   ├── resonances.json
│   ├── props.json
│   ├── terrain.json
│   ├── bindings.json
│   ├── escalation.json
│   ├── lair_upgrades.json
│   ├── locations/               # one file per archetype (grammar)
│   │   ├── village.json
│   │   └── ...
│   └── rooms/                   # room template files per archetype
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
│   ├── test_gen.cpp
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
        │   ├── harvest.h/.cpp
        │   ├── lair.h/.cpp
        │   ├── calendar.h/.cpp
        │   ├── heat.h/.cpp
        │   ├── research.h/.cpp
        │   ├── location_rules.h # LocationRules interface (§7, §25.4)
        │   └── gen/             # procedural generation
        │       ├── roomgraph.h/.cpp
        │       └── spawner.h/.cpp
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
| Content IDs | Interned `DefId<Tag>` wrapping `uint32_t` (§1.7) | Type-safe, cache-friendly, no pointer churn across save/load |
| Save format | JSON in v-slice stages, switch to versioned binary (or compressed JSON) in Stage 8 | Debuggability first |
| Strings shown to player | All UI strings via one `strings.json` from Stage 5 onward | Localization door stays open |
| CI | Optional but recommended early: GitHub Actions, Linux build + tests | Catch breakage while codebase is small |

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
[§25.4 Location signature mechanics](#254-location-signature-mechanics).

---

## 6. Obstacles: Walls, Boxes, Doors

### 6.1 Walls (tile-based)

- A wall is a tile whose terrain sets `kBlocksMove | kBlocksSight`.
- Wall *variants* (which sprite: corner, T-junction, horizontal run) are **not stored**
  — the renderer computes a 4-bit neighbor mask (`N|E|S|W` walls present) per visible
  wall tile each frame and picks from a 16-entry sprite table. 80×80 worst case is
  trivial, and generation code stays free of cosmetic concerns.
- Destructible walls (rare; alchemical bomb): swap terrain to `rubble` (move cost
  2.0, no sight block), emit a big noise event. Terrain swap is legal at runtime; FOV
  and paths recompute naturally since nothing caches terrain across turns (§10.6).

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
| Bookshelf | yes | yes | 25 | no | Container (tower/monastery loot) |
| Rubble pile | no (cost 2.0) | no | — | no | Terrain, not a prop — listed for contrast |

\* "Cover" in v1 is deliberately shallow: attacking a target adjacent-behind a
`BlocksMove && !BlocksSight` prop from the far side gives the defender +15 evasion.
One rule, no cover system. (GDD has no overwatch/cover core; this is flavor.)

**Push rules** (`PushAction`, 1 AP): pusher must have Str ≥ prop weight threshold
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
  noise), `ForceAction` (2 AP, Str check, always loud, may jam the door permanently
  open/broken).
- Doors are placed only on template-declared door sockets (§7.2), guaranteeing they
  always sit in a 1-wide wall gap — no orphan-door validation needed at runtime.

---

## 7. Efficient Scene Generation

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
  scaled by difficulty inputs (heat, escalation week, fortification count):
  tables map class → weighted list of enemy defs + count modifiers.
- **Patrol routes:** for each spawned patroller, build a waypoint loop: its own
  room's socket tiles + the sockets of 1–2 adjacent rooms (walk the room graph, not
  the tile map — routes come out sensible by construction). Store as
  `Patrol { std::vector<glm::ivec2> waypoints; int current; }`.
- Loot markers roll their tables into `Container` inventories now (generation time),
  so save files and determinism don't depend on open-time rolls.
- Opportunities (GDD §10.2): 0–2 rolls, each claims a compatible marker
  (caged beast needs a `cage` marker, etc.). Templates advertise what they support.

### 7.7 Finalize

- Entry zone = entry room's socket-adjacent exterior tiles; flagged on the map;
  extraction check is `player on entry-zone tile` ([§23.6](#236-ground-items-containers-extraction)).
- Baked light pass: light sources (torch props from templates, windows by archetype
  daylight rule) → additive falloff into `Tile::lightLevel`. Dynamic lights (carried
  lantern) are a render/stealth-time overlay, not re-baking.
- Emit `GenReport` (seed, attempts, room list, timings) to the log — every
  generation bug report starts with a seed.

### 7.8 Location signature rules hook

Per-archetype special rules attach at finalize time, one small interface implemented
per archetype (Stage 6.4 in the roadmap, [§25.4](#254-location-signature-mechanics)):

```cpp
// sim/location_rules.h
enum class AlarmStage { None, Suspicious, Alerted, FullLockdown };

struct LocationRules {
    virtual ~LocationRules() = default;
    virtual void OnAlarm(World&, AlarmStage stage) {}       // e.g. gatehouse portcullis drop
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

- 8-directional. Cost = `terrainCost × (diagonal ? 1.5 : 1.0) × encumbrance × legStat`.
- **No corner cutting:** a diagonal step `(dx,dy)` is legal only if *both*
  orthogonal neighbors `(dx,0)` and `(0,dy)` are `!BlocksMove`. (Prevents slipping
  between a wall corner and a crate — the classic grid exploit.)
- Bump semantics — a move action into an occupied/blocked tile is *reinterpreted*,
  never an error:
  - enemy actor → melee attack (default zone),
  - closed door → open (or begin lockpick prompt if locked),
  - pushable prop and Str sufficient → push,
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
- **Heuristic:** octile distance `max(dx,dy) + 0.5*min(dx,dy)`, admissible for our
  costs; scaled by min terrain cost.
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
Body             { ... }        // full 31-slot schema (§16); enemies use ZonedHealth (§15.1)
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
(`ApplyDamage(World&, entt::entity, const DamagePacket&, ZoneId)`, [§15.2](#152-damage-model)).

### 11.2 Derived stats plumbing

`DerivedStats` is a component cached on the player, rebuilt when a `BodyDirty` tag
appears (set by graft/damage/serum/equip code). Systems read the cache; nothing
recomputes ad hoc. The rebuild also refreshes: `Actor::apMax`, `Noise::perStep`,
carry state, granted-action list (§11.3), and FOV radius — one choke point, so a
wolf-leg graft *provably* affects everything it should. Full struct in
[§16.2](#162-derivedstats-and-its-breakdown).

### 11.3 Granted actions

The player's action menu = base actions + weapon actions + `grantedActions` from
every functional body part (GDD §7.6). Materialized as a small vector of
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
| `h` | Harvest menu on adjacent corpse |
| `1–4` | Quick slots / granted actions |
| `Tab` | Cycle visible enemies (keyboard target lock) |
| `b` / `i` / `l` | Body screen / inventory / message log |
| Hold `Alt` | Info overlay: threat ranges, noise radius preview, harvest tints |

Everything rebindable via `data/bindings.json` ([§19.3](#193--input-mapping)). Full keyboard-only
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
  (accuracy − evasion − zone penalty + aim + flank + light...; every term listed —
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
ZonedHealth  { head, torso, arms, legs }      // simplified schema (GDD: enemies); see §15.1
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
  "id": "castle_guard",
  "name": "Castle Guard",
  "faction": "greyspire",
  "ap": 5, "initiative": 3,
  "zones": {
    "head":  {"hp": 8,  "armor": {"slash": 2, "blunt": 1}},
    "torso": {"hp": 22, "armor": {"slash": 3, "pierce": 2}},
    "arms":  {"hp": 10}, "legs": {"hp": 12}
  },
  "melee": {"damage": [5, "slash"], "accuracy": 65},
  "perception": {"vision": 9, "fovDeg": 120, "hearing": 6},
  "behavior": "guard_patrol",
  "morale": {"fleeAtPct": 0},
  "parts": [
    {"part": "human_cond_arm",  "zone": "arms",  "quality": 0.9},
    {"part": "human_cond_torso","zone": "torso", "quality": 0.9},
    {"part": "human_heart",     "zone": "torso", "organ": true}
  ],
  "loot": "guard_gear"
}
```

The **parts manifest binds harvest to zones**: destroy the arms zone, ruin the arm
parts (condition × 0.3). This is the data link that makes "kill carefully" real —
see [§15.1](#151-health--zones) for how zone destruction maps to harvest quality.

### 13.3 Spawning

`Spawn(World&, EnemyDefId, glm::ivec2)` builds the component set from the def.
All numbers flow from JSON; there is no per-enemy C++ except behaviors ([§14.4](#144-behaviors--utility-selector-not-a-bt-framework))
and the five scripted bosses ([§28.1](#281-remaining-six-location-archetypes)).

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
| **Unaware** | meter < 40 | Base behavior (patrol/post/prowl). First strike vs these = free action (GDD §8) |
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
live in `ai_util.h`. No generic tree/utility framework in v1 — eight behaviors do
not justify one; the plan's "~500 line" budget is for these functions *total*.

Concrete shape of the simplest one, `guard_post`, to make the interface unambiguous
before the other seven are written against it:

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
| `archer` | Post behavior | Keep `[3, visionRange−1]` band: step away if closer, shoot if LOS, reposition if no LOS (never spends last AP stepping into melee ring) |
| `coward` | Flee work/idle | Run toward map-edge flee target or alarm point; **reaching the edge = witness report** (heat hook, §27.2) |
| `zealot` | Post/patrol | Rusher, +damage under chant aura, never morale-breaks |
| `formation` | Patrol near sergeant | Hold within 2 tiles of sergeant, attack what he attacks; sergeant dead → becomes `guard_patrol` with −20 morale threshold shift |
| `boss_*` | scripted per boss ([§28.1](#281-remaining-six-location-archetypes)) | scripted |

Morale: humans with `Morale` check at zone-destruction and at `< fleeAtPct` total
HP → swap to `coward` permanently. Knights have `fleeAtPct: 0` (never), brigands 30.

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
their slot); spawns during a phase (summons) act next phase. This single convention
removes the entire class of "AI order changed after registry churn" determinism bugs.

### 14.8 AI cheating policy (explicit)

AI never reads: player position without a perception event, the real map through
fog (AI paths use true map data *only* for terrain it could plausibly know — its
own patrol areas; investigation paths toward stimuli are allowed full pathing as a
deliberate simplification), player inventory, or RNG intent. AI may read: everything
about itself and its faction blackboard. Violations are bugs, not tuning.

---

## 15. Combat & Damage Resolution

*(This section formalizes the mechanics that the roadmap's Stage 2 introduces —
see [§21](#21-stage-2--combat-vertical-slice--milestone-a) for sequencing. Enemy bodies use the simplified 4-zone schema below;
the player's full 31-slot body is [§16](#16-body-schema--derived-stats).)*

### 15.1 Health & zones

```cpp
struct Zone { int hp, hpMax; std::unordered_map<DamageType, int> armor; bool destroyed; };
struct ZonedHealth { std::array<Zone, 4> zones; }; // Head, Torso, Arms, Legs
```

Death when torso or head reaches 0 (beasts: torso only). `Corpse` component created
on death, carrying the dead entity's parts manifest reference (§13.2) and a
`killDamageType` (drives butchery-quality, §17.4).

Zone destruction side effects (returned in the `ApplyResult` events for UI, and
applied immediately): arm destroyed → drop-weapon flag; leg destroyed → movement
crippled flag; either destroyed zone multiplies harvestable-part condition from that
zone by 0.3 (§13.2 parts manifest).

### 15.2 Damage model

```cpp
// sim/combat.h
struct DamagePacket { DamageType type; int amount; };   // Slash…Toxin per GDD §7.4

int ResolveDamage(const Zone& zone, const ResistTable& resist, DamagePacket packet) {
    int   afterArmor  = std::max(0, packet.amount - zone.ArmorFor(packet.type));
    float resistMult  = 1.0f - resist.PercentFor(packet.type);   // 0..1, data-driven per enemy def
    return static_cast<int>(std::round(afterArmor * resistMult));
}
// Resolution pipeline: zone armor -> resist table -> hp.
// Emits: HitEvent, ZoneDestroyedEvent (on threshold cross), DeathEvent (on kill).
```

Resist tables are data-driven per enemy def (§13.2); armor lives per-zone as shown
in the JSON example.

### 15.3 Attacks & hit chance

```cpp
struct MeleeAttackAction { entt::entity target; std::optional<ZoneId> zone; };

struct HitChanceBreakdown {
    int accuracy, evasion, zonePenalty, aimBonus, flankBonus, lightPenalty;
    int total;   // clamped [5, 95]
};

int ZonePenalty(ZoneId zone) {
    switch (zone) {
        case ZoneId::Head:  return -40;
        case ZoneId::Arms:  return -25;
        case ZoneId::Legs:  return -20;
        case ZoneId::Torso: default: return 0;
    }
}

HitChanceBreakdown ComputeHitChance(const World& w, entt::entity attacker,
                                     entt::entity target, ZoneId zone) {
    HitChanceBreakdown b{};
    b.accuracy    = DerivedStatsOf(w, attacker).accuracy.total;
    b.evasion     = DerivedStatsOf(w, target).evasion.total;
    b.zonePenalty = ZonePenalty(zone);
    b.aimBonus    = HasAimStack(w, attacker) ? 15 : 0;      // AimAction, one stack
    b.total = std::clamp(b.accuracy - b.evasion + b.zonePenalty + b.aimBonus, 5, 95);
    return b;   // full breakdown surfaces in the targeting UI, §12.5 — every term listed (Pillar P5)
}
```

- `AimAction` (+15% accuracy, one stack, consumed on next attack).
- `GuardAction`: flags the defender for **50% flat damage reduction** on the next
  hit taken — a damage-mitigation effect, applied in `ResolveDamage`, *not* part of
  the hit-chance formula above (kept as two separate, individually-legible rules
  rather than one compound one, per Pillar P5).
- `TargetZoneAction`: +1 AP surcharge over the default-zone attack, lets the player
  pick the zone (defaults to torso otherwise).

Doctests: hit-chance formula table (accuracy/evasion/zone/aim combinations against
known expected outputs), zone destruction side effects (§15.1).

### 15.4 Enemy definitions & minimal AI (bootstrap)

Ship 3 test enemies at first light-up: **Militiaman** (`melee_rusher`), **Wolf**
(fast rusher, bite), **Castle Guard** (tanky). `melee_rusher` itself is the
deliberately-dumb bootstrap behavior used only until [§14.4](#144-behaviors--utility-selector-not-a-bt-framework)'s real behaviors land in
Stage 7 — if player visible within radius, A* toward and attack when adjacent, else
idle. Keep it separate from the real behavior set so replacing it later touches only
one enemy def field (`behavior`).

### 15.5 Combat feedback

Floating damage text, hit/miss/blocked flashes, corpse sprites, event log panel
(last 6 lines, expandable), attack preview tooltip with the full hit-chance
breakdown (§15.3) before confirming, death → run-over screen with restart.

---

## 16. Body Schema & Derived Stats

*(Formalizes Stage 3 of the roadmap, [§22](#22-stage-3--body-schema--flesh-simulation); this is the mechanical heart of the game
— GDD §4–§5. Budget generously when implementing.)*

### 16.1 Content & body model

`data/flesh_types.json`: id, rejection rate/day, regen mult, weight mult,
conspicuousness per part, idle-audio tag, trait hooks (`rage_instinct`,
`cold_sluggish`, `no_regen`, `unstable`…).

`data/parts.json` (~90 entries): id, fleshType, slot, statBlock (str/resil/regen
contributions per GDD §4), grantedActions (bite, maul, force_lash…), tier, weight.

```cpp
// sim/body.h
enum class BodySlot { Head, Neck, ShoulderL, ShoulderR, /* ... */ BrainStem, VocalTract }; // 16 external + 15 internal
inline constexpr size_t kSlotCount = /* 31 */;

struct PartInstance {
    PartDefId def;
    float hp, hpMax;
    float condition;    // 0..1, degrades from damage/necrosis
    float rejection;    // 0..100, non-native parts only; see §16.3
    bool  scarred;
    bool  native;        // native parts never accrue rejection
};

struct Body { std::array<PartInstance, kSlotCount> slots; };
```

Player entity swaps `ZonedHealth` (§15.1) for `Body`; zone-hit mapping (head zone →
Head/Eyes/Ears roll, etc.) with an organ-hit table when torso armor is bypassed.

### 16.2 `DerivedStats` and its breakdown

`DeriveStats(const Body&, const ResearchState&) -> DerivedStats` is *the* test
target for this stage: table-driven doctests covering baseline human, wolf-arm
build, degraded parts, destroyed parts. Every field carries its contribution
breakdown so the Body Screen (§16.6) can show *why* a number is what it is —
this is Pillar P5 applied to stats, not just to combat odds.

```cpp
// sim/body.h
struct StatContribution { std::string source; float amount; };   // e.g. {"wolf_arm_l", +2.0}
struct StatBreakdown     { float total; std::vector<StatContribution> contributions; };

struct DerivedStats {
    StatBreakdown strength, resilience, regen, accuracy, evasion,
                  carryCapacity, noisePerStep, conspicuousness;
    float apMax;
    int   fovRadius;
    std::vector<ActionDefId> grantedActions;   // §11.3
};

DerivedStats DeriveStats(const Body& body, const ResearchState& research);
```

Cached on a component, invalidated by a `BodyDirty` tag (§11.2); recomputation is
the single choke point through which grafts, damage, serums, and equipment all
provably propagate to every downstream system.

### 16.3 Time-based part processes

`sim/calendar.h/.cpp` (introduced early here, fully used from Stage 5):
`AdvanceDays(World&, float days)` fires daily ticks.

```cpp
// sim/body.cpp — daily tick per part
void TickPartRejection(PartInstance& part, const FleshTypeDef& flesh,
                        float spleenModifier, float days) {
    if (part.native) return;
    part.rejection = std::min(100.0f,
        part.rejection + flesh.rejectionRatePerDay * spleenModifier * days);
    ApplyRejectionThresholdEffects(part);   // fires at 25/50/75/100 per GDD §5.4
}

void TickPartNecrosis(PartInstance& part, const FleshTypeDef& flesh, float days) {
    if (part.rejection < 100.0f) return;
    part.hp = std::max(0.0f, part.hp - flesh.necrosisDamagePerDay * days);
}

void TickPartRegen(PartInstance& part, const DerivedStats& stats, float days) {
    part.hp = std::min(part.hpMax,
        part.hp + stats.regen.total * part.condition * days);
}
```

Daily tick per part: rejection accrual (flesh type rate × spleen modifier),
rejection threshold effects (25/50/75/100 per GDD §5.4), necrosis damage, natural
regen (regen stat × condition). Doctests: rejection timeline for a wolf arm with/
without spleen quality; necrotic cascade.

### 16.4 Grafting logic (sim only; UI in Stage 5)

```cpp
// sim/body.h
struct GraftPlan { int days; float failPct; std::vector<Requirement> requirements; };

GraftPlan PlanGraft(const Body& body, BodySlot slot, PartDefId part,
                     int atelierTier, const TechniqueSet& techniques);
std::vector<SimEvent> ExecuteGraft(World&, const GraftPlan&, Rng& rngCombat);
// Removal, toughening, purging as sibling operations with the same
// Plan/Execute shape — one pattern for every atelier operation.
```

Doctests: plan numbers match the GDD table; failure applies exactly the documented
penalties (§5.3 in the GDD).

### 16.5 Resonances

`data/resonances.json`: required (slot, fleshType) sets → effect hooks.
`EvaluateResonances(const Body&) -> active set`, feeding `DeriveStats` and granting
actions. Discovery flag stored in meta-progress (Stage 8; local struct until then).

### 16.6 Granted combat actions & the Body Screen UI

Bridge parts → available actions: attack menu is built from equipped weapon +
`grantedActions` of functional parts (bite needs Head jaw part functional, etc.).
Implement `Bite` and `Maul` first as proof; the rest arrive with content in Stage 9.

`ui/body_screen.h/.cpp`: anatomy diagram (two columns: external silhouette grid +
internal organ list), per-slot cell shows condition/rejection color coding; click →
part detail panel (stats, contributions from §16.2's breakdown, active traits);
derived stats sidebar with expandable breakdowns. A debug-key dev command grafts
any part instantly — needed for playtesting long before the Lair exists.

---

## 17. Items, Inventory & Harvesting

*(Formalizes Stage 4 of the roadmap, [§23](#23-stage-4--items-inventory--harvesting) — the loot half of the loop.)*

### 17.1 Item model & content

`data/items.json`: weapons (class, damage packets, AP cost, reach, ammo, flesh
requirements), armor (zone coverage, durability, resist table, fit type), tools
(surgical kit tier, lockpicks, rope, lantern, cloak…), materials, reagents.

```cpp
struct Item     { ItemDefId defId; float durability; float quality; int stack; };
struct Inventory{ std::vector<Item> items; };
struct Equipped { entt::entity weaponMain, weaponOff; std::array<entt::entity,4> armorByZone; std::array<entt::entity,4> quickSlots; };
```

### 17.2 Weight & encumbrance

Carry capacity from `DerivedStats::carryCapacity` (§16.2); encumbrance bands
(normal/strained/overloaded) applying move-cost and noise modifiers per GDD §9.4.
Shown persistently in HUD.

### 17.3 Equipment rules

Equip validation against body: two-handed needs both arms functional; grip quality
gates masterwork; armor on non-human-shaped grafts requires a `custom_fit` item
variant (crafting in Stage 5) else the slot is unarmorable. Durability loss on hits,
breakage events.

### 17.4 Flesh as items & harvest quality

```cpp
struct HarvestedPart { PartDefId partDefId; float condition; float freshness; float weight; };
// carried in inventory like items but with per-day freshness decay (calendar hook, §16.3)
// and butchery-quality stamped from the corpse's killDamageType (§15.1).

float HarvestQuality(float donorCondition, float kitTierMult,
                      float handsFineWork, float butcheryPenalty) {
    return std::clamp(donorCondition * kitTierMult * handsFineWork * butcheryPenalty,
                       0.0f, 1.0f);
}
// butcheryPenalty comes from killDamageType: burn/blunt kills penalize per GDD §5.2;
// clean slash/pierce kills do not.
```

### 17.5 Harvest actions

- `HarvestExternalAction` (3 AP, adjacent corpse, kit required): pick part from
  corpse manifest; quality per §17.4.
- `HarvestOrganAction` (5 AP): requires target in `Dying` state (incapacitated
  actors enter `Dying` for N turns before `Dead`) or ≤2 turns dead for hardy organs.
  This forces the risk-play of live extraction mid-combat.
- "Quick harvest" (1 AP, −40% quality) behind a config flag — GDD risk §18.2,
  decide by playtest.
- Corpse UI: manifest list with predicted quality per part, wanted-part flagging
  (feeds the Stage 7 harvest overlay, §14.3).

### 17.6 Ground items, containers, extraction

Drop/pickup, loot containers (chests, shelves — content from loot tables, rolled at
generation time per §7.6), and the extraction rule: standing on the entry zone
(§7.7) + confirm ⇒ raid ends, inventory becomes the haul.

---

## 18. Determinism, Testing & Performance Budgets

### 18.1 Test matrix (doctest, headless — runs in CI)

| Suite | Covers |
|-------|--------|
| `test_map` | occupancy invariant fuzz (10k random legal moves → full cross-check), blocking queries, door toggling |
| `test_fov` | shadowcast known-pattern fixtures (pillar, corridor, corner peek), explored/visible flags |
| `test_path` | corridor, blocked, corner-cut denial, door costs, determinism (same seed/world → identical path), no-alloc after warmup |
| `test_gen` | 1,000 seeds × archetype: zero connectivity failures, required markers present, doorways never prop-blocked, same seed → identical map hash |
| `test_ai` | perception truth table (cone/light/distance grid), awareness thresholds, flank slot spread, coward reaches edge, stable-order regression |
| `test_turns` | AP accounting, bump semantics table, interruption triggers |
| `test_body` | `DeriveStats` table (baseline/wolf-arm/degraded/destroyed), rejection timeline, grafting outcomes (added in Stage 3, §22) |
| `test_combat` | hit-chance formula table, zone destruction side effects, damage resolution pipeline (added in Stage 2, §21) |

### 18.2 Performance budgets (assert-in-CI where possible)

| Operation | Budget | Expected actual |
|-----------|--------|-----------------|
| Full scene generation (largest archetype) | 50 ms | < 10 ms |
| Player FOV pass (r=12, 80×80) | 0.5 ms | < 0.1 ms |
| Single A* (80×80 worst case) | 0.5 ms | < 0.1 ms |
| Full enemy faction phase, 40 actors | 5 ms | < 1 ms |
| Render frame, 1080p, full visible scene | 3 ms | — |

Budgets are generous by an order of magnitude on purpose: if any is exceeded, the
cause is a *bug* (runaway loop, accidental O(n²)), not a scaling wall — and the CI
assert catches it the week it happens, not in beta.

### 18.3 Debug tooling (build alongside, not after)

- `F1` overlay: tile grid, occupancy entities, blockers, light levels.
- `F2`: AI overlay — vision cones, hearing radii, awareness meters, current path,
  blackboard target lines.
- `F3`: generation overlay — room rects, sockets, corridor spines, seed + regenerate
  button (dev builds regenerate the current floor in place).
- Sim log: every `Apply` appends `(turn, actor, action, apBefore/After, events)` to
  a ring buffer, dumpable on crash — the replay/bug-report backbone.

---

# Part III — Staged Implementation Roadmap

**Sequencing rules** (apply throughout):
- Never start Stage N+1 with Stage N's acceptance criteria unmet — the acceptance
  demos are the schedule's honesty mechanism.
- Tuning pauses are *scheduled* at Milestones A and B; the GDD's open questions
  (§18) each name the stage where they get answered by play, not by argument.
- Content authoring (room templates, enemy defs) can run in parallel with code from
  Stage 6 onward — the JSON pipelines exist precisely so this parallelizes.
- Each stage below references the Part II sections that define *how* its systems
  work; this roadmap only sequences *when* they get built and states acceptance.

---

## 19. Stage 0 — Engine Foundations

**Goal:** the engine layer can render sprites and text, read mapped input, and manage
a camera — everything the first playable grid needs. No game rules yet.

### Steps

**19.0 — Scaffold hardening (fix what the generated scaffold got wrong)**
- `Resources` (`resources.h`): copy ctor/assignment are `= default` while the class
  owns raw `SDL_Texture*` and frees them in the destructor — any copy double-frees.
  Delete copy *and* move ops; the cache is passed by reference only.
- `Application::Run` (`application.cpp`): renderer is created without vsync, so the
  frame loop spins uncapped (100% of a core, GPU at max). Call
  `SDL_SetRenderVSync(renderer, 1)` after creation; keep the `maxDeltaSeconds` clamp.
- Deliberately **kept as-is**: manual SDL teardown in `Run`'s error paths (RAII
  wrappers would add three headers to save four lines), `SDL_RenderDebugText` for
  debug overlays, and the current file layout — it already matches the target tree.

**19.1 — Build hygiene**
- Add `tests/` target with doctest (FetchContent, `fleshgolem_USE_SYSTEM_DOCTEST` option matching the existing pattern). Wire `ctest`.
- Add `nlohmann_json` dependency the same way.
- Add `-Wall -Wextra -Wpedantic` to the game target (not to fetched deps).
- Files: `CMakeLists.txt`, `tests/CMakeLists.txt`, `tests/test_smoke.cpp`.

**19.2 — RNG**
- `engine/rng.h`: PCG32 struct (seed, next_u32, range(int lo, int hi), chance(float p), pick(span)) — full code in [§2.3](#23-determinism-rules-bind-everything-below). Doctest: same seed ⇒ same sequence.

**19.3 — Input mapping**
- `engine/input.h/.cpp`: consumes `SDL_Event`s, exposes logical actions
  (`MoveN/NE/E/…`, `Confirm`, `Cancel`, `EndTurn`, `ToggleBodyScreen`, `Quick1..4`, mouse pos/click/wheel).
- Edge detection (`Pressed` vs `Held`), rebind table loaded from `data/bindings.json` (defaults hardcoded; see the full binding table in [§12.2](#122-bindings-defaults)).
- `Application::Run` forwards events to game as today; `Game` owns an `Input` instance it feeds events into, then reads once per frame.

**19.4 — Text rendering**
- `engine/text.h/.cpp`: init/quit `TTF`, load font(s) from `assets/fonts/`, draw string at (x, y, color, size-class {small, body, heading}). Cache per (font,size) via `TTF_Text` objects or a glyph atlas texture — measure first, optimize only if slow.
- Replace nothing yet; `SDL_RenderDebugText` stays available for debug overlays.

**19.5 — Sprite atlas & draw helpers**
- `engine/atlas.h/.cpp`: load a sheet PNG + JSON manifest (`{"wolf_idle": {"x":0,"y":0,"w":16,"h":16}}`), lookup by name → `SDL_FRect` source. `Atlas::MakePlaceholder` (procedural flat-color tiles) already exists; this step adds the real PNG+manifest loader alongside it.
- `engine/draw.h/.cpp`: promote corebreach's anonymous helpers (FillRect/StrokeRect/Line/Text) into the engine, add `Sprite(renderer, atlas, name, dst, tint)`.
- Placeholder art: `assets/sprites/dawnlike/` is already imported and grid-sliced into per-sheet manifests (`tools/assets/generate_atlas_manifests.py`) — see `assets/sprites/dawnlike/SOURCE.md`. Wiring it in means writing the loader above and mapping game sprite names to DawnLike's positional `<Sheet>_<row>_<col>` names (or a curated semantic manifest layered on top).

**19.6 — Camera**
- `engine/camera.h/.cpp`: `worldToScreen`/`screenToWorld` (tile size constant), pan (edge/keys/middle-drag), zoom steps ×1/×2/×3, clamp to map bounds, smooth follow target.

**Acceptance:** demo scene (temporary code in `Game`) renders a 40×40 checkerboard of
atlas sprites with text labels, camera pans/zooms, input actions log to console.
Tests green.

---

## 20. Stage 1 — Grid World & Turn Loop

**Goal:** a controllable player entity on a real tilemap with FOV, pathfinding, and a
working turn structure. Still no combat.
**Core systems used:** [§5 Scene Representation](#5-scene-representation), [§9 Field of View](#9-field-of-view), [§10 Grid Movement & Pathfinding](#10-grid-movement--pathfinding).

### Steps

**20.1 — Map**
- `sim/map.h/.cpp`: `Map` per [§5.2](#52-the-map-struct) (`Tile` struct + occupancy arrays).
- Terrain defs data-driven (`data/terrain.json`): move cost, sprite, noise material.
- Hardcode one authored test map (ASCII in a `.txt`, loader parses it) — this map is the test fixture for stages 1–4.
- Implement the occupancy invariant functions (`PlaceActor`/`RemoveActor`, [§5.3](#53-occupancy-index-maintenance--the-one-invariant-that-must-never-break)) and blocking queries ([§5.4](#54-composite-blocking-queries)) now — everything downstream depends on them.

**20.2 — World & core components**
- `sim/world.h`: `World { entt::registry reg; Map map; Rng rngGen, rngCombat, rngAi; TurnState turns; EventLog log; const ContentRegistry* content; }`.
- Components (in `components.h`): `GridPos {ivec2}`, `Renderable {spriteId, layer}`, `Name`, `PlayerTag`, `BlocksTile`, `Facing`.

**20.3 — FOV & pathfinding**
- Symmetric shadowcasting FOV per [§9](#9-field-of-view) (`ComputeFov(map, origin, radius) -> visited set`); store per-actor `Visibility` component for the player, plain radius for NPCs until Stage 7.
- A* per [§10.2](#102-a) (8-dir, diagonal cost 1.5, respects blocksMove + closed doors). Doctests: corridor path, blocked path, diagonal corner-cut forbidden.
- Player memory: `Explored` bitset on the map — unexplored is black, explored-not-visible is dimmed.

**20.4 — Actions & the turn machine**
- `sim/actions.h`: `Action` variant + `ApplyResult` per [§1 principle 3](#1-architecture-principles).
- `sim/turns.h/.cpp`: phase machine `PlayerPhase → FactionPhase(each) → UpkeepPhase → PlayerPhase`. `Actor { float apMax, ap; int initiative; FactionId faction; }`. Upkeep = per-turn statuses later.
- `Apply()` is the *only* mutation entry point for gameplay.

**20.5 — Raid state & rendering**
- `game/states/`: introduce `AppState` interface (Enter/Exit/HandleInput/Update/Render) and a state stack owned by `Game`. States now: `RaidState` (the demo), later MainMenu/Lair/WorldMap.
- `render/raid_renderer.cpp`: layers per [§8](#8-efficient-scene-rendering) — terrain, items, actors, effects, fog. Movement tween (sim teleports; render interpolates over ~100 ms).
- Click-to-path: LMB on visible tile previews A* path with AP cost per step ([§10.3](#103-path-preview-ui-contract)); confirm executes steps until AP exhausted or interrupted by an event.

**Acceptance:** move around the fixture map with keyboard + click-path, doors open,
FOV/fog correct, AP pips deplete and reset on End Turn, a dummy NPC with 2 AP wanders
randomly in its phase. All sim tests pass headless.

---

## 21. Stage 2 — Combat Vertical Slice ★ Milestone A

**Goal:** the first *game*: kill and be killed on the fixture map, with zones, limb
targeting, and damage types. Enemy bodies here use the simplified 4-zone schema
(head/torso/arms/legs); the player's full 31-slot body comes in Stage 3.
**Core systems used:** [§15 Combat & Damage Resolution](#15-combat--damage-resolution), [§13 Enemies](#13-enemies).

### Steps

**21.1 — Health & zones**
- Components: `ZonedHealth` per [§15.1](#151-health--zones). Death when torso or head reaches 0 (beasts: torso only).
- `Corpse` component created on death, carrying the dead entity's parts manifest reference and a `killDamageType` (for butchery-quality later, [§17.4](#174-flesh-as-items--harvest-quality)).

**21.2 — Damage model**
- `sim/combat.h/.cpp`: `DamagePacket` + `ResolveDamage` per [§15.2](#152-damage-model); events emitted (`HitEvent`, `ZoneDestroyedEvent`, `DeathEvent`).
- Damage types enum per GDD §7.4 (Slash…Toxin). Resist tables data-driven per enemy def.

**21.3 — Attacks & hit chance**
- `MeleeAttackAction { target; optional<ZoneId> zone; }`. Hit chance formula and `HitChanceBreakdown` struct: full code in [§15.3](#153-attacks--hit-chance).
- `AimAction` (+15%, one stack), `GuardAction` (50% reduction flag), `TargetZoneAction` (+1 AP surcharge), zone penalties: head −40, arms −25, legs −20, torso 0.
- Doctests: hit-chance formula table, zone destruction side effects (arm→drop weapon flag, leg→movement crippled flag).

**21.4 — Enemy definitions & spawning (minimal)**
- `data/enemies.json`: schema per [§13.2](#132-definitions-dataenemiesjson) — id, name, sprite, faction, ap, zones (hp/armor/resists), melee profile (damage, type, accuracy), simple behavior tag (`melee_rusher` for now), parts manifest (ids only — inert until Stage 4).
- `sim/gen/spawner.cpp` (minimal): spawn enemy by id at tile.
- Ship 3 test enemies: Militiaman (rusher), Wolf (fast rusher, bite), Castle Guard (tanky).

**21.5 — Minimal combat AI**
- `melee_rusher` per [§15.4](#154-enemy-definitions--minimal-ai-bootstrap): if player visible within radius → A* toward, attack when adjacent; else idle. (Real AI in Stage 7, [§14](#14-enemy-ai) — keep this deliberately dumb and separate.)

**21.6 — Combat feedback**
- Floating damage text, hit/miss/blocked flashes, corpse sprites, event log panel (last 6 lines, expandable), attack preview tooltip with the full hit-chance breakdown before confirming ([§15.3](#153-attacks--hit-chance), [§12.5](#125-targeting-context)), death → run-over screen with restart.

**Acceptance (Milestone A):** a stranger can play "enter room, fight 3 enemy types,
target limbs, die or clear it" for 10 minutes and correctly explain why each attack
hit or missed. This build decides whether combat *feels* right — stop and tune here
before proceeding.

---

## 22. Stage 3 — Body Schema & Flesh Simulation

**Goal:** the player's real body: 16 external + 15 internal slots, parts with
condition/rejection, derived stats, resonances. Sim + tests first, then the Body
Screen UI. This stage is the heart of the game — budget generously.
**Core systems used:** [§16 Body Schema & Derived Stats](#16-body-schema--derived-stats) (read this whole section before starting).

### Steps

**22.1 — Content: flesh types & parts**
- `data/flesh_types.json` and `data/parts.json` (~90 entries) per [§16.1](#161-content--body-model).
- Loader + registry with validation pass (unknown ids, slot mismatches → hard startup error listing all problems).

**22.2 — Body model**
- `sim/body.h/.cpp`: `Body`/`PartInstance` per [§16.1](#161-content--body-model).
- `DeriveStats(const Body&, const ResearchState&) -> DerivedStats` per [§16.2](#162-derivedstats-and-its-breakdown) — every formula from GDD §4.4, each returning a breakdown vector (`{source, contribution}`) for tooltips. This function is *the* test target: table-driven doctests covering baseline human, wolf-arm build, degraded parts, destroyed parts.
- Player entity swaps `ZonedHealth` for `Body`; zone-hit mapping (head zone → Head/Eyes/Ears roll, etc.) with organ-hit table when torso armor is bypassed.

**22.3 — Time-based part processes**
- `sim/calendar.h/.cpp` (introduced early, fully used in Stage 5): `AdvanceDays(World&, float days)` fires daily ticks.
- Daily tick per part: rejection accrual, threshold effects, necrosis damage, natural regen — full formulas and code in [§16.3](#163-time-based-part-processes).
- Doctests: rejection timeline for a wolf arm with/without spleen quality; necrotic cascade.

**22.4 — Grafting logic (sim only; UI in Stage 5)**
- `sim/body.cpp`: `PlanGraft`/`ExecuteGraft` per [§16.4](#164-grafting-logic-sim-only-ui-in-stage-5). Removal, toughening, purging as sibling operations.
- Doctests: plan numbers match the GDD table; failure applies exactly the documented penalties.

**22.5 — Resonances**
- `data/resonances.json`: required (slot, fleshType) sets → effect hooks. `EvaluateResonances(Body) -> active set` per [§16.5](#165-resonances), feeding DeriveStats and granting actions. Discovery flag stored in meta-progress (Stage 8; local struct until then).

**22.6 — Granted combat actions**
- Bridge parts → available actions per [§16.6](#166-granted-combat-actions--the-body-screen-ui): attack menu is built from equipped weapon + `grantedActions` of functional parts (bite needs Head jaw part functional, etc.). Implement Bite and Maul now as proof; the rest with content in Stage 9.

**22.7 — Body Screen UI**
- `ui/body_screen.h/.cpp` per [§16.6](#166-granted-combat-actions--the-body-screen-ui): anatomy diagram (two columns: external silhouette grid + internal organ list), per-slot cell shows condition/rejection color coding; click → part detail panel (stats, contributions, active traits); derived stats sidebar with expandable breakdowns.
- Dev command (debug key): graft any part instantly — needed for playtesting long before the Lair exists.

**Acceptance:** via debug grafting, assemble the wolf-arm predator build; observe
changed AP/damage/carry in the Body Screen with correct breakdowns; watch rejection
climb over debug-advanced days and hit each documented threshold. Sim test suite
covers DeriveStats, rejection, grafting outcomes.

---

## 23. Stage 4 — Items, Inventory & Harvesting

**Goal:** the loot half of the loop: items with weight/durability, equipment
interacting with the body, and the signature field-harvest mechanic.
**Core systems used:** [§17 Items, Inventory & Harvesting](#17-items-inventory--harvesting).

### Steps

**23.1 — Item model & content**
- `data/items.json` and components (`Item`, `Inventory`, `Equipped`) per [§17.1](#171-item-model--content).

**23.2 — Weight & encumbrance**
- Carry capacity from DerivedStats ([§16.2](#162-derivedstats-and-its-breakdown)); encumbrance bands (normal/strained/overloaded) applying move-cost and noise modifiers per GDD §9.4. Shown persistently in HUD.

**23.3 — Equipment rules**
- Equip validation against body per [§17.3](#173-equipment-rules): two-handed needs both arms functional; grip quality gates masterwork; armor on non-human-shaped grafts requires `custom_fit` item variant (crafting in Stage 5) else slot unarmorable. Durability loss on hits, breakage events.

**23.4 — Flesh as items**
- `HarvestedPart` and `HarvestQuality()` per [§17.4](#174-flesh-as-items--harvest-quality) — carried in inventory like items but with per-day freshness decay (calendar hook) and butchery-quality stamped from `killDamageType` (burn/blunt penalties per GDD §5.2).

**23.5 — Harvest actions**
- `HarvestExternalAction` (3 AP, adjacent corpse, kit required) and `HarvestOrganAction` (5 AP) per [§17.5](#175-harvest-actions): requires target in `Dying` state (new: incapacitated actors enter Dying for N turns before Dead) or ≤2 turns dead for hardy organs. This forces the risk-play in live combat.
- "Quick harvest" (1 AP, −40% quality) behind a config flag — GDD risk §18.2, decide by playtest.
- Corpse UI: manifest list with predicted quality per part, wanted-part flagging (feeds the Stage 7 harvest overlay).

**23.6 — Ground items, containers, extraction**
- Drop/pickup, loot containers (chests, shelves — content from loot tables), and the extraction rule per [§17.6](#176-ground-items-containers-extraction): standing on the entry zone + confirm ⇒ raid ends, inventory becomes the haul.

**Acceptance:** full micro-loop on the fixture map: fight → some kills ruin parts,
one live organ extraction under pressure → loot a chest → walk out overloaded →
"haul summary" debug screen. Weight, durability, freshness all observable.

---

## 24. Stage 5 — The Lair & the Calendar ★ Milestone B

**Goal:** the second half of the game: a navigable lair where every GDD station
works, driven by a real calendar. After this stage the core loop is closed.

### Steps

**24.1 — Lair state & map**
- `LairState` (app state): hand-authored lair map (same map/render tech as raids, [§5](#5-scene-representation)/[§8](#8-efficient-scene-rendering), no turn machine — free realtime movement, interaction prompts at stations).
- `LairStorage`: material/flesh/fluid stores separate from carried inventory; haul deposit flow on return.

**24.2 — Calendar as the master clock**
- Promote `calendar.h` to the meta driver: every lair activity and travel costs days; `AdvanceDays` fires: part ticks ([§16.3](#163-time-based-part-processes)), storage freshness (cold storage multiplier per tier), brew/craft/research job completion, heat decay, escalation steps (counter only until Stage 8).
- Activity queue UI: starting a 3-day graft shows what else completes during it. Always confirmable (Pillar P5: show all consequences before committing time).

**24.3 — Flesh Atelier (station 1)**
- Graft UI on top of Stage 3 sim ([§16.4](#164-grafting-logic-sim-only-ui-in-stage-5)): pick slot → pick stored part → GraftPlan panel (days, fail %, ichor cost, requirements) → confirm → days advance → result. Removal, toughening, purging flows. Atelier tier gates cross-type/internal per GDD §12.

**24.4 — Cold Storage (station 2)**
- Capacity slots by tier; per-part decay multiplier (feeds [§17.4](#174-flesh-as-items--harvest-quality) freshness); T3 stasis flag for one part. Simple list UI with freshness bars.

**24.5 — Alchemical Vat (station 3)**
- `data/fluids.json` + `data/recipes.json`; brew job = recipe + reagents + days; potency from reagent freshness × vat tier. Fluid items usable: in-raid (Consume action — wire Rage Serum, Stone Blood, Iron Salt now) and in-lair (Binding Ichor applies to a part; Quickening pre-dose flag on next graft).
- Blood-saturation rule (max 2 active serums) as a `SerumState` component with upkeep-phase duration ticking.

**24.6 — Forge & Workbench (station 4)**
- Craft/repair from `recipes.json` (weapons/armor/tools/ammo/custom-fit variants); quality cap by tier; repair costs materials + fractions of a day.

**24.7 — Rest Chamber & healing**
- Rest N days → HP/condition recovery per formulas ([§16.3](#163-time-based-part-processes) regen tick); wound/infection treatment; serum testing (consume safely, see effect description unlocked).

**24.8 — Lair upgrades**
- `data/lair_upgrades.json`: per-room 3-tier tracks, material+coin costs, build days. Room tier stored in `LairState`, gates all the above.

**24.9 — Loop glue (temporary world map)**
- Placeholder target-select screen: fixture raid map at 3 difficulty presets, travel cost in days. Real world map is Stage 8.

**Acceptance (Milestone B):** the full loop plays end-to-end without debug commands:
raid → haul → deposit → brew Ichor → graft a harvested wolf arm (days pass, rejection
managed) → forge a spear → raid again *as a measurably different creature*. This is
the "is the game good?" milestone — expect a tuning pause here.

---

## 25. Stage 6 — Procedural Raid Generation

**Goal:** replace the fixture map with generated instances of the eight location
archetypes.
**Core systems used:** [§7 Efficient Scene Generation](#7-efficient-scene-generation) (read this whole section before starting — it is
the complete design, this stage is mostly "implement §7 against real content").

### Steps

**25.1 — Room template format & editor-lite**
- `data/rooms/*.json`: format per [§7.2](#72-room-templates-authored-content) — ASCII grid + legend (terrain, door sockets N/S/E/W, spawn markers by class, loot markers by table, trap markers), tags (entry, prize, boss, corridor, chapel…).
- In-game debug viewer: render any template standalone; hot-reload on file change (dev builds) — template authoring is a content bottleneck, make it pleasant early.

**25.2 — Graph assembly**
- `sim/gen/roomgraph.cpp`: per-archetype grammar in `data/locations/*.json` ([§7.3](#73-floor-plan-selection-grammar)). Algorithm per [§7.4](#74-placement--socket-matching-on-a-canvas)–[§7.5](#75-carving--validation): pick rooms → lay out on a canvas via door-socket matching → carve stairs between floors → validate full connectivity (flood fill) → retry on failure (bounded attempts, seeded).
- Doctest: 1,000 seeds × each archetype ⇒ zero connectivity failures, entry & prize always present.

**25.3 — Population**
- `spawner.cpp` full version per [§7.6](#76-decoration--population): spawn tables per archetype scaled by difficulty inputs (heat, escalation week, prior-raid fortification count); patrol route extraction (waypoints from room graph); loot tables per marker class; opportunity rolls (0–2 per GDD §10.2 — caged beast and cache first, captive/inquisitor with Stage 8 hooks).

**25.4 — Location signature mechanics**
- Per-archetype special rules, implemented against the `LocationRules` interface defined in [§7.8](#78-location-signature-rules-hook): gatehouse portcullis, monastery chant aura, warren darkness + tunnel width, village witness-flee. Castle interior multi-faction and tower/lair boss floors land in Stages 7/9.

**25.5 — Two archetypes shipped now**
- Author full template pools for **Village** and **Beast Warren** (~15 each) to prove the pipeline breadth (humans+alarm vs beasts+tunnels). Remaining six archetypes are Stage 9 content work.

**Acceptance:** "New raid → Village or Warren → seed shown" generates varied,
connected, populated maps; same seed reproduces exactly; both archetypes feel
distinct with their signature rules active.

---

## 26. Stage 7 — AI, Stealth & Alarms ★ Milestone C

**Goal:** enemies worth sneaking past: perception, the two-stage detection model,
alarm states, and group behavior.
**Core systems used:** [§14 Enemy AI](#14-enemy-ai) (read this whole section before starting).

### Steps

**26.1 — Perception**
- `Perception { visionRange, fovDegrees, hearingRadius }` per enemy def; vision cone check (facing-based) × light level × player conspicuousness multiplier; hearing = accumulated noise events (movement by surface, combat, thrown objects) vs radius. Full mechanics in [§14.2](#142-perception-update).
- Noise events become first-class `SimEvent`s routed into stealth (`stealth.h/.cpp`).

**26.2 — Detection meter & states**
- Per-enemy awareness meter per [§14.3](#143-awareness-states): rises in cone/on noise, decays out of stimulus. Thresholds: `Suspicious` (move to investigate last stimulus point) → `Alerted` (combat + shout: nearby allies gain awareness + may trigger location alarm).
- First-strike rule: attack from `Unaware` target state = 0 AP guaranteed hit.
- UI: per-enemy awareness pips, player visibility/noise indicator in HUD, harvest overlay toggle (wanted-part tinting, from Stage 4 flags).

**26.3 — Behavior trees (lightweight)**
- Replace `melee_rusher` with the composable behavior system of [§14.4](#144-behaviors--utility-selector-not-a-bt-framework) (hand-rolled, keep under ~500 lines total): archetypes `guard_patrol`, `guard_post`, `pack_hunter` (flank via ally-position bias, [§14.5](#145-pack-flanking-the-one-nontrivial-group-maneuver)), `coward` (flee to alarm point), `zealot` (frenzy under chant), `archer` (kite, min-range), `formation` (hold near sergeant; break on sergeant death), `boss_scripted` (per-boss hardcoded phases, Stage 9).
- Faction service: shared alert level, corpse-found reactions (evidence rule: found corpse ⇒ +alarm stage; *harvested* corpse ⇒ straight to Alerted). Faction blackboard structure in [§14.6](#146-ai-pathfinding-economics--the-faction-blackboard).

**26.4 — Alarm state machines per location**
- Wire Stage 6's `LocationRules` ([§7.8](#78-location-signature-rules-hook)) to detection: village musters militia after 10 turns, gatehouse drops portcullis and reroutes extraction, monastery chant buff activates, camp has none (per GDD).
- Body dragging (1 AP/tile) and hiding (containers/dark tiles reduce find chance).

**26.5 — Beast senses & panic**
- Dogs/wolves: smell channel (radius, ×2 vs undead grafts, [§14.2](#142-perception-update) item 3), fear response to fire and to bear-part players (conspicuousness interactions from GDD §4.5).

**Acceptance (Milestone C):** a full-stealth village raid is possible for a low-
conspicuousness build (enter, live-harvest one target unseen, extract, zero alarm);
the same attempt with a chimera build fails believably. Guards investigate sounds,
find corpses, escalate; packs flank in the warren. *The three pillars of play —
fight, sneak, harvest — all read as intended from here.*

---

## 27. Stage 8 — Meta Layer

**Goal:** world map, Heat, escalation clock, Grimoire research, black market, and
real save/load. The campaign becomes a campaign.

### Steps

**27.1 — World map state**
- `WorldMapState`: region map (static image + node overlay), location nodes with tier/lock state, travel = days, current date + escalation step display.

**27.2 — Heat**
- `sim/heat.h/.cpp`: two tracks (crown/church) per GDD — *behind one interface* so collapsing to one track (GDD risk §18.5) is a data change:

  ```cpp
  class HeatModel {
  public:
      virtual ~HeatModel() = default;
      virtual void AddWitnessedRaid(FactionId track, int severity) = 0;
      virtual void AddEscapedWitness(FactionId track) = 0;
      virtual void AddEvidenceLeft(FactionId track, int amount) = 0;
      virtual void Decay(float days) = 0;
      virtual int  Level(FactionId track) const = 0;
  };
  class DualTrackHeat   : public HeatModel { /* crown/church tracked separately */ };
  class SingleTrackHeat : public HeatModel { /* fallback per GDD risk §18.5 */ };
  ```

  Sources: witnessed raids, escaped witnesses (AI `coward` reaching map edge now
  reports, [§14.4](#144-behaviors--utility-selector-not-a-bt-framework)), evidence left. Effects: patrol density input to spawner, village
  trade lockout, lair-discovery risk roll, inquisitor spawn weighting. Sinks: time,
  bribes (coin at black market), inquisitor kills.

**27.3 — Escalation clock**
- Weekly steps (visible on map): tier unlocks, enemy mix upgrades, inquisitor activation. All step effects in `data/escalation.json`.

**27.4 — Grimoire & research**
- `sim/research.h/.cpp` + `data/research.json` (~40 nodes): tracks (grafting technique, recipes, acclimation, resonance analysis); jobs = days + consumed specimens; parallel-slot count by room tier. Research UI as a simple tiered list (no graph viz needed for v1).
- Meta-persistence: resonance discoveries + bestiary anatomy knowledge survive run end (GDD §14) — stored in a separate `profile.json`.

**27.5 — Trophy wall & bestiary**
- Kill/harvest counters per flesh type; threshold unlocks (advanced insight = research discount + parts manifest visibility pre-kill, resolving GDD open question §18.6 in the "unlock" direction).

**27.6 — Save/load**
- `save/save.cpp`: full serialization — registry snapshot (EnTT snapshot API), map, calendar, lair, heat, research, rng streams, content-version stamp with migration hook.

  ```cpp
  // save/save.h
  struct SaveHeader { uint32_t magic; uint32_t contentVersion; uint64_t worldHash; };

  bool SaveGame(const World&, const std::filesystem::path&);
  std::optional<World> LoadGame(const std::filesystem::path&, const ContentRegistry&);
  // Migration hook: if header.contentVersion < kCurrentVersion, run
  // MigrateSave(json&, fromVersion) chain before deserializing — one function per
  // version bump, applied in sequence.
  ```

- Save at lair (free) + save-on-exit in raid (delete-on-load). Round-trip doctest: save → load → world hash identical.

**27.7 — Events**
- Lair discovery raid (defense mission on the lair map, or the cut-list flat penalty if schedule demands), inquisitor roaming injection into raids, black-market contact (unlocked via captive-rescue opportunity).

**Acceptance:** a 5+ hour campaign file: heat visibly changes raid difficulty and
options, escalation forces forward motion, research gates open mid-run powers,
save/load is transparent. Run end → new run keeps grimoire knowledge.

---

## 28. Stage 9 — Content Fill & Balancing

**Goal:** everything the GDD scope table lists, in data. Code changes should be rare
and small here — if content work forces code changes, the earlier stages leaked.

### Steps

**28.1 — Remaining six location archetypes** — template pools + signature rules + bosses: Bandit Camp, Monastery Crypt (revenants, ward traps), Gatehouse, Castle Interior (multi-faction servants/knights/Lord duel), Mage Tower (arcane traps, shifted-floor gimmick, Vessig phases), Sunken Lair (flood/Lungs rules, The Unfinished One — the harvest-you-back grapple). Bosses use `boss_scripted` per [§14.4](#144-behaviors--utility-selector-not-a-bt-framework).
**28.2 — Full rosters** — all 24 enemies with parts manifests ([§13.2](#132-definitions-dataenemiesjson)); all ~90 parts ([§16.1](#161-content--body-model)); granted actions completed (force lash, twist strike, throw voice…); all 12 resonances ([§16.5](#165-resonances)); 14 fluids; ~55 items; arcane branch (mage flesh + conductant economy).
**28.3 — The broken state & scarring** — full GDD §14 flow with its dedicated UI moment.
**28.4 — Balancing pass** — spreadsheet-exported simulations for: ichor economy per raid cycle (GDD risk §18.1), TTK curves by tier, carry-weight pressure, escalation vs progression race. Add a headless autoplayer (random-but-legal actions, using `Legal()` from [§12.3](#123-the-turn-input-loop-how-input-becomes-sim)) for soak testing: 1,000 generated raids, zero crashes/softlocks.
**28.5 — Tutorialization** — contextual first-time hints (first corpse → harvest prompt; first rejection fever → explanation), no separate tutorial level.

**Acceptance:** GDD §17 table fully checked off; a complete campaign is winnable and
loseable; soak tests clean.

---

## 29. Stage 10 — Polish, Audio, Release

**29.1 — Audio system** — `engine/audio.h/.cpp` on SDL3 audio streams: SFX events mapped from `SimEvent`s (§1 principle 3), ambient beds per location, alarm-state soundscapes, the per-flesh-type idle layers and the graft sound (GDD §16), lair theme with conspicuousness-driven degradation (stem crossfade).
**29.2 — Visual polish** — final sprite pass, lighting/darkness rendering ([§9](#9-field-of-view) light rules), hit effects, screen shake budget (subtle), UI skin pass (surgical field-notes aesthetic per GDD §15).
**29.3 — UX hardening** — full keyboard-only audit ([§12](#12-player-control)), rebinding UI, colorblind-safe status palette, text scaling, `strings.json` sweep for localization readiness.
**29.4 — Performance & stability** — profile against the budgets in [§18.2](#182-performance-budgets-assert-in-ci-where-possible) (target: 144 fps render, <5 ms worst sim apply on generated maps), memory audit of registries, crash reporter (minidump + log).
**29.5 — Release engineering** — Windows cross-build or native CI runner, itch/Steam depot layout, settings file (window/vsync/volume), version stamping, demo build flag (2 archetypes, 1 week clock cap).

---

## 30. Milestone Summary

| Milestone | After stage | Proves |
|-----------|-------------|--------|
| **A — Combat slice** | 2 | Fighting on a grid with zones/limb-targeting is fun in isolation |
| **B — Closed loop** | 5 | Raid→harvest→lair→graft→raid loop is compelling; body-as-build fantasy lands |
| **C — Full raid experience** | 7 | Stealth/fight/harvest triangle + procedural variety hold up |
| **1.0** | 10 | Full campaign, 8 locations, complete content scope |

**Sequencing rules:**
- Never start Stage N+1 with Stage N's acceptance criteria unmet — the acceptance
  demos are the schedule's honesty mechanism.
- Tuning pauses are *scheduled* at A and B; the GDD's open questions (§18) each name
  the stage where they get answered by play, not by argument.
- Content authoring (room templates, enemy defs) can run in parallel with code from
  Stage 6 onward — the JSON pipelines exist precisely so this parallelizes.

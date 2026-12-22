# FLESHGOLEM: ANATHEMA — Technical Design: Scene, Movement, Player, Enemies & AI

> **Superseded — do not build from this.** Written for GDD v0.1 and kept for history.
> Use [`TECHNICAL_MASTER_PLAN.md`](TECHNICAL_MASTER_PLAN.md) and [`GDD.md`](GDD.md).

**Companion to:** `docs/GDD.md`, `docs/IMPLEMENTATION_PLAN.md` (covers Stages 1, 2, 6, 7 at code level)
**Scope:** scene representation & efficient generation, grid movement, the player entity,
player control, obstacles (walls, boxes, doors), enemy entities, and enemy AI.
**Codebase assumptions:** C++20, SDL3, EnTT 3.16, glm. Engine/game split per the plan:
everything here except rendering lives in `src/game/sim/` and never includes SDL.

---

## Table of Contents

1. [Conventions & Coordinate Systems](#1-conventions--coordinate-systems)
2. [Scene Representation](#2-scene-representation)
3. [Obstacles: Walls, Boxes, Doors](#3-obstacles-walls-boxes-doors)
4. [Efficient Scene Generation](#4-efficient-scene-generation)
5. [Efficient Scene Rendering](#5-efficient-scene-rendering)
6. [Field of View](#6-field-of-view)
7. [Grid Movement & Pathfinding](#7-grid-movement--pathfinding)
8. [The Player](#8-the-player)
9. [Player Control](#9-player-control)
10. [Enemies](#10-enemies)
11. [Enemy AI](#11-enemy-ai)
12. [Determinism, Testing & Performance Budgets](#12-determinism-testing--performance-budgets)

---

## 1. Conventions & Coordinate Systems

### 1.1 Units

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

### 1.2 Sizing reality check

Generated raid maps are **40×40 to 80×80 tiles per floor** (GDD locations, 2–3 floors).
That is at most 6,400 tiles and **< 40 actors** per floor. Every design decision below
should be read against that scale: we optimize for *predictability and simplicity*,
not for millions of cells. Flat arrays and per-agent A* are entirely sufficient;
anything fancier (chunking, flow fields, nav meshes) is unjustified complexity.

### 1.3 Determinism rules (bind everything below)

- All sim randomness from seeded PCG32 streams on `World` (`rngGen`, `rngCombat`, `rngAi`).
- Iteration over actors always in a **stable order** (see §11.7) — never raw
  `registry.view` order, which EnTT does not guarantee across mutations.
- No floats in *rules decisions* where avoidable: AP is `float` but only ever sums
  multiples of 0.25; positions are ints; hit chances are int percent.

---

## 2. Scene Representation

### 2.1 Two-layer model: **tiles** for the static world, **entities** for everything else

The single most important structural decision:

- **Tile layer** (dense array): terrain, walls, and anything that never moves and is
  per-cell unique — floor material, wall segments, static light, explored/visible flags.
- **Entity layer** (EnTT): the player, enemies, corpses, items on the ground, **boxes,
  barrels, furniture, doors** — anything that can move, be destroyed, be opened, be
  picked up, or carry per-instance state.

Rule of thumb: *if it can ever change independently of its neighbors, it's an entity.*
Walls are tiles (they change rarely and only "exist/destroyed"); boxes are entities
(HP, loot, pushability).

### 2.2 The `Map` struct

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

### 2.3 Occupancy index maintenance — the one invariant that must never break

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

### 2.4 Composite blocking queries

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

### 2.5 Multi-floor

Each floor is an independent `Map` + its own entity population. Only one floor is
*active* (simulated) at a time; stair transit serializes nothing — inactive floors'
entities simply don't get turns (frozen world, Quasimorph-style). `World` holds
`std::vector<Floor>` and an `activeFloor` index. Cross-floor sound/alarm is handled
at the location-rules level (a raised alarm sets faction alertness on all floors),
not by simulating inactive floors.

---

## 3. Obstacles: Walls, Boxes, Doors

### 3.1 Walls (tile-based)

- A wall is a tile whose terrain sets `kBlocksMove | kBlocksSight`.
- Wall *variants* (which sprite: corner, T-junction, horizontal run) are **not stored**
  — the renderer computes a 4-bit neighbor mask (`N|E|S|W` walls present) per visible
  wall tile each frame and picks from a 16-entry sprite table. 80×80 worst case is
  trivial, and generation code stays free of cosmetic concerns.
- Destructible walls (rare; alchemical bomb): swap terrain to `rubble` (move cost
  2.0, no sight block), emit a big noise event. Terrain swap is legal at runtime; FOV
  and paths recompute naturally since nothing caches terrain across turns (§7.6).

### 3.2 Boxes, crates, barrels, furniture (entity-based)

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

\* “Cover” in v1 is deliberately shallow: attacking a target adjacent-behind a
`BlocksMove && !BlocksSight` prop from the far side gives the defender +15 evasion.
One rule, no cover system. (GDD has no overwatch/cover core; this is flavor.)

**Push rules** (`PushAction`, 1 AP): pusher must have Str ≥ prop weight threshold
(derived stat); target tile must be free (`!BlocksMove`); the prop moves 1 tile in
the push direction, emits noise (weight-scaled). Pushing into an enemy is not
allowed in v1 (no crush mechanics — cut-list candidate that stays cut).

**Why entities, not tiles:** every one of these has per-instance state (HP, loot,
opened, moved-from-spawn), all of which the tile array would have to grow fields
for. As entities they also participate in the same damage pipeline as actors
(a stray maul swing breaks the crate — no special casing).

### 3.3 Doors

```cpp
struct Door { bool open; bool locked; int lockTier; bool jammed; };
```

- Closed: entity has `BlocksMove + BlocksSight`. Open: neither (components removed/
  added on toggle — EnTT add/remove is cheap and keeps the §2.4 queries branchless).
- `OpenDoorAction` (1 AP), `CloseDoorAction` (1 AP), `PickLockAction` (2 AP, needs
  lockpicks, success = lockpick tier + Hands fine-work vs lockTier, failure emits
  noise), `ForceAction` (2 AP, Str check, always loud, may jam the door permanently
  open/broken).
- Doors are placed only on template-declared door sockets (§4.2), guaranteeing they
  always sit in a 1-wide wall gap — no orphan-door validation needed at runtime.

---

## 4. Efficient Scene Generation

Generation runs once at raid start. Budget: **< 50 ms** for the largest location
(measured, not guessed — see §12). At our scale the challenge is *quality and
determinism*, not speed; the algorithm below is deterministic given a seed and
retry-bounded at every stochastic step.

### 4.1 Pipeline overview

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

### 4.2 Room templates (authored content)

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
  — the spawner resolves classes against difficulty-scaled tables (§4.6), so one
  template serves every difficulty.
- Templates may be **mirrored/rotated** at placement (flags in the file; default:
  mirror allowed, rotation allowed for square-ish rooms). This multiplies effective
  pool size ~4–6× for free — the single biggest content-efficiency lever.

### 4.3 Floor plan selection (grammar)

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

### 4.4 Placement — socket matching on a canvas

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

### 4.5 Carving & validation

- Stamp templates into `Map::tiles` at their placements (legend → terrain + flags).
  Overlapping shared walls are idempotent (same terrain).
- Sockets that got matched become door tiles → spawn Door entities (locked % by
  archetype and depth-from-entry). Unmatched sockets become wall.
- **Validation:** flood fill (BFS over `!kBlocksMove`, doors count as passable) from
  the entry tile. Every walkable tile must be reached **and** every required marker
  (prize, stairs) must sit on a reached tile. Isolated decorative pockets are
  auto-sealed (turned to wall) rather than failing — only unreachable *required*
  content triggers a retry.

### 4.6 Decoration & population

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

### 4.7 Finalize

- Entry zone = entry room's socket-adjacent exterior tiles; flagged on the map;
  extraction check is `player on entry-zone tile` (§ plan Stage 4).
- Baked light pass: light sources (torch props from templates, windows by archetype
  daylight rule) → additive falloff into `Tile::lightLevel`. Dynamic lights (carried
  lantern) are a render/stealth-time overlay, not re-baking.
- Emit `GenReport` (seed, attempts, room list, timings) to the log — every
  generation bug report starts with a seed.

---

## 5. Efficient Scene Rendering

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
  while the *player's own* action tween runs (feel; §9.6).

---

## 6. Field of View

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
  by radius check and vision cone (§11.2). Cost: ≤ range tiles per query, a handful
  of queries per enemy per turn. Symmetry with player shadowcasting is imperfect at
  a few corner cases; acceptable (enemies are also cone-limited, and asymmetric
  edge cases favor the *player*, which is the right direction for a stealth game).
- Light: a tile must be visible **and** `lightLevel ≥ threshold` (or within
  self-light radius) to *identify* actors; shapes in visible-but-dark tiles render
  as silhouettes. One rule powers the whole night-raid fantasy.

---

## 7. Grid Movement & Pathfinding

### 7.1 Movement rules (sim)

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

### 7.2 A*

```cpp
// sim/path.h
struct PathQuery {
    glm::ivec2 from, to;
    bool ignoreActors   = false;  // planning through allies: false for player,
                                  // true for AI planning (see §11.6)
    int  maxCost        = 200;    // abort guard
};
std::optional<std::vector<glm::ivec2>> FindPath(const World& w, const PathQuery& q);
```

Implementation notes:

- **Open list:** `std::priority_queue` over f-cost with g-cost tiebreak, then the
  §1.1 neighbor order for full determinism.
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
  turn is fine at 40 agents (§11.6 caches anyway). No hierarchical anything.

### 7.3 Path preview (UI contract)

Hovering a tile shows the path with per-step AP ticks and a cut marker where this
turn's AP runs out; unreachable → red X with reason (blocked / too far / unexplored
tiles are *assumed walkable* — planning into fog uses explored knowledge only,
never true map data. The preview must not leak information).

---

## 8. The Player

### 8.1 Entity composition

```cpp
// Player = the same components enemies use, plus:
PlayerTag        {}
Body             { ... }        // full 31-slot schema (plan Stage 3); enemies use ZonedHealth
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
(`ApplyDamage(World&, entt::entity, const DamagePacket&, ZoneId)`).

### 8.2 Derived stats plumbing

`DerivedStats` is a component cached on the player, rebuilt when a `BodyDirty` tag
appears (set by graft/damage/serum/equip code). Systems read the cache; nothing
recomputes ad hoc. The rebuild also refreshes: `Actor::apMax`, `Noise::perStep`,
carry state, granted-action list (§8.3), and FOV radius — one choke point, so a
wolf-leg graft *provably* affects everything it should.

### 8.3 Granted actions

The player's action menu = base actions + weapon actions + `grantedActions` from
every functional body part (GDD §7.6). Materialized as a small vector of
`ActionDefId` on rebuild; UI renders from it; hotkeys 1–4 bind to it. An action
whose source part is impaired shows disabled-with-reason (Pillar P5).

---

## 9. Player Control

### 9.1 Input contexts (a stack, not a mode enum)

```
BaseRaid            movement, bump, end turn, open screens
 └─ Targeting       direction/tile picker for an action (attack zone, throw, push)
 └─ ScreenModal     body screen / inventory / log (sim frozen, raid input off)
 └─ PathConfirm     transient: path preview shown, click again = commit
```

Contexts push/pop; each consumes the input it understands and passes the rest down.
This kills the "walked while inventory open" class of bug by construction.

### 9.2 Bindings (defaults)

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

Everything rebindable via `data/bindings.json` (plan Stage 0.3). Full keyboard-only
play is a hard requirement — mouse is sugar.

### 9.3 The turn-input loop (how input becomes sim)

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
  half of `Apply`, exposed).
- **One-step input buffer** during the player tween gives responsive corridor
  running without letting a held key queue a death march.

### 9.4 Enemy phase pacing

`RunEnemyPhases()` computes all enemy actions **instantly in the sim**, but the
resulting events are *metered out* to the renderer: each enemy's events play over
~80 ms, enemies acting outside player FOV play silently in 0 ms (their events are
tagged with visibility at emission time). A "skip" input (any key) flushes the
queue. Result: snappy turns, no watching invisible enemies think.

### 9.5 Targeting context

Entering zone-targeting or a ranged/thrown action:

- Highlights legal targets/tiles (from the action's range/LOS spec).
- Shows the full hit-chance breakdown panel for the hovered zone *before* commit
  (accuracy − evasion − zone penalty + aim + flank + light...; every term listed).
- Esc/RMB cancels with no AP spent. Commit applies and pops.

### 9.6 Feel guarantees (testable)

- Input → visible response < 50 ms always (tween starts same frame).
- No action without its cost and outcome previewable first.
- Interruptions (path, enemy phase) always end with the camera on the cause.

---

## 10. Enemies

### 10.1 Entity composition

```cpp
GridPos, Facing, Renderable, Name
Actor        { apMax, ap, initiative, faction }
ZonedHealth  { head, torso, arms, legs }      // simplified schema (GDD: enemies)
EnemyDef     { EnemyDefId def; }              // -> stats, sprites, parts manifest
Awareness    { float meter; AwareState state; glm::ivec2 lastStimulus; }
Perception   { visionRange, fovDeg, hearingRadius, smellRadius? }
Brain        { BehaviorId behavior; Blackboard bb; }
Patrol       { waypoints, current }           // patrollers only
MeleeProfile / RangedProfile                  // from def
Morale       { fleeThresholdPct }             // humans mostly
```

### 10.2 Definitions (`data/enemies.json`)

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
parts (condition × 0.3). This is the data link that makes "kill carefully" real.

### 10.3 Spawning

`Spawn(World&, EnemyDefId, glm::ivec2)` builds the component set from the def.
All numbers flow from JSON; there is no per-enemy C++ except behaviors (§11.4)
and the five scripted bosses (plan Stage 9).

---

## 11. Enemy AI

Philosophy: **legible over clever** (Pillar P5). The player must be able to predict
"if I make noise here, the guard walks there." All AI decisions derive from three
inputs the player can reason about: *sight, sound, and faction alarm state*.

### 11.1 The AI turn (faction phase)

```
for each faction (fixed order):
  for each living actor of faction (stable order, §11.7):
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

### 11.2 Perception update

Per enemy, per its turn (not per frame — turn-based):

1. **Vision:** player within `visionRange`? within cone (`Facing` ± fovDeg/2)?
   line clear (Bresenham, §6)? → stimulus strength = f(distance, lightLevel at
   player tile, player Conspicuousness multiplier, player sprinting).
2. **Hearing:** consume the **noise event queue** for this turn: events within
   `hearingRadius × surface attenuation` → stimulus at the event tile (strength by
   loudness − distance). Noise events carry no *identity* — a heard guard
   investigates; he doesn't magically know it's you.
3. **Smell** (beasts only): radius test vs player smell score (undead grafts ×2);
   gives direction-only stimulus (biases patrol/investigation toward the player's
   side of the room, never an exact tile — dogs feel eerie, not psychic).
4. Awareness meter: `meter = clamp(meter + strongestStimulus − decay)`.

### 11.3 Awareness states

| State | Threshold | Behavior overlay |
|-------|-----------|------------------|
| **Unaware** | meter < 40 | Base behavior (patrol/post/prowl). First strike vs these = free action (GDD §8) |
| **Suspicious** | 40–99 | Move to investigate `lastStimulus` tile; look around (facing sweeps); decay back after N turns without stimulus |
| **Alerted** | ≥ 100 | Combat behavior; **shout** — every same-faction actor within shout radius gains +60 meter and the stimulus tile; may trigger location alarm (per LocationRules) |

Corpse discovery: a corpse in an Unaware/Suspicious enemy's FOV forces
Suspicious→Alerted escalation (harvested corpses: instant Alerted + alarm eligibility,
GDD §8). Discovered-corpse memory is a per-corpse flag, so one body doesn't
re-alert forever.

### 11.4 Behaviors — utility selector, not a BT framework

Each `BehaviorId` is a hand-written C++ function ~30–80 lines:
`Action Decide(const World&, entt::entity self)`. Shared building blocks
(`StepToward`, `StepAway`, `BestAdjacentAttack`, `SeekLastStimulus`, `AtWaypoint`)
live in `ai_util.h`. No generic tree/utility framework in v1 — eight behaviors do
not justify one; the plan's "~500 line" budget is for these functions *total*.

| Behavior | Unaware | Alerted |
|----------|---------|---------|
| `guard_post` | Stand at post tile, sweep facing 90° every 2 turns | Melee approach + attack; returns to post when calm |
| `guard_patrol` | Walk `Patrol` loop; pause 1 turn at waypoints | As above; resumes patrol from nearest waypoint |
| `pack_hunter` | Prowl (random walk biased to den) | **Flank:** steer to the side slot (§11.5); attack when ≥2 packmates adjacent-capable or self is blocked from waiting |
| `archer` | Post behavior | Keep `[3, visionRange−1]` band: step away if closer, shoot if LOS, reposition if no LOS (never spends last AP stepping into melee ring) |
| `coward` | Flee work/idle | Run toward map-edge flee target or alarm point; **reaching the edge = witness report** (heat hook) |
| `zealot` | Post/patrol | Rusher, +damage under chant aura, never morale-breaks |
| `formation` | Patrol near sergeant | Hold within 2 tiles of sergeant, attack what he attacks; sergeant dead → becomes `guard_patrol` with −20 morale threshold shift |
| `boss_*` | scripted per boss (Stage 9) | scripted |

Morale: humans with `Morale` check at zone-destruction and at `< fleeAtPct` total
HP → swap to `coward` permanently. Knights have `fleeAtPct: 0` (never), brigands 30.

### 11.5 Pack flanking (the one nontrivial group maneuver)

Cheap slot assignment, no reservations system:

- The pack's blackboard (per-faction, §11.6) holds `engagedTarget`.
- The 8 tiles around the target are **approach slots**. Each acting wolf picks the
  nearest *free, reachable* slot not already claimed this turn (claims recorded in
  the faction blackboard, cleared each faction phase), preferring slots ≥ 90° away
  from the average of already-claimed slot directions.
- Effect: wolves visibly spread around you rather than queueing — emergent
  surround-feel from ~20 lines of slot math.

### 11.6 AI pathfinding economics & the faction blackboard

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

### 11.7 Stable actor ordering

The turn system iterates a **sorted snapshot**: `std::vector<entt::entity>` of the
faction's actors, sorted by (initiative desc, entity id asc), captured at phase
start. Death during the phase marks entities skipped (registry validity check at
their slot); spawns during a phase (summons) act next phase. This single convention
removes the entire class of "AI order changed after registry churn" determinism bugs.

### 11.8 AI cheating policy (explicit)

AI never reads: player position without a perception event, the real map through
fog (AI paths use true map data *only* for terrain it could plausibly know — its
own patrol areas; investigation paths toward stimuli are allowed full pathing as a
deliberate simplification), player inventory, or RNG intent. AI may read: everything
about itself and its faction blackboard. Violations are bugs, not tuning.

---

## 12. Determinism, Testing & Performance Budgets

### 12.1 Test matrix (doctest, headless — runs in CI)

| Suite | Covers |
|-------|--------|
| `test_map` | occupancy invariant fuzz (10k random legal moves → full cross-check), blocking queries, door toggling |
| `test_fov` | shadowcast known-pattern fixtures (pillar, corridor, corner peek), explored/visible flags |
| `test_path` | corridor, blocked, corner-cut denial, door costs, determinism (same seed/world → identical path), no-alloc after warmup |
| `test_gen` | 1,000 seeds × archetype: zero connectivity failures, required markers present, doorways never prop-blocked, same seed → identical map hash |
| `test_ai` | perception truth table (cone/light/distance grid), awareness thresholds, flank slot spread, coward reaches edge, stable-order regression |
| `test_turns` | AP accounting, bump semantics table, interruption triggers |

### 12.2 Performance budgets (assert-in-CI where possible)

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

### 12.3 Debug tooling (build alongside, not after)

- `F1` overlay: tile grid, occupancy entities, blockers, light levels.
- `F2`: AI overlay — vision cones, hearing radii, awareness meters, current path,
  blackboard target lines.
- `F3`: generation overlay — room rects, sockets, corridor spines, seed + regenerate
  button (dev builds regenerate the current floor in place).
- Sim log: every `Apply` appends `(turn, actor, action, apBefore/After, events)` to
  a ring buffer, dumpable on crash — the replay/bug-report backbone.

# FLESHGOLEM: ANATHEMA — Code Implementation Plan

> **Superseded — do not build from this.** Written for GDD v0.1 and kept for history.
> Use [`TECHNICAL_MASTER_PLAN.md`](TECHNICAL_MASTER_PLAN.md) and [`GDD.md`](GDD.md).

**Companion to:** `docs/GDD.md` (v0.1)
**Codebase:** C++20, SDL3 3.4.x, EnTT 3.16, glm 1.0, SDL3_ttf 3.2 — CMake, system-first with FetchContent fallback
**Current state:** engine/game scaffold in place (`Application` shell, `GameInterface`, `Resources`, empty `components.h`)

---

## Table of Contents

- [Architecture Principles](#architecture-principles)
- [Target Directory Layout](#target-directory-layout)
- [Cross-Cutting Decisions](#cross-cutting-decisions)
- [Stage 0 — Engine Foundations](#stage-0--engine-foundations)
- [Stage 1 — Grid World & Turn Loop](#stage-1--grid-world--turn-loop)
- [Stage 2 — Combat Vertical Slice](#stage-2--combat-vertical-slice) ★ Milestone A
- [Stage 3 — Body Schema & Flesh Simulation](#stage-3--body-schema--flesh-simulation)
- [Stage 4 — Items, Inventory & Harvesting](#stage-4--items-inventory--harvesting)
- [Stage 5 — The Lair & the Calendar](#stage-5--the-lair--the-calendar) ★ Milestone B
- [Stage 6 — Procedural Raid Generation](#stage-6--procedural-raid-generation)
- [Stage 7 — AI, Stealth & Alarms](#stage-7--ai-stealth--alarms) ★ Milestone C
- [Stage 8 — Meta Layer: World Map, Heat, Research, Save/Load](#stage-8--meta-layer)
- [Stage 9 — Content Fill & Balancing](#stage-9--content-fill--balancing)
- [Stage 10 — Polish, Audio, Release](#stage-10--polish-audio-release)
- [Milestone Summary](#milestone-summary)

---

## Architecture Principles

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
   `sim::Apply(World&, const Action&) -> std::vector<SimEvent>`.

4. **Determinism.** One seeded RNG stream per concern (`gen`, `combat`, `ai`),
   stored in the save. Identical seed + identical action list ⇒ identical world.
   Never call `std::random_device` inside the sim after world creation.

5. **Data-driven content.** All content (flesh types, parts, items, enemies, room
   templates, recipes, research) lives in JSON under `data/`, loaded at startup into
   immutable registries. Code defines *mechanics*; data defines *content*. Balancing
   never requires recompiling.

6. **Derived stats are computed, never stored** (GDD §4.4). One function,
   `DeriveStats(const Body&) -> DerivedStats`, is the single source of truth, called
   whenever the body changes. Cached on a component, invalidated by a dirty flag.

7. **IDs over pointers.** Content is referenced by interned string IDs
   (`PartDefId`, `ItemDefId`, …) wrapping a `uint32_t` index into the loaded
   registry. Entities reference each other by `entt::entity`.

8. **UI is immediate-mode over engine primitives.** No external UI lib in v1.0. A
   small internal `ui::` toolkit (panel, label, button, list, tooltip) drawn with
   SDL3 rects + SDL3_ttf text, driven per-frame from game state.

---

## Target Directory Layout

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
│   ├── locations/               # one file per archetype
│   │   ├── village.json
│   │   └── ...
│   └── rooms/                   # room template files per archetype
├── assets/                      # png, ttf, wav/ogg
├── docs/
│   ├── GDD.md
│   └── IMPLEMENTATION_PLAN.md
├── tests/                       # doctest unit tests (sim only)
│   ├── test_body.cpp
│   ├── test_combat.cpp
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
        │   ├── actions.h        # Action variant + Apply()
        │   ├── events.h         # SimEvent variant (for UI/audio/log)
        │   ├── body.h/.cpp      # Body, Part, DeriveStats
        │   ├── combat.h/.cpp
        │   ├── turns.h/.cpp
        │   ├── map.h/.cpp       # grid, tiles, FOV, pathfinding
        │   ├── ai.h/.cpp
        │   ├── stealth.h/.cpp
        │   ├── inventory.h/.cpp
        │   ├── harvest.h/.cpp
        │   ├── lair.h/.cpp
        │   ├── calendar.h/.cpp
        │   ├── heat.h/.cpp
        │   ├── research.h/.cpp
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

## Cross-Cutting Decisions

| Topic | Decision | Rationale |
|-------|----------|-----------|
| JSON | `nlohmann/json` via find_package/FetchContent (same pattern as existing deps) | De-facto standard, header-only |
| Tests | `doctest` via FetchContent, `fleshgolem_tests` target, sim-code only | Sim is headless by design — cheap to test; combat/body math *must* be tested |
| RNG | PCG32, own 30-line implementation in `engine/rng.h` | Determinism, seedable streams, no heavy dep |
| Fixed-point vs float | `float` ok in sim (no cross-machine lockstep needed); all *rules* integer/percent based | Simplicity; determinism within one platform is enough |
| Coordinates | `glm::ivec2` for tiles, `glm::vec2` for render positions | glm already linked |
| Save format | JSON in v-slice stages, switch to versioned binary (or compressed JSON) in Stage 8 | Debuggability first |
| Strings shown to player | All UI strings via one `strings.json` from Stage 5 onward | Localization door stays open |
| CI | Optional but recommended early: GitHub Actions, Linux build + tests | Catch breakage while codebase is small |

**Definition of Done applies to every step:** compiles clean (`-Wall -Wextra`),
clang-format clean, new sim logic has at least one doctest case, feature demonstrably
works in-game (or in test) before moving on.

---

## Stage 0 — Engine Foundations

**Goal:** the engine layer can render sprites and text, read mapped input, and manage
a camera — everything the first playable grid needs. No game rules yet.

### Steps

**0.0 — Scaffold hardening (fix what the generated scaffold got wrong)**
- `Resources` (`resources.h`): copy ctor/assignment are `= default` while the class
  owns raw `SDL_Texture*` and frees them in the destructor — any copy double-frees.
  Delete copy *and* move ops; the cache is passed by reference only.
- `Application::Run` (`application.cpp`): renderer is created without vsync, so the
  frame loop spins uncapped (100% of a core, GPU at max). Call
  `SDL_SetRenderVSync(renderer, 1)` after creation; keep the `maxDeltaSeconds` clamp.
- Deliberately **kept as-is**: manual SDL teardown in `Run`'s error paths (RAII
  wrappers would add three headers to save four lines), `SDL_RenderDebugText` for
  debug overlays, and the current file layout — it already matches the target tree.

**0.1 — Build hygiene**
- Add `tests/` target with doctest (FetchContent, `fleshgolem_USE_SYSTEM_DOCTEST` option matching the existing pattern). Wire `ctest`.
- Add `nlohmann_json` dependency the same way.
- Add `-Wall -Wextra -Wpedantic` to the game target (not to fetched deps).
- Files: `CMakeLists.txt`, `tests/CMakeLists.txt`, `tests/test_smoke.cpp`.

**0.2 — RNG**
- `engine/rng.h`: PCG32 struct (seed, next_u32, range(int lo, int hi), chance(float p), pick(span)). Doctest: same seed ⇒ same sequence.

**0.3 — Input mapping**
- `engine/input.h/.cpp`: consumes `SDL_Event`s, exposes logical actions
  (`MoveN/NE/E/…`, `Confirm`, `Cancel`, `EndTurn`, `ToggleBodyScreen`, `Quick1..4`, mouse pos/click/wheel).
- Edge detection (`Pressed` vs `Held`), rebind table loaded from `data/bindings.json` (defaults hardcoded).
- `Application::Run` forwards events to game as today; `Game` owns an `Input` instance it feeds events into, then reads once per frame.

**0.4 — Text rendering**
- `engine/text.h/.cpp`: init/quit `TTF`, load font(s) from `assets/fonts/`, draw string at (x, y, color, size-class {small, body, heading}). Cache per (font,size) via `TTF_Text` objects or a glyph atlas texture — measure first, optimize only if slow.
- Replace nothing yet; `SDL_RenderDebugText` stays available for debug overlays.

**0.5 — Sprite atlas & draw helpers**
- `engine/atlas.h/.cpp`: load a sheet PNG + JSON manifest (`{"wolf_idle": {"x":0,"y":0,"w":16,"h":16}}`), lookup by name → `SDL_FRect` source.
- `engine/draw.h/.cpp`: promote corebreach's anonymous helpers (FillRect/StrokeRect/Line/Text) into the engine, add `Sprite(renderer, atlas, name, dst, tint)`.
- Placeholder art: generate a programmer-art sheet (colored glyph tiles) — commit it so the repo always runs.

**0.6 — Camera**
- `engine/camera.h/.cpp`: `worldToScreen`/`screenToWorld` (tile size constant), pan (edge/keys/middle-drag), zoom steps ×1/×2/×3, clamp to map bounds, smooth follow target.

**Acceptance:** demo scene (temporary code in `Game`) renders a 40×40 checkerboard of
atlas sprites with text labels, camera pans/zooms, input actions log to console.
Tests green.

---

## Stage 1 — Grid World & Turn Loop

**Goal:** a controllable player entity on a real tilemap with FOV, pathfinding, and a
working turn structure. Still no combat.

### Steps

**1.1 — Map**
- `sim/map.h/.cpp`: `Map { ivec2 size; std::vector<Tile> }`. `Tile { TerrainId terrain; bool blocksMove, blocksSight; uint8_t noise; entt::entity occupant; }` plus flags (door open/closed, light level).
- Terrain defs data-driven (`data/terrain.json`): move cost, sprite, noise material.
- Hardcode one authored test map (ASCII in a `.txt`, loader parses it) — this map is the test fixture for stages 1–4.

**1.2 — World & core components**
- `sim/world.h`: `World { entt::registry reg; Map map; Rng rngCombat, rngAi; TurnState turns; EventLog log; const ContentRegistry* content; }`.
- Components (in `components.h`): `GridPos {ivec2}`, `Renderable {spriteId, layer}`, `Name`, `PlayerTag`, `BlocksTile`, `Facing`.

**1.3 — FOV & pathfinding**
- Symmetric shadowcasting FOV (`ComputeFov(map, origin, radius) -> visited set`); store per-actor `Visibility` component for the player, plain radius for NPCs until Stage 7.
- A* over the grid (8-dir, diagonal cost 1.5, respects blocksMove + closed doors). Doctests: corridor path, blocked path, diagonal corner-cut forbidden.
- Player memory: `Explored` bitset on the map — unexplored is black, explored-not-visible is dimmed.

**1.4 — Actions & the turn machine**
- `sim/actions.h`: `Action = std::variant<MoveAction, WaitAction, OpenDoorAction, EndTurnAction, ...>`; `ApplyResult { bool consumed; float apCost; std::vector<SimEvent> events; }`.
- `sim/turns.h/.cpp`: phase machine `PlayerPhase → FactionPhase(each) → UpkeepPhase → PlayerPhase`. `Actor { float apMax, ap; int initiative; FactionId faction; }`. Upkeep = per-turn statuses later.
- `Apply()` is the *only* mutation entry point for gameplay.

**1.5 — Raid state & rendering**
- `game/states/`: introduce `AppState` interface (Enter/Exit/HandleInput/Update/Render) and a state stack owned by `Game`. States now: `RaidState` (the demo), later MainMenu/Lair/WorldMap.
- `render/raid_renderer.cpp`: layers — terrain, items, actors, effects, fog. Movement tween (sim teleports; render interpolates over ~100 ms).
- Click-to-path: LMB on visible tile previews A* path with AP cost per step; confirm executes steps until AP exhausted or interrupted by an event.

**Acceptance:** move around the fixture map with keyboard + click-path, doors open,
FOV/fog correct, AP pips deplete and reset on End Turn, a dummy NPC with 2 AP wanders
randomly in its phase. All sim tests pass headless.

---

## Stage 2 — Combat Vertical Slice ★ Milestone A

**Goal:** the first *game*: kill and be killed on the fixture map, with zones, limb
targeting, and damage types. Enemy bodies here use the simplified 4-zone schema
(head/torso/arms/legs); the player's full 31-slot body comes in Stage 3.

### Steps

**2.1 — Health & zones**
- Components: `ZonedHealth { std::array<Zone, 4>; }`, `Zone { hp, hpMax, armor, destroyed }`. Death when torso or head reaches 0 (beasts: torso only).
- `Corpse` component created on death, carrying the dead entity's parts manifest reference and a `killDamageType` (for butchery-quality later).

**2.2 — Damage model**
- `sim/combat.h/.cpp`: `DamagePacket { DamageType type; int amount; }`; resolution = zone armor → resist table → hp; events emitted (`HitEvent`, `ZoneDestroyedEvent`, `DeathEvent`).
- Damage types enum per GDD §7.4 (Slash…Toxin). Resist tables data-driven per enemy def.

**2.3 — Attacks & hit chance**
- `MeleeAttackAction { target; optional<ZoneId> zone; }`. Hit % = attacker accuracy − target evasion − zone penalty + aim bonus; clamped 5–95. Full breakdown returned in the result for UI (Pillar P5).
- `AimAction` (+15%, one stack), `GuardAction` (50% reduction flag), `TargetZone` = +1 AP surcharge, zone penalties: head −40, arms −25, legs −20, torso 0.
- Doctests: hit-chance formula table, zone destruction side effects (arm→drop weapon flag, leg→movement crippled flag).

**2.4 — Enemy definitions & spawning (minimal)**
- `data/enemies.json`: id, name, sprite, faction, ap, zones (hp/armor/resists), melee profile (damage, type, accuracy), simple behavior tag (`melee_rusher` for now), parts manifest (ids only — inert until Stage 4).
- `sim/gen/spawner.cpp` (minimal): spawn enemy by id at tile.
- Ship 3 test enemies: Militiaman (rusher), Wolf (fast rusher, bite), Castle Guard (tanky).

**2.5 — Minimal combat AI**
- `melee_rusher`: if player visible within radius → A* toward, attack when adjacent; else idle. (Real AI in Stage 7 — keep this deliberately dumb and separate.)

**2.6 — Combat feedback**
- Floating damage text, hit/miss/blocked flashes, corpse sprites, event log panel (last 6 lines, expandable), attack preview tooltip with the full hit-chance breakdown before confirming, death → run-over screen with restart.

**Acceptance (Milestone A):** a stranger can play "enter room, fight 3 enemy types,
target limbs, die or clear it" for 10 minutes and correctly explain why each attack
hit or missed. This build decides whether combat *feels* right — stop and tune here
before proceeding.

---

## Stage 3 — Body Schema & Flesh Simulation

**Goal:** the player's real body: 16 external + 15 internal slots, parts with
condition/rejection, derived stats, resonances. Sim + tests first, then the Body
Screen UI. This stage is the heart of the game — budget generously.

### Steps

**3.1 — Content: flesh types & parts**
- `data/flesh_types.json`: id, rejection rate/day, regen mult, weight mult, conspicuousness per part, idle-audio tag, trait hooks (rage_instinct, cold_sluggish, no_regen, unstable…).
- `data/parts.json` (~90 entries): id, fleshType, slot, statBlock (str/resil/regen contributions per GDD §4), grantedActions (bite, maul, force_lash…), tier, weight.
- Loader + registry with validation pass (unknown ids, slot mismatches → hard startup error listing all problems).

**3.2 — Body model**
- `sim/body.h/.cpp`: `Body { std::array<PartInstance, kSlotCount> slots; }` with fixed slot enum (Head, Neck, ShoulderL … BrainStem, VocalTract). `PartInstance { PartDefId def; float hp, hpMax; float condition; float rejection; bool scarred; bool native; }`.
- `DeriveStats(const Body&, const ResearchState&) -> DerivedStats` — every formula from GDD §4.4, each returning a breakdown vector (`{source, contribution}`) for tooltips. This function is *the* test target: table-driven doctests covering baseline human, wolf-arm build, degraded parts, destroyed parts.
- Player entity swaps `ZonedHealth` for `Body`; zone-hit mapping (head zone → Head/Eyes/Ears roll, etc.) with organ-hit table when torso armor is bypassed.

**3.3 — Time-based part processes**
- `sim/calendar.h/.cpp` (introduced early, fully used in Stage 5): `AdvanceDays(World&, float days)` fires daily ticks.
- Daily tick per part: rejection accrual (flesh type rate × spleen modifier), rejection threshold effects (25/50/75/100 per GDD §5.4), necrosis damage, natural regen (regen stat × condition).
- Doctests: rejection timeline for a wolf arm with/without spleen quality; necrotic cascade.

**3.4 — Grafting logic (sim only; UI in Stage 5)**
- `sim/body.cpp`: `PlanGraft(body, slot, partDefId, atelierTier, techniques) -> GraftPlan { days, failPct, requirements }`; `ExecuteGraft(World&, plan, rng)` with failure consequences per GDD §5.3. Removal, toughening, purging as sibling operations.
- Doctests: plan numbers match the GDD table; failure applies exactly the documented penalties.

**3.5 — Resonances**
- `data/resonances.json`: required (slot, fleshType) sets → effect hooks. `EvaluateResonances(Body) -> active set`, feeding DeriveStats and granting actions. Discovery flag stored in meta-progress (Stage 8; local struct until then).

**3.6 — Granted combat actions**
- Bridge parts → available actions: attack menu is built from equipped weapon + `grantedActions` of functional parts (bite needs Head jaw part functional, etc.). Implement Bite and Maul now as proof; the rest with content in Stage 9.

**3.7 — Body Screen UI**
- `ui/body_screen.h/.cpp`: anatomy diagram (two columns: external silhouette grid + internal organ list), per-slot cell shows condition/rejection color coding; click → part detail panel (stats, contributions, active traits); derived stats sidebar with expandable breakdowns.
- Dev command (debug key): graft any part instantly — needed for playtesting long before the Lair exists.

**Acceptance:** via debug grafting, assemble the wolf-arm predator build; observe
changed AP/damage/carry in the Body Screen with correct breakdowns; watch rejection
climb over debug-advanced days and hit each documented threshold. Sim test suite
covers DeriveStats, rejection, grafting outcomes.

---

## Stage 4 — Items, Inventory & Harvesting

**Goal:** the loot half of the loop: items with weight/durability, equipment
interacting with the body, and the signature field-harvest mechanic.

### Steps

**4.1 — Item model & content**
- `data/items.json`: weapons (class, damage packets, AP cost, reach, ammo, flesh requirements), armor (zone coverage, durability, resist table, fit type), tools (surgical kit tier, lockpicks, rope, lantern, cloak…), materials, reagents.
- Components: `Item { defId; durability; quality; stack; }`, `Inventory { items; }`, `Equipped { weaponMain, weaponOff, armorByZone, quickSlots[4]; }`.

**4.2 — Weight & encumbrance**
- Carry capacity from DerivedStats; encumbrance bands (normal/strained/overloaded) applying move-cost and noise modifiers per GDD §9.4. Shown persistently in HUD.

**4.3 — Equipment rules**
- Equip validation against body: two-handed needs both arms functional; grip quality gates masterwork; armor on non-human-shaped grafts requires `custom_fit` item variant (crafting in Stage 5) else slot unarmorable. Durability loss on hits, breakage events.

**4.4 — Flesh as items**
- `HarvestedPart { partDefId; condition; freshness; weight; }` — carried in inventory like items but with per-day freshness decay (calendar hook) and butchery-quality stamped from `killDamageType` (burn/blunt penalties per GDD §5.2).

**4.5 — Harvest actions**
- `HarvestExternalAction` (3 AP, adjacent corpse, kit required): pick part from corpse manifest; quality = donor condition × kit tier × hands fine-work.
- `HarvestOrganAction` (5 AP): requires target in `Dying` state (new: incapacitated actors enter Dying for N turns before Dead) or ≤2 turns dead for hardy organs. This forces the risk-play in live combat.
- "Quick harvest" (1 AP, −40% quality) behind a config flag — GDD risk §18.2, decide by playtest.
- Corpse UI: manifest list with predicted quality per part, wanted-part flagging (feeds the Stage 7 harvest overlay).

**4.6 — Ground items, containers, extraction**
- Drop/pickup, loot containers (chests, shelves — content from loot tables), and the extraction rule: standing on the entry zone + confirm ⇒ raid ends, inventory becomes the haul.

**Acceptance:** full micro-loop on the fixture map: fight → some kills ruin parts,
one live organ extraction under pressure → loot a chest → walk out overloaded →
"haul summary" debug screen. Weight, durability, freshness all observable.

---

## Stage 5 — The Lair & the Calendar ★ Milestone B

**Goal:** the second half of the game: a navigable lair where every GDD station
works, driven by a real calendar. After this stage the core loop is closed.

### Steps

**5.1 — Lair state & map**
- `LairState` (app state): hand-authored lair map (same map/render tech as raids, no turn machine — free realtime movement, interaction prompts at stations).
- `LairStorage`: material/flesh/fluid stores separate from carried inventory; haul deposit flow on return.

**5.2 — Calendar as the master clock**
- Promote `calendar.h` to the meta driver: every lair activity and travel costs days; `AdvanceDays` fires: part ticks (Stage 3), storage freshness (cold storage multiplier per tier), brew/craft/research job completion, heat decay, escalation steps (counter only until Stage 8).
- Activity queue UI: starting a 3-day graft shows what else completes during it. Always confirmable (Pillar P5: show all consequences before committing time).

**5.3 — Flesh Atelier (station 1)**
- Graft UI on top of Stage 3 sim: pick slot → pick stored part → GraftPlan panel (days, fail %, ichor cost, requirements) → confirm → days advance → result. Removal, toughening, purging flows. Atelier tier gates cross-type/internal per GDD §12.

**5.4 — Cold Storage (station 2)**
- Capacity slots by tier; per-part decay multiplier; T3 stasis flag for one part. Simple list UI with freshness bars.

**5.5 — Alchemical Vat (station 3)**
- `data/fluids.json` + `data/recipes.json`; brew job = recipe + reagents + days; potency from reagent freshness × vat tier. Fluid items usable: in-raid (Consume action — wire Rage Serum, Stone Blood, Iron Salt now) and in-lair (Binding Ichor applies to a part; Quickening pre-dose flag on next graft).
- Blood-saturation rule (max 2 active serums) as a `SerumState` component with upkeep-phase duration ticking.

**5.6 — Forge & Workbench (station 4)**
- Craft/repair from `recipes.json` (weapons/armor/tools/ammo/custom-fit variants); quality cap by tier; repair costs materials + fractions of a day.

**5.7 — Rest Chamber & healing**
- Rest N days → HP/condition recovery per formulas; wound/infection treatment; serum testing (consume safely, see effect description unlocked).

**5.8 — Lair upgrades**
- `data/lair_upgrades.json`: per-room 3-tier tracks, material+coin costs, build days. Room tier stored in `LairState`, gates all the above.

**5.9 — Loop glue (temporary world map)**
- Placeholder target-select screen: fixture raid map at 3 difficulty presets, travel cost in days. Real world map is Stage 8.

**Acceptance (Milestone B):** the full loop plays end-to-end without debug commands:
raid → haul → deposit → brew Ichor → graft a harvested wolf arm (days pass, rejection
managed) → forge a spear → raid again *as a measurably different creature*. This is
the "is the game good?" milestone — expect a tuning pause here.

---

## Stage 6 — Procedural Raid Generation

**Goal:** replace the fixture map with generated instances of the eight location
archetypes.

### Steps

**6.1 — Room template format & editor-lite**
- `data/rooms/*.json`: ASCII grid + legend (terrain, door sockets N/S/E/W, spawn markers by class, loot markers by table, trap markers), tags (entry, prize, boss, corridor, chapel…).
- In-game debug viewer: render any template standalone; hot-reload on file change (dev builds) — template authoring is a content bottleneck, make it pleasant early.

**6.2 — Graph assembly**
- `sim/gen/roomgraph.cpp`: per-archetype grammar in `data/locations/*.json` — required rooms (entry, prize, boss), count ranges by tag, connection rules, floor count. Algorithm: pick rooms → lay out on a canvas via door-socket matching (rectangle packing with corridors as fallback connectors) → carve stairs between floors → validate full connectivity (flood fill) → retry on failure (bounded attempts, seeded).
- Doctest: 1,000 seeds × each archetype ⇒ zero connectivity failures, entry & prize always present.

**6.3 — Population**
- `spawner.cpp` full version: spawn tables per archetype scaled by difficulty inputs (heat, escalation week, prior-raid fortification count); patrol route extraction (waypoints from room graph); loot tables per marker class; opportunity rolls (0–2 per GDD §10.2 — caged beast and cache first, captive/inquisitor with Stage 8 hooks).

**6.4 — Location signature mechanics**
- Per-archetype special rules, each behind a small interface (`LocationRules::OnAlarm`, `OnTurnStart`): gatehouse portcullis, monastery chant aura, warren darkness + tunnel width, village witness-flee. Castle interior multi-faction and tower/lair boss floors land in Stages 7/9.

**6.5 — Two archetypes shipped now**
- Author full template pools for **Village** and **Beast Warren** (~15 each) to prove the pipeline breadth (humans+alarm vs beasts+tunnels). Remaining six archetypes are Stage 9 content work.

**Acceptance:** "New raid → Village or Warren → seed shown" generates varied,
connected, populated maps; same seed reproduces exactly; both archetypes feel
distinct with their signature rules active.

---

## Stage 7 — AI, Stealth & Alarms ★ Milestone C

**Goal:** enemies worth sneaking past: perception, the two-stage detection model,
alarm states, and group behavior.

### Steps

**7.1 — Perception**
- `Perception { visionRange, fovDegrees, hearingRadius }` per enemy def; vision cone check (facing-based) × light level × player conspicuousness multiplier; hearing = accumulated noise events (movement by surface, combat, thrown objects) vs radius.
- Noise events become first-class `SimEvent`s routed into stealth (`stealth.h/.cpp`).

**7.2 — Detection meter & states**
- Per-enemy awareness meter: rises in cone/on noise, decays out of stimulus. Thresholds: `Suspicious` (move to investigate last stimulus point) → `Alerted` (combat + shout: nearby allies gain awareness + may trigger location alarm).
- First-strike rule: attack from `Unaware` target state = 0 AP guaranteed hit.
- UI: per-enemy awareness pips, player visibility/noise indicator in HUD, harvest overlay toggle (wanted-part tinting, from Stage 4 flags).

**7.3 — Behavior trees (lightweight)**
- Replace `melee_rusher` with a small composable behavior system (hand-rolled BT or utility selector — keep under ~500 lines): archetypes `guard_patrol`, `guard_post`, `pack_hunter` (flank via ally-position bias), `coward` (flee to alarm point), `zealot` (frenzy under chant), `archer` (kite, min-range), `formation` (hold near sergeant; break on sergeant death), `boss_scripted` (per-boss hardcoded phases, Stage 9).
- Faction service: shared alert level, corpse-found reactions (evidence rule: found corpse ⇒ +alarm stage; *harvested* corpse ⇒ straight to Alerted).

**7.4 — Alarm state machines per location**
- Wire Stage 6's `LocationRules` to detection: village musters militia after 10 turns, gatehouse drops portcullis and reroutes extraction, monastery chant buff activates, camp has none (per GDD).
- Body dragging (1 AP/tile) and hiding (containers/dark tiles reduce find chance).

**7.5 — Beast senses & panic**
- Dogs/wolves: smell channel (radius, ×2 vs undead grafts), fear response to fire and to bear-part players (conspicuousness interactions from GDD §4.5).

**Acceptance (Milestone C):** a full-stealth village raid is possible for a low-
conspicuousness build (enter, live-harvest one target unseen, extract, zero alarm);
the same attempt with a chimera build fails believably. Guards investigate sounds,
find corpses, escalate; packs flank in the warren. *The three pillars of play —
fight, sneak, harvest — all read as intended from here.*

---

## Stage 8 — Meta Layer

**Goal:** world map, Heat, escalation clock, Grimoire research, black market, and
real save/load. The campaign becomes a campaign.

### Steps

**8.1 — World map state**
- `WorldMapState`: region map (static image + node overlay), location nodes with tier/lock state, travel = days, current date + escalation step display.

**8.2 — Heat**
- `sim/heat.h/.cpp`: two tracks (crown/church) per GDD — *behind one interface* so collapsing to one track (GDD risk §18.5) is a data change. Sources: witnessed raids, escaped witnesses (AI `coward` reaching map edge now reports), evidence left. Effects: patrol density input to spawner, village trade lockout, lair-discovery risk roll, inquisitor spawn weighting. Sinks: time, bribes (coin at black market), inquisitor kills.

**8.3 — Escalation clock**
- Weekly steps (visible on map): tier unlocks, enemy mix upgrades, inquisitor activation. All step effects in `data/escalation.json`.

**8.4 — Grimoire & research**
- `sim/research.h/.cpp` + `data/research.json` (~40 nodes): tracks (grafting technique, recipes, acclimation, resonance analysis); jobs = days + consumed specimens; parallel-slot count by room tier. Research UI as a simple tiered list (no graph viz needed for v1).
- Meta-persistence: resonance discoveries + bestiary anatomy knowledge survive run end (GDD §14) — stored in a separate `profile.json`.

**8.5 — Trophy wall & bestiary**
- Kill/harvest counters per flesh type; threshold unlocks (advanced insight = research discount + parts manifest visibility pre-kill, resolving GDD open question §18.6 in the "unlock" direction).

**8.6 — Save/load**
- `save/save.cpp`: full serialization — registry snapshot (EnTT snapshot API), map, calendar, lair, heat, research, rng streams, content-version stamp with migration hook. Save at lair (free) + save-on-exit in raid (delete-on-load). Round-trip doctest: save → load → world hash identical.

**8.7 — Events**
- Lair discovery raid (defense mission on the lair map, or the cut-list flat penalty if schedule demands), inquisitor roaming injection into raids, black-market contact (unlocked via captive-rescue opportunity).

**Acceptance:** a 5+ hour campaign file: heat visibly changes raid difficulty and
options, escalation forces forward motion, research gates open mid-run powers,
save/load is transparent. Run end → new run keeps grimoire knowledge.

---

## Stage 9 — Content Fill & Balancing

**Goal:** everything the GDD scope table lists, in data. Code changes should be rare
and small here — if content work forces code changes, the earlier stages leaked.

### Steps

**9.1 — Remaining six location archetypes** — template pools + signature rules + bosses: Bandit Camp, Monastery Crypt (revenants, ward traps), Gatehouse, Castle Interior (multi-faction servants/knights/Lord duel), Mage Tower (arcane traps, shifted-floor gimmick, Vessig phases), Sunken Lair (flood/Lungs rules, The Unfinished One — the harvest-you-back grapple).
**9.2 — Full rosters** — all 24 enemies with parts manifests; all ~90 parts; granted actions completed (force lash, twist strike, throw voice…); all 12 resonances; 14 fluids; ~55 items; arcane branch (mage flesh + conductant economy).
**9.3 — The broken state & scarring** — full GDD §14 flow with its dedicated UI moment.
**9.4 — Balancing pass** — spreadsheet-exported simulations for: ichor economy per raid cycle (GDD risk §18.1), TTK curves by tier, carry-weight pressure, escalation vs progression race. Add a headless autoplayer (random-but-legal actions) for soak testing: 1,000 generated raids, zero crashes/softlocks.
**9.5 — Tutorialization** — contextual first-time hints (first corpse → harvest prompt; first rejection fever → explanation), no separate tutorial level.

**Acceptance:** GDD §17 table fully checked off; a complete campaign is winnable and
loseable; soak tests clean.

---

## Stage 10 — Polish, Audio, Release

**10.1 — Audio system** — `engine/audio.h/.cpp` on SDL3 audio streams: SFX events mapped from `SimEvent`s, ambient beds per location, alarm-state soundscapes, the per-flesh-type idle layers and the graft sound (GDD §16), lair theme with conspicuousness-driven degradation (stem crossfade).
**10.2 — Visual polish** — final sprite pass, lighting/darkness rendering, hit effects, screen shake budget (subtle), UI skin pass (surgical field-notes aesthetic per GDD §15).
**10.3 — UX hardening** — full keyboard-only audit, rebinding UI, colorblind-safe status palette, text scaling, `strings.json` sweep for localization readiness.
**10.4 — Performance & stability** — profile (target: 144 fps render, <5 ms worst sim apply on generated maps), memory audit of registries, crash reporter (minidump + log).
**10.5 — Release engineering** — Windows cross-build or native CI runner, itch/Steam depot layout, settings file (window/vsync/volume), version stamping, demo build flag (2 archetypes, 1 week clock cap).

---

## Milestone Summary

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

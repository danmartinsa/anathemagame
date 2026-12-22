# FLESHGOLEM: ANATHEMA

> *The Church has a word for what you are. They whisper it at your excommunication,*
> *they carve it above the pyres they build for your kind:* **anathema**.
> *Let them. You have work to do — and they have such wonderful hands.*

A turn-based tactical roguelite of medieval body horror. You are a heretic surgeon
in a plague-broken duchy, raiding villages, bandit camps, beast warrens, and crypts —
not for gold, but for **flesh**. Everything that bleeds is a donor. Everything you
take can become part of you.

There is no XP bar. There are no levels. There is only the table in your cellar,
the knife in your hand, and the slow, wet question the game keeps asking:

**What are you becoming?**

---

## The Practice

- **The body is the build.** Sixteen graft slots — limbs, organs, eyes, spine.
  Your character sheet is an anatomy diagram, and every stat you have is derived
  from what you've stitched into it. A soldier's conditioned arm. A wolf's jaw.
  A revenant's tireless legs, still cold.

- **Kill carefully.** Fire ruins hide. Bludgeons pulp the organs. Two clean
  wounds and patience spoil less than a flurry — so the *optimal* kill is often the
  slower one.
  Organs must be taken while the donor is still dying. Field surgery, mid-combat,
  while the garrison hunts you through the dark.

- **Everything decays.** Flesh rots without cold storage. Grafts reject without
  Binding Ichor. Wounds fester, equipment shatters, and every six days the world
  turns another notch against you. Stand still and it will bury you.

- **The lair is your sanctum.** An abandoned watermill above a flooded cellar:
  atelier, forge, alchemical vat, cold storage, grimoire. Heal. Brew. Graft.
  Research. Walk back out as something the old prayers have no name for.

- **They will notice.** Witnesses talk. Corpses are found — and *harvested* corpses
  are remembered. Heat rises, patrols thicken, and sooner or later the hunters
  find your door.

*This describes the planned game. See [Status](#status) for what exists today.*

## The Instruments

| | |
|---|---|
| Language | C++20 |
| Platform layer | [SDL3](https://libsdl.org) + SDL3_ttf |
| ECS | [EnTT](https://github.com/skypjack/entt) |
| Math | [glm](https://github.com/g-truc/glm) |
| Build | CMake ≥ 3.24 — system packages preferred, FetchContent fallback |

No engine middleware. By design, the simulation is headless, deterministic, and seeded —
the renderer only watches.

## The Procedure

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
./build/fleshgolem
```

One-liner:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build --parallel && ./build/fleshgolem
```

Dependencies resolve automatically: installed system packages for SDL3, EnTT, glm,
and SDL3_ttf are used when found; otherwise they are fetched and built from source.

## The Grimoire

| Document | Contents |
|----------|----------|
| [`docs/GDD.md`](docs/GDD.md) | Game design v0.3 — start here. Rules, prototype, 1.0 scope, and what changed |
| [`docs/COMBAT_FLOW.md`](docs/COMBAT_FLOW.md) | How a fight should play, the simulated odds, and what to test |
| [`docs/ENEMIES.md`](docs/ENEMIES.md) | The twelve enemies: stats, behavior, tells, counters, and later ideas |
| [`docs/LEVELS.md`](docs/LEVELS.md) | The prototype map and ten levels: layouts, exploration, enemy placement |
| [`docs/TECHNICAL_MASTER_PLAN.md`](docs/TECHNICAL_MASTER_PLAN.md) | Architecture, core systems, and staged roadmap for GDD v0.3. Where they disagree on a rule, the GDD wins |
| [`docs/IMPLEMENTATION_PLAN.md`](docs/IMPLEMENTATION_PLAN.md), [`docs/TECH_CORE_SYSTEMS.md`](docs/TECH_CORE_SYSTEMS.md) | Superseded by the master plan; kept for history |

## Status

**Pre-alpha — movement testbed.** A character walks around a small fixed room with
eight-directional grid movement, animation, collision, and a follow camera. There are
no turns, combat, or flesh yet.

Next is a small prototype that closes the core loop (raid, harvest, graft, raid again)
before any more content is built:

1. **Turns** — headless simulation with tests, action points, one enemy, basic save/load
2. **Combat and harvest** — three enemies, body zones, part quality
3. **Closed loop** — eight body slots, grafting, rejection, a menu lair
4. **Playtest** — the results decide whether the full game gets built

Details are in [GDD §17](docs/GDD.md#17-scope-prototype-and-10).

## Credits

Prototype art: [DawnLike](assets/sprites/dawnlike/SOURCE.md) by DragonDePlatino, with
the DawnBringer palette by DawnBringer, under CC-BY-SA 3.0.

## License

Copyright © 2026 Danilo Martins de Araujo. All rights reserved. The code and design
documents are published for reading only; no license to reuse them is granted.

Third-party assets keep their own licenses:
[DawnLike](assets/sprites/dawnlike/LICENSE.txt), [Liberation Sans](assets/fonts/LICENSE.txt).

---

*No gods. No kings. Only meat — and the discipline to shape it.*

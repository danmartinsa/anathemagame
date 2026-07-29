# FLESHGOLEM: ANATHEMA

> *The Church has a word for what you are. They whisper it at your excommunication,*
> *they carve it above the pyres they build for your kind:* **anathema**.
> *Let them. You have work to do — and they have such wonderful hands.*

A turn-based tactical roguelite of medieval body horror. You are a heretic surgeon
in a plague-broken duchy, raiding castles, mage towers, crypts, and villages —
not for gold, but for **flesh**. Everything that bleeds is a donor. Everything you
take can become part of you.

There is no XP bar. There are no levels. There is only the table in your cellar,
the knife in your hand, and the slow, wet question the game keeps asking:

**What are you becoming?**

---

## The Practice

- **The body is the build.** Thirty-one graft slots — limbs, organs, eyes, spine.
  Your character sheet is an anatomy diagram, and every stat you have is derived
  from what you've stitched into it. A knight's conditioned arm. A wolf's jaw.
  A mage's conducting hands, still warm.

- **Kill carefully.** Fire ruins hide. Bludgeons pulp the organs. The parts you
  want survive a piercing kill — so the *optimal* strike is often the harder one.
  Organs must be taken while the donor is still dying. Field surgery, mid-combat,
  while the garrison hunts you through the dark.

- **Everything decays.** Flesh rots without cold storage. Grafts reject without
  Binding Ichor. Wounds fester, equipment shatters, and every seven days the world
  turns another notch against you. Stand still and it will bury you.

- **The lair is your sanctum.** An abandoned watermill above a flooded cellar:
  atelier, forge, alchemical vat, cold storage, grimoire. Heal. Brew. Graft.
  Research. Walk back out as something the old prayers have no name for.

- **They will notice.** Witnesses talk. Corpses are found — and *harvested* corpses
  are remembered. Heat rises with crown and Church alike, patrols thicken, and one
  day an Inquisitor starts walking your roads.

## The Instruments

| | |
|---|---|
| Language | C++20 |
| Platform layer | [SDL3](https://libsdl.org) + SDL3_ttf |
| ECS | [EnTT](https://github.com/skypjack/entt) |
| Math | [glm](https://github.com/g-truc/glm) |
| Build | CMake ≥ 3.24 — system packages preferred, FetchContent fallback |

No engine middleware. The simulation is headless, deterministic, and seeded —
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
| [`docs/GDD.md`](docs/GDD.md) | Full game design — pillars, the flesh system, fluids, combat, locations, the lair, progression |
| [`docs/IMPLEMENTATION_PLAN.md`](docs/IMPLEMENTATION_PLAN.md) | Staged build plan, Stage 0 through release, with milestones and acceptance criteria |
| [`docs/TECH_CORE_SYSTEMS.md`](docs/TECH_CORE_SYSTEMS.md) | Technical design — scene generation, grid movement, player control, enemy AI |

## Status

**Pre-alpha — design complete, engine scaffold standing, first incision pending.**

The application shell runs, the documents are written, and Stage 0 (engine
foundations) is next on the table.

---

*No gods. No kings. Only meat — and the discipline to shape it.*

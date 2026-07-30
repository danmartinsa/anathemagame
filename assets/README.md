# Assets

Runtime asset tree for FLESHGOLEM: ANATHEMA. Content (JSON game data) lives in
`data/` instead — see `docs/TECHNICAL_MASTER_PLAN.md` §1 principle 5. This
directory is images/fonts/audio only.

```
assets/
├── fonts/              UI text font (LiberationSans) — engine/text.h
└── sprites/
    └── dawnlike/        imported third-party tileset — see its SOURCE.md
        ├── Characters/  actors: player classes, monsters, animals (2-frame anim pairs)
        ├── Objects/     terrain: walls, floors, doors, decor, traps, trees
        ├── Items/       weapons, armor, consumables, loot icons
        ├── GUI/         panel/button sheets + bitmap fonts
        ├── _reference/  non-runtime preview images (not loaded by the game)
        ├── LICENSE.txt  CC-BY-SA 3.0 terms + attribution obligations
        └── SOURCE.md    provenance, what was/wasn't imported, manifest convention
```

Each `.png` sprite sheet under `sprites/` has a sibling `.json` atlas
manifest (`{"name": {"x":.., "y":.., "w":.., "h":..}}`) — see
`sprites/dawnlike/SOURCE.md` for how those are generated and regenerated.

## Not yet present

- **`sprites/fleshgolem/`** — first-party art (custom chimera-limb sprites,
  anything DawnLike doesn't cover) will get its own subfolder here once it
  exists. Don't pre-create an empty one; add it when there's content.
- **`audio/`** — SFX and music land in Stage 10
  (`docs/TECHNICAL_MASTER_PLAN.md` §29.1); same rule, create it with content.

## License hygiene

Every third-party asset folder under `sprites/` must carry its own
`LICENSE.txt` (see `fonts/LICENSE.txt` for the existing pattern) and,
if non-trivial, a `SOURCE.md` recording where it came from and what
obligations it carries. Check a new pack's license *before* importing it —
some require attribution, some are share-alike, some restrict commercial use.

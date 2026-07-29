# FLESHGOLEM: ANATHEMA — Game Design Document

**Version:** 0.1 (internal draft)
**Genre:** Turn-based tactical RPG / extraction roguelite
**Perspective:** Overhead grid, square tiles
**Primary reference:** Quasimorph. Secondary: XCOM (limb/aim economy), Darkwood (tone), Project Zomboid (body simulation depth)
**Platform target:** PC (Linux/Windows), keyboard + mouse
**Engine:** Custom C++20 / SDL3

---

## Table of Contents

1. [Vision](#1-vision)
2. [World & Tone](#2-world--tone)
3. [Core Loop](#3-core-loop)
4. [The Body Schema](#4-the-body-schema)
5. [The Flesh System](#5-the-flesh-system)
6. [Bodily Fluids & Serums](#6-bodily-fluids--serums)
7. [Combat](#7-combat)
8. [Stealth & Detection](#8-stealth--detection)
9. [Equipment](#9-equipment)
10. [Raid Locations](#10-raid-locations)
11. [Enemy Design](#11-enemy-design)
12. [The Lair](#12-the-lair)
13. [Progression & Economy](#13-progression--economy)
14. [Time, Death & Permanence](#14-time-death--permanence)
15. [UI & UX](#15-ui--ux)
16. [Audio Direction](#16-audio-direction)
17. [Content Scope for 1.0](#17-content-scope-for-10)
18. [Design Risks & Open Questions](#18-design-risks--open-questions)

---

## 1. Vision

### 1.1 Pitch

A turn-based tactical roguelite set in a decaying medieval world. You are a heretic
surgeon — part scholar, part predator — who raids castles, mage towers, villages, and
beast warrens not for gold, but for **flesh**. Everything you kill is a potential donor.
You graft what you take onto your own body: a knight's conditioned arm, a wolf's jaw,
a mage's conducting hands, a wyrm's scaled hide. Between raids you retreat to your
hidden lair to operate on yourself, brew serums from harvested organs, forge and repair
equipment, and research techniques from your grimoire.

You do not level up. You are **assembled**.

### 1.2 Design pillars

Every feature must serve at least one pillar. Features serving none get cut.

| # | Pillar | Meaning |
|---|--------|---------|
| P1 | **The body is the build** | No XP, no classes, no skill trees on the character. All player power comes from grafted flesh, equipment, and researched technique. The character sheet *is* the anatomy diagram. |
| P2 | **Harvest is the reward** | Loot is secondary. The most valuable thing any enemy carries is itself. Combat decisions should constantly weigh "kill efficiently" against "kill *carefully* so the parts survive." |
| P3 | **Everything decays** | Flesh rots, equipment breaks, wounds fester, heat rises, the world escalates. Stasis is death. The player is always triaging. |
| P4 | **Adaptation fantasy, not power fantasy** | The player should feel like a careful craftsperson operating at the edge of what is survivable. Wins come from preparation and creative self-modification, not from stat inflation. |
| P5 | **Legible consequences** | Turn-based, deterministic where possible. Every action has a clear, inspectable outcome. Randomness exists in generation and hit resolution, never in rules. |

### 1.3 Player fantasy

"I know what this raid demands. I have grafted the right body for it. What I bring back
will make the next body possible." The horror is ambient — the player *is* the monster
the villagers whisper about, and the game never lets them forget it, but never punishes
them morally with mechanics. The judgment is aesthetic, not systemic.

### 1.4 What this game is not

- Not a colony sim: the lair is a workshop, not a settlement to defend (lair discovery is a fail-forward event, not a tower defense).
- Not a story-driven RPG: narrative is environmental and systemic. No dialogue trees in v1.0.
- Not a grand-strategy layer: the world map is a target list with pressure mechanics, not a conquest map.

---

## 2. World & Tone

### 2.1 Setting

A late-medieval European analog, roughly a duchy-sized region — three or four days'
travel across. The Great Plague ended a generation ago and broke everything: the
kingdom fractured, the Church lost its monopoly on defining what is human, and the
line between medicine and sorcery collapsed in the plague hospitals. Flesh-work —
the grafting of living tissue between bodies — emerged from that collapse. The Church
burns practitioners. Nobles fund them in secret. You are the most advanced one alive,
and you experiment only on yourself.

**No high fantasy.** Magic is rare, contested, industrial-feeling where it exists
(bound constructs, warded doors, alchemical light). No glowing swords. No chosen one.

### 2.2 The region (world map anchors)

- **The Weald** — old forest, beast warrens, the player's hidden lair.
- **Three villages** — Marsh End, Cobb's Ford, Aldergate. Sources of common flesh, food, and low-grade materials. Raiding them raises Heat fastest.
- **Greyspire Castle** — seat of the local lord. Gatehouse and interior are separate raid locations.
- **The Monastery of the Closed Eye** — its crypt predates the order. Source of undead flesh and the Church's attention.
- **Vessig's Tower** — a living mage's tower. Constructs, apprentices, arcane materials.
- **The Sunken Lair** — a *dead* mage's lair, half-flooded. Endgame location; the previous flesh-mage worked here, and what he left is still moving.

### 2.3 Tone references

- **Darkwood** — dread from half-understood things, not jump scares.
- **Quasimorph** — looting as archaeology; body modification with real cost.
- **Scorn / Cronenberg** — flesh as material, presented clinically rather than as gore spectacle.
- **A Plague Tale** — medieval decay texture.

Grotesque is **atmosphere**, not spectacle. The wet sound of one graft procedure lands
harder than fountains of blood.

---

## 3. Core Loop

```
┌─────────────────────────────────────────────────────────────┐
│                                                             │
│   LAIR PHASE                    RAID PHASE                  │
│   (slow, methodical)            (tense, turn-based)         │
│                                                             │
│   heal / rest          ──►      travel (advances time)      │
│   graft flesh                   infiltrate (stealth start)  │
│   brew serums                   fight / avoid / manipulate  │
│   craft & repair gear           HARVEST flesh & organs      │
│   research grimoire             loot equipment & reagents   │
│   choose next target   ◄──      EXTRACT (carry-limited)     │
│                                                             │
└─────────────────────────────────────────────────────────────┘
```

### 3.1 Loop cadence

- One full loop (lair → raid → return) represents 2–6 in-game days.
- A raid is 15–40 minutes of real time. A lair phase is 5–15 minutes.
- A full run (campaign) to the final location: 15–30 hours first time.

### 3.2 The three currencies of every decision

1. **Time** — flesh degrades, wounds fester, the world escalates on the calendar.
2. **Body integrity** — HP is distributed across parts; damage has location.
3. **Carry weight** — you cannot take everything. A wolf carcass is 40 kg. Choose.

### 3.3 Failure forward

Failed raids still return *something* (whatever was harvested before retreat). Retreat
is always mechanically available from the entry zone. The punishing outcomes are being
**broken** (near-death; see §14) or **losing time** while carrying nothing.

---

## 4. The Body Schema

The player character has **no base stats**. Every capability is derived from what
occupies the body's slots. This is the character sheet, the equipment screen, and the
health readout, all at once.

### 4.1 External graft slots (16)

| Slot | Count | Governs |
|------|-------|---------|
| Head | 1 | Perception radius, bite attacks (if jawed flesh), critical-hit vulnerability |
| Neck | 1 | Bleed-out speed, vocal abilities, decapitation resistance |
| Shoulder L/R | 2 | Carry capacity, charge attacks, armor mounting |
| Arm L/R | 2 | Melee damage, weapon requirements (2-handed needs both arms functional) |
| Hand L/R | 2 | Grip (weapon quality usable), fine work (lockpicking, field surgery), claw attacks |
| Torso | 1 | Total HP pool contribution (largest), organ protection, armor core |
| Hip & Groin | 1 | Movement AP cost, balance (knockdown resistance) |
| Thigh L/R | 2 | Sprint, kick attacks, carry capacity |
| Shin L/R | 2 | Move speed, silence of movement |
| Foot L/R | 2 | Terrain penalty reduction, climbing, silence |

### 4.2 Internal organ slots (15)

| Organ | Count | Governs |
|-------|-------|---------|
| Heart | 1 | Stamina regeneration per turn, bleed-out timer, serum circulation speed |
| Lungs | 2 | Sprint duration, resistance to gas/smoke, underwater turns |
| Liver | 1 | Toxin processing, serum side-effect severity, alcohol/venom resistance |
| Stomach | 1 | What can be eaten (raw flesh? carrion?), food efficiency |
| Kidneys | 2 | Passive toxin bleed-off rate, serum duration |
| Spleen | 1 | Infection resistance, blood quality (affects Binding Ichor brewed from own blood) |
| Spine (upper/mid/lower) | 3 | Paralysis thresholds, twist attacks, load-bearing |
| Eyes | 2 | Vision range, night vision, accuracy at range |
| Ears | 2 | Sound detection radius, initiative bonus |
| Brain stem | 1 | **Never replaceable.** The self. Damage here = death regardless of mode |
| Vocal tract | 1 | Mimicry (lure guards), beast calls, intimidation |

### 4.3 Part state

Every part (slot occupant) tracks:

- **HP** — local hit points. At 0, the part is *destroyed* (arm: useless; heart: death).
- **Condition %** — long-term quality. Degrades with damage taken, poor surgery, rejection, and time (slowly). Below 30%: impaired (stat output halved). Below 10%: **necrotic** — deals systemic infection damage each day until removed or treated.
- **Rejection %** — only for grafted (non-native) parts. See §5.4.
- **Scarred flag** — parts lost to the broken state leave scarred stumps: graftable, but grafts there start at −15% condition.

### 4.4 Derived stats (computed, never stored)

`MaxHP`, `AP per turn`, `Carry capacity`, `Move cost`, `Melee damage bonus`,
`Accuracy`, `Perception radius`, `Noise per step`, `Conspicuousness`,
`Toxin resistance`, `Infection resistance`, `Stamina regen`.

Each is a sum/formula over the contributing parts' stats × condition. **Design rule:**
any derived stat must be explainable in one tooltip: "Move cost 0.9 AP = base 1.0 ×
(wolf thighs 0.85) × (human shins 1.05)".

### 4.5 Conspicuousness

A 0–100 derived stat: how obviously inhuman you look. Human flesh contributes 0;
predator limbs ~8 each; visible chimeric parts ~20. Affects:

- Guard detection radius multiplier (§8).
- Village vendor access (above 40, villages are raid-only — no trade).
- Certain enemy behaviors (dogs panic; zealots enter frenzy).

Clothing/armor can mask up to 30 points at a movement penalty (heavy cloak).

---

## 5. The Flesh System

The central gimmick. Every living (or once-living) enemy is a parts catalog.

### 5.1 Flesh types

| Type | Sources | Str | Resil | Regen | Rejection | Signature traits |
|------|---------|-----|-------|-------|-----------|------------------|
| **Human (common)** | Peasants, bandits | ▪▪ | ▪▪ | ▪▪▪ | Low | Baseline. Cheap to maintain. Conspicuousness 0. |
| **Human (conditioned)** | Soldiers, knights, monks | ▪▪▪ | ▪▪▪ | ▪▪ | Low | +Str/Resil over common. Knights' parts arrive damaged (you fought them). |
| **Predator** | Wolf, bear, lynx | ▪▪▪▪ | ▪▪▪ | ▪▪ | Medium | High Str. Jaw = bite attack. **Rage instinct:** below 25% total HP, forced +damage/−defense stance unless resisted. |
| **Prey** | Deer, pig, goat | ▪ | ▪ | ▪▪▪▪▪ | Low | Outstanding regen, light weight. Fails under load (breaks first when overloaded). |
| **Avian** | Eagle, vulture, crow | ▪ | ▪ | ▪▪▪ | Medium | Hollow bones: −weight, −fall damage. Eyes: best-in-slot vision. Talon hands. |
| **Reptile** | Serpents, cave lizards | ▪▪ | ▪▪▪▪ | ▪ | Medium | Scales: slash resist. Venom immunity. **Cold-sluggish:** −1 AP in cold environments. |
| **Undead** | Crypt revenants | ▪▪ | ▪▪▪▪ | none | High | Never regenerates, never fatigues, feels no pain (no impairment until destroyed). Carrion smell: dogs detect at 2× range. |
| **Magical beast** | Chimeras, bound wyrms | ▪▪▪▪▪ | ▪▪▪▪ | ▪▪▪ | High | Best raw stats. **Unstable:** each week, small chance of mutation (roll on mutation table — can be good). |
| **Mage** | Apprentices, tower mages | ▪▪ | ▪▪ | ▪▪ | Very high | The only flesh that conducts arcane force. Required for any casting-adjacent ability. Goes **dormant** without Arcane Conductant upkeep. |

### 5.2 Harvesting (in the field)

- **Requires:** target incapacitated (0 HP or grappled+pinned) and a surgical kit equipped.
- **External parts** (limbs, hide, jaw): 3 AP per part, from a *dead* target. Part quality = target's part condition at death × kit quality × your Hands' fine-work stat.
- **Internal organs:** must be extracted while the donor is **dying, not dead** (the ~3-turn window between incapacitation and bleed-out), or within 2 turns of death for hardy organs (liver, kidneys). 5 AP. This is the game's signature risk: field surgery in a hostile room.
- **Butchery penalty:** killing with fire, crushing blunt trauma, or explosions damages the parts. Piercing kills preserve best. (Pillar P2: kill *carefully*.)
- Harvested parts have **freshness**: 24h raw, then condition decays 10%/day. Cold storage at the lair slows this (§12).

### 5.3 Grafting (at the lair, Flesh Atelier)

A graft procedure needs: the part, **Binding Ichor** (consumed), surgical tool tier ≥
part tier, and **time** (advances the calendar):

| Procedure | Time | Failure risk (base) |
|-----------|------|---------------------|
| External graft, same-type replacement (human→human arm) | 0.5 day | 2% |
| External graft, cross-type (wolf arm on human shoulder) | 1 day | 8% |
| Internal organ, compatible | 1.5 days | 10% |
| Internal organ, cross-type or magical | 3 days | 20% |
| Removal (back to scarred stump) | 0.5 day | 1% |

Failure = part destroyed + slot damaged (condition −25%) + infection risk. Risk is
reduced by Atelier upgrades, technique research, and Quickening Broth pre-dosing.
**The player always sees the exact final percentage before confirming.** (Pillar P5.)

### 5.4 Rejection

Every non-native part accrues Rejection % daily (rate by flesh type, reduced by Spleen
quality and technique research). Thresholds:

- **25%** — fever: −10% all derived stats.
- **50%** — the part is impaired (as if condition < 30%).
- **75%** — systemic: 3 HP/day damage, spreading condition loss to adjacent slots.
- **100%** — the part dies (necrotic) and must be removed.

**Binding Ichor** (§6) resets a part's rejection to 0 — this is the maintenance
treadmill that keeps human flesh relevant (it needs almost none) and makes an
all-chimera build an expensive, ichor-hungry lifestyle. Research can *permanently
acclimate* one part type per research track (endgame).

### 5.5 Resonance (set bonuses)

Adjacent slots of the same flesh type link:

- Wolf shoulder + wolf arm: **Predator Linkage** — +20% melee damage on that arm, +1 reach on claw attacks.
- Both legs full reptile: **Scaled Gait** — slash resist on lower body, immune to caltrops.
- 3+ avian parts: **Hollow Frame** — carry −15% but fall damage −75%, +1 tile jump.
- Full undead limb set: **Deathless March** — no fatigue, no pain impairment, but regen 0 and Ichor upkeep doubled.
- Mage hands ×2: **Conduit** — unlock two-handed arcane channeling (tier-3 arcane actions).

Resonances are **discovered** (shown as "???" until first assembled) and then recorded
in the Grimoire permanently across runs.

### 5.6 Flesh improvement

Parts can be *worked on* at the Atelier without replacing them:

- **Toughening** (reagents + 0.5 day): +10% max condition, up to +30%. Adds visible scarring (+2 conspicuousness each).
- **Splicing** (endgame research): merge two same-slot parts into one hybrid carrying a chosen trait from each. Destroys both originals on failure (15%).
- **Purging** (leeches + 0.5 day): −30% rejection on one part without Ichor cost. Cheap, slow.

---

## 6. Bodily Fluids & Serums

Brewed at the Alchemical Vat from harvested organs and reagents. Fluids are the
"consumables" layer and the primary *sink* for organ parts you don't graft.

### 6.1 Core fluids

| Fluid | Recipe core | Effect | Notes |
|-------|------------|--------|-------|
| **Binding Ichor** | Fresh blood (any) + bonewort | Resets one part's rejection to 0 | The economy's keystone. Own-blood brewing costs 5 HP. |
| **Iron Salt Wash** | Iron filings + salt + fat | Applied to wound: stops bleed, prevents infection. No healing | Cheap. Field kit essential. |
| **Quickening Broth** | Prey marrow (fresh <1 day) | 2× natural regen for 2 days; −graft failure risk if dosed before surgery | Freshness-gated: creates "brew it now" pressure after warren raids. |
| **Rage Serum** | Predator adrenal gland | Combat: +40% melee dmg, −30% defense, fear immune, 4 turns. 1 AP to drink | Overdose (2 in one raid): forced rage instinct for rest of raid. |
| **Nightmare Sap** | Human pineal (executed criminals valued) | Night vision + no sleep need, 2 days | Side effect: −Sanity-adjacent "composure"; hallucinated sounds at low composure. |
| **Stone Blood** | Reptile blood + chalk | +50% slash/pierce resist for 5 turns; move cost +0.3 AP | The "tank potion." |
| **Arcane Conductant** | Mage bile, crystallized | Upkeep: keeps mage flesh active for 7 days | Only from mage-line enemies. Gate on the whole arcane branch. |
| **Wyrm Ash Tincture** | Magical beast organ + fire | Permanently +1 mutation roll on one magical part (choose from 2 results) | Turns instability into a controlled gamble. |

### 6.2 Rules

- Brewing takes 0.25–1 day per batch; batch size scales with Vat tier.
- Potency scales with reagent freshness and Vat tier.
- The **Liver** governs side-effect severity; the **Kidneys** govern duration; the **Heart** governs onset speed (turns until effect in combat). Organ choices thus shape a "serum build."
- Max 2 active serums simultaneously (blood saturation). A third forces the oldest out with a toxin backlash.

---

## 7. Combat

### 7.1 Structure

- Square grid, 8-directional movement. Turn-based, side-sequential: **player acts →
  each enemy faction group acts** in initiative order. No overwatch in v1.0.
- Player AP pool: base 6, modified by legs/heart/serums (soft range 4–9).
- All rules deterministic; only hit resolution and generation roll dice. Hit chances
  always displayed before committing.

### 7.2 Action economy

| Action | AP | Notes |
|--------|----|----|
| Move 1 tile | 1 (1.5 diagonal) | Modified by leg stats, terrain, load |
| Melee attack | 2 | Weapon or natural (claw/bite from grafts) |
| Ranged attack | 2 | Bow/crossbow/thrown; ammo tracked |
| Aim | 1 | +15% hit on next attack, stacks once |
| Target limb | +1 on attack | Choose enemy body zone (§7.3) |
| Guard | 1 | 50% damage reduction until next player turn |
| Grapple | 2 | Contested by Str; pinned target can't act; enables live harvest |
| Consume serum | 1 | Onset delay per Heart stat |
| Use item / interact | 1–2 | Doors, levers, bandages |
| **Harvest (external)** | 3 | Dead target, adjacent, surgical kit |
| **Harvest (organ)** | 5 | Dying/fresh target — the risk play |
| Sprint (toggle) | — | Move cost −0.5, noise ×3, costs stamina |

### 7.3 Limb targeting

Enemies use the same body schema (simplified for beasts). Zones: head / torso /
arms / legs. Targeted shots cost +1 AP and take an accuracy penalty by zone size:

- **Arm destroyed** → weapon dropped; humanoid morale check.
- **Leg destroyed** → grounded; cannot flee; move 1 tile/turn crawl.
- **Head hit** → ×2.5 damage, but −40% accuracy; heavy helm negates.
- **Torso** (default, no AP surcharge) → largest zone, protects organs behind armor.

**Harvest-aware targeting:** the UI marks which zones hold parts you've flagged as
wanted (e.g., "wolf jaw — head zone"). Destroying a zone ruins its parts. The optimal
kill for harvesting is often the *harder* shot. (Pillar P2.)

### 7.4 Damage types

`Slash / Pierce / Blunt / Bite / Claw / Burn / Arcane / Toxin`

- Resistances come from flesh + armor, summed per zone.
- Burn ruins harvestable parts in the affected zone. Blunt damages organs through
  intact skin (organs harvested from bludgeoned corpses: −30% condition).
- Arcane can only be dealt/absorbed by mage flesh or warded equipment.
- Toxin bypasses armor entirely; countered by liver/kidneys/reptile flesh.

### 7.5 Wounds & statuses

Hits can inflict: **Bleeding** (HP/turn until bandaged/Iron Salt), **Fracture**
(part impaired until lair treatment), **Infection** (starts post-raid if untreated
wounds; daily condition loss), **Knockdown**, **Stun**, **Fear** (enemies mostly),
**Pain** (accuracy penalty, scales with damaged parts; undead flesh ignores).

### 7.6 The player's aggression toolkit is body-derived

Examples of graft-granted combat actions (this is where P1 pays off):

- Wolf jaw: **Bite** (2 AP, high damage, causes fear in animals, hands stay free).
- Bear arm: **Maul** (3 AP, blunt+claw, knockdown chance).
- Serpent spine (mid): **Twist strike** — attack any adjacent tile without turning.
- Eagle eyes: +2 vision, +20% ranged accuracy beyond 5 tiles.
- Mage hand: **Force lash** (2 AP + conductant charge, 3-tile arcane pull/push).
- Vocal tract (mimic): **Throw voice** — create a sound marker guards investigate.

---

## 8. Stealth & Detection

- Raids begin unalerted unless Heat dictates otherwise. Enemies have **vision cones**
  (range × conspicuousness multiplier) and **hearing radii** (your noise per step ×
  surface material).
- Detection is a 2-stage meter per enemy: *suspicious* (investigates) → *alerted*
  (combat, may raise location alarm).
- **Alarm states** are per-location: e.g., castle gatehouse drops the portcullis
  (extraction route changes); monastery starts bell-chanting (enemy buff aura);
  village militia musters after 10 turns.
- First strike from unalerted state: free action (0 AP) and guaranteed hit.
- Light matters: torches, lanterns, night raids. Nightmare Sap / avian or predator
  eyes enable dark raids; most human enemies carry light or hug lit areas.
- Bodies are evidence. Guards finding a corpse (or a *harvested* corpse — worse)
  escalate the alarm state. Corpses can be dragged (1 AP/tile) or hidden.

---

## 9. Equipment

Equipment is the **temporary** layer (Pillar P3): it breaks, it's lost on being
broken, and it's always replaceable. Flesh is the build; gear is the loadout.

### 9.1 Weapons

| Class | Examples | Notes |
|-------|----------|-------|
| Blades | Knife, falchion, arming sword | Slash/pierce. Knife doubles as surgical backup (−1 tier). |
| Hafted | Club, mace, woodaxe, warhammer | Blunt/slash. Cheap. Ruins harvests. |
| Polearms | Spear, billhook | Reach 2. Pierce preserves parts. |
| Ranged | Sling, hunting bow, crossbow | Ammo crafted/looted. Crossbow: high damage, 2 AP reload. |
| Alchemical | Fire flask, choke-gas bladder, leech bomb | Crafted at the Vat. Gas respects Lungs stat. |

Quality tiers: **rough / forged / masterwork** (damage, durability, accuracy).
Some weapons have flesh requirements: two-handed needs both arms ≥ functional;
masterwork grips need Hands fine-work ≥ threshold; a mage's rod needs mage flesh.

### 9.2 Armor

- Armor occupies external body zones **on top of** flesh. Non-human-shaped grafts
  need **custom fitting** (Forge upgrade + leather/time) or the zone goes unarmored.
- Types: padded cloth, leather, mail, plate pieces, and **grown armor** (endgame:
  toughened hide grafts that count as both flesh and armor).
- Armor has durability; hits degrade it before flesh. Repair at the Forge.

### 9.3 Tools & kits

Surgical kit (tiers 1–3; gates what you can harvest), lockpicks, rope & grapnel,
lantern/hooded lantern, bandage roll, butcher's satchel (+flesh freshness in field),
heavy cloak (masks conspicuousness), snare kit.

### 9.4 Weight

Hard carry limit from shoulders/torso/thighs. Encumbrance bands: normal / strained
(+0.25 AP move) / overloaded (+0.75 AP move, no sprint, noise ×2). A full extraction
haul should *usually* put the player in strained — walking home heavy is the design.

---

## 10. Raid Locations

Eight archetypes, procedurally instantiated per visit (hand-authored room templates +
procedural assembly, Quasimorph-style). Every location: 2+ floors, 1 entry zone
(= extraction zone), optional secondary exits discoverable inside.

| # | Location | Tier | Enemies | Signature harvest | Signature risk |
|---|----------|------|---------|-------------------|----------------|
| 1 | **Peasant Village** | 1 | Farmers, militia, priest, dogs | Common human flesh, livestock organs | Low combat threat, highest Heat gain; witnesses flee to report |
| 2 | **Bandit Camp** | 1–2 | Brigands, hired swords, war dogs | Scarred human flesh, weapons, coin | No Heat (nobody mourns bandits); open brutal combat, no alarm structure |
| 3 | **Beast Warren** | 2 | Wolves, cave bear, giant rats, alpha | Prime predator/prey parts; zero equipment | Tunnels (no reach weapons), pack AI, darkness |
| 4 | **Monastery Crypt** | 2 | Monks, zealot guards, revenants | Undead flesh, pineal stock, relics (sell/research) | Ward traps; chant aura buffs enemies; Church Heat is separate & meaner |
| 5 | **Castle Gatehouse** | 2–3 | Guards, sergeant, archers, dogs | Conditioned flesh, iron gear, crossbows | Alarm = portcullis; rotating patrols; murder-holes |
| 6 | **Castle Interior** | 3 | Knights, court mage, servants, the Lord | Noble & knight flesh, court mage tissue, treasury | Multi-faction (servants flee, knights hunt); Lord duel mechanics |
| 7 | **Mage Tower (Vessig's)** | 3–4 | Apprentices, constructs, summons, Vessig | Mage flesh, conductant stock, beast organs, grimoire pages | Arcane traps, teleport-shifted floor layouts, boss with phases |
| 8 | **The Sunken Lair** | 4 | Flesh abominations, the Unfinished One | Chimeric flesh, splicing knowledge, campaign end | Semi-flooded (Lungs matter), enemies use YOUR mechanics against you |

### 10.1 Generation rules

- Each location archetype has a **room template pool** (hand-authored 2D layouts with
  spawn/loot/trap markers) and a **graph grammar** (which rooms connect to which).
- Fixed per-archetype: entry room, "prize" room (guaranteed signature harvest/loot),
  boss/miniboss placement rules.
- Difficulty dials per visit: Heat level → patrol count; calendar week → enemy tier
  mix; prior raids on same location → fortification (barricades, extra dogs, hired
  hunters).

### 10.2 Objectives

Default objective is always self-set (harvest & extract), but each visit rolls 0–2
**opportunities**: a caged beast (free exotic donor), a captive (rescue → contact/
vendor unlock), a rival flesh-crafter's cache, a Church inquisitor visiting (kill =
big Heat drop with the crown, big rise with the Church).

---

## 11. Enemy Design

### 11.1 Enemies are donors first

Every enemy definition includes its **parts manifest** (what it yields, at what
quality) alongside combat stats. The bestiary screen shows both: threat on the left,
anatomy on the right.

### 11.2 Roster (v1.0 — 24 types)

**Humans:** Farmer, Militiaman, Brigand, Hired Sword, Village Priest, Monk,
Zealot Guard, Castle Guard, Archer, Sergeant, Knight, Servant (non-combat),
Court Mage, Apprentice, Inquisitor (elite roamer), Lord (unique), Vessig (unique).

**Beasts:** War Dog, Wolf, Giant Rat, Cave Bear, Warren Alpha (unique wolf).

**Other:** Revenant, Bound Construct, Summoned Beast, Flesh Abomination,
The Unfinished One (final unique).

### 11.3 AI behavior model

State machine per enemy: `Idle/Patrol → Suspicious → Alerted → Combat → Flee/Rally`.
Group behaviors: pack flanking (wolves), formation holding (guards with a sergeant
alive — kill the sergeant and cohesion breaks), fleeing to raise alarms (servants,
farmers), aura buffing (monks, court mage). Beasts respond to smell (undead grafts)
and fear (fire, bear presence). Knights never flee; brigands flee at 30% HP.

### 11.4 Bosses use the player's grammar

The Warren Alpha has harvestable prime parts *because* it's dangerous. Vessig
force-lashes like a mage-handed player. The Unfinished One is a failed version of
what the player is becoming — it has rejection sores, mismatched limbs, and its
"attacks" include grappling the player to *harvest them back*.

---

## 12. The Lair

An abandoned watermill above a flooded cellar in the Weald. Navigated as a real
(small) map, not a menu — walking to the vat to brew is deliberate friction that
sells the workshop fantasy. Each room is an interactable station + upgrade track.

| Room | Function | Upgrade track (3 tiers) |
|------|----------|-------------------------|
| **Flesh Atelier** | Graft / remove / improve parts; view body schema | Failure −, cross-type unlocked, splicing unlocked |
| **Cold Storage** | Slows flesh decay (5 days → 14 → stasis for 1 flagged part) | Capacity + duration; T3 requires captured cold-wyrm organ |
| **Alchemical Vat** | Brew all fluids | Batch size, potency, T3 recipes (Wyrm Ash, Conductant refinement) |
| **Forge & Workbench** | Craft/repair weapons, armor, tools; custom-fit armor to inhuman limbs | Quality cap rough→forged→masterwork |
| **Grimoire Room** | Research: techniques, recipes, resonance records, acclimation | Research speed; parallel slots (1→2) |
| **Rest Chamber** | Heal (advances calendar), test serums safely | Heal rate; T3 removes one scar |
| **Hidden Entrance** | Gate for lair discovery events when Heat is high | Discovery chance −; T3 concealment ward (needs mage flesh installed in the door — flavor: the lair itself gets a graft) |
| **Trophy Wall** | Kill/harvest records; at thresholds per flesh type, unlocks that type's advanced grafting insight | Passive; no tiers |

**Lair discovery event:** if Heat maxes, a hunter party raids the lair (defensive
mission on the lair map). Losing it = lose stored flesh/materials and relocate
(downgraded rooms), not game over.

---

## 13. Progression & Economy

### 13.1 Resources

| Resource | Source | Sink | Decays? |
|----------|--------|------|---------|
| **Flesh parts** | Harvest | Grafts, fluids, research, trophy | Yes (freshness) |
| **Organs** | Live harvest | Fluids, grafts, research | Fast |
| **Materials** (iron, leather, bone, wood, reagents) | Loot, butchery | Forge, Vat, upgrades | No |
| **Coin** | Loot, selling relics | Black market (materials, rare parts, Heat bribes) | No |
| **Heat (crown)** / **Heat (church)** | Witnessed raids, per faction | Time, bribes, killing inquisitors (crown only) | Slowly, by time |
| **Research points** | Grimoire time + consumed specimens | Technique unlocks | No |

### 13.2 Three parallel progression tracks (all required)

1. **Body** — grafts and improvements (raid-gated: need donors).
2. **Lair** — room tiers (material/coin-gated).
3. **Knowledge** — grimoire research (time/specimen-gated; the *only* meta-persistent
   track: resonance discoveries and bestiary anatomy knowledge persist across runs).

### 13.3 World escalation clock

Every 7 in-game days: +1 escalation step. Steps add patrol density, upgrade enemy
tier mixes, unlock the next location tier, and eventually spawn the roaming
**Inquisitor** on the world map (can appear inside any raid). The clock is visible.
The player can *slow* it (kill inquisitors, burn records in the monastery) but never
stop it. Standing still loses. (Pillar P3.)

### 13.4 Difficulty knob philosophy

No difficulty settings in v1.0 except **permadeath toggle** (§14). Tuning lives in
escalation speed and Ichor economy, both data-driven for fast iteration.

---

## 14. Time, Death & Permanence

- **Calendar:** everything meaningful costs days (travel 0.5–1, surgery 0.5–5,
  research 1–4, rest 1+). Raids themselves cost fixed 0.5 day + in-raid turns are
  free (abstracted).
- **Default death mode — Broken:** at 0 total HP (or brain-stem hit avoided by luck
  margin) the player is *broken*, not dead: auto-extracted by unclear means (lore
  hook), lose everything carried, permanently lose the most-damaged limb slot
  (becomes scarred stump), +2 days recovery. Brutal but build-forward — a broken
  state often *forces* interesting grafts.
- **Brain-stem destruction or drowning = real death** even in default mode: run ends.
  Grimoire knowledge (resonances, anatomy records) carries to the next run.
- **Permadeath toggle:** any death ends the run.
- **Saving:** save-on-exit during raids (no save-scumming); free save at the lair.

---

## 15. UI & UX

- **Aesthetic:** surgical field-notes. Parchment-dark panels, monospaced numerals,
  anatomical line drawings. No decorative chrome. Blood-red used *only* for damage
  and rejection warnings — never decoration.
- **The Body Schema screen** is the centerpiece: full anatomy diagram, every slot
  clickable, condition/rejection/stat contribution per part, derived stats with
  expandable formulas (Pillar P5).
- **Raid HUD:** AP pips, hands (equipped), 4 quick slots, noise/visibility indicator,
  turn order strip. Everything else on-demand (hold key: threat ranges, harvest
  targets overlay, zone-of-noise preview).
- **Harvest overlay:** toggled view tinting enemies by wanted-part locations.
- **Tooltips everywhere; every number inspectable.** Hit chance breakdown on hover
  before every attack.
- Full keyboard playable; mouse optional. Rebindable.

---

## 16. Audio Direction

Sparse and material. Wind through stone, water in the cellar, leather creak, the low
wet presence of grafted parts (each flesh type adds a subtle idle layer to the
player's own sound — an all-chimera body *sounds* wrong, quietly).

- Combat: weight and impact. No musical stingers on kills.
- Grafting: one distinctive procedural wet sound per operation, then silence — the
  signature audio moment of the game.
- Music: drones and sustained tones for raid tension; a single recurring melodic
  fragment ("the surgeon's theme") only at the lair, degrading in instrumentation as
  the player's humanity (conspicuousness) drops.
- Alarm states have distinct soundscapes per location (castle bell, monastery chant,
  village dogs) so the player hears the state change before reading it.

---

## 17. Content Scope for 1.0

| Category | Count |
|----------|-------|
| Location archetypes | 8 |
| Room templates | ~120 (15 per archetype avg) |
| Enemy types | 24 (5 unique/boss) |
| Flesh types | 9 |
| Graftable part definitions | ~90 (types × slots, curated) |
| Fluids/serums | 8 core + 6 research-gated |
| Weapons | ~25 |
| Armor pieces | ~20 + custom-fit variants |
| Tools | ~10 |
| Research nodes | ~40 |
| Lair rooms | 8, 3 tiers each |
| Resonances | 12 |
| Campaign length | 15–30 h to the Sunken Lair |

**Cut-first list** (if scope demands): Splicing, lair defense event (replace with
flat penalty), Church/crown Heat split (merge to one), vocal tract mimicry, grown
armor.

---

## 18. Design Risks & Open Questions

1. **Ichor treadmill feel** — rejection upkeep could read as chore rather than
   tension. Mitigation: keep human flesh genuinely viable (P1 builds around
   *selective* grafting), tune Ichor to ~1 brew per raid cycle. Playtest early.
2. **Harvest pacing** — 3–5 AP field surgery could stall combat flow. Consider
   "quick harvest" (1 AP, worse quality) as pressure valve.
3. **Anatomy UI complexity** — 31 slots is a lot. The schema screen must be
   exceptional or the whole fantasy collapses. Budget UI time accordingly.
4. **Conspicuousness dead-end** — does a max-chimera player lose too much (trade,
   stealth)? Intended answer: yes, and the build compensates with power — verify.
5. **Two Heat tracks** — may be one too many. Prototype with one, split later.
6. Open: should beasts' parts manifest be visible pre-kill (bestiary knowledge as
   unlock) or always? Current lean: unlocked via Trophy Wall thresholds.
7. Open: multiplayer/daily-seed ambitions — explicitly out of scope for 1.0.

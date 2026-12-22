# FLESHGOLEM: ANATHEMA — Game Design Document

**Version:** 0.3 (internal draft)
**Companions:** [`LEVELS.md`](LEVELS.md), [`ENEMIES.md`](ENEMIES.md), [`COMBAT_FLOW.md`](COMBAT_FLOW.md), [`TECHNICAL_MASTER_PLAN.md`](TECHNICAL_MASTER_PLAN.md)
**Genre:** Turn-based tactical RPG / extraction roguelite
**Perspective:** Overhead grid, square tiles
**Primary reference:** Quasimorph. Secondary: XCOM (limb/aim economy), Darkwood (tone), Project Zomboid (body simulation depth)
**Platform target:** PC (Linux/Windows), keyboard + mouse
**Engine:** Custom C++20 / SDL3
**Project goal:** hobby project first; commercial release if the prototype passes its test (§17.1)

Numbers marked † are starting values for the prototype, not final balance.
Section numbers match v0.1 so references from the technical docs still resolve.
Changes are listed in [Appendix A](#appendix-a--changes-from-v01); ideas
moved past 1.0 are in [Appendix B](#appendix-b--after-10).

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
17. [Scope: Prototype and 1.0](#17-scope-prototype-and-10)
18. [Design Risks & Open Questions](#18-design-risks--open-questions)

---

## 1. Vision

### 1.1 Pitch

A turn-based tactical roguelite set in a decaying medieval world. You are a heretic
surgeon — part scholar, part predator — who raids villages, bandit camps, beast
warrens, and crypts not for gold, but for **flesh**. Everything you kill is a
potential donor. You graft what you take onto your own body: a soldier's conditioned
arm, a wolf's jaw, a revenant's tireless legs. Between raids you retreat to your
hidden lair to operate on yourself, brew serums from harvested organs, and repair
your gear.

You do not level up. You are **assembled**.

### 1.2 Design pillars

Every feature must serve at least one pillar. Features serving none get cut.

| # | Pillar | Meaning |
|---|--------|---------|
| P1 | **The body is the build** | No XP, no classes, no character skill tree. Power comes from grafted flesh, equipment, and researched technique. The character sheet *is* the anatomy diagram. |
| P2 | **Harvest is the reward** | The most valuable thing any enemy carries is itself. Combat constantly weighs "kill quickly" against "kill *carefully* so the parts survive." |
| P3 | **Everything decays** | Flesh rots, equipment breaks, wounds fester, the world escalates. The player is always triaging. |
| P4 | **Adaptation fantasy, not power fantasy** | The player is a careful craftsperson at the edge of what is survivable. Wins come from preparation and self-modification, not stat inflation. |
| P5 | **Legible consequences** | Every action has a clear, inspectable outcome. Dice are used only for generation, hit resolution, and surgery, and the odds are always shown first. Nothing permanent happens without a warning. |

### 1.3 Player fantasy

"I know what this raid demands. I have grafted the right body for it. What I bring back
will make the next body possible." The horror is ambient — the player *is* the monster
the villagers whisper about. The game never lets them forget it, but never moralizes
through mechanics. The judgment is aesthetic, not systemic.

### 1.4 What this game is not

- Not a colony sim: the lair is a workshop, not a settlement to defend.
- Not a story-driven RPG: narrative is environmental and systemic. No dialogue trees.
- Not a grand-strategy layer: the world map is a target list with pressure mechanics.

---

## 2. World & Tone

### 2.1 Setting

A late-medieval European analog, roughly a duchy-sized region. The Great Plague ended
a generation ago and broke everything: the kingdom fractured, the Church lost its
monopoly on defining what is human, and the line between medicine and sorcery
collapsed in the plague hospitals. Flesh-work — the grafting of living tissue between
bodies — emerged from that collapse. The Church burns practitioners. Nobles fund them
in secret. You are the most advanced one alive, and you experiment only on yourself.

**No high fantasy.** Magic is rare and contested. No glowing swords. No chosen one.

### 2.2 The region (world map anchors)

- **The Weald** — old forest, bandit camps, beast warrens, the player's hidden lair.
- **Three villages** — Marsh End, Cobb's Ford, Aldergate. Common flesh and low-grade materials. Raiding them raises Heat fastest.
- **The Monastery of the Closed Eye** — its crypt predates the order. Source of undead flesh. Below it, sealed, is the workshop of the flesh-worker who came before you. What he left is still moving.

Greyspire Castle and Vessig's Tower are visible on the map but closed in 1.0
([Appendix B](#appendix-b--after-10)).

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
│   LAIR PHASE                    RAID PHASE                  │
│   (slow, methodical)            (tense, turn-based)         │
│                                                             │
│   heal / rest          ──►      travel (advances time)      │
│   graft flesh                   infiltrate (stealth start)  │
│   brew serums                   fight / avoid               │
│   craft & repair gear           HARVEST flesh & organs      │
│   research grimoire             loot equipment & reagents   │
│   choose next target   ◄──      EXTRACT (carry-limited)     │
└─────────────────────────────────────────────────────────────┘
```

### 3.1 Loop cadence

| Unit | Target |
|------|--------|
| Raid | 10–20 minutes real time |
| Lair phase | 3–6 minutes real time |
| One loop | 3–4 in-game days (§14.1) |
| Full run | 10–14 loops, **3–5 hours**, about 30–45 in-game days |

Runs are short because this is a roguelite: replaying with a different body is the
point, and losing a run must not cost a week of evenings.

### 3.2 The three currencies of every decision

1. **Time** — flesh spoils, rejection climbs, the world escalates.
2. **Body integrity** — damage has location, and location is your build.
3. **Carry weight** — you cannot take everything. Choose.

### 3.3 Failure forward

A retreat keeps everything harvested so far. Retreat is always available from the
entry zone unless an alarm has changed the exits, which is announced when it happens.
The punishing outcome is being **broken** (§14.2).

---

## 4. The Body Schema

The player character has **no base stats**. Every capability is derived from what
occupies the body's slots. This is the character sheet and the health readout at once.

v0.1 had 33 slots (its tables said 31). 1.0 has **16**: enough to read as an anatomy,
few enough that every slot changes how you play. Left/right organ pairs share one slot.

### 4.1 External graft slots (8)

| Slot | Count | Governs |
|------|-------|---------|
| Head | 1 | Accuracy, bite attacks (if jawed) |
| Torso | 1 | Largest share of Vitality, organ protection, armor core |
| Arm L/R | 2 | Melee damage, carry capacity, two-handed weapons (needs both) |
| Hand L/R | 2 | Grip, fine work (surgery, locks), claw attacks |
| Leg L/R | 2 | Move cost, noise, sprint, knockdown resistance |

### 4.2 Internal organ slots (8)

| Organ | Governs |
|-------|---------|
| Heart | Stamina regeneration, bleed rate, serum onset |
| Lungs | Sprint duration, gas/smoke resistance |
| Liver | Toxin resistance, serum side-effect severity |
| Kidneys | Serum duration |
| Spleen | Rejection rate, infection resistance |
| Spine | Carry capacity, stun resistance |
| Eyes | Vision range, dark vision |
| Ears | Hearing radius, initiative |

The brain is not a slot. It is the self: never grafted, never targeted.

**Prototype subset (8):** Head, Torso, Arm L/R, Leg L/R, Heart, Spleen. Arms include
hands in the prototype.

### 4.3 Part state

- **HP** — short-term damage. At 0 the part stops working until treated at the lair.
- **Condition %** — long-term quality, set at harvest and worn down by spoilage, poor surgery, infection, and being reduced to 0 HP (−10% each time).
- **Rejection %** — grafted parts only (§5.4).
- **Scarred** — the slot is an empty stump. Graftable, but new parts start at −15% condition.

| Condition | Band | Stat contribution |
|-----------|------|-------------------|
| 60–100% | **Sound** | 100% |
| 30–59% | **Worn** | 75% |
| 10–29% | **Impaired** | 50% |
| below 10% | **Necrotic** | 0%, and starts an infection (§7.5) until removed |

### 4.4 Derived stats (computed, never stored)

`Vitality`, `AP per turn`, `Carry capacity`, `Move cost`, `Melee damage`, `Accuracy`,
`Vision`, `Hearing`, `Noise per step`, `Conspicuousness`, `Regen`, `Toxin resistance`,
`Infection resistance`.

**One rule for all of them:** stat = human baseline + the sum of each part's modifier
× its condition band. Nothing multiplies anything else, so every stat fits in one
tooltip: "Melee +3 = predator arm +2, conditioned arm +1."

The band reduces bonuses. A part below Sound also loses the same share of the function
its slot provides, listed as a penalty line in the tooltip.

**Baseline† (all-native common human):** Vitality 30, AP 6, carry 40 kg, move 1 AP,
melee +0, accuracy 70%, vision 9, noise 3, Conspicuousness 0, regen 3 HP/part/day.

**Part HP†:** Head 10, Torso 20, Arm 12, Leg 14, organs 6.

**Rounding:** AP per turn and move cost round to the nearest 0.25 after everything is
summed. A move never costs less than 0.5 AP. A diagonal adds 0.5 AP.

### 4.5 Conspicuousness

0–100: how obviously inhuman you look. External parts only: human 0, undead 6 each†,
predator 10 each†.

- Enemy vision range is multiplied by `1 + Conspicuousness / 100`.
- Above 40, the fence at Cobb's Ford refuses to trade.
- Dogs panic or attack on sight above 40.

A heavy cloak masks up to 30 points for +0.25 AP per move.

---

## 5. The Flesh System

The central gimmick. Every enemy is a parts catalog.

### 5.1 Flesh types

Three types in 1.0, each with donors in the roster (§11.2). **A flesh type may not
ship unless at least two enemies supply it.**

| Type | Donors | Strength | Weakness | Rejection/day† |
|------|--------|----------|----------|----------------|
| **Human** (common, conditioned) | Villagers, militia, brigands, hired swords, zealots | Works with all gear, invisible in a crowd. Conditioned parts add modest bonuses. | No special actions | 1% |
| **Predator** | War dogs, wolves, bears | High damage, speed, natural weapons, dark vision | Conspicuous, clumsy with tools. **Rage instinct:** below 25% Vitality, +2 melee but you cannot Guard | 6% |
| **Undead** | Revenants, the Unfinished One | Never tires, feels no pain, does not bleed | **Never regenerates:** must be stitched at the lair with materials. Dogs smell it at 2× range | 8% |

**Prototype part modifiers†** (compared with a common human part):

| Slot | Conditioned human | Predator | Undead |
|------|-------------------|----------|--------|
| Head | +5% accuracy | **Bite** (5 pierce, bleed 2, 2 AP), −5% accuracy | Immune to Stun |
| Torso | +3 Vitality | +4 Vitality, −1 noise | +6 Vitality, 0 regen |
| Arm (each) | +1 melee, +3 kg | +2 melee, **Claw** (4 slash, bleed 2, 2 AP), no two-handed weapons | +1 melee, works at 0 HP for one more turn |
| Leg (each) | +3 kg | −0.15 AP move, −0.5 noise | Ignores encumbrance move penalty for Strained |
| Heart | +2 Vitality | +0.5 AP, bleeding on you is +1 per turn | Bleeding on you is halved |
| Spleen | −20% rejection rate | +1 regen | Immune to infection, +20% rejection rate |

### 5.2 Harvesting (in the field)

Requires a surgical kit and a target that is **Dying** or **Dead** (§7.6).

- **External parts:** 3 AP each, from a Dying or Dead target.
- **Organs:** 5 AP each, from a Dying target. Liver and Kidneys can also be taken up to 2 turns after death.
- AP spent on a harvest is kept between turns while you stay adjacent, so a low-AP body can still operate. Being hit does not cancel progress; moving away does.

**Part quality** becomes the part's starting condition:

```
quality = (40% + 60% × HP left in the donor's zone) × kit × fine work × cause
```

| Factor | Values† |
|--------|---------|
| Kit | Tier 1: 0.85, tier 2: 0.95, tier 3: 1.0 |
| Fine work | Human hands 1.0, undead 0.9, predator 0.8 (better hand counts) |
| Cause | Organs, if the zone took mostly blunt damage: 0.7. Any part in a burned zone: 0.3. Otherwise 1.0 |

**A zone at 0 HP is destroyed:** nothing in it can be harvested. Killing an enemy does
*not* require destroying a zone (§7.4). That is the point of the whole system.

**Freshness:** external parts keep full quality for 2 days, then lose 10% condition
per day. Organs keep it for 1 day, then lose 25% per day. Cold storage slows this (§12).

### 5.3 Grafting (at the lair, Flesh Atelier)

A graft needs the part, one dose of Binding Ichor, and time:

| Procedure | Time | Failure risk (base)† |
|-----------|------|----------------------|
| External, human → human slot | 0.5 day | 2% |
| External, predator or undead | 1 day | 8% |
| Organ, human | 1 day | 10% |
| Organ, predator or undead | 1.5 days | 18% |
| Removal (leaves a scarred stump) | 0.5 day | 0% |

Failure destroys the new part, leaves the slot scarred, and starts an infection. The
replaced part is lost either way. Risk is reduced by Atelier tier and research.
**The player always sees the exact final percentage before confirming.**

Healing continues while surgery time passes.

### 5.4 Rejection

Every grafted part gains Rejection daily at its type's rate, modified by the Spleen.
Native parts never do.

| Rejection | Effect |
|-----------|--------|
| 25% | **Fever:** −5% to all derived stats per feverish part, −25% at most |
| 50% | The part counts as Impaired |
| 75% | The part loses 10% condition per day |
| 100% | The part becomes Necrotic |

**Binding Ichor** resets one part to 0. A Tier 1 Vat brews 2 doses per batch, one
batch per lair phase is the expected habit, and this is what it buys:

| Grafted parts | Doses per loop, never feverish | Doses per loop, tolerating fever |
|---------------|-------------------------------|----------------------------------|
| 8 human | ~1 | ~0.5 |
| 2 predator | 2 | 1 |
| 4 predator | 4 | 2 |
| 2 predator + 2 undead | 4 | 2 |
| 8 predator | 8 | 4 |

*(Assumes 3-day loops and the † rates, with no Spleen bonus. "Tolerating fever" keeps
every part below 50%.)*

The intended reading: two inhuman parts are comfortable, four are a lifestyle, and
eight need a better Vat and a strong stomach. New grafts also cost a dose, so growing
and maintaining the body compete for the same supply.

### 5.5 Resonance (set bonuses)

Discovered by assembling them (shown as "???" before), then kept in the Grimoire
across runs. Six in 1.0:

- **Predator Linkage** — predator arm + hand on one side: +1 melee and +1 reach on Claw.
- **Pack Gait** — both legs predator: sprinting makes no extra noise.
- **Deathless March** — both legs undead: sprinting costs no stamina.
- **Dead Grip** — undead arm + hand on one side: grappled targets cannot break free.
- **Stilled Blood** — undead heart + torso: you cannot bleed.
- **Whole Cloth** — all external slots human: rejection rate halved.

**Prototype:** Pack Gait only.

### 5.6 Flesh improvement

- **Toughening** (reagents + 0.5 day): +10% condition, once per part, +2 Conspicuousness.
- **Purging** (leeches + 0.5 day): −30% rejection on one part without Ichor. Cheap, slow.

---

## 6. Bodily Fluids & Serums

Brewed at the Alchemical Vat. Fluids are the consumables layer and the main use for
organs you don't graft.

### 6.1 Core fluids (6)

| Fluid | Recipe | Effect† |
|-------|--------|---------|
| **Binding Ichor** | 2 blood vials + bonewort | Resets one part's rejection to 0. Required for every graft. Makes 2 doses |
| **Iron Salt Wash** | Iron filings + salt + fat | Stops bleeding and prevents infection. No healing |
| **Rage Serum** | Predator heart | +3 melee, immune to Fear, cannot Guard, 4 turns |
| **Nightmare Sap** | Human eyes | Dark vision for one raid. Side effect: false sound markers on the map |
| **Marrow Broth** | Predator or human spine | Doubles regen for 2 days |
| **Grave Tincture** | Undead liver | Ignore Pain and Bleeding for 4 turns; both return afterward |

**Blood vials** come from any living-flesh enemy that is Dying: 1 AP, one vial each.
You can also draw your own at the lair: one vial for 5 Vitality, which
costs half a day of recovery (§14.1). Undead give none.

**Prototype:** Binding Ichor and Iron Salt Wash only.

### 6.2 Rules

- A batch takes 0.5 day. Potency depends on reagent freshness and Vat tier.
- Liver governs side effects, Kidneys duration, Heart onset.
- Two active serums at most. A third pushes out the oldest and deals toxin damage.

---

## 7. Combat

### 7.1 Structure

- Square grid, 8-directional. The player acts, then each enemy group in initiative order. No overwatch.
- **Each enemy attacks at most once per turn**, however much AP it has. Uniques may attack twice; their entry says so. The player has no such limit.
- **Heavy enemy attacks are announced:** the tiles are marked one turn before they are struck.
- The screen shows every tile alert enemies can attack next turn.
- Player AP: base 6, range 4–9. AP is tracked in quarter points.
- Hit chances are always shown before committing.

### 7.2 Action economy

| Action | AP | Notes |
|--------|----|-------|
| Move 1 tile | 1 (1.5 diagonal) | Modified by legs, terrain, load |
| Attack (melee or ranged) | 2 | Unaimed attacks hit the torso |
| Target a zone | +1 | Choose head, arms, or legs (§7.3) |
| Aim | 1 | +15% on the next attack, does not stack |
| Guard | 1 | Halves the next hit taken |
| **Shove** | 1 | Push an adjacent enemy one tile. Into something solid: Knockdown. Off a ledge: 6 Vitality and Knockdown. Not bears or uniques |
| **Special move** | 3 | One per weapon: Spear *Pin* (hit, target can't move next turn), Falchion *Hamstring* (hit the legs with no penalty), Club *Stagger* (hit, +2 Vitality damage, target loses its next attack) |
| **Transfuse** | 2 | Use a human or predator blood vial: +8 Vitality†. Twice per raid |
| Grapple | 2 | Contested by melee; a pinned human or beast counts as Dying for harvest, without the timer |
| Bandage | 2 | Stops your bleeding |
| Consume serum | 1 | Onset depends on Heart |
| Interact | 1 | Doors, levers, containers |
| **Take blood** | 1 | Dying target |
| **Harvest external** | 3 | §5.2 |
| **Harvest organ** | 5 | §5.2 |
| Sprint (toggle) | — | Move cost −0.5, noise ×3, costs stamina |

### 7.3 Zones

Enemies have four zones: head, torso, arms (forelegs on beasts), legs.

| Zone | Accuracy | Vitality lost per damage | At 0 HP | Holds |
|------|----------|--------------------------|---------|-------|
| Head | −40% | ×2 | Stunned 1 turn | Head, Eyes, Ears |
| Torso | 0 | ×1 | Cannot Guard or sprint | Torso, all other organs |
| Arms | −25% | ×0.5 | Drops weapon, morale check | Arms, Hands |
| Legs | −20% | ×0.5 | Crawls 1 tile per turn | Legs |

Fractions of Vitality round up.

**When the player is hit:** enemies don't aim. A hit lands on the torso 60%, an arm
15%, a leg 15%, or the head 10%† of the time, left or right at random. It damages the
part in that slot and removes Vitality by the table above. Organs are only hit when
the external part covering them is already at 0 HP. Bosses may aim, and say so.

The attack preview marks any wanted part in the targeted zone and shows its predicted
harvest quality after the hit.

### 7.4 Vitality: how things go down

v0.1 killed enemies by emptying the head or torso, which also ruined everything worth
taking from it. Now **zone HP and life are separate**.

- Every enemy has zone HP *and* one **Vitality** pool (blood and shock together).
- A hit reduces the zone's HP and removes Vitality by the zone's multiplier.
- **Bleeding** removes Vitality each turn and never damages a zone.
- At 0 Vitality the enemy is **Dying**. No zone has to be destroyed.

The player uses the same rules: Vitality comes from the body (§4.4), and hits also
damage the specific part they land on.

**Weapon profiles†:**

| Damage type | Example | Damage | Bleed per hit | Harvest effect |
|-------------|---------|--------|---------------|----------------|
| Pierce | Spear | 5 | 2 | Best for parts: less zone damage, more bleeding |
| Slash | Falchion | 6 | 1 | Middle ground |
| Blunt | Club | 6, +2 Vitality | 0 | Organs ×0.7. Best against undead, which don't bleed |

Armor reduces each hit by a fixed amount, to a minimum of 1. Bleeding stacks to 6 and
is applied at the start of the bleeding character's own turn. Remaining types: Burn (ruins parts) and Toxin (Vitality
only, ignores armor).

**What this produces.** Simulated with 70% accuracy, 3 attacks per turn, and the
prototype enemies of §11.2; organ quality uses a tier 1 kit:

| Target, weapon | Approach | Turns to Dying | Torso HP left | Organ quality |
|----------------|----------|----------------|---------------|---------------|
| Militiaman, spear | Attack until down | 1.7 | 32% | 50% (Worn) |
| Militiaman, spear | Two hits, then let it bleed | 2.2 | 56% | 63% (Sound) |
| Militiaman, spear | One hit, then let it bleed | 6.0 | 78% | 74% (Sound) |
| Militiaman, club | Attack until down | 1.7 | 17% | 30% (Worn) |
| Wolf, spear | Attack until down | 1.2 | 22% | 45% (Worn) |
| Revenant, spear | Attack until down | 2.7 | 23% | 46% (Worn) |
| Revenant, club | Attack until down | 1.7 | 42% | 39% (Worn) |

The careful kill costs turns next to something still trying to kill you. That is
Pillar P2 as arithmetic. The bleeding rows assume the enemy keeps fighting, so the
following counter-behaviors are part of the design, not optional AI polish:

- **Humans** bandage (2 AP) if bleeding with no threat adjacent. Walking away does not work.
- **Beasts** rush when bleeding below half Vitality: +1 damage, no retreat.
- **Undead** do not bleed.

### 7.5 Statuses

**Bleeding** (Vitality per turn), **Infection** (−5% condition per day on one part;
starts after a raid if bleeding was never treated with Iron Salt; one day of rest
cures it), **Stun** (loses its next turn), **Knockdown** (standing up costs 2 AP; attacks
against it have +20% accuracy), **Fear**, **Pain** (−5% accuracy per part of yours
at 0 HP).

### 7.6 Dying and Dead

- **Dying** lasts 3 full player turns, not counting the one it started in. The enemy is helpless; this is the organ window.
- Then it is **Dead**. External parts remain available; organs do not (exception in §5.2).
- Attacking a Dying enemy (2 AP) finishes it immediately, if you need the noise to stop.
- Undead go through the same states.

Bodies are contested: dogs and wolves feed on the Dying, and zealots give last rites that
end the organ window ([COMBAT_FLOW.md](COMBAT_FLOW.md#4-bodies-on-the-ground)).

The timer runs while the rest of the fight continues. Five AP of surgery in a hostile
room is the game's signature risk.

### 7.7 The body is the toolkit

Grafts grant combat actions: a wolf's jaw bites while both hands stay full; predator
arms claw but can't hold a billhook; undead limbs keep swinging after they should
have stopped. Six granted actions in 1.0, two (Bite, Claw) in the prototype.

---

## 8. Stealth & Detection

- Raids begin unalerted unless Heat says otherwise. Enemies have **vision cones** (range × Conspicuousness multiplier, §4.5) and **hearing radii**.
- Detection is a meter per enemy: *suspicious* (investigates) → *alerted* (fights, may raise the alarm).
- Darkness halves vision range. Most humans carry light or stay near it.
- Bodies are evidence. A corpse raises the alarm one stage; a *harvested* corpse alerts whoever finds it. Corpses can be dragged (1 AP per tile) or hidden.

**First strike.** An unaimed attack on an unaware enemy always hits, at **normal AP
cost**. Targeting a zone still costs +1 AP and rolls against that zone's penalty, so
there is no guaranteed headshot. Every attack makes noise (radius 4†). In v0.1 the
first strike cost 0 AP, which made clearing a map one free kill at a time the best
strategy.

### 8.1 Disturbance

One clock per raid, always visible. It replaces separate alarm rules per location and
gives waiting a cost.

| Points† | Source |
|---------|--------|
| +1 | Every 5 turns |
| +1 | Each turn in which a fight is heard by someone not in it |
| +3 | A body is found (+5 if harvested) |
| to 30 | A bell is rung |

| Stage | From | What happens everywhere |
|-------|------|-------------------------|
| **Quiet** | 0 | Placement as described in the level |
| **Uneasy** | 10 | Enemies notice you 25% faster |
| **Searching** | 20 | One group goes to the last noise |
| **Hunted** | 30 | Everyone alert knows your last seen tile |

Each level adds its own event to each stage ([LEVELS.md](LEVELS.md)). The clock never
goes down during a raid, and the next stage's event is shown in advance once you have
seen it.

---

## 9. Equipment

Equipment is the **temporary** layer: it breaks, it's lost when you're broken, and
it's always replaceable. Flesh is the build; gear is the loadout.

### 9.1 Weapons (~12)

| Class | Examples | Notes |
|-------|----------|-------|
| Blades | Knife, falchion, arming sword | Slash or pierce. A knife works as a tier 1 kit |
| Hafted | Club, mace, woodaxe | Blunt or slash. Cheap. Bad for organs |
| Polearms | Spear, billhook | Reach 2, two-handed |
| Ranged | Sling, hunting bow, crossbow | Ammo tracked. Crossbow: 2 AP reload |
| Thrown | Fire flask, choke-gas bladder | Made at the Vat. Gas respects Lungs |

Quality tiers: **rough / forged**.

### 9.2 Armor (~8)

Armor covers a zone on top of flesh and absorbs a fixed amount per hit. It has
durability and is repaired at the Forge. Predator parts can't wear standard armor;
Forge tier 2 fits a piece to one.

### 9.3 Tools

Surgical kit (tiers 1–3), lockpicks, hooded lantern, bandages, butcher's satchel (+1
day of freshness), heavy cloak.

### 9.4 Weight

Bands: normal / strained (+0.25 AP per move) / overloaded (+0.75 AP per move, no
sprint, noise ×2). A good haul should *usually* put the player in strained — walking
home heavy is the design.

---

## 10. Raid Locations

Four location types in 1.0, with ten hand-authored levels between them. Each level has
one entry zone (= extraction zone) and a secondary exit; the finale has only the entry.
Maps, placement, and exploration are in [LEVELS.md](LEVELS.md).

| Location | Levels | Signature harvest | Signature risk |
|----------|--------|-------------------|----------------|
| **Village** | Marsh End, Cobb's Ford, Aldergate | Common human flesh | Highest Heat. Farmers run to report, the priest rings the bell |
| **Bandit Camp** | Gallows Crossing, The Quarry | Conditioned flesh, weapons, coin | No Heat and no bell: everyone just fights |
| **Beast Warren** | The Thornmother, The Alpha's Hollow | Prime predator parts | Tunnels, darkness, packs |
| **Monastery Crypt** | The Ossuary, The Bell Choir | Undead flesh | Ward traps; the bell seals the main exit and wakes the dead |

**Finale: the Lower Crypt.** Opened by the research *The Unfinished Work*, which consumes
one specimen of each flesh type, or by the page found in the Bell Choir. Killing the
Unfinished One wins the run.

**Prototype:** the Quarantine Barn, replayed with more enemies each time.

### 10.1 Variation

Levels don't change shape. Each visit rolls a **condition** such as rain, fog, or night;
each level changes permanently once after your first raid; and escalation upgrades some
enemies. Rules are in [LEVELS.md §4](LEVELS.md#4-what-changes-between-visits).

### 10.2 Opportunities

Each visit rolls 0–1 extra: a caged beast, a rival flesh-worker's cache, or a wounded
hired sword who is already Dying when you arrive.

---

## 11. Enemy Design

### 11.1 Enemies are donors first

Every enemy definition includes its **parts manifest** alongside combat stats. The
bestiary shows threat on the left, anatomy on the right.

### 11.2 Roster (1.0 — 12 types)

| # | Enemy | Flesh | Found in | Role |
|---|-------|-------|----------|------|
| 1 | Farmer | Common human | Village | Flees to report |
| 2 | Militiaman | Common human | Village | Basic melee, spear |
| 3 | Priest | Common human | Village | Rings the bell, does not fight |
| 4 | Brigand | Common human | Camp | Knife or sling; flees at 30% Vitality |
| 5 | Hired Sword | Conditioned human | Camp | Armored, guards well |
| 6 | Zealot Guard | Conditioned human | Crypt | Never flees, frenzies under the bell |
| 7 | War Dog | Predator | Village, Camp | Detects by smell |
| 8 | Wolf | Predator | Warren | Fast, flanks in packs |
| 9 | Cave Bear | Predator | Warren | Slow, heavy damage, knockdown |
| 10 | Warren Alpha | Predator (prime) | Warren | Unique miniboss |
| 11 | Revenant | Undead | Crypt | Does not bleed, slow, relentless |
| 12 | The Unfinished One | Undead + mixed | Lower Crypt | Final boss |

**Prototype enemies†:**

| Enemy | Vitality | Head | Torso | Arms | Legs | Armor | AP | Accuracy | Attack |
|-------|----------|------|-------|------|------|-------|----|----------|--------|
| Militiaman | 16 | 8 | 18 | 10 | 12 | 1 | 5 | 60% | Spear, 5 pierce, bleed 2 |
| Wolf | 14 | 8 | 16 | 10 | 10 | 0 | 7 | 65% | Bite, 5 pierce, bleed 2 |
| Revenant | 18 | 10 | 26 | 14 | 14 | 1 | 4 | 60% | Club, 6 blunt |

Full stats, tells, and counters for all twelve are in [ENEMIES.md](ENEMIES.md).

### 11.3 AI behavior

States: `Idle/Patrol → Suspicious → Alerted → Combat → Flee`. Enemies should be easy
to predict. Group behaviors: pack flanking (wolves), fleeing to raise alarms (farmers,
priest). Bleeding responses are in §7.4.

### 11.4 Bosses use the player's grammar

The Warren Alpha has the best predator parts *because* it's dangerous. The Unfinished
One is a failed version of what the player is becoming: rejection sores, mismatched
limbs, and a grapple that tries to *harvest them back*.

---

## 12. The Lair

An abandoned watermill above a flooded cellar in the Weald. In 1.0 it is one
illustrated screen with a station per activity. A walkable lair map is deferred:
it's atmosphere, and it doesn't test the loop.

| Station | Function | Upgrades |
|---------|----------|----------|
| **Flesh Atelier** | Graft, remove, improve parts; body schema | T2: −25% failure risk. T3: −50% |
| **Cold Storage** | Slows spoilage | T1: half speed. T2: quarter speed. T3: one part never spoils |
| **Alchemical Vat** | Brew fluids | Ichor doses per batch: 2 / 3 / 4 |
| **Forge** | Craft and repair gear | T2: forged quality, armor fitting |
| **Grimoire** | Research | — |
| **Rest Chamber** | Heal, stitch undead parts | T2: +1 regen |

**Prototype:** a plain menu with Atelier, Vat, and Rest.

**Discovery:** at maximum Heat, hunters find the lair. You lose half your stored
materials and Heat drops by half. No defense mission.

---

## 13. Progression & Economy

### 13.1 Resources

| Resource | Source | Sink | Decays? |
|----------|--------|------|---------|
| **Flesh parts** | Harvest | Grafts, research | Slowly |
| **Organs** | Harvest from the Dying | Grafts, fluids, research | Fast |
| **Blood vials** | The Dying, or yourself | Ichor | No |
| **Materials** | Loot | Forge, Vat, upgrades, stitching | No |
| **Coin** | Loot | Fence at Cobb's Ford: materials, bribes | No |
| **Heat** | Witnesses, evidence | Time, bribes, discovery | Slowly, by time |

One Heat track.

### 13.2 Progression tracks

1. **Body** — grafts. Needs donors.
2. **Lair** — station tiers. Needs materials and coin.
3. **Knowledge** — ~15 research nodes. Needs time and specimens.

**Kept across runs:** discovered resonances and bestiary anatomy. Knowledge, never
stat bonuses.

### 13.3 World escalation clock

Every 6 days†: +1 step, 6 steps total. Steps add patrols and better-armed enemy mixes,
and unlock levels ([LEVELS.md](LEVELS.md#1-the-level-list)). After step 6 every raid starts with
one enemy group already suspicious, and stays that way. The clock is always visible.

### 13.4 Difficulty

No difficulty settings in 1.0 except the **permadeath toggle** (§14.4).

---

## 14. Time, Death & Permanence

### 14.1 Calendar

Time moves in half-days.

| Activity | Days |
|----------|------|
| Travel, one way | 0.5 (Crypt: 1) |
| Raid | 0.5 |
| Brew a batch | 0.5 |
| Graft | 0.5–1.5 |
| Rest | 0.5 or more |

Typical loop: 1.5 days out and back, 1.5–2 days at the lair. Brewing, research, and
healing continue while other activities take time; surgery and rest occupy you.

**Recovery:** Vitality returns at 10 per day† and parts heal at their regen rate, at the
lair only. Treating a part at 0 HP starts it healing again.

### 14.2 Broken

At 0 Vitality you are **broken**, not dead:

- You wake at the lair. Everything carried or equipped is gone.
- You permanently lose your most-damaged arm, hand, or leg. The slot becomes a scarred stump.
- 2 days pass.
- You are **Threadbare**.

The lair always has a knife, a tier 1 kit, and a poor common-human limb (40%
condition) if a break leaves you without a working arm or leg. Being broken can't
leave the run unplayable.

### 14.3 Threadbare: the only way to lose a run

Threadbare lasts until you spend **3 days at the lair** (surgery and brewing count).
**If you are broken while Threadbare, you die and the run ends.**

- The state is shown on the world map, the body screen, and the raid HUD.
- Starting a raid while Threadbare requires a separate confirmation that says so.
- Nothing else can end a run: no instant-kill hits, no luck rolls, no lair event.

The cost of safety is three days of escalation and rejection. The player chooses.

### 14.4 Permadeath and saving

- **Permadeath toggle:** the first break ends the run.
- Save on exit during raids, free save at the lair.

---

## 15. UI & UX

- **Aesthetic:** surgical field-notes. Parchment-dark panels, monospaced numerals, anatomical line drawings. Blood-red is used *only* for damage and rejection warnings.
- **The Body Schema screen** is the centerpiece and the store-page image: every slot clickable; condition, rejection, and stat contribution per part; derived stats with expandable sums. It gets custom art before anything else does.
- **Raid HUD:** AP pips, Vitality and bleeding, equipped weapon, 4 quick slots, noise and visibility indicator, turn order, Dying timers over bodies.
- **Harvest overlay:** tints enemies by wanted-part location and shows predicted quality.
- **Every number inspectable.** Hit chance breakdown before every attack.
- Fully playable by keyboard; mouse optional. Rebindable.
- Status colors must also differ by icon or shape.

---

## 16. Audio Direction

Sparse and material. Wind through stone, water in the cellar, leather creak, the low
wet presence of grafted parts: each flesh type adds a subtle idle layer to the
player's own sound.

- Combat: weight and impact. No musical stingers on kills.
- Grafting: one distinctive sound per operation, then silence — the signature audio moment of the game.
- Music: drones for raid tension; one melodic fragment ("the surgeon's theme") at the lair only, degrading as Conspicuousness rises.
- Alarms have a distinct sound per location, so the player hears the change before reading it.

---

## 17. Scope: Prototype and 1.0

| Category | Prototype | 1.0 |
|----------|-----------|-----|
| Body slots | 8 | 16 |
| Flesh types | 3 | 3 |
| Graftable parts | ~20 | ~45 |
| Enemy types | 3 | 12 |
| Levels | 1 map, replayed | 10 authored, across 4 location types |
| Fluids | 2 | 6 |
| Weapons / armor | 3 / 0 | ~12 / ~8 |
| Resonances | 1 | 6 |
| Research nodes | — | ~15 |
| Lair | Menu, 3 stations | Illustrated screen, 6 stations |
| Stealth | None | Full §8 |
| Run length | 3–4 loops, under an hour | 3–5 hours |

### 17.1 Build order and the decision point

1. **Turns** — headless simulation with tests, AP, one enemy, basic save/load.
2. **Combat and harvest** — three enemies, zones, Vitality, Dying, part quality.
3. **Closed loop** — 8 slots, grafting, rejection, Ichor, menu lair.
4. **Test** — 5–10 people who don't know the developer play it without help.
5. **Only if it passes** — stealth, levels, full content, original art.

The prototype passes if most testers:

- start another raid without being asked to;
- can name a graft they want and which enemy has it;
- change how they fight to protect a part at least once;
- can explain why they lost a part, a fight, or the run.

If it fails, change the loop. Do not add content.

The engine gets a feature only when the next playable build needs it.

### 17.2 Commercial requirements

- Original art before a store page goes up. DawnLike is the prototype tileset. If any of it ships, its license terms apply: see `assets/sprites/dawnlike/LICENSE.txt`.
- Automated Windows builds from step 1.

### 17.3 Cut-first list

In order: opportunities, armor fitting, Toughening, Marrow Broth and Grave Tincture,
visit conditions, then levels 5 (The Quarry) and 9 (The Bell Choir).

---

## 18. Design Risks & Open Questions

1. **Ichor treadmill feel** — rejection could read as a chore. §5.4 gives numbers to test. Watch whether testers plan around Ichor or merely tolerate it.
2. **Harvest pacing** — 3–5 AP of surgery could stall fights. Fallback: quick harvest (1 AP, −40% quality).
3. **Careful kills may be too slow or too safe** — the §7.4 table assumes standing targets. If retreating while enemies bleed wins every fight, raise enemy speed or bandaging before touching bleed values.
4. **Conspicuousness dead end** — a full-predator body loses stealth and trade. Intended, but its power must make up for it.
5. **Heat** — one track in 1.0. Splitting Crown and Church is an Appendix B idea.
6. **Open:** are parts manifests visible before the first kill? Current lean: hidden until you've harvested one of that enemy, then remembered across runs.
7. **Disturbance pacing** — §8.1 is untested. If it hurries players past the interesting decisions, slow the time points before removing them.
8. **Authored levels may get stale** — ten levels in a 10–14 loop run means repeats. Conditions and return changes must be enough; if not, add entry points before considering generation.
9. **Group fights** — v0.2's numbers made three enemies unbeatable. v0.3 is tuned by simulation ([COMBAT_FLOW.md](COMBAT_FLOW.md#5-what-the-numbers-say)), not yet by play.
10. **Open:** is losing a limb on every break too harsh with only 6 limb slots in 1.0 and 4 in the prototype?

---

## Appendix A — Changes from v0.1

| Area | v0.1 | v0.2 | Why |
|------|------|------|-----|
| Killing | Head or torso to 0 HP | Vitality pool; zones separate | Every kill ruined the best parts |
| Flesh types | 9, of which avian, reptile, and prey had no donor in the roster | 3, all with donors | Parts could not be obtained |
| Slots | 33 (documented as 31) | 16 | UI and content load; many slots barely mattered |
| Enemies | 27 (documented as 24) | 12 | Scope |
| Locations | 8 | 4 + finale | Scope |
| Run length | 15–30 hours | 3–5 hours | Run-ending death didn't fit a 30-hour run |
| Run-ending death | Brain-stem hit or drowning, with a "luck margin" | Broken while Threadbare | Avoidable and always announced |
| First strike | 0 AP, always hits | Normal AP, always hits unaimed only | Free kills were the best strategy |
| Rejection | No rates given | Rates and upkeep table | The core economy could not be evaluated |
| Stats | Part stats × condition, *and* halved below 30% | Additive, four condition bands | Two overlapping rules |
| 5 AP organ harvest | Impossible with a 4 AP body | Progress carries over between turns | Rules conflict |
| Heat | Crown and Church | One track | Listed as a v0.1 risk |
| Lair | Walkable map, 8 rooms, defense event | One screen, 6 stations, flat penalty | Scope |
| Escalation | Every 7 days, no end | Every 6 days, 6 steps | Fits the shorter run |

### v0.2 → v0.3

| Area | v0.2 | v0.3 | Why |
|------|------|------|-----|
| Enemy attacks | As many as AP allows | One per turn | Two enemies usually beat a starting body; three always did |
| Recovery in raids | None | Transfuse | One bad fight ended a raid |
| Player moves | Attack, aim, guard | Adds Shove and one special per weapon | Fights were static |
| Alarms | Per location | One Disturbance clock with level events | Clearer, and waiting has a cost |
| Levels | Assembled from ~40 room templates | Ten authored levels with changing conditions | Less work for one developer, better pacing |

---

## Appendix B — After 1.0

Kept for updates or a sequel. None of it should shape 1.0 code beyond keeping content
data-driven. Full descriptions are in v0.1 (git history of this file).

- **Flesh:** avian, reptile, prey, magical beast (mutation), mage flesh and the arcane branch. Each needs at least two donor enemies.
- **Locations:** Castle Gatehouse, Castle Interior, Vessig's Tower, the Sunken Lair.
- **Slots:** neck, shoulders, stomach, vocal tract, feet, split spine and paired organs.
- **Levels:** procedural assembly from room templates (design kept in the master plan, §7).
- **Enemies:** twelve ideas in [ENEMIES.md](ENEMIES.md#6-ideas-after-10).
- **Systems:** splicing, grown armor, voice mimicry, permanent acclimation, roaming Inquisitor, captives, trophy wall, walkable lair, lair defense, separate Church Heat, masterwork gear.
- **Fluids:** Quickening Broth, Stone Blood, Arcane Conductant, Wyrm Ash Tincture.

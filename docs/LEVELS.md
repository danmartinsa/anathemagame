# FLESHGOLEM: ANATHEMA — Levels

**Companion to:** [`GDD.md`](GDD.md) §10 (locations), [`ENEMIES.md`](ENEMIES.md), [`COMBAT_FLOW.md`](COMBAT_FLOW.md)
**Contents:** one prototype map and ten levels for 1.0. Rules live in the GDD; this document says how each level uses them.

Levels are **hand-authored**. Replay comes from what changes around them (§4), not from
generated layouts. For one developer, ten good maps are cheaper to build and test than a
generator plus the forty room templates it needs.

---

## Table of Contents

1. [The level list](#1-the-level-list)
2. [How the player explores a level](#2-how-the-player-explores-a-level)
3. [Placement rules](#3-placement-rules)
4. [What changes between visits](#4-what-changes-between-visits)
5. [Map legend](#5-map-legend)
6. [The levels](#6-the-levels)
7. [Checklist for a new level](#7-checklist-for-a-new-level)

---

## 1. The level list

| Level | Type | Tier | Opens | Size | Enemies | Teaches |
|-------|------|------|-------|------|---------|---------|
| [Prototype: The Quarantine Barn](#prototype-the-quarantine-barn) | Village edge | 1 | Prototype | 34×18 | 3 | The whole loop |
| [1. Marsh End](#1-marsh-end) | Village | 1 | Day 1 | 46×20 | 6 | Noise |
| [2. Gallows Crossing](#2-gallows-crossing) | Bandit camp | 1 | Day 1 | 46×20 | 5 | Open ground |
| [3. Cobb's Ford](#3-cobbs-ford) | Village | 1 | Day 1 | 48×20 | 6 | Guarded crossings |
| [4. The Thornmother](#4-the-thornmother) | Beast warren | 2 | Step 1 | 46×22 | 8 | Darkness and packs |
| [5. The Quarry](#5-the-quarry) | Bandit camp | 2 | Step 1 | 48×22 | 9 | Height and one-way drops |
| [6. Aldergate](#6-aldergate) | Village | 2 | Step 2 | 50×24 | 12 | Controlling the alarm |
| [7. The Ossuary](#7-the-ossuary) | Monastery crypt | 2 | Step 2 | 48×22 | 6 | Enemies that don't bleed |
| [8. The Alpha's Hollow](#8-the-alphas-hollow) | Beast warren | 3 | Step 3 | 48×24 | 7 | Turning enemies on each other |
| [9. The Bell Choir](#9-the-bell-choir) | Monastery crypt | 3 | Step 3 | 50×24 | 10 | Acting under cover of sound |
| [10. The Lower Crypt](#10-the-lower-crypt) | Finale | 3 | Research | 48×24 | 4 | Everything |

A 10–14 loop run visits most levels once and repeats a few. Tier 1 levels stay useful
late because they are quick and safe sources of common parts and blood.

---

## 2. How the player explores a level

Every level is explored in the same five beats. A level that skips one feels wrong.

| Beat | What the player does | What the level must provide |
|------|----------------------|-----------------------------|
| **1. Read** | Stands in the entry zone and looks | A safe entry, no enemy within 9 tiles, and one landmark in view |
| **2. Choose** | Picks a route | At least two routes that differ in risk, not only in length |
| **3. Hunt** | Finds a donor worth taking and a quiet way to it | Enemies visible or audible before they notice you |
| **4. Take** | Fights and operates | A chokepoint near every group, and a reason not to stay |
| **5. Leave** | Carries it out, heavier and slower | A way back that has changed, and a second exit |

**What the player knows on arrival.** The world map shows the level's type, tier, enemy
types seen before, and its current condition (§4). The layout is unknown on a first visit.
On later visits the walls and doors already seen are drawn on the map from the start;
enemies are not.

**Seeing.** Sight is 9 tiles, halved in darkness and brush. Explored tiles stay on the
map, dimmed. Enemies out of sight disappear from it.

**Hearing.** Enemies that make noise out of sight show as a sound marker at their
tile, with an icon for the kind of sound (steps, breathing, singing) but not the name.

**Being heard and seen.** Holding `Alt` shows vision cones of enemies in sight and your
noise radius, before you move.

**Pressure.** The Disturbance clock (GDD §8.1) rises with time and noise, and each
level below says what happens at each stage. A quiet raid of 40–60 turns reaches Uneasy
around turn 50.

**Prize.** Each level has one guaranteed reward at its far end. Reaching it is optional:
extraction is allowed at any time.

---

## 3. Placement rules

1. **Groups, not individuals.** Enemies are placed in groups of 1–3 that fight together. The table for each level names them A, B, C.
2. **Size limits.** Tier 1: 2 per group. Tiers 2–3: 3 per group. The simulation in [COMBAT_FLOW.md](COMBAT_FLOW.md#5-what-the-numbers-say) shows why: a starting body beats two enemies and usually loses to three.
3. **Keep groups at least 7 steps apart**, further than a normal fight can be heard (4 tiles). Groups should join because the player was careless or slow, not because of the layout.
4. **Give every enemy a job.** Guarding, eating, sleeping, praying. The job explains where it looks and how to get past it.
5. **Put a chokepoint within 5 tiles of every group.**
6. **First enemy at least 9 steps from the entry.**
7. **Put the wanted donor in the awkward place.** The best part on a level should not be the easiest kill.
8. **Never require a kill.** Every prize can be reached with at least one group left alive.

---

## 4. What changes between visits

**Condition.** Each visit rolls one, shown on the world map before you travel:

| Condition | Effect |
|-----------|--------|
| Clear | None |
| Rain | Noise radii −1, dogs and wolves can't smell, fire does nothing |
| Fog | Sight 5 for everyone |
| Night | The level is dark except near light; human enemies carry lanterns |
| Feast day | Villages and camps: one group is drunk (−20% accuracy, slower to notice), one more farmer or brigand |
| Fresh patrol | One group swaps places with another |

**Return visits.** Each level lists one permanent change after your first raid.
**Escalation.** From step 3, one member of one group in each tier 1 level is replaced by the next enemy up (Farmer → Militiaman → Hired Sword).
**The dead stay dead** for 6 days. Then ordinary groups return; uniques never do.

---

## 5. Map legend

One character is one tile. Coordinates are (column, row) from 0 at the top left.

| Tile | Meaning | Tile | Meaning |
|------|---------|------|---------|
| `#` | Wall or solid object | `E` | Entry and extraction |
| `.` | Floor | `X` | Secondary exit |
| `"` | Brush or darkness: sight halved | `P` | Prize |
| `~` | Water: double move cost, noise +2 | `$` | Loot container |
| `+` | Door | `T` | Ward trap |
| `L` | Locked door | `!` | Bell |
| `^` | One-way drop | | |

Enemies: `f` Farmer, `m` Militiaman, `p` Priest, `b` Brigand, `h` Hired Sword,
`z` Zealot Guard, `d` War Dog, `w` Wolf, `B` Cave Bear, `A` Warren Alpha, `r` Revenant,
`U` the Unfinished One.

**Odds** in each level give the simulated chance to clear every group: *all ambushed /
half ambushed / two groups merged*. They use simple tactics and no shoves, serums, or
retreats, so compare levels with them rather than reading them as real win rates.

---

## 6. The levels

### Prototype: The Quarantine Barn

**Prototype only (Stages 1–4). Outskirts of Marsh End**

Everything the prototype must prove, on one screen-and-a-half: three flesh types, three approaches, one chokepoint each. The village locked its plague dead, a mad wolf, and its grain in the same place and posted one tired man to watch.

```
##################################
#""""""""""""""""""""""""""""""""#
#""""""""""""""""""""""""""""""""#
#......................#########.#
#......................#.......#.#
#........#####.#####...#....w..#.#
#........#.........#...........#.#
#........#.......$.#...#.......#.#
#E............#....#...#########.#
#........#..m.#....#.............#
#........#....#..................#
#........#....#....#...###.#####.#
#........###########...#.......#.#
#......................#.......#.#
#......................#....r..#.#
#""""""""""............#......P#.#
#""""""""""............#########.#
##################################
```

| Entry to prize | Nearest two groups | Expected body | Odds |
|---|---|---|---|
| 31 steps | B and C, 17 steps | Starting body | 100 / 98 / 89 (raid 1), 97 / 82 / 38 (raid 4) |

**How you explore it**

1. **Start** on the west road. The barn fills the view, with a gap in its west wall straight ahead.
2. **Choose an order.** The militiaman is closest. The wolf's yard (north-east) and the plague pit (south-east) can both be reached around the barn without meeting him.
3. **Learn the gaps.** The barn, the yard, and the pit each open through one-tile gaps, where only one enemy can reach you at a time.
4. **Leave** the way you came, now carrying weight.

**Enemy placement**

| Group | Enemy | Tile | Job |
|-------|-------|------|-----|
| A | Militiaman | (12, 9) | Guards the barn door |
| B | Wolf | (28, 5) | Chained in the kennel yard until it wakes |
| C | Revenant | (28, 14) | Lies in the plague pit |

**Fighting here.** The barn's back room holds the loot and two exits, so you can retreat through it. The yard is a dead end: fighting the wolf from its gap is safe, inside is not. The pit is slow and cramped, which suits a club against the revenant.

**Disturbance.** Not in the prototype. Enemies wake when you come within 6 tiles, or when an ally within 4 is hurt.

**What you take.** Wolf arm or jaw (the graft that changes your next raid), revenant legs, human heart or spleen. The prize chest holds 2 Iron Salt and bonewort for one batch of Ichor.

**On return.** This map is replayed for the whole prototype run. Raid 2 adds a militiaman in the barn's back room. Raid 3 adds one more beside the first guard. Raid 4 adds a wolf by the pit entrance.

**Playtest question.** Do players pick a target because of the part it carries?

---

### 1. Marsh End

**Village · Tier 1 · open from day 1**

A drowned village of stilt houses joined by one causeway. The first real level: it teaches that noise is a place, and that water is loud.

```
##############################################
#""""""""~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~#
#""""""""~~########~~~~#########~~~~~~~~~~~~~#
#""""""""~~#......#~~~~#.......#~~~~~~~~~~~~~#
#""""""""~~#....f.#~~~~#.$.....#~~~~~~~~~~~~~#
#""""""""~~#......#~~~~#.......#~~~~##########
#""""""""~~###+####~~~~####+####~~~~#.!.....##
#""""""""~~~~~.~~~~~~~~~~~~.~~~~~~~~#..p....##
#""""""""~~~~~.~~~~~~~~~~~~.~~~~~~~~#......P##
#E..................m...............+.......##
#...................................#...m...X#
#""""""""~~~~~.~~~~~~~~~~~~.~~~~~~~~#.......##
#""""""""~~~~~.~~~~~~~~~~~~.~~~~~~~~#.......##
#""""""""~~###+####~~~~####+####~~~~#.......##
#""""""""~~#......#~~~~#.......#~~~~##########
#""""""""~~#.$....#~~~~#..d...f#~~~~~~~~~~~~~#
#""""""""~~#......+....+.......#~~~~~~~~~~~~~#
#""""""""~~########~~~~#########~~~~~~~~~~~~~#
#""""""""~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~#
##############################################
```

| Entry to prize | Nearest two groups | Expected body | Odds |
|---|---|---|---|
| 42 steps | A and B, 10 steps | Starting body | 100 / 99 / 75 |

**How you explore it**

1. **Start** in tall reeds on the west bank, hidden, with the whole causeway ahead.
2. **Read it.** One militiaman walks the only dry road. Lamps show which houses are lived in.
3. **Pick a route.** The causeway is fast and exposed. The house on the south-west has a second door onto the planks behind it, which bypasses the guard but comes out in the dog's house. Wading reaches any house but every step can be heard.
4. **Reach the chapel** at the east end. Its door faces the causeway; the priest and his bell are in the corner.
5. **Leave** back along the causeway, or by the boat behind the chapel (secondary exit).

**Enemy placement**

| Group | Enemy | Tile | Job |
|-------|-------|------|-----|
| A | Farmer | (16, 4) | Mends nets indoors |
| B | Militiaman | (20, 9) | Walks the causeway between the two crossings |
| C | War Dog | (26, 15) | Sleeps by the hearth |
| C | Farmer | (30, 15) | Feeds the dog |
| D | Militiaman | (40, 10) | Posted inside the chapel |
| — | Priest | (39, 7) | Stands beside the bell; does not fight |

**Fighting here.** House doors are one tile wide. The causeway is two tiles wide, so two enemies fit side by side. Shoving someone into the water knocks them down.

**Disturbance.** **Uneasy:** the farmers bar their doors (locked). **Searching:** the causeway guard and the dog walk house to house. **Hunted:** two militiamen arrive at the west bank, between you and the main exit. The boat stays free.

**What you take.** Common human parts, a dog's jaw. **Prize:** the chapel's bone-saw, a tier 2 surgical kit.

**On return.** The south planks are pulled up and the chapel guard brings a dog.

**Playtest question.** Do players notice the back route before their second raid?

---

### 2. Gallows Crossing

**Bandit camp · Tier 1 · open from day 1**

A crossroads where brigands collect tolls under a row of gibbets. No Heat and no bell: nobody will come, so nobody will stop either. It teaches open-ground fighting.

```
##############################################
#""""""""""""""""""""""""""""""""""""""""""""#
#"""""""""""""""""""""""""""""""""""""""""""X#
#""""""""""""""""""""""""""""""""""""""""""""#
#..................."".........########..#...#
#..................."".........#.$....#..#...#
#........##.........""....##...+...b..#..#...#
#........##...............##...#......#..#...#
#..............................########..#...#
#..............##.....b......................#
#E..........b..##............................#
#......................d.......###+####..#...#
#..............................#......#..#.$.#
#........##.........""....##...#...h..#..#...#
#........##.........""....##...#....P.#..#...#
#..................."".........########..#...#
#""""""""""""""""""""""""""""""""""""""""""""#
#""""""""""""""""""""""""""""""""""""""""""""#
#""""""""""""""""""""""""""""""""""""""""""""#
##############################################
```

| Entry to prize | Nearest two groups | Expected body | Odds |
|---|---|---|---|
| 37 steps | A and B, 10 steps | Starting body | 100 / 91 / 78 |

**How you explore it**

1. **Start** on the west road in plain view, with brush along both edges of the map.
2. **Read it.** A fire in the middle lights everything near it. The gibbets and wagons (solid blocks) are the only cover.
3. **Pick a route.** The north brush leads behind the toll house. The south brush leads to the prisoner tent. The road leads into the firelight.
4. **Reach the tent** in the south-east. The prize is a wounded man, already Dying: his organs are yours if you get there and work fast.
5. **Leave** by the road, or by the brush at the north-east corner.

**Enemy placement**

| Group | Enemy | Tile | Job |
|-------|-------|------|-----|
| A | Brigand | (12, 10) | Watches the road, half asleep |
| B | Brigand | (22, 9) | Sits at the fire |
| B | War Dog | (23, 11) | Lies at the fire |
| C | Brigand | (35, 6) | Counts coin in the toll house |
| D | Hired Sword | (35, 13) | Guards the prisoner tent |

**Fighting here.** Around the fire, everyone sees everyone. Fight with a wagon at your back so only two can reach you. The toll house and tent have one door each.

**Disturbance.** **Uneasy:** the brigand at the fire starts a patrol loop. **Searching:** the toll house empties and joins him. **Hunted:** the hired sword finishes the prisoner to deny you, and the prize is gone.

**What you take.** Brigand hands and arms, one conditioned arm from the hired sword. **Prize:** one human organ of your choice at full freshness.

**On return.** The brush on one side is burned back and a second dog sleeps there.

**Playtest question.** Do players use the brush, or does the road feel like the intended path?

---

### 3. Cobb's Ford

**Village · Tier 1 · open from day 1**

A mill town split by a river with one guarded bridge. Your fence lives here, so raiding it costs you trade. It teaches crossing guarded ground.

```
################################################
#"""""""""""""".....~~~~~~."...................#
#"""""""""""""".....~~~~~~.".#########.........#
#"""""""""""""".....~~~~~~.".#.......#.........#
#...................~~~~~~...#..f....#.........#
#.....###+#####.....~~~~~~...+.......#..########
#.....#.......#.....~~~~~~...#.......#..#.....##
#.....#.$.....#.....~~~~~~...####+####..#...P.##
#.....#.......+.....######..............#.....##
#.....#.......#..m......................+.....##
#.....#########.............m.d.........#.....##
#...................######..............#..m..##
#...................~~~~~~...####+####..#.....##
#E..................~~~~~~...#.......#..########
#...................~~~~~~...#.....m.#.........#
#...................~~~~~~...#.......+.........#
#"""""""""""".......~~~~~~...#.$.....#.........#
#"""""""""""".......~~~~~~...#########........X#
#"""""""""""".......~~~~~~.....................#
################################################
```

| Entry to prize | Nearest two groups | Expected body | Odds |
|---|---|---|---|
| 43 steps | B and C, 7 steps | Starting body | 100 / 93 / 77 |

**How you explore it**

1. **Start** on the south-west bank, with brush on either side.
2. **Read it.** The bridge has a guard at each end and a dog on the far side. The river runs the full height of the map.
3. **Pick a route.** Cross the bridge, or wade north by the mill (loud but far from the dog) or south by the guardhouse (loud and close to a resting guard).
4. **Reach the tithe store** at the east edge, a single room with one door and one guard.
5. **Leave** back over the river with a heavy load, or by the south-east track past the guardhouse's back door.

**Enemy placement**

| Group | Enemy | Tile | Job |
|-------|-------|------|-----|
| A | Militiaman | (17, 9) | Holds the west end of the bridge |
| B | Militiaman | (28, 10) | Holds the east end of the bridge |
| B | War Dog | (30, 10) | Roams near the east guard |
| C | Farmer | (32, 4) | Works the mill |
| D | Militiaman | (35, 14) | Rests in the guardhouse |
| E | Militiaman | (43, 11) | Guards the tithe store |

**Fighting here.** The bridge is two tiles wide with walls on both sides: the best chokepoint in tier 1, for whoever holds it. The guardhouse has two doors, so you can be surrounded in it.

**Disturbance.** **Uneasy:** the resting guard steps out. **Searching:** both bridge guards hold the bridge together. **Hunted:** militia arrive from the south-east track, closing the secondary exit.

**What you take.** Common human parts from sturdier donors. **Prize:** tithe coin and iron, enough for one lair upgrade.

**On return.** **Raiding here closes the fence for one escalation step.** The bridge gains a gate that needs opening (1 AP, loud).

**Playtest question.** Is the fence worth protecting, or do players raid it without thinking?

---

### 4. The Thornmother

**Beast warren · Tier 2 · from escalation step 1**

A nest of tunnels under a thorn thicket, home to wolves that share it with something larger. It teaches darkness and packs.

```
##############################################
##############################################
##################........####################
##################."""w...####################
###########........"""...........#############
###########.######.$....w.######.#############
###########.######........######.#############
###########.####################.#############
########.......################...........####
########....w..######.......###........P..####
########.......######...w...###.............X#
#E...................................B....####
#..............######....w..###...........####
########.......######.......###...........####
########.......################...........####
###########.##########################.#######
###########.######........############.#######
###########.######..w.""".############.#######
###########..........."""..............#######
##################...w..$.####################
##################........####################
##############################################
```

| Entry to prize | Nearest two groups | Expected body | Odds |
|---|---|---|---|
| 38 steps | A and C, 12 steps | Mid-run body | 99 / 92 / 37 |

**How you explore it**

1. **Start** at a tunnel mouth. It is dark: you see 4 tiles without a lantern, dark vision, or Nightmare Sap.
2. **Read it by ear.** Sound markers show breathing in the side chambers before you see them.
3. **Pick a route.** From the first chamber, the middle tunnel is shortest and crosses the feeding wolves. The north tunnel passes the nursery, the south one the wet tunnel. All three meet at the bear.
4. **Reach the den.** The Thornmother sleeps on the prize. You can take it without waking her if you make no noise within 5 tiles.
5. **Leave** back through the tunnels, or by the crack behind the den, which is too narrow while Overloaded.

**Enemy placement**

| Group | Enemy | Tile | Job |
|-------|-------|------|-----|
| A | Wolf | (12, 9) | Guards the first chamber |
| B | Wolf | (22, 3) | Sleeps in the nursery |
| B | Wolf | (24, 5) | Sleeps in the nursery |
| C | Wolf | (24, 10) | Feeds at the carcass |
| C | Wolf | (25, 12) | Feeds at the carcass |
| D | Wolf | (20, 17) | Prowls the wet tunnel |
| D | Wolf | (21, 19) | Prowls the wet tunnel |
| E | Cave Bear | (37, 11) | The Thornmother; sleeps over the prize |

**Fighting here.** Tunnels are one tile wide: wolves come one at a time and can't flank. Chambers are where packs win. A two-handed polearm can't be used in the tunnels.

**Disturbance.** **Uneasy:** the wet-tunnel pair starts to roam. **Searching:** the nursery wakes. **Hunted:** the bear wakes and hunts by smell.

**What you take.** Two good wolves and a bear arm. **Prize:** the bear's cache: a preserved predator heart.

**On return.** The pack has a new leader: one wolf gains 6 Vitality. The bear, if killed, stays dead and wolves take the den.

**Playtest question.** Do players steal the prize, or always kill the bear?

---

### 5. The Quarry

**Bandit camp · Tier 2 · from escalation step 1**

A mercenary company living in a stepped stone pit. Three terraces, few ramps, and lookouts above. It teaches height and one-way choices.

```
################################################
##################"""""".......................#
##################"""""".....#................X#
##################...........#........b..b.....#
##################...........#.................#
##################.............................#
####################..##################..######
####################..##################..######
#..............................#####...........#
#..$......##...................#####...........#
#.........##....h.........................h....#
#.................b............#####.........P.#
#..............................#####...........#
#####..####################^^############+######
#####..####################^^############+######
#..........................^^..................#
#...........##...................##............#
#...........##..b................##............#
#E................b...###.....h..##............#
#""""""""......................d.............$.#
#""""""""......................................#
################################################
```

| Entry to prize | Nearest two groups | Expected body | Odds |
|---|---|---|---|
| 46 steps | A and C, 12 steps | Mid-run body | 99 / 68 / 27 |

**How you explore it**

1. **Start** in the scrub at the south-west corner, on the pit floor.
2. **Read it.** The slingers on the top terrace see the lower ones by daylight. The wagon in the south-east is the loud, obvious target.
3. **Pick a route.** Climb the west ramp and cross the middle terrace under the lookouts, or cross the pit floor past the dice players and the wagon to the door by the paymaster.
4. **Drop down.** The ledge on the middle terrace is a one-way fall to the pit: a fast way out, and a mistake if you aren't done.
5. **Reach the paymaster** on the east side of the middle terrace.
6. **Leave** by the south-west, or by the hoist at the top north-east corner.

**Enemy placement**

| Group | Enemy | Tile | Job |
|-------|-------|------|-----|
| A | Brigand | (16, 17) | Plays dice in the pit |
| A | Brigand | (18, 18) | Plays dice in the pit |
| B | Hired Sword | (16, 10) | Walks the middle terrace |
| B | Brigand | (18, 11) | Walks with the hired sword |
| C | Hired Sword | (30, 18) | Guards the wagon |
| C | War Dog | (31, 19) | Chained to the wagon |
| D | Brigand | (38, 3) | Sling lookout on the top terrace |
| D | Brigand | (41, 3) | Sling lookout on the top terrace |
| D | Hired Sword | (42, 10) | Paymaster's guard |

**Fighting here.** Slingers can hit the terraces below but not the pit wall directly beneath them. Shoving someone off the ledge costs them 6 Vitality and a Knockdown. The stone blocks on the floor break line of sight.

**Disturbance.** **Uneasy:** the dice game ends and both players look around. **Searching:** the middle-terrace pair comes down the ramp. **Hunted:** no one arrives, but every group knows where you are.

**What you take.** The best source of conditioned arms and torsos. **Prize:** the pay chest and one forged weapon.

**On return.** The west ramp is watched by a dog, and the hoist needs two turns to work.

**Playtest question.** Do players understand the ledge is one-way before they use it?

---

### 6. Aldergate

**Village · Tier 2 · from escalation step 2**

A walled market town under curfew. The gate is guarded, the church bell is feared, and there are people who aren't soldiers. It teaches control of the alarm.

```
##################################################
#"""""".#........................................#
#"""""".#...##########...#########...............#
#"""""".#...#........#...#.......#...............#
#"""""".#...#.$......#...+..m....#...............#
#"""""".#...#.....f..#...#.....m.#...............#
#"""""".#...#........#...#.......#...#############
#"""""".#...#........#...####+####...#.!........##
#"""""".#...####+#####...............#..p.....P.##
#"""""".#............................#...#......##
#"""""".#..................####......#...#......##
#E""""".+.m............m...####......+...#.m....##
#E""""".+..................####......+...#...d..##
#"""""".#.d.............m............#...#.m....##
#"""""".#...####+#####...............#..........##
#"""""".#...#........#...............#..........##
#"""""".#...#........#...####+####...#..........##
#"""""".#...#.$...f..+...#.......#...#####+#######
#"""""".#...#........#...#.......#...............#
#"""""".#"""##########...#.......+...............#
#""""""."""""............#.....$.#...............#
#"""""".#""""............#.......#...............#
#"""""".#""""............#########..............X#
##################################################
```

| Entry to prize | Nearest two groups | Expected body | Odds |
|---|---|---|---|
| 46 steps | B and C, 10 steps | Mid-run body | 99 / 91 / 56 |

**How you explore it**

1. **Start** on the west road, in the tree line facing the gate.
2. **Read it.** One guard and one dog at the gate, a patrol crossing the square, light in the barracks.
3. **Get in.** Through the gate, or through the collapsed wall to the south-west, hidden by weeds.
4. **Cross the market.** The well house in the centre blocks sight across the square. Houses have two doors in places and can be used to pass unseen.
5. **Silence the bell.** The priest is in the church's north corner. If he is Dying, dragged off, or the bell rope is cut (2 AP), there is no alarm at all.
6. **Leave** by the breach or the gate, or by the postern in the south-east corner.

**Enemy placement**

| Group | Enemy | Tile | Job |
|-------|-------|------|-----|
| A | Militiaman | (10, 11) | Gate guard |
| A | War Dog | (10, 13) | Gate dog |
| B | Militiaman | (23, 11) | Patrols the market loop |
| B | Militiaman | (24, 13) | Patrols the market loop |
| C | Militiaman | (28, 4) | Off duty in the barracks |
| C | Militiaman | (31, 5) | Off duty in the barracks |
| D | Militiaman | (43, 11) | Church guard |
| D | Militiaman | (43, 13) | Church guard |
| D | War Dog | (45, 12) | Church dog |
| — | Priest | (40, 8) | Rings the bell if warned |
| — | Farmer | (18, 17) | Runs for the church if she sees you |
| — | Farmer | (18, 5) | Runs for the church if he sees you |

**Fighting here.** The barracks has a south and a west door: holding one leaves the other open. The church is split by a screen wall that you can fight around.

**Disturbance.** **Uneasy:** farmers run for the church to warn the priest. **Searching:** the barracks empties into the square. **Bell rung:** jumps to Hunted. **Hunted:** the gate shuts and four militiamen muster at the well after 10 turns.

**What you take.** Many common human parts, two dogs. **Prize:** the reliquary: research notes worth one free Grimoire node.

**On return.** The breach is repaired and the patrol becomes three. Raiding it twice raises Heat by half again.

**Playtest question.** Do players plan around the priest?

---

### 7. The Ossuary

**Monastery crypt · Tier 2 · from escalation step 2**

The monks stacked their dead with care. Some have started to move. Nothing here bleeds, so everything you learned about bleeding kills stops working.

```
################################################
################################################
###########################.........############
#############.........#####.$.......############
#############.........#####...r.....############
#############..#.#.#....T.................######
#############.........#####......r..#####.######
#############..#.#.#..#####.........#####+######
#############.........#########.######.........#
#........####..#.#.#..#########.######.......P.#
#........####.........#########T######.........#
#E............r.......#########.######....z....#
#........####.........#########.######.........#
#........####..#.#.#..#########.######.....r..X#
#############.........#####.........##.........#
#############..#.#.#..#####.........#####+######
#############.........#####.........#####.######
#############..#.#.#...........z......T...######
#############"""""""""#####.........############
#############"""""""""#####.......$.############
################################################
################################################
```

| Entry to prize | Nearest two groups | Expected body | Odds |
|---|---|---|---|
| 51 steps | B and C, 12 steps | Mid-run body | 100 / 87 / 66 |

**How you explore it**

1. **Start** at the foot of the crypt stair.
2. **Read it.** The bone hall is a grid of pillars. Dormant revenants look like the other dead, but the preview names them once you are within 3 tiles.
3. **Pick a wing.** North: two revenants on biers. South: one zealot at prayer. A trapped passage links the wings behind the pillars.
4. **Mind the seals.** Ward plates (T) are visible within 2 tiles, or from anywhere with the Grimoire note. Stepping on one is loud and burns 4 Vitality. They cost 2 AP to disarm.
5. **Reach the reliquary** in the east, by the north or south door.
6. **Leave** by the stair, or by the charnel chute beside the reliquary.

**Enemy placement**

| Group | Enemy | Tile | Job |
|-------|-------|------|-----|
| A | Revenant | (14, 11) | Dormant in a wall niche |
| B | Revenant | (30, 4) | Dormant on a bier |
| B | Revenant | (33, 6) | Dormant on a bier |
| C | Zealot Guard | (31, 17) | Prays over the bones |
| D | Zealot Guard | (42, 11) | Guards the reliquary |
| D | Revenant | (43, 13) | Dormant; wakes if the zealot shouts |

**Fighting here.** Between pillars, only two enemies can reach you. Revenants have 4 AP: you can always walk away from them, but not with a zealot chasing you. Undead give no blood, so bring vials.

**Disturbance.** **Uneasy:** the zealots start walking. **Searching:** revenants within 10 tiles of the last noise wake. **Hunted:** all of them wake.

**What you take.** Undead legs and torsos, conditioned zealot parts. **Prize:** a sealed undead heart, the key piece of Stilled Blood.

**On return.** The monks burn some of the dead: one fewer revenant, one more zealot.

**Playtest question.** Do players switch to a blunt weapon for this level?

---

### 8. The Alpha's Hollow

**Beast warren · Tier 3 · from escalation step 3**

A sinkhole open to the sky where the largest pack in the Weald sleeps around its leader. It teaches using enemies against each other.

```
################################################
################################################
################################################
################################################
########################..................######
########...........#####."".............P.######
########.""".......#####.""...............######
########.""".B...........""....~~~....A...######
########.""".......#####.......~~~........######
########.$.........#####.......~~~..w.......X###
########...........#####..................##.###
#############.##########..................##.###
#############.##########..................##.###
#############.################.#######^#####.###
#############.################.######....###.###
#############.################.######..$.###.###
#########.........########........###....###.###
#########.........########."""....####.#####.###
#########.....w...########."""w...####.#####.###
#########....................................###
#E.............w..########.....w..##############
#.................########........##############
#########.........##############################
################################################
```

| Entry to prize | Nearest two groups | Expected body | Odds |
|---|---|---|---|
| 43 steps | A and B, 11 steps | Late-run body | 98 / 45 / 23 |

**How you explore it**

1. **Start** in the south-west tunnel, with the wind in your face: wolves can't smell you until you pass the first cave.
2. **Read it.** Claw marks separate bear ground (west cave) from wolf ground. Neither crosses the line by choice.
3. **Pick a route.** Through the bear's cave to the hollow's west lip, or through the pack den to its south entrance.
4. **Lead the bear.** If it is chasing you when you enter the hollow, bear and wolves fight each other first.
5. **Reach the high ledge** at the hollow's north-east, where the Alpha keeps what it kills.
6. **Leave** by the drop into the bone pit (one way, comes out behind the den), or by the east cleft.

**Enemy placement**

| Group | Enemy | Tile | Job |
|-------|-------|------|-----|
| A | Wolf | (14, 18) | Guards the cave mouth |
| A | Wolf | (15, 20) | Guards the cave mouth |
| B | Cave Bear | (13, 7) | Holds the west cave; hates the wolves |
| C | Wolf | (30, 18) | Sleeps in the pack den |
| C | Wolf | (31, 20) | Sleeps in the pack den |
| D | Warren Alpha | (38, 7) | The Alpha; watches from the ledge |
| D | Wolf | (36, 9) | Stays near the Alpha |

**Fighting here.** The hollow is wide open and the Alpha attacks twice per turn. The pool in the middle slows wolves as much as you. Fight at the west lip, where the tunnel is one tile wide.

**Disturbance.** **Uneasy:** the Alpha howls and the den wakes. **Searching:** the pack moves to the south entrance. **Hunted:** two more wolves enter by the east cleft.

**What you take.** Prime predator parts. The Alpha's jaw, arms, and heart start at +15% quality. **Prize:** a grown pelt that counts as light armor and fits predator bodies.

**On return.** The Alpha doesn't come back. The strongest wolf left takes its place, without the second attack.

**Playtest question.** Does anyone find the bear trick without being told?

---

### 9. The Bell Choir

**Monastery crypt · Tier 3 · from escalation step 3**

A buried chapel where zealots sing around the bell that keeps the dead still, or wakes them. The hardest ordinary level: every group is close to another.

```
##################################################
##################################################
####################.........#####################
####################.$.......#####################
####################....r........#################
###############..............###.#################
###############.####......r..###T#################
###############.####.........###.########........#
############........############.########......P.#
############........###...............###........#
#.......####....z...###...#..#....#...###...z....#
#.......####........###.......z.z.....###........#
#E..........+..........+.......!.........+....r..#
#.......####.....z..###...#..#..z.#...###........#
#.......####........###...............###...z....#
############""".....############.########........#
############"""....."""".....###.########........#
###############.####""""...........T.............#
###############.####.........###.#################
###############..................#################
####################.$.......#####################
####################........X#####################
##################################################
##################################################
```

| Entry to prize | Nearest two groups | Expected body | Odds |
|---|---|---|---|
| 46 steps | C and D, 12 steps | Late-run body | 100 / 85 / 53 |

**How you explore it**

1. **Start** on the pilgrim stair in the west.
2. **Read it by sound.** The singing covers noise: while the choir is alive and calm, your noise radius is halved everywhere.
3. **Clear or skip the vestry**, the only way in.
4. **Pick a gallery.** North cells hold two dormant revenants and a trap. The south gallery is dark and longer, with a second exit, and its passage runs right round to the sanctum.
5. **Decide about the choir.** Kill it and lose the cover. Leave it and it stands between you and the way out.
6. **Reach the sanctum** in the east.
7. **Leave** by the stair, or by the shaft in the south gallery.

**Enemy placement**

| Group | Enemy | Tile | Job |
|-------|-------|------|-----|
| A | Zealot Guard | (16, 10) | Guards the vestry |
| A | Zealot Guard | (17, 13) | Guards the vestry |
| B | Revenant | (24, 4) | Dormant in the cells |
| B | Revenant | (26, 6) | Dormant in the cells |
| C | Zealot Guard | (30, 11) | Sings at the bell |
| C | Zealot Guard | (32, 11) | Sings at the bell |
| C | Zealot Guard | (32, 13) | Sings at the bell |
| D | Zealot Guard | (44, 10) | Guards the sanctum |
| D | Zealot Guard | (44, 14) | Guards the sanctum |
| D | Revenant | (46, 12) | Chained to the altar until the bell rings |

**Fighting here.** The choir has pillars and four entrances; three zealots there will surround you. Draw them into the north or south passage, one tile wide. In the sanctum, kill the zealots before the bell frees the chained revenant.

**Disturbance.** **Uneasy:** one singer leaves to look. **Searching:** the singing stops, and your noise is no longer covered. **Bell rung:** jumps to Hunted. **Hunted:** the stair is sealed, all dead wake, and zealots deal +2 damage. Only the shaft is open.

**What you take.** The best conditioned parts in the game. **Prize:** the Unfinished Work, the last page needed to open the Lower Crypt if research hasn't yet.

**On return.** A fourth singer, and the shaft is barred until opened from inside (2 turns).

**Playtest question.** Do players notice when the singing stops?

---

### 10. The Lower Crypt

**Finale · opened by *The Unfinished Work***

The workshop of the surgeon who came before you. It is your lair, larger and ruined. Same tables, same vats. He is still working.

```
################################################
##########################........##############
##########################......$.##############
#################.................##############
#################.########........##############
#################.########........##############
############..........########.#################
############..........########+#################
############..r.......#####....................#
#.......####...~~~~...#####....................#
#.......####...~~~~...#####....##...##...##....#
#E.............~~~~.......L....................#
#..............~~~~.......L............U.....P.#
#.......####...~~~~...#####....##...##...##....#
#.......####..........#####....................#
############........r.#####....................#
############..........########+#################
############..........########.#################
#################.########........##############
#################.########........##############
#################.########.$.r....##############
#################...............$.##############
##########################........##############
################################################
```

| Entry to prize | Nearest two groups | Expected body | Odds |
|---|---|---|---|
| 50 steps | B and C, 14 steps | Late-run body | 68 / 63 / 28 |

**How you explore it**

1. **Start** at the broken seal. There is no secondary exit and no Disturbance clock: nothing here cares about noise except him.
2. **Recognize it.** Each room mirrors a lair station. The flooded theatre is the Atelier, the north room the Vat, the south room Cold Storage.
3. **Prepare.** The north vat gives one serum of your choice. Cold Storage holds two spare parts at 80% and one last revenant.
4. **Choose your door.** The great doors are locked from the far side (lockpicks, tier 2). The side rooms both open into the hall, north or south of him.
5. **Face him** at the last table. Winning ends the run.

**Enemy placement**

| Group | Enemy | Tile | Job |
|-------|-------|------|-----|
| A | Revenant | (14, 8) | Wades the flooded theatre |
| A | Revenant | (20, 15) | Wades the flooded theatre |
| B | Revenant | (29, 20) | Strapped to a table in the specimen store |
| C | The Unfinished One | (39, 12) | Waits at the last table |

**Fighting here.** Flooded floor costs double AP. In the hall, operating tables (solid) keep him from reaching you directly: circle them. See [ENEMIES.md](ENEMIES.md#12-the-unfinished-one) for his three phases.

**Disturbance.** None. The way back stays open until he sees you.

**What you take.** Nothing needs to be carried out. **Prize:** what he has been building. The ending shows the body you finished with, part by part.

**On return.** Never. This level is played once per run.

**Playtest question.** Does the final fight feel like a test of the body, not of the player's patience?

---

## 7. Checklist for a new level

- [ ] One sentence says what it teaches that no other level does
- [ ] Every tile that matters can be reached from the entry (`test_levels`, master plan §18.1)
- [ ] First enemy at least 9 steps from the entry, groups at least 7 apart
- [ ] Two routes that differ in risk, and a secondary exit (the finale is the exception)
- [ ] A chokepoint within 5 tiles of every group
- [ ] Something happens at Uneasy, Searching, and Hunted
- [ ] One prize, one return change, one playtest question
- [ ] Played three times: quietly, loudly, and as a full-predator body

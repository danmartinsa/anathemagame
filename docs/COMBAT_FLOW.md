# FLESHGOLEM: ANATHEMA — Combat Flow

**Companion to:** [`GDD.md`](GDD.md) §7–§8 (the rules), [`ENEMIES.md`](ENEMIES.md), [`LEVELS.md`](LEVELS.md)
**Purpose:** how a fight should feel from start to finish, why the v0.3 rules exist, and what to test. If this and the GDD disagree on a rule, the GDD wins.

---

## 1. What was wrong in v0.2

We simulated the v0.2 rules for whole groups instead of single enemies. Three problems showed up:

| Problem | Evidence | Fix (GDD v0.3) |
|---------|----------|----------------|
| **Groups were unbeatable.** Enemies spent all their AP on attacks, up to 3 per turn each. | A starting body beat 1 militiaman 91% of the time, 2 only 20%, 3 never. The three prototype enemies together: 2%. | An enemy attacks **once per turn**. Uniques may attack twice, and say so. |
| **No way to recover during a raid.** One bad fight ended it. | A starting body loses about 8 of its 30 Vitality to one alert militiaman. | **Transfuse** a blood vial: +8 Vitality, twice per raid. |
| **Every turn was "attack three times".** Positions changed nothing. | — | **Shove**, one special move per weapon, contested bodies, and the Disturbance clock. |

One feared problem did not appear. GDD v0.2 worried that hitting and retreating would win
every fight. In simulation it did worse than standing still against pairs of militiamen,
because spears reach two tiles and humans bandage. So v0.3 adds **no** penalty for
moving away from an enemy. Test it with real players before adding one.

---

## 2. The six beats of a fight

```
 READ ──► OPEN ──► CONTROL ──► DOWN ──► TAKE ──► GO
 watch    ambush   keep it     choose   operate  before the
 & plan   one      to one or   how it   under    clock turns
          donor    two at a    falls    the
                   time                 timer
```

| Beat | The question | Tools |
|------|--------------|-------|
| **Read** | Who has the part I want, and who is standing near them? | Vision cones, sound markers, harvest overlay |
| **Open** | Can I start with a guaranteed hit? | First strike, darkness, throwing a sound with a stone |
| **Control** | How many can reach me next turn? | Doorways, Shove, special moves, Guard |
| **Down** | Quick and ruined, or slow and clean? | Weapon choice, bleeding, zone targeting |
| **Take** | Is there time for the organ, or only the arm? | Dying timer, dragging, a second body as a wall |
| **Go** | One more, or leave now? | Disturbance, weight, Vitality left |

A good fight lasts **3–6 turns**, and at least one of them should be spent on something
other than attacking.

---

## 3. The turn

**Player phase.** 6 AP to spend in any order. Before any action, the screen shows:

- **Who can hit you next turn.** Tiles threatened by each alert enemy are tinted, with the total worst-case damage at your current tile.
- **The result of an attack:** hit chance, Vitality left, bleeding, and predicted quality of the parts you flagged.
- **What you'll have left:** AP after the action.

**Enemy phase.** Each alert enemy, in order: bleeds, reacts to bleeding, moves, attacks
once. Special attacks are the exception: they are announced a turn early (see below).

### Moves worth a turn

| Action | AP | Effect |
|--------|----|--------|
| **Shove** | 1 | Push an adjacent enemy one tile straight back. Into a wall, object, or another enemy: Knockdown. Off a ledge: 6 Vitality and Knockdown. Doesn't work on bears, the Alpha, or the Unfinished One |
| **Spear: Pin** | 3 | A normal hit; the target can't move on its next turn |
| **Falchion: Hamstring** | 3 | Hits the legs with no accuracy penalty |
| **Club: Stagger** | 3 | A normal hit with +2 more Vitality damage; the target loses its next attack |
| **Bite / Claw** | 2 | Leaves the weapon hand free, so it can follow any weapon attack |
| **Transfuse** | 2 | Use one human or predator blood vial: +8 Vitality. Twice per raid |

**Knockdown:** standing up costs the target 2 AP on its next turn, and attacks against it have +20% accuracy.

### Announced attacks

Some enemies have one heavy attack. It is **announced**: the affected tiles are marked at
the end of the enemy phase and struck in the next one. Leave the tiles, shove the enemy,
stagger it, or put another enemy in the way. Announced attacks hit whoever is there.

This is how big enemies stay frightening without being unfair, and it is what makes
moving worth AP.

---

## 4. Bodies on the ground

Harvesting shouldn't be a pause after the fight. Bodies are something both sides want:

| Who | What they do to a Dying body |
|-----|------------------------------|
| **You** | Blood 1 AP, external part 3 AP, organ 5 AP. Drag it one tile for 1 AP |
| **War dogs, wolves** | If hungry and not threatened, they feed: each turn ruins one external part |
| **Zealots** | Give last rites (2 AP): the body becomes Dead and the organ window closes |
| **Hired swords** | Finish wounded prisoners when a raid is Hunted |
| **Bears** | Drag a body toward their den |

A body also blocks a doorway for enemies: stepping over costs them 2 AP. Harvest the one
in the door last.

---

## 5. What the numbers say

Simulated on a 17×17 grid with a spear, 400 fights per cell. The player attacks the
nearest enemy, bandages at 4 bleeding, and uses no shoves, specials, or serums.
Enemies are already alert.

**Chance to win, starting body**

| Enemies | v0.2, open | v0.3, open | v0.3, in a doorway |
|---------|-----------|-----------|--------------------|
| 1 militiaman | 91% | 100% | 100% |
| 2 militiamen | 20% | 66% | 91% |
| 3 militiamen | 0% | 8% | 60% |
| 2 wolves | 16% | 84% | 99% |
| 3 wolves | 0% | 25% | 72% |
| 2 revenants | 17% | 69% | 84% |
| Militiaman, wolf, revenant | 2% | 14% | 52% |

What the levels take from this:

- **Two is a fight. Three is a mistake,** unless you hold a doorway or have a better body.
- **A doorway is worth about one enemy.** That is why every group has one nearby.
- **An ambush is worth more than a doorway.** Opening with a guaranteed hit usually removes one enemy before it acts, so a starting body beats two militiamen 99% of the time.
- **Merged groups are what kills.** See the odds in each level of [LEVELS.md](LEVELS.md#6-the-levels): the last number is always the worst.

**Bodies used for later levels.** These are guesses at a typical build, to be replaced
with playtest data:

| Body | Vitality | Damage | AP | Accuracy | Armor |
|------|----------|--------|----|----------|-------|
| Starting | 30 | 5 | 6 | 70% | 0 |
| Mid-run | 34 | 7 | 6.5 | 70% | 1 |
| Late-run | 42 | 8 | 7 | 75% | 2 |

---

## 6. A worked example

*Marsh End, the hearth house. You want the dog's jaw. A farmer is feeding it.*

1. **Read.** From the plank door you see both. The dog is 3 tiles away, asleep. The farmer faces the fire.
2. **Open.** Two steps in (2 AP). First strike on the dog: guaranteed, normal cost (2 AP). It is hurt and bleeding. You have 2 AP: attack again, or step back into the door? You step back, 1 AP, and Guard with the last.
3. **Enemy phase.** The dog bleeds, rushes you, and bites into your guard for 2. The farmer runs for the front door to warn the chapel.
4. **Control.** The dog is in the doorway in front of you. A torso hit would finish it but you want the head undamaged, and torso hits don't touch the head. One attack: it falls. 4 AP left.
5. **Choose.** The farmer is 5 tiles away and nearly out. Chase him, or take the jaw (3 AP) before the militiaman comes? You cut.
6. **Go.** Jaw in the satchel, 1 AP for a blood vial. Outside, the lamps on the causeway start to move.

Every step had a second option that a different player would take. That's the standard.

---

## 7. What to test in the prototype

| Question | Healthy sign | If not |
|----------|--------------|--------|
| Do players move during fights? | Shove or a step in most fights | Make objects and walls more common, not Shove stronger |
| Do they use special moves? | Each used at least once per run | Lower to 2.5 AP before raising the effect |
| Do they harvest while something is alive? | At least once per run | Lengthen Dying to 4 turns |
| Is hit-and-retreat dominant? | No | Then, and only then, add a cost for leaving an enemy's reach |
| Is Transfuse automatic? | Some players save the vial for Ichor | Raise the Ichor recipe's value, or lower healing to 6 |
| Are fights too long? | 3–6 turns | Lower enemy Vitality, not hit chance |

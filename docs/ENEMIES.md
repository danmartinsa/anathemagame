# FLESHGOLEM: ANATHEMA — Enemies

**Companion to:** [`GDD.md`](GDD.md) §11, [`COMBAT_FLOW.md`](COMBAT_FLOW.md), [`LEVELS.md`](LEVELS.md)
**Contents:** the twelve enemies of 1.0, and ideas for later. All numbers are † starting values, tuned by simulation and not yet by play.

---

## 1. What makes a good enemy here

1. **It is a donor first.** Someone should want a part of it, and that part should explain the fight.
2. **It asks one question.** "Can you stop me reaching the bell?" "Can you fight without bleeding me?"
3. **You can predict it.** The player should be able to say what it will do next.
4. **It changes its neighbors.** Pairs should be more than twice as interesting as one.

---

## 2. The roster at a glance

Zones are HP for head / torso / arms / legs. Everyone attacks once per turn except where noted.

| # | Enemy | Flesh | Vit | Zones | Armor | AP | Acc | Attack | Bleeding response |
|---|-------|-------|-----|-------|-------|----|-----|--------|-------------------|
| 1 | Farmer | Common | 12 | 7/14/9/10 | 0 | 5 | 45% | Fork, 3 pierce, bleed 1, reach 2 | Bandages |
| 2 | Militiaman | Common | 16 | 8/18/10/12 | 1 | 5 | 60% | Spear, 5 pierce, bleed 2, reach 2 | Bandages |
| 3 | Priest | Common | 12 | 7/14/8/9 | 0 | 5 | — | None | Bandages |
| 4 | Brigand | Common | 14 | 8/16/10/11 | 0 | 6 | 60% | Knife, 4 slash, bleed 2; or sling, 4 blunt, range 6 | Bandages |
| 5 | Hired Sword | Conditioned | 20 | 10/22/13/14 | 2 | 5 | 65% | Sword, 6 slash, bleed 1 | Bandages |
| 6 | Zealot Guard | Conditioned | 20 | 10/22/13/14 | 1 | 5 | 65% | Flail, 6 blunt | Ignores it |
| 7 | War Dog | Predator | 10 | 7/12/7/8 | 0 | 8 | 60% | Bite, 4 pierce, bleed 1 | Rushes |
| 8 | Wolf | Predator | 14 | 8/16/10/10 | 0 | 7 | 65% | Bite, 5 pierce, bleed 2 | Rushes |
| 9 | Cave Bear | Predator | 34 | 16/40/22/24 | 1 | 5 | 60% | Claw, 9 slash, bleed 2 | Rushes |
| 10 | Warren Alpha | Predator | 38 | 18/40/20/20 | 0 | 8 | 70% | Bite, 7 pierce, bleed 2, **twice** | Rushes |
| 11 | Revenant | Undead | 18 | 10/26/14/14 | 1 | 4 | 60% | Club, 6 blunt | Doesn't bleed |
| 12 | The Unfinished One | Undead, mixed | 60 | 24/70/30/30 | 1 | 5 | 70% | 8 slash, bleed 1, reach 2, **twice** | Doesn't bleed |

---

## 3. The enemies

### 1. Farmer
**Question:** can you stop someone who doesn't want to fight?
**Behavior:** Works. When alarmed, runs for the nearest bell, guard, or map edge. Fights only when cornered. One who escapes adds Heat.
**Tell:** Drops what he is holding the turn before he runs.
**Counter:** Block the door, Pin him, or let him go and hurry.
**Wanted for:** Blood, and cheap human parts with little rejection.
**Pairs with:** Anyone he can reach.

### 2. Militiaman
**Question:** can you get past a spear?
**Behavior:** Holds a post or walks a loop. Attacks from two tiles away, so backing off one step isn't enough. In pairs, one stays in front while the other reaches past.
**Tell:** Lowers the spear when suspicious.
**Counter:** Fight around corners, where reach is wasted. Shove him into his partner.
**Wanted for:** Sound arms and legs.
**Pairs with:** War dogs, which hold you in place at spear distance.

### 3. Priest
**Question:** how fast can you cross a room?
**Behavior:** Never attacks. At Suspicious, walks to the bell. Ringing takes one full turn and sets the raid to Hunted.
**Tell:** Hands on the rope: one turn left.
**Counter:** Reach him first, cut the rope (2 AP), or block his path with a body.
**Wanted for:** Eyes, for Nightmare Sap.

### 4. Brigand
**Question:** can you finish it before he leaves?
**Behavior:** Fast and brave until hurt; flees at 30% Vitality and comes back bandaged. Slingers stay at range 4–6 and move if you get close.
**Tell:** Glances at the exit when he is one hit from fleeing.
**Counter:** Hamstring first. Break line of sight from slingers and make them come to you.
**Wanted for:** Hands, quick with locks and scalpels.
**Pairs with:** Hired swords, who hold while he circles.

### 5. Hired Sword
**Question:** what do you do when small hits don't work?
**Behavior:** Guards on any turn he can't reach you. Armor 2 blunts fast attacks. **Announced: Cleave,** 8 slash on the three tiles in front of him, every third turn.
**Tell:** Shifts to a two-handed grip.
**Counter:** Stagger cancels Cleave. Bleeding ignores armor. Step beside him, not back.
**Wanted for:** Conditioned arms and torso, the best quiet upgrade.

### 6. Zealot Guard
**Question:** what if they won't stop?
**Behavior:** Never flees, never bandages. Gives last rites to the Dying to close your organ window. While the bell rings: +2 damage.
**Tell:** Sings when calm, goes silent when he has seen you.
**Counter:** Let him bleed, since he won't treat it. Harvest his friends before he reaches them.
**Wanted for:** Conditioned parts, spleen.
**Pairs with:** Revenants, which he shouts awake.

### 7. War Dog
**Question:** can you stay hidden from something that doesn't need to see you?
**Behavior:** Smells you within 6 tiles, 12 if you wear undead parts. Barks when Suspicious (a noise of radius 8), then attacks. Feeds on bodies.
**Tell:** Raises its head and turns to you a turn before barking.
**Counter:** Kill it first and in one turn: it is the weakest fighter and the worst alarm. Rain hides you.
**Wanted for:** A cheap jaw, small legs.

### 8. Wolf
**Question:** how many sides do you have?
**Behavior:** Prowls. A lone wolf circles and waits for others. With two or more, they approach from different sides.
**Tell:** Stops and lowers its head when the pack is ready.
**Counter:** Tunnels and doorways. Kill the one that is bleeding and rushing, since it comes alone.
**Wanted for:** Arms, legs, and jaw: the core predator set.

### 9. Cave Bear
**Question:** can you fight something you can't trade blows with?
**Behavior:** Sleeps, eats, guards. Slow to turn. **Announced: Maul,** 14 slash and Knockdown on one tile, whenever it starts its turn next to you. Attacks wolves and dogs that come too close.
**Tell:** Rears up, and your tile is marked.
**Counter:** Move every time it rears. Shove doesn't work, but a closed door buys one turn while it breaks through.
**Wanted for:** Arms with the highest melee bonus. Its torso is excellent and very heavy to carry out.

### 10. Warren Alpha
**Question:** the leader or the pack?
**Behavior:** Watches from high ground until a wolf falls, then joins. Bites twice per turn. **Howl** (once, below half Vitality): every living wolf rushes.
**Tell:** Stands up on the ledge.
**Counter:** Thin the pack from the tunnel first. Save Pin for after the howl. Bring the bear.
**Wanted for:** Prime parts, +15% starting quality.

### 11. Revenant
**Question:** what if patience doesn't work?
**Behavior:** Dormant until noise within 6 tiles, a zealot's shout, or a touch. Then walks straight at the last thing it heard, forever. Doesn't Guard, bandage, or flee.
**Tell:** Dust falls from it the turn before it rises.
**Counter:** Blunt weapons. Walk away: it is the slowest enemy. Lead it into a ward trap.
**Wanted for:** Legs that never tire, a heart that doesn't bleed.

### 12. The Unfinished One
**Question:** what did you build?
**Behavior:** Three phases, changing at two thirds and one third of his Vitality.

| Phase | What he does |
|-------|--------------|
| **The Surgeon** | Keeps two tiles away, attacks twice. **Announced: Precise Cut** aimed at your best graft; if it lands, that part loses 25% condition |
| **The Patient** | Goes to a table and takes a part from it: a bear's arm (+3 damage) or undead legs (immune to Knockdown). You see which, and can break the table first (2 AP) |
| **The Harvest** | Tries to grapple. If he holds you for a full turn, he takes one of your external parts. Break free by hitting his arms, or with Bite |

**Tell:** He says the name of the part he is going for.
**Counter:** Circle the tables. Destroy the ones with parts you don't want him to have. Keep something sharp in your mouth.
**Yields:** The end of the run.

---

## 4. Good groups

| Group | Why it works | Where |
|-------|--------------|-------|
| Militiaman + war dog | The dog finds and holds you, the spear hits from behind it | 3, 6 |
| Hired sword + two brigands | One wall, two that circle. Take the brigands as they flee | 5 |
| Hired sword + slingers | Cover from one exposes you to the other | 5 |
| Two wolves | Teaches corners | 4, 8 |
| Alpha + wolf | The small one makes you waste the turn | 8 |
| Zealot + dormant revenant | A race to silence him before he shouts | 7, 9 |
| Three zealots | Unfair in the open, fine in a corridor | 9 |

Avoid: a bear with anything it doesn't hate, two slingers without cover, or a priest
the player can't see before he sees them.

---

## 5. Variants

Cheap variety: same art, same behavior, one difference. One change per level at most.

| Variant | Change |
|---------|--------|
| Militiaman with lantern | Lights 4 tiles; you see him first |
| Militiaman with crossbow | 7 pierce, range 6, reload takes a turn |
| Brigand with fire flask | One throw, ruins parts in the area, including the ones you want |
| Muzzled dog | Doesn't bark, bites harder (+1) |
| Old wolf | Half Vitality, +2 damage: poor parts, dangerous to ignore |
| Armored revenant | Armor 3; blunt ignores 2 of it |
| Wounded | Starts at half Vitality with one ruined zone. A cheap kill with a flaw you can see |

---

## 6. Ideas after 1.0

Each has a question and a part worth taking. None is planned, and none should be built
before the playtest. "Cost" is a rough guess at how much new code it needs.

| Idea | Flesh | Question | Part | Cost |
|------|-------|----------|------|------|
| **Plague Doctor** | Common | Heals and stitches others in a fight. Kill him first or outpace him? | Hands: +fine work | Low |
| **Houndmaster** | Conditioned | His dogs act right after him, and go wild when he falls | Vocal tract: calm beasts | Low |
| **Gravedigger** | Common | Drags bodies away and buries them. Follow him to a pit full of parts | Spine: carry capacity | Low |
| **Flagellant** | Common | Gets stronger as he bleeds. Your best weapon is the wrong one | Skin: pain into damage | Low |
| **Ratcatcher's Swarm** | Predator | One enemy covering four tiles. No zones to aim at, nothing big to take | Stomach: eat spoiled flesh | Medium |
| **Falconer** | Conditioned | The bird sees for him. Blind it or stay under a roof | Avian eyes | Medium |
| **The Body Thief** | Mixed | A rival surgeon who harvests *your* kills if you are slow, then leaves | Whatever he grafted | Medium |
| **Stitched Hound** | Undead + predator | Two flesh types in one donor: quick but doesn't bleed | A hybrid part | Low |
| **Lepers' Procession** | Common | Harmless, but they block the road, and they see you | None. That is the point | Medium |
| **Bog Serpent** | Reptile | Strikes from water, then vanishes | Scales, venom immunity | High |
| **Inquisitor** | Conditioned | Follows your trail of bodies between raids. He knows what you're made of | Eyes that see grafts | High |
| **The Bride of the Bell** | Undead | Moves only while the bell rings. Would you ring it yourself? | Lungs that never empty | Medium |

The best first additions are **Plague Doctor** and **The Body Thief**. Both create new
fights around bodies, which is what this game has that others don't.

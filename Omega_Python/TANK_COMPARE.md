# Tank Comparison

This is a round-robin tournament of the cybertanks shipped with the OMEGA
Python simulator, fought on every battlefield in the disk image, with an
analysis of how each tank's program plays. §8 runs the whole field a second
time with one added tank, APEX, which was written for this project and is
not an Origin design.

It is the only tank-comparison document. A second page, `docs/tank_comparison.md`,
used to cover the nine shipped tanks separately; it was folded in here, because
the two restated the same rankings and the same program readings and had begun
to disagree. Every number below belongs to one of the two tournaments — the
13-tank one of §1 or the 14-tank one of §8 — and appears in one place only.

> **These results replace all earlier ones.** The first version of this
> document was produced while the simulator still followed the Ghidra
> decompilation and got many rules wrong. The simulator now follows the
> byte-identical C reconstruction in `recon/omega/` (commits `17839ac`,
> `a6092d0`, `0a16c91`, `b5970fc`, `7df02f9`, and `1025210` for the rebuilt
> user tanks). Every number, ranking and behavioural claim below comes from
> that simulator, or from the C and the tanks' disassembly. None of the old
> numbers carry over.

**The short version:**

* 46,800 battles (13 tanks, 3 maps, 200 battles per pairing per map).
* Of those thirteen, OGRE wins 92.6 % of its battles and is first on every
  map.
* PANDA, MIRAGE, EIDOLON and INTREPID follow.
* 1,417 battles (3.0 %) ended in a stalemate and 16 (0.03 %) hit the tick
  budget.
* A second tournament (§8) adds a fourteenth tank, APEX, and runs the same
  three maps again: 54,600 battles. APEX wins all 7,800 of its battles and
  is first on every map. **APEX is not an Origin tank.** It was written
  for this project by someone who could read the whole simulator, and its
  parts and its program are chosen against the rules in §2. The other
  thirteen finish in exactly the order §3 gives them, so §3–§6 — the
  comparison of the tanks that shipped on the disk — stands on its own.

## 1. Method

### Battle set-up

Each battle is set up the way the game's clearance evaluation sets one up
(`neweval.c`):

* two tanks with no team (`TEAM_NONE`), so each is the other's enemy;
* no HQ;
* random start squares from `fldrnd.c`.

Every battle is a fresh battle with its own seed. Wins are not carried over
between battles. This differs from the game's own series of battles (the
evaluation runs 10, `runsim.c`), where `rseed` is seeded once and runs on;
the per-battle seed makes each battle reproducible on its own.

`omega_sim.tools.tournament.run_tournament` defines the pairings. For each
pairing (in the order the tanks are listed) and each round `r`:

* the roster is `[A, B]` on even rounds and `[B, A]` on odd rounds;
* the seed is `base + match_index`, where `match_index` counts every battle
  of the map's tournament from 0.

Roster slot 0 is placed first (`fldrnd.c`) and runs first in every pass
(`simexec.c`), so the alternation balances any advantage slot 0 might have.

### Outcomes

The simulator's `run_headless_battle` classifies every battle:

| Outcome | Meaning |
|---|---|
| **win** | `endbatl.c` awards the battle to the tank that is still in it: not destroyed and with fuel left |
| **stalemate** | `STALL_MAX` (5,120) passes went by without a move step or a shot. `stalltm` is reset only by `tnkmove()` and `dofire()`. The game ends the battle and nobody wins. |
| **timeout** | the Python tick budget of 1,000,000 ticks ran out; the game has no such limit. A tick is one `simexec()` call, which lasts until some tank executes an opcode. |
| **draw** | the battle ended with both or neither tank winning; this never happened |

The scores follow `tournament.py`: a win is 1, a draw 0.5, and a stalemate or
timeout 0.25. The CLI's `T` column counts stalemates and timeouts together;
the tables here show them separately.

### Parameters

| | |
|---|---|
| Tanks | `OGRE EIDOLON PANDA MIRAGE BUSTER DINKY DUCKY INTREPID HUNTER SCOUT STRIKER WANDER VIPER`, in this order |
| Maps | `AUSTIN`, `HOUSTON`, `SMALL` (`disk/*.FL`) |
| Battles | 200 per pairing per map, 100 in each roster order. That is 78 pairings × 200 = 15,600 per map and 46,800 in total. Each tank fights 2,400 battles per map and 7,200 in all. |
| Seeds | AUSTIN 100000, HOUSTON 200000, SMALL 300000; each battle uses `seed + match_index` |
| Tick budget | 1,000,000 (`DEFAULT_MAX_TICKS`) |
| Runtime | 3 min 4 s wall clock (399 s CPU): AUSTIN 92 s, HOUSTON 63 s, SMALL 29 s. Python 3.14.7, 16 worker processes, macOS. |

The battles were run in parallel by a helper script, `run_rr.py` (§9), which builds exactly the battles
`run_tournament` builds, with the same seeds, roster order and
`build_state(..., teams=[0, 0], seed=...)`, and records stalemates and
timeouts separately. A sequential run of the same tournament gives the same
battles:

```bash
cd Omega_Python
python -m omega_sim.tools.tournament_cli \
    OGRE EIDOLON PANDA MIRAGE BUSTER DINKY DUCKY INTREPID \
    HUNTER SCOUT STRIKER WANDER VIPER \
    --battlefield AUSTIN --rounds 200 --seed 100000 --matrix --quiet
# and --battlefield HOUSTON --seed 200000, --battlefield SMALL --seed 300000
```

This was checked for SMALL. The sequential CLI run took 5 min 5 s, and its
ranking table (W, L, `T` = stalemates + timeouts, and average ticks) matches
the parallel run tank for tank (§3).

## 2. The rules that decide these battles

These are the C rules the analysis below relies on. The file names are
`recon/omega/` files.

### Timing

* A tank acts when its wait counter (`tr_wait`) is 0. Each pass on which
  the tank runs either counts the counter down by one or executes one
  statement (`simexec.c`).
* On every second pass only tanks with the **Accelerator** run, and only
  when their wait is 10 or less. So the Accelerator makes zero-wait
  statements (IFs, assignments, branches) run twice as often, and shortens
  every wait by about 10 passes.
* The waits (`tnkrec.h`) are:

  | Action | Wait (cycles) |
  |---|---:|
  | move one square | 40 + chassis cost + drive adjustment (`tnkmove.c`) |
  | fire | 50 for shells and the Nuke, 30 for lasers, 40 for Gauss and Plasma |
  | rotate or turn | 16 |
  | scan | 8 |
  | detect | 4 |
  | lock or unlock | 5 |
  | launch | 15 |
  | repair | 60 |
  | IF, assignment, BRANCH, DO, RESUME | 0 |

### Fuel

* The tank's fuel register starts at the fuel part × 10, so "600 units" is
  60 (`batlset.c`).
* Every `usefuel()` call takes 3 off a per-tank clock (`usefuel.c`). When the
  clock runs out, one unit of fuel burns and the clock is refilled with
  `cpuspd[drive]`, doubled by the **Energy Miser**.
* The calls per action are:

  | Action | `usefuel()` calls |
  |---|---:|
  | move one square | 2 |
  | shot (even a refused one) | 2 |
  | scan or detect | 1 |
  | rotation or turn | 1 |
  | launch or lock | 1 |
  | repair | 2 |
  | raised shield | 1 per executed statement |
  | COPY COMMLINK DATA, IF, assignment | 0 |

* A tank whose fuel runs out leaves the battle at once but stays on the map.
  With two tanks, that ends the battle.

### Damage

* A hit applies the weapon's column of `hitdmg[]` (`operand.c`) to
  INTDAMAGE, ARMORDAMAGE, TREADDAMAGE, WEAPDAMAGE and SCANDAMAGE, in that
  order.
* For each register, the amount is shifted right by the target chassis's
  `clsred[]` entry, and the damage is `rand(amount) + 1` (`usefuel.c`).
* INTDAMAGE or ARMORDAMAGE reaching 100 destroys the tank.
* Collisions also do damage (`tnkmove.c`):

  | Collision | Damage |
  |---|---|
  | another tank | 3/2/1 to the mover, 7/4/2 to the tank that was standing there |
  | trees | 5/2/3, and the move is stopped 3 times in 4 |
  | houses | 3/2/2, and the move is stopped 3 times in 4 |
  | walls | 9/7/6/3/3, and the move is stopped |
  | water, for a hull that is not amphibious | 2/25/4 |

### Weapon range

* FIRE walks at most **four squares** toward the target and stops at the
  first tank or at terrain of class 3 or higher (`dofire.c`).
* A shot that stops on terrain turns the square into a crater (79), except
  for water and walls, which do not change. Bridges become water.
* WITHIN WEAPON RANGE is `1 <= distance <= 4`, and BEYOND is
  `distance == 0 || distance > 4`. Distances are Chebyshev distances,
  `max(|dy|, |dx|)`.

### Scanning

* SCAN FOR ENEMY walks the ray table `SCANTBL.DAT` (`doscan.c`). The
  scanner's arc part picks the table, and its range part (20/35/50) is the
  number of ray segments, which is doubled on a diagonal and halved by a
  raised shield.
* An enemy tank counts only if `cansee()` finds a line of sight.
* **`cansee()` is not symmetric**, so "a line of sight" is not a property
  of a pair of squares. `stpline()` computes each square from the
  *destination* and rounds the minor axis with `(n*dx + (dy>>1))/dy`, so
  the walk from A to B can visit a blocking square that the walk from B to
  A misses. On AUSTIN, the wooded map and the worst of the three, 5.78 % of
  sampled square pairs answer differently the two ways round — the per-map
  figures, the sampling and a worked case are in ARCHITECTURE.md, *Line of
  sight is not symmetric*. `dofire()` walks its own line, from the
  firer and with a lower bar — class 3 rather than class 4 — so **a tank
  can be shot from a square it cannot see out of.** Every SCAN, LOCK and
  lock-tracking test in this document inherits that, and the tank in §8 is
  designed around it.
* DETECT OBSTRUCTION looks at most **three squares** along one heading. It
  reports any terrain of class 2 or higher, including water, and reports a
  tank as type 7.
* IF OBSTRUCTED means "the obstacle is in the very next square".

### Scanner Lock

* LOCK needs the item, and a scan result to lock on to (`lokscan.c`).
* While the lock holds, `scnlock()` copies the target's square into
  ENEMYX/ENEMYY and turns the scanner toward it every pass, and `tnkdist()`
  updates ENEMYDIST (`simexec.c`).
* The lock drops as soon as the line of sight is lost — `cansee()` measured
  from the holder's own square, so a lock can drop on a target that can
  still see, and shoot, the holder.  Dropping it costs a 5-cycle wait.

### Remote scanner (Launcher, 4 remotes)

`launscn.c` keeps the original's lagged search: it measures the distance to
the previously chosen tank, not to the one it is looking at. With two tanks
this has these effects:

* **Slot 0** gets the enemy's correct square, but ENEMYDIST = 0 and
  ENEMYTYPE = 0 ("not found").
* **Slot 1** gets the enemy's square, the true distance, and a "found" type.

So after a launch, IF TANK FOUND and IF WITHIN RANGE are always false for
slot 0, and IF BEYOND RANGE is always true.

### Comm-Link

TRANSMIT does nothing unless the sender is on a team (`comlink.c`). In these
no-team battles COPY COMMLINK DATA therefore copies zeros, and with ALLYENEMYX
= 0 `tnkdist()` sets ALLYENEMYDIST to 0.

### User variables

Assignments clamp to 0..100 (`opset`).

### Which reproduced bugs decide anything here

The simulator keeps the original's bugs (README, "Where the rules come
from"), so it is worth saying which of them touch these battles.

* **None of the 14 programs** contains IF FUEL IS REMAINING/EMPTY, IF WEAPON
  IS (NOT) FUNCTIONAL (whose label bytes run as code), IF ALLY TANK (which
  lands two bytes past its label) or CLEAR COMMLINK DATA (which would throw
  away the repair kits and remotes). Those reproduced bugs play no part here.
* **The lagged remote scanner (`launscn.c`) does, and it is what makes three
  tanks' behaviour non-obvious.** EIDOLON, INTREPID and OGRE branch on IF
  TANK BEYOND RANGE right after their LAUNCH; for slot 0 that answer is
  fixed before the battle starts, so the same program plays differently from
  the two roster slots (§6.1, §6.2).
* **BUSTER and APEX launch too and are immune.** Both read only
  ENEMYX/ENEMYY, which the bug leaves correct in both slots, and measure the
  range themselves with GET DISTANCE (§6.9, §8), so both play the same from
  either roster slot.

## 3. Overall ranking (all maps)

Each tank fought 7,200 battles. The columns are:

* **W / L / Stal. / T.out:** wins, losses, stalemates and timeouts.
* **Win %:** wins out of all 7,200 battles.
* **Avg ticks:** the mean battle length.
* **Won by kill:** wins in which the opponent was destroyed.
* **Won by fuel:** wins in which the opponent ran dry.
* **Lost by kill / Lost by fuel:** how the tank itself left its lost
  battles.

| Rank | Tank | W | L | Stal. | T.out | Score | Win % | Avg ticks | Won by kill | Won by fuel | Lost by kill | Lost by fuel |
|---:|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 1 | **OGRE** | 6664 | 461 | 59 | 16 | **6682.75** | **92.6 %** | 9,274 | 6470 | 194 | 408 | 53 |
| 2 | PANDA | 5942 | 1238 | 20 | 0 | 5947.00 | 82.5 % | 4,055 | 5465 | 477 | 1091 | 147 |
| 3 | MIRAGE | 5891 | 1301 | 8 | 0 | 5893.00 | 81.8 % | 3,810 | 5584 | 307 | 975 | 326 |
| 4 | EIDOLON | 5767 | 1392 | 41 | 0 | 5777.25 | 80.1 % | 1,610 | 5731 | 36 | 1388 | 4 |
| 5 | INTREPID | 5020 | 2130 | 50 | 0 | 5032.50 | 69.7 % | 1,646 | 5009 | 11 | 2125 | 5 |
| 6 | DUCKY | 3501 | 3699 | 0 | 0 | 3501.00 | 48.6 % | 6,159 | 2719 | 782 | 3610 | 89 |
| 7 | HUNTER | 2927 | 3565 | 708 | 0 | 3104.00 | 40.7 % | 3,040 | 2647 | 280 | 2683 | 882 |
| 8 | WANDER | 2802 | 4391 | 7 | 0 | 2803.75 | 38.9 % | 12,688 | 0 | 2802 | 3391 | 1000 |
| 9 | BUSTER | 2758 | 4432 | 10 | 0 | 2760.50 | 38.3 % | 1,826 | 2758 | 0 | 3923 | 509 |
| 10 | STRIKER | 1301 | 4923 | 960 | 16 | 1545.00 | 18.1 % | 17,779 | 10 | 1291 | 4923 | 0 |
| 11 | VIPER | 1225 | 5975 | 0 | 0 | 1225.00 | 17.0 % | 3,544 | 1109 | 116 | 4580 | 1395 |
| 12 | DINKY | 1148 | 6051 | 1 | 0 | 1148.25 | 15.9 % | 3,142 | 1110 | 38 | 4692 | 1359 |
| 13 | SCOUT | 421 | 5809 | 970 | 0 | 663.50 | 5.8 % | 4,288 | 7 | 414 | 4830 | 979 |

No draws occurred.

**Slot balance.** Slot 0 won 22,771 battles and slot 1 won 22,596. No tank's
win rate differs by more than 1.7 points between the two slots.

### The nine shipped tanks among themselves

Four of the 13 entrants are the user demo tanks of `disk/USER/` (HUNTER,
SCOUT, STRIKER, WANDER), and two of them barely play. Restricting the count
to the 4,800 battles each shipped tank fought against the other eight — the
eight `disk/*.TN` tanks plus `disk/USER/VIPER.TNK` — moves exactly one place
in the order. The wins below are the row sums of §5 over those eight
columns:

| Tank | Wins of 4,800 | Among the nine | Win % of all 7,200 |
|---|---:|---:|---:|
| OGRE | 4,379 | 91.2 % | 92.6 % |
| MIRAGE | 3,683 | 76.7 % | 81.8 % |
| PANDA | 3,663 | 76.3 % | 82.5 % |
| EIDOLON | 3,421 | 71.3 % | 80.1 % |
| INTREPID | 2,708 | 56.4 % | 69.7 % |
| DUCKY | 1,644 | 34.2 % | 48.6 % |
| BUSTER | 1,388 | 28.9 % | 38.3 % |
| VIPER | 384 | 8.0 % | 17.0 % |
| DINKY | 288 | 6.0 % | 15.9 % |

PANDA and MIRAGE change places: PANDA is ahead over the whole field and
MIRAGE among the nine, which is the order their own pairing gives (§5).

### Stalemates and timeouts

| Map | Battles | Stalemates | Timeouts |
|---|---:|---:|---:|
| AUSTIN | 15,600 | 714 | 6 |
| HOUSTON | 15,600 | 500 | 10 |
| SMALL | 15,600 | 203 | 0 |
| **All** | **46,800** | **1,417 (3.0 %)** | **16 (0.03 %)** |

**Stalemates.** Most stalemates involve the three tanks that can sit still
for good: SCOUT (970), STRIKER (960) and HUNTER (708).

* **SCOUT vs STRIKER** is a stalemate in all 600 battles: neither tank ever
  moves or fires.
* **HUNTER vs SCOUT and HUNTER vs STRIKER** are stalemates 189/200 times on
  AUSTIN and 144/142 times on HOUSTON. HUNTER only moves when it sees an
  enemy, and these two stationary tanks usually never come into its
  view.
* **EIDOLON, INTREPID and OGRE** stalemate when they have used their four
  remotes and neither tank can see the other. From then on their program
  only sweeps the scanner where it stands (§6.2).

**Timeouts.** All 16 timeouts are OGRE against STRIKER. Sampled after
900,000 ticks (`check_timeouts.py`), OGRE is in its wait-and-advance loop in
every one of them (§6.1). It holds a lock on STRIKER 7 to 38 squares away,
and the square ahead of it is a wall (obstacle type 6), which a shot cannot
remove. OGRE fires at that wall once every 90 checks. Every shot resets the stall
timer, so the game would not stop this. Re-run with a 10,000,000-tick budget
(`rerun_timeouts.py`), all 16 end between 1.29 M and 1.43 M ticks with OGRE
out of fuel and STRIKER the winner. Counting those as STRIKER wins would
move OGRE to 6664-477 and STRIKER to 1317-4923, which changes no rank.

## 4. Map-by-map

| Tank | AUSTIN | HOUSTON | SMALL | Rank range |
|---|:-:|:-:|:-:|:-:|
| OGRE | **1** (89.3 %) | **1** (91.5 %) | **1** (96.8 %) | 1 |
| PANDA | 3 (79.8 %) | 3 (85.1 %) | 3 (82.6 %) | 3 |
| MIRAGE | 4 (74.3 %) | 2 (85.7 %) | 2 (85.5 %) | 2–4 |
| EIDOLON | 2 (80.6 %) | 4 (79.5 %) | 4 (80.2 %) | 2–4 |
| INTREPID | 5 (69.8 %) | 5 (69.0 %) | 5 (70.4 %) | 5 |
| DUCKY | 6 (52.4 %) | 6 (46.9 %) | 7 (46.5 %) | 6–7 |
| HUNTER | 10 (31.1 %) | 7 (39.6 %) | 6 (51.3 %) | 6–10 |
| WANDER | 7 (38.5 %) | 9 (37.3 %) | 8 (41.0 %) | 7–9 |
| BUSTER | 8 (37.0 %) | 8 (41.4 %) | 9 (36.5 %) | 8–9 |
| STRIKER | 9 (31.6 %) | 10 (14.3 %) | 12 (8.3 %) | 9–12 |
| VIPER | 12 (12.5 %) | 11 (17.0 %) | 10 (21.6 %) | 10–12 |
| DINKY | 13 (11.1 %) | 12 (15.9 %) | 11 (20.8 %) | 11–13 |
| SCOUT | 11 (12.0 %) | 13 (5.5 %) | 13 (0.0 %) | 11–13 |

<details>
<summary>Per-map tables (W / L / stalemates / timeouts, 2,400 battles per tank)</summary>

| Rank | AUSTIN | W | L | S | T | | HOUSTON | W | L | S | T | | SMALL | W | L | S | T |
|---:|---|---:|---:|---:|---:|---|---|---:|---:|---:|---:|---|---|---:|---:|---:|---:|
| 1 | OGRE | 2144 | 197 | 53 | 6 | | OGRE | 2197 | 188 | 5 | 10 | | OGRE | 2323 | 76 | 1 | 0 |
| 2 | EIDOLON | 1935 | 430 | 35 | 0 | | MIRAGE | 2057 | 343 | 0 | 0 | | MIRAGE | 2051 | 349 | 0 | 0 |
| 3 | PANDA | 1916 | 464 | 20 | 0 | | PANDA | 2043 | 357 | 0 | 0 | | PANDA | 1983 | 417 | 0 | 0 |
| 4 | MIRAGE | 1783 | 609 | 8 | 0 | | EIDOLON | 1908 | 489 | 3 | 0 | | EIDOLON | 1924 | 473 | 3 | 0 |
| 5 | INTREPID | 1675 | 683 | 42 | 0 | | INTREPID | 1656 | 736 | 8 | 0 | | INTREPID | 1689 | 711 | 0 | 0 |
| 6 | DUCKY | 1258 | 1142 | 0 | 0 | | DUCKY | 1126 | 1274 | 0 | 0 | | HUNTER | 1231 | 1167 | 2 | 0 |
| 7 | WANDER | 923 | 1470 | 7 | 0 | | HUNTER | 950 | 1156 | 294 | 0 | | DUCKY | 1117 | 1283 | 0 | 0 |
| 8 | BUSTER | 889 | 1501 | 10 | 0 | | BUSTER | 993 | 1407 | 0 | 0 | | WANDER | 983 | 1417 | 0 | 0 |
| 9 | STRIKER | 758 | 1220 | 416 | 6 | | WANDER | 896 | 1504 | 0 | 0 | | BUSTER | 876 | 1524 | 0 | 0 |
| 10 | HUNTER | 746 | 1242 | 412 | 0 | | STRIKER | 343 | 1703 | 344 | 10 | | VIPER | 519 | 1881 | 0 | 0 |
| 11 | SCOUT | 287 | 1688 | 425 | 0 | | VIPER | 407 | 1993 | 0 | 0 | | DINKY | 500 | 1900 | 0 | 0 |
| 12 | VIPER | 299 | 2101 | 0 | 0 | | DINKY | 381 | 2018 | 1 | 0 | | STRIKER | 200 | 2000 | 200 | 0 |
| 13 | DINKY | 267 | 2133 | 0 | 0 | | SCOUT | 133 | 1922 | 345 | 0 | | SCOUT | 1 | 2199 | 200 | 0 |

</details>

**The big five hold the same places on every map.** OGRE is first
everywhere; PANDA, MIRAGE and EIDOLON share places 2–4; INTREPID is fifth
everywhere.

**The spread comes from the passive tanks:**

* **HUNTER** climbs from 10th (AUSTIN) to 6th (SMALL). On the small map it
  finds its opponent before its search times out, and its stalemates drop
  from 412 to 2.
* **STRIKER and SCOUT** only win when the opponent runs dry or never finds
  them. On SMALL everything finds them:
  * STRIKER falls from 31.6 % on AUSTIN to 8.3 % on SMALL, and its SMALL
    wins all come from WANDER running dry;
  * SCOUT wins exactly one SMALL battle.

**AUSTIN is the hardest map to find a stationary tank on.** STRIKER wins
96/200 against PANDA and 90/200 against MIRAGE there, all by the opponent
running dry, against 8 and 11 on HOUSTON and none on SMALL.

## 5. Win matrix (all maps; row beat column, out of 600)

```
              OGRE EIDOLON  PANDA MIRAGE BUSTER  DINKY  DUCKY INTREP HUNTER  SCOUT STRIKE WANDER  VIPER
OGRE             -     413    530    500    594    597    594    552    577    588    570    550    599
EIDOLON        186       -    126    253    600    600    597    459    565    592    589    600    600
PANDA           58     474      -    222    600    600    572    537    586    600    496    597    600
MIRAGE          93     347    378      -    600    600    549    516    588    600    499    521    600
BUSTER           6       0      0      0      -    567    242      0     15    547    554    254    573
DINKY            3       0      0      0     33      -      2      0      4    413    430     13    250
DUCKY            6       3     28     51    358    598      -      4    146    600    511    600    596
INTREPID        46     130     55     83    600    600    596      -    529    589    595    599    598
HUNTER          11      22     14     12    580    595    454     59      -    267    269     53    591
SCOUT            0       0      0      0     50    187      0      0      0      -      0      0    184
STRIKER          2       3    104    101     44    170     89      0      0      0      -    598    190
WANDER          49       0      3     79    346    587      0      1    546    597      0      -    594
VIPER            1       0      0      0     27    350      4      2      9    416    410      6      -
```

Each cell counts the battles the row tank won against the column tank, out
of 600 (200 per map). Row plus column can be less than 600; the rest are
stalemates and timeouts.

**Highlights:**

* **OGRE** beats every tank head to head. Its closest matchups are EIDOLON
  (413–186), MIRAGE (500–93) and PANDA (530–58). Per map, OGRE–MIRAGE is
  147–46 on AUSTIN, 160–40 on HOUSTON and 193–7 on SMALL.
* **PANDA beats EIDOLON 474–126,** although both carry the Gauss Gun on a
  Bentley with a Light drive and 700 units. PANDA adds the Accelerator and
  backs off a square after each pair of shots; EIDOLON has the Scanner Lock
  and the Launcher instead.
* **MIRAGE and PANDA** share one program. MIRAGE wins the pairing 378–222 with
  the Nuke and Dual-Turbo drive. PANDA wins on AUSTIN (116–84); MIRAGE wins
  on HOUSTON (129–71) and on SMALL (165–35).
* **EIDOLON beats INTREPID 459–130** with the same program. EIDOLON has the
  Energy Miser, which gets it twice as many actions from a tank of fuel, and
  a Gauss Gun whose armour row (56) is heavier than the Turbo Laser's
  (40).
* **DUCKY vs HUNTER** is 146–454 overall, but DUCKY wins on AUSTIN (117–83)
  and loses badly on HOUSTON (18–182) and SMALL (11–189).
* **The passive pairings are decided by fuel.**
  * STRIKER beats WANDER 598–0.
  * WANDER beats SCOUT 597–0 and HUNTER 546–53.

  Every one of these wins comes from the loser running out of fuel.
* **VIPER beats DINKY 350–250,** although its obstacle routine has a bug
  (§6.10).

## 6. Algorithm analysis

The programs were read with `python3 -m omega_sim.tools.disasm_cli TANK`
(with `--sym disk/USER/TANK.SYM` for the user tanks). "UVn" is user
variable n. Directions are 0 = N, clockwise. The byte counts are program
bytes; the loaded program has the game's four zero bytes on top.

### 6.0 The nine shipped tanks run six programs

The eight `disk/*.TN` tanks and `disk/USER/VIPER.TNK` carry only six distinct
programs between them. Reading them as six families rather than nine tanks is
what makes the results legible: where two tanks share a program, the gap
between them is pure equipment.

| Family | Tanks | Program | What it does | Where |
|---|---|---:|---|---|
| **Lock and chase** | EIDOLON, INTREPID | 367 B, byte-identical | Sweep in place, launch a remote, walk to the reported square, lock on and brawl | §6.2, §6.5 |
| **Lock and chase, then kite** | OGRE | 473 B | EIDOLON's travel half unchanged, then an engagement of its own: back off after each pair of shots and wait for the enemy to close | §6.1 |
| **Sweep, charge, corner** | PANDA, MIRAGE | 347 B, byte-identical | Four-way sweep between steps, a retreat step after each pair of shots, and a corner retreat once INTDAMAGE reaches 60 | §6.3, §6.4 |
| **Scan, hop, launch** | BUSTER | 174 B | Eight-way sweep, then hop up to three squares at a time toward a remote's report | §6.9 |
| **Spiral** | DUCKY | 190 B | An expanding octagonal spiral, and the only program that refuses a target over 15 squares away | §6.6 |
| **Sweep and walk** | DINKY, VIPER | 119 B / 137 B, one design | Scan, step, and turn aside at obstacles; no lock, no remote, no memory of where the enemy was | §6.10 |

* **INTREPID and EIDOLON** are byte-identical over all 367 program bytes; the
  two `.TN` files differ only in four header bytes. **PANDA and MIRAGE** are
  the same case over 347 bytes.
* **OGRE** has the same statements as EIDOLON up to offset 0xf6: the sweep
  call, the launch, the travel and the local search. Only three branch
  targets differ, all of them pointing at a RESUME (0x18e). From 0xf6 on, the
  sweep and the engagement are OGRE's own.
* **DINKY and VIPER** are two versions of one design: VIPER replaces DINKY's
  random obstacle turn with a parity flag and adds a subroutine to toggle it.

Each of the five user tanks (HUNTER, WANDER, STRIKER, SCOUT, APEX) has a
program of its own.

**Two designs account for the top of the table.** *Lock and chase* (EIDOLON,
INTREPID, OGRE) spends remote scanners to find the enemy and the Scanner Lock
to hold it; the chase stops after the fourth remote, and the lock only lasts
while the line of sight does. *Sweep and back off* (PANDA, MIRAGE) has
neither item, and instead sweeps four headings between every step and gives
up a square after every pair of shots. In this tournament the second beats
the first when it carries the Accelerator and the first does not: PANDA and
MIRAGE both beat EIDOLON (§5). OGRE, which combines the lock with the
Accelerator, a waiting loop and the retreat, beats both.

Neither family does the third thing, which is to keep moving after the
remotes are gone; that is what APEX's program adds, and it is why the two
designs stalemate where APEX does not (§8).

### 6.1 OGRE — first everywhere among the shipped tanks (92.6 %: 89.3 / 91.5 / 96.8)

**Equipment.** Bentley, Nuke, 50 Hm/90° scanner, Dual-Turbo drive, 600
units of fuel, Energy Miser, Scanner Lock, Launcher, Accelerator. 473 bytes.

**Program.** The travel part is the one EIDOLON uses (§6.2): sweep, launch,
travel to the remote's report, look around — including its dependence on the
reproduced `launscn.c` bug, which makes a slot-0 OGRE always take the travel
branch after a launch and a slot-1 OGRE sometimes skip straight to the local
search (§2). The engagement part is OGRE's own:

* **Tracking.** After a sweep finds the enemy, OGRE saves the enemy's square
  in UV6/UV7, locks on, turns its hull toward the enemy and aligns the
  scanner. The lock keeps ENEMYX/Y/DIST current while the line of sight
  lasts.
* **Retreat room.** If the enemy is 7 or more squares away, OGRE detects at
  the heading behind it (hull + 4) and stores the free squares there in UV9:
  * clear: UV9 = OBSTACLEDIST − 1. A detect that finds nothing within its
    three squares reports OBSTACLEDIST 0, and the −1 clamps back to 0
    (`operand.c` opset clamps every assignment to 0..100);
  * water: UV9 = OBSTACLEDIST, and IF OBSTRUCTED is only true at distance 1
    (`simthen.c`), so this is always 1;
  * anything else: OGRE shoots it first, detects again and takes
    OBSTACLEDIST − 1.

  Closer enemies set UV9 = 0.
* **Waiting.** In the waiting loop OGRE fires two Nukes whenever the enemy is
  within four squares, and leaves the loop when the lock drops. Otherwise it
  compares ENEMYDIST with the value it saved:
  * **closer:** it starts the wait again;
  * **farther:** it advances;
  * **unchanged:** it counts (UV10) and advances after 90 checks.
* **Advancing.** OGRE aligns the hull with the scanner — and only when the
  hull was not already aligned does that reset UV9 to 0 — then detects
  ahead:
  * clear or water: it moves one square and adds one to UV9;
  * anything else, **including a wall**: it fires at it and goes back to
    waiting.
* **Kiting.** After each double shot, while UV9 > 0, OGRE backs up one
  square (MOVE BACKWARD 1) and takes one off UV9. So it retreats at most as
  far as it has advanced, plus any room it measured behind it.
* **Losing the lock.** OGRE restores UV0/UV1 to the saved sighting and
  carries on sweeping.

**Why it wins.** 97 % of its wins (6,470 of 6,664) are kills. The reasons:

* **The Nuke** has the largest INTDAMAGE and ARMORDAMAGE rows (61/61). A
  Bentley's shift halves that to rolls of 1–30, and a Mercury or Sherman
  takes the full 1–61.
* **The Bentley's shift** halves every incoming hit.
* **The Accelerator** runs its 5-statement wait loop and its IFs on both
  passes, and the Dual-Turbo drive gives it the fastest move (34 cycles).
* **The kite** backs away from brawlers, and the wait loop lets approaching
  tanks walk into Nuke range.

**Weaknesses.**

* **Walls.** While advancing it fires at any obstacle, including walls,
  without checking the type. That costs fuel and caused all 16 timeouts.
* **Fuel.** It shares the smallest fuel supply of the big tanks (60 units)
  with MIRAGE.
* **Remotes.** Once its four remotes are gone it only sweeps in place. When
  neither tank can then see the other, the battle stalls.

### 6.2 EIDOLON — lock and chase (80.1 %: 80.6 / 79.5 / 80.2)

**Equipment.** Bentley, Gauss Gun, 50 Hm/90° scanner, Light drive, 700
units, Energy Miser, Scanner Lock, Launcher. 367 bytes. INTREPID runs the
same program.

**Program.**

1. **Sweep** (a subroutine). Scan the current scanner heading, then rotate
   right 2 (90°), up to four times. The 50/90 scanner uses the widest arc
   table, so four headings cover the circle. On contact: save the enemy's
   square in UV6/UV7, LOCK, and enter the engagement loop.
2. **Launch.** If no remotes are left, go back to 1. So once four remotes
   have been used, the tank **stands still and sweeps for the rest of the
   battle** unless an enemy comes into view. Otherwise LAUNCH:
   * **slot 1** gets the true distance. If the enemy is within four squares,
     it turns the scanner toward it and goes to the local search (step 4).
   * **slot 0** always takes the travel branch, because of the lagged
     remote (§2).
3. **Travel** to the remote's report (UV0 = ENEMYX, UV1 = ENEMYY). Each step
   first runs the full sweep, then:
   * if GET DISTANCE to the target is 4 or less, go to the local search;
   * otherwise close the row difference first (turn N or S), then the column
     difference (E or W), turning the hull, aligning the scanner and
     detecting ahead before each move.
   * An obstacle in the next square is handled by type:
     * **water:** the tank drives in (Bentley and Britannia hulls are
       amphibious);
     * **wall:** it tries headings from the scanner's heading onward until
       one is free (or water), sidesteps a square, and repeats until its
       original heading is clear;
     * **anything else:** it fires at it until the square ahead is clear.
   * After the local search, or on reaching the reported square, it goes
     back to 1 and then launches the next remote.
4. **Local search.**
   * Scan the current scanner heading, up to six times. On contact, lock and
     engage.
   * Between scans, SCAN FOR OBJECT:
     * a wall: detect along the scanner's heading. If the next square is
       clear, give up and go to 1; otherwise fire at the obstruction there
       (a wall does not change);
     * any other object, which includes the enemy tank: fire at it, even
       without a line of sight. The shot stops at the first blocking
       square.
5. **Engagement.**
   * While the enemy is within four squares, fire two Gauss rounds and
     repeat as long as the lock holds.
   * Otherwise turn to face the enemy, align the scanner and step toward it,
     treating obstacles as in step 3.
   * When the lock drops, restore UV0/UV1 from the first sighting and carry
     on sweeping.

**How it plays.** EIDOLON is a pure brawler: it closes in and fires until
one tank dies. Its battles are short (1,610 ticks on average), and 99.4 % of
its wins are kills. It loses to OGRE (186–413), PANDA (126–474) and MIRAGE
(253–347), and beats INTREPID and everything below.

**The Gauss Gun** rolls against INTDAMAGE only 15 (halved to 7 on a
Bentley), but hits ARMORDAMAGE for 56 and SCANDAMAGE for 61. Its kills are
therefore almost always armour kills, and it damages scanners on the way.

### 6.3 PANDA — sweep, charge, back off (82.5 %: 79.8 / 85.1 / 82.6)

**Equipment.** Bentley, Gauss Gun, 50 Hm/90° scanner, Light drive, 700
units, Energy Miser, Accelerator. 347 bytes. MIRAGE runs the same program.

**Program.**

1. **Search.**
   * Scan four headings, rotating left 2 between scans. Any contact goes to
     step 2.
   * If INTDAMAGE is 60 or more, go to the corner routine (step 4).
   * Detect ahead. If the square is clear or water, move forward one square
     and start again.
   * If it is blocked, scan four more headings, then turn left 1 (45°) and
     count the turns in UV2. After 8 turns, fire straight ahead (4 squares)
     before each further turn.
2. **Pursuit.**
   * If the enemy is within range, go to close combat.
   * Otherwise remember the enemy's square (UV4/UV5), turn toward it and
     scan. In range, go to close combat.
   * Detect ahead:
     * clear or water: move and sweep four headings; a contact restarts the
       pursuit from the new sighting, otherwise turn toward the remembered
       square again;
     * blocked by anything else: count the obstacle in UV3, in this order.
       A wall first calls the wall routine — turn left until the next square
       is not a wall, fire ahead unless that square is clear or water, and
       move. Then the 10th obstacle restarts the whole program. Otherwise
       fire ahead (4 squares), scan, and move.
3. **Close combat.**
   * If INTDAMAGE is 60 or more, go to the corner routine.
   * Otherwise fire twice and **move backward one square**.
   * Then scan up to 15 times while waiting for the enemy to come back into
     range, firing again whenever it does.
   * A scan that finds nothing sends it back into the pursuit of the
     remembered square. If the enemy is still in sight but out of range
     after 15 scans, it pursues too. If the enemy is gone by then, it
     searches again.
4. **Corner routine** (INTDAMAGE ≥ 60).
   * Drive to square (1, 1), the north-west corner inside the edge wall:
     turn toward it, handle walls with the wall routine, and fire ahead at
     other obstacles.
   * There, alternately scan east and south. When something is found, fire
     four times whenever it is within range, rescanning up to 10 times while
     waiting.
   * The tank never leaves the corner, and the corner loop only scans. If
     the opponent is also idle, the stall timer ends the battle; otherwise
     the tank eventually runs dry.

**How it plays.** The four-heading sweep between every step finds enemies
early. The one-square retreat after each pair of shots keeps some distance.
The Accelerator doubles the rate of its many IFs. PANDA beats EIDOLON and
INTREPID, and loses to OGRE and (378–222) to its twin MIRAGE.

On AUSTIN it runs dry in 134 of its 464 losses. That map is where the
stationary STRIKER beats it 96 times in 200.

### 6.4 MIRAGE — PANDA's program with a Nuke (81.8 %: 74.3 / 85.7 / 85.5)

**Equipment.** Bentley, Nuke, 50 Hm/90° scanner, Dual-Turbo drive, 600
units, Energy Miser, Accelerator. The program is PANDA's.

**Compared with PANDA:**

* the Nuke kills in fewer hits;
* the Dual-Turbo moves take 34 cycles instead of PANDA's 48;
* it carries 60 fuel units instead of 70.

It is the second-best tank on HOUSTON and SMALL. On AUSTIN it is fourth, and
293 of its 609 AUSTIN losses are fuel-outs, against 23 on HOUSTON and 10 on
SMALL.

### 6.5 INTREPID — EIDOLON's program on a cheaper tank (69.7 %: 69.8 / 69.0 / 70.4)

**Equipment.** Britannia, Turbo Laser, 50 Hm/90° scanner, Light drive, 700
units, Scanner Lock, Launcher. No Energy Miser. The program is EIDOLON's.

**Compared with EIDOLON:**

* **Fuel.** Without the Miser, INTREPID burns fuel twice as fast per action:
  3,710 `usefuel()` calls per tank of fuel against EIDOLON's 7,420.
* **Chassis.** The Britannia has the same damage shift as the Bentley (1),
  but moves more slowly (53 cycles against 48).
* **Weapon.** The Turbo Laser fires every 30 cycles instead of 40. Its rows
  are INT 28 / ARM 40 / TRD 35 / WPN 15 / SCN 15.

INTREPID is fifth on every map. It beats everything below it, including
DUCKY 596–4, and loses to all four tanks above it.

### 6.6 DUCKY — spiral search (48.6 %: 52.4 / 46.9 / 46.5)

**Equipment.** Mercury, Turbo Laser, 50 Hm/45° scanner, Dual-Turbo drive,
700 units, Energy Miser. 190 bytes.

**Program.**

1. **Search.**
   * Eight scans, rotating the scanner left 1 (45°) between them, which
     covers the full circle with the 45° scanner. A contact calls the
     combat routine.
   * With no contact, try the hull heading and the next eight headings
     clockwise until the square ahead is clear or water (the Mercury is
     amphibious), turn there and move one square.
   * UV6 counts steps. When it reaches the leg length UV1 (starting at 2),
     the leg grows by one and the tank turns left 45°. The result is an
     expanding octagonal spiral.
2. **Combat.**
   * If the enemy is within range, go to the fire loop.
   * If GET DISTANCE says it is **more than 15 squares** away, return and
     keep searching. DUCKY ignores distant enemies.
   * Otherwise make up to 10 approach steps. Each step turns the hull and the
     scanner toward the remembered square and detects ahead:
     * clear or water: move;
     * a wall: up to 9 times, rotate the scanner left 45°, fire along it
       and detect it, until a heading is clear or water; then align the hull
       with it and move;
     * anything else: fire ahead and move.

     After each step, scan. A contact restarts the combat routine with the
     new position.
3. **Fire loop.** Fire twice and scan:
   * lost: branch straight back to the search (out of the subroutine);
   * in range: fire again;
   * otherwise: approach.

**How it plays.** DUCKY is the fastest mover among the shipped tanks after
OGRE and MIRAGE (39 cycles). It fires every 30 cycles and has 7,420 fuel
calls. But its Mercury chassis has **no damage shift** (`clsred` 0): every
hit rolls at full strength. The four Bentley shooters above it beat it
549–597 times out of 600 each.

It farms the weak tanks (DINKY 598, SCOUT 600, WANDER 600, VIPER 596) and
beats BUSTER 358–242 and STRIKER 511–89. HUNTER beats it 454–146. 22 % of its
wins are opponents running dry while it spirals.

### 6.7 HUNTER — seek, chase, shoot (40.7 %: 31.1 / 39.6 / 51.3)

**Equipment.** Bentley, Gauss Gun, 50 Hm/90° scanner, Light drive, 700
units, no specials. 30 bytes. This is a demo tank from `disk/USER/HUNTER.CCL`.

**Program.**

* **SEEK:** scan; if nothing is found, rotate right 90° and scan again.
* **CHASE:**
  * if the enemy is within range, SHOOT: rotate toward it and fire once;
  * otherwise turn toward it and detect ahead. If the square is obstructed
    (water included), start seeking again; otherwise move one square and
    seek again.

The DO calls in the program never return. The subroutine depth saturates
at 8 (`branch.c` shifts the stack), which is harmless.

**How it plays.**

* **It never moves until it sees the enemy.** Against the other passive
  tanks (SCOUT, STRIKER) the battle stalls, and most of its 708 stalemates
  are those.
* **It cannot get around obstacles.** A wall or water between HUNTER and its
  target leaves it scanning in place.
* **It keeps winning fights.** With the Bentley and the Gauss Gun it beats
  DUCKY (454–146), BUSTER (580–15), DINKY and VIPER. It loses to WANDER
  (53–546) by running dry.

### 6.8 WANDER — walk and turn (38.9 %: 38.5 / 37.3 / 41.0)

**Equipment.** HUNTER's parts. 21 bytes.

**Program.** Count UV0 (it stops at 100), detect ahead, and move one square.
If the next square is obstructed, turn right 90° instead. WANDER never scans
and never fires.

**How it plays.** Every one of its 2,802 wins is an opponent running dry.
Those opponents are DINKY and VIPER (30 units each), SCOUT, HUNTER and
BUSTER, plus MIRAGE (79 times, all on AUSTIN) and OGRE (49 times, 47 of them
on HOUSTON). It loses whenever the opponent finds it,
and loses 598–0 to STRIKER, which burns no fuel at all.

### 6.9 BUSTER — scan, hop, launch (38.3 %: 37.0 / 41.4 / 36.5)

**Equipment.** Mercury, Laser, 35 Hm/60° scanner, Light drive, 300 units,
Launcher. 174 bytes.

**Program.**

1. Scan and rotate right 45°, up to eight times.
   * An enemy in range gets two shots, and the program starts over.
   * An enemy seen out of range: align the hull with the scanner and move one
     square.
2. After eight empty scans, launch a remote (only when UV1 = 0) and remember
   ENEMYX/ENEMYY in UV2/UV3. Then turn toward that square.
   * **Within 4 squares:** go to the local search (step 3).
   * **Next square blocked:**
     * a wall: turn to the first free heading from the hull onward and move
       one square;
     * water: move into it;
     * anything else: fire at it, then move one square.
   * **Otherwise** hop forward OBSTACLEDIST − 1 squares, or 3 squares when
     DETECT saw nothing, and start over.
3. **Local search**, at most 5 rounds, then start over:
   * scan; a contact means two shots, **without a range check**;
   * otherwise SCAN FOR OBJECT: fire at a non-wall object, or deal with a
     wall as above.

   The search clears UV1, so the next search round launches again.

BUSTER is the one launching tank the reproduced `launscn.c` bug does not
touch (§2): it never reads ENEMYDIST, only ENEMYX/ENEMYY, which the bug
leaves correct in either slot, and it measures the range itself with GET
DISTANCE.

It has a failure of its own instead. Once the four remotes are gone, LAUNCH
does nothing, and step 2 is only reached after eight scans that found
nothing — and a scan that finds nothing zeroes its four answer registers
first (`doscan.c`). UV2/UV3 therefore take 0 and 0, and **every later hop
aims at square (0, 0)**, which on all three maps is part of the class-6 wall
that rings the 64×64 field. A remote-less BUSTER that sees nothing walks
north-west and then works the corner, scanning and firing only when an enemy
happens into its sweep.

**How it plays.**

* The Laser is weak: 23/28 against INT/ARM, halved on a Bentley, and 30
  cycles per shot.
* It has only 300 units of fuel and no Miser (1,590 calls).
* It has no damage shift.

BUSTER beats DINKY, VIPER, SCOUT and STRIKER, splits with DUCKY (242–358) and
WANDER (254–346), and wins 6 battles against the five big tanks.

### 6.10 VIPER and DINKY — the beginner designs (17.0 % and 15.9 %)

**Equipment.** Both are Sherman M7 (amphibious, no damage shift), Explosive,
20 Hm/45° scanner, Light drive, 300 units, no specials, $1,000.

DINKY (119 bytes) is `disk/DINKY.TN`. VIPER (137 bytes) is
`disk/USER/VIPER.TNK`, built from `VIPER.DSN`.

**DINKY's program.**

* **Search.** Scan, rotate the scanner left 45°, detect ahead. If the square
  is clear, move one square. If it is obstructed (water included), pick a
  random side (`GET RANDOM TO 2`) and keep turning 45° that way until the
  next square is clear.
* **Approach.** Scan:
  * in range: fire, then scan again;
  * otherwise, if the square in the scanner's direction is obstructed,
    handle it:
    * water: ignore it;
    * trees, houses or debris: fire at it;
    * a wall: probe headings from the scanner's heading upward (UV0 + 1)
      until one is clear or water, turn and move one square.

    Then align the hull with the scanner and move. After a wall detour this
    can drive it back into the same wall.
* If all eight headings are blocked, UV0 climbs until `opset` clamps it at
  100, while DETECT masks the heading to 0..7. 100 & 7 is 4, so a DINKY boxed
  in on every side probes heading 4 for the rest of the battle.

**VIPER's changes.** Both are bugs in the shipped tank program, not
reproduced bugs of the interpreter (§2):

* **Deterministic turns.** A two-statement subroutine toggles UV0, and the
  search calls it once per pass and the approach once per step, so the
  obstacle turn alternates by that parity instead of being random.
* **A bug in the wall routine.** The probe starts at `UserVar1 = SCANDIR`,
  but steps with `UserVar1 = UserVar2 + 1`, and UV2 is never written
  anywhere in the program, so every step after the first probes heading 1
  (NE). When NE is blocked as well, VIPER detects NE forever, one fuel check
  per detect, until it runs dry. DINKY's probe, which steps `UserVar0 =
  UserVar0 + 1`, counts up correctly.

**How they play.** Both tanks have 300 units of fuel and the weakest weapon.
The Explosive's rows are 15/10 against INT/ARM, and a Bentley halves them to
rolls of 1–7 and 1–5.

* **Lost fuel-outs.** Nearly a quarter of their losses are running dry:
  1,395 of VIPER's and 1,359 of DINKY's.
* **Their wins** are mostly against each other (VIPER 350–250), SCOUT and
  STRIKER.

### 6.11 STRIKER — waits for data that never comes (18.1 %: 31.6 / 14.3 / 8.3)

**Equipment.** Bentley, Gauss Gun, 50 Hm/90° scanner, Light drive, 700
units, Comm-Link. 48 bytes.

**Program.** SWITCH COMMLINK ON, then a loop of COPY COMMLINK DATA and
`IF ALLYENEMYDIST > 0 THEN DO ATTACK`. The ATTACK routine advances toward
ALLYENEMY and fires at it.

**In these battles.** No tank transmits: TRANSMIT needs a team, and these
tanks have none. So ALLYENEMYDIST stays 0 and STRIKER never leaves the
three-statement loop.

* **It never moves, scans or fires.** Those statements burn no fuel, so its
  fuel never drops.
* **It wins only when the opponent runs dry** (1,291 of 1,301 wins) or
  wrecks itself. The other 10 wins are BUSTER battles in which BUSTER was
  destroyed by collision damage; STRIKER never fires here.
* **Its stalemates** (960) are the battles in which the opponent stops
  acting too.

STRIKER is meant for team play in `SCOUTSTR.SIM`. As a lone tank it is a
target.

### 6.12 SCOUT — scans and transmits to nobody (5.8 %: 12.0 / 5.5 / 0.0)

**Equipment.** STRIKER's parts. 9 bytes.

**Program.** SWITCH COMMLINK ON, then a loop of SCAN FOR ENEMY, TRANSMIT 1
(a no-op here) and ROTATE SCANNER RIGHT 2.

SCOUT never moves or fires, but each loop burns two fuel checks. It wins
only when the opponent runs dry first: 414 wins, mostly against DINKY,
VIPER and BUSTER. On SMALL it is found and destroyed in all but one battle.

## 7. Equipment comparison

### Parts and costs

The names and prices are from `dsgscr.c parts[]`. The cost is the sum of the
five part prices and the special items (`crdok.c`).

| Tank | Chassis | Fuel | Drive | Weapon | Scanner | Specials | Cost | Program |
|---|---|---:|---|---|---|---|---:|---:|
| OGRE | Bentley | 600 u | Dual-Turbo | Nuke | 50 Hm - 90° | EM SL LA AC | $9,225 | 473 B |
| EIDOLON | Bentley | 700 u | Light | Gauss Gun | 50 Hm - 90° | EM SL LA | $5,850 | 367 B |
| PANDA | Bentley | 700 u | Light | Gauss Gun | 50 Hm - 90° | EM AC | $6,575 | 347 B |
| MIRAGE | Bentley | 600 u | Dual-Turbo | Nuke | 50 Hm - 90° | EM AC | $7,975 | 347 B |
| BUSTER | Mercury | 300 u | Light | Laser | 35 Hm - 60° | LA | $2,975 | 174 B |
| DINKY | Sherman M7 | 300 u | Light | Explosive | 20 Hm - 45° | — | $1,000 | 119 B |
| DUCKY | Mercury | 700 u | Dual-Turbo | Turbo Laser | 50 Hm - 45° | EM | $3,500 | 190 B |
| INTREPID | Britannia | 700 u | Light | Turbo Laser | 50 Hm - 90° | SL LA | $4,950 | 367 B |
| HUNTER | Bentley | 700 u | Light | Gauss Gun | 50 Hm - 90° | — | $4,350 | 30 B |
| SCOUT | Bentley | 700 u | Light | Gauss Gun | 50 Hm - 90° | CL | $4,675 | 9 B |
| STRIKER | Bentley | 700 u | Light | Gauss Gun | 50 Hm - 90° | CL | $4,675 | 48 B |
| WANDER | Bentley | 700 u | Light | Gauss Gun | 50 Hm - 90° | — | $4,350 | 21 B |
| VIPER | Sherman M7 | 300 u | Light | Explosive | 20 Hm - 45° | — | $1,000 | 137 B |
| *APEX* | M5 Turtle | 700 u | Ion | Gauss Gun | 50 Hm - 90° | EM RK SL LA AC | $9,650 | 425 B |

The italic row is APEX. It fights in the 14-tank tournament only (§8) and is
not an Origin tank; it is listed here so that its parts can be compared with
the shipped ones, and it is in no result in §3–§6. Its $9,650 is inside the
15,000 credits `crdok.c` allows at clearance 10.

The special-item abbreviations follow the `parts[5]` order: EM = Energy
Miser, CL = Comm-Link, RK = Repair Kit, SL = Scanner Lock, LI = Listener,
JM = Jammer, LA = Launcher, SH = Shield, AC = Accelerator.

### What the parts do

| Tank | Move wait | Fire wait | Fuel checks per unit | Checks per full tank | Damage shift | Amphibious |
|---|---:|---:|---:|---:|---:|:-:|
| OGRE | 34 | 50 | 106 | 6,360 | 1 | yes |
| EIDOLON | 48 | 40 | 106 | 7,420 | 1 | yes |
| PANDA | 48 | 40 | 106 | 7,420 | 1 | yes |
| MIRAGE | 34 | 50 | 106 | 6,360 | 1 | yes |
| BUSTER | 53 | 30 | 53 | 1,590 | 0 | yes |
| DINKY | 58 | 50 | 53 | 1,590 | 0 | yes |
| DUCKY | 39 | 30 | 106 | 7,420 | 0 | yes |
| INTREPID | 53 | 30 | 53 | 3,710 | 1 | yes |
| HUNTER, SCOUT, STRIKER, WANDER | 48 | 40 | 53 | 3,710 | 1 | yes |
| VIPER | 58 | 50 | 53 | 1,590 | 0 | yes |
| *APEX* | 25 | 40 | 106 | 7,420 | **2** | yes |

The columns are:

* **Move wait:** `40 + mvcost[chassis] + cpuadj[drive]`. The chassis adds 0
  for the Bentley, 5 for the Mercury, the Britannia and the M5 Turtle, and
  10 for the Sherman. The drive adds +8 for Light, −6 for Dual-Turbo and
  −20 for the Ion, the largest subtraction in `cpuadj[]`.
* **Fuel checks per unit:** `cpuspd[drive] / 3`, rounded up. Light,
  Dual-Turbo and Ion all have `cpuspd` 159, doubled by the Energy Miser.
* **Damage shift:** `clsred[chassis − 1]`, the number of bits every incoming
  hit is shifted right before the roll. `clsred[]` is
  `{0, 0, 0, 2, 0, 2, 1, 2, 1, 1}`, so only three chassis shift by 2: the
  Bradley M4 (4), the Centaur (6) and the M5 Turtle (8). None of the thirteen
  Origin designs buys one; APEX does.
* **Amphibious:** `amphib[chassis]`, which is
  `{0, 0, 1, 0, 0, 1, 0, 0, 1, 1, 1}` indexed by the class itself. Every
  chassis in the table crosses water; the shop's five dry hulls are the
  Cougar X (1), the Olympia II (3), the Bradley M4 (4), the Centaur (6) and
  the Challenger (7). Of the three shift-2 hulls only the M5 Turtle is also
  amphibious.

Weapon damage before the target's shift (`hitdmg[]`):

| Weapon | INT | ARM | TREAD | WEAP | SCAN | Wait |
|---|---:|---:|---:|---:|---:|---:|
| Explosive | 15 | 10 | 10 | 10 | 10 | 50 |
| Laser | 23 | 28 | 18 | 10 | 10 | 30 |
| Turbo Laser | 28 | 40 | 35 | 15 | 15 | 30 |
| Gauss Gun | 15 | 56 | 15 | 15 | 61 | 40 |
| Nuke | 61 | 61 | 45 | 45 | 45 | 50 |

**What the results say about the parts:**

* **The damage shift** is the biggest single factor. The top five of §3 all
  have a shift-1 hull (four Bentleys and the Britannia). Every tank with a zero
  shift (Mercury, Sherman) is below 50 %. The shipped designs never buy the
  next step: APEX's shift-2 M5 Turtle is what puts it above all of them
  (§8).
* **Weapons.** The two Nuke tanks (OGRE, MIRAGE) and the two Gauss tanks
  with the Miser (PANDA, EIDOLON) take places 1–4. The lasers fire fastest
  (30 cycles) but hit lighter.
* **Fuel economy** decides a large share of the lower-half results. The
  300-unit tanks without a Miser (DINKY, VIPER, BUSTER) lose 1,359, 1,395
  and 509 battles by running dry. On AUSTIN even PANDA and MIRAGE lose 134
  and 293 battles that way, and STRIKER and WANDER win every battle they win
  that way.
* **The Accelerator** helps the statement-heavy programs (OGRE, PANDA,
  MIRAGE).
* **Scanner Lock and Launcher** did not make EIDOLON and INTREPID better than
  PANDA and MIRAGE. After four launches they also leave those tanks
  stationary. APEX carries both and does not stop when the fourth remote is
  gone (§8), which is the difference that item buys.
* **The nine shipped tanks use only four of the nine special items.** The
  Energy Miser is on OGRE, EIDOLON, PANDA, MIRAGE and DUCKY; the Launcher on
  OGRE, EIDOLON, INTREPID and BUSTER; the Scanner Lock on OGRE, EIDOLON and
  INTREPID; the Accelerator on OGRE, PANDA and MIRAGE. None of them carries
  the Comm-Link, Repair Kit, Listener, Jammer or Shield. Two of those five
  turn up only on the user tanks — the Comm-Link on SCOUT and STRIKER, the
  Repair Kit on APEX (§8) — and the Listener, the Jammer and the Shield are
  carried by no tank in either field at all.
* **Cost.** For the eight shipped .TN tanks, price order (OGRE, MIRAGE,
  PANDA, EIDOLON, INTREPID, DUCKY, BUSTER, DINKY) is the ranking exactly,
  once PANDA and MIRAGE are counted among the nine rather than over the whole
  field (§3). The exceptions are among the other tanks:
  * SCOUT and STRIKER ($4,675 each) rank below DUCKY ($3,500) and BUSTER
    ($2,975);
  * APEX is both the dearest tank here ($9,650) and the first (§8), which
    continues the line rather than breaking it — but it is the one design
    that was priced against the rules on purpose.

## 8. APEX vs the field

**APEX is not an Origin tank.** `disk/USER/APEX.TN` is built from
`disk/USER/APEX.CCL`, which was written for this project, redesigned in
`bf24894` and revised in `efecb61` and again in `4cf31f6`. Everything about
it — the five
parts, the five items and every branch in the program — was chosen with the
whole rule set of §2 in front of the author, and measured against this
tournament while it was being written. The tanks on the disk were written
against a manual and a 1989 machine. So
the table below is not a claim that the disk's designs are bad; it is a
measurement of what the rules allow once they are fully known, and it belongs
in a section of its own for that reason. No result in §3–§6 includes APEX;
§7 lists its parts beside the others' so that they can be compared, and
marks the row.

That also means the numbers below were the design's own target while it was
being written, and on these very seeds, so they deserve one check the design
did not get to choose. A shorter run of the same 14-tank round robin at
unrelated seeds — 9400000 / 9500000 / 9600000, 50 rounds a pairing, 13,650
battles in 58 s — gives APEX 1,950 of 1,950, with OGRE second on 85.1 %.
The result is not an artefact of the seeds in the table. It is not proof
of a perfect tank either: 1,950 battles is too few to expect a loss at
the rate *What is left* measures, and that section is where the losses
that remain are counted.

**Equipment.** M5 Turtle, 700 units, Ion drive, Gauss Gun, the 50 Hm/90°
scanner, and the Energy Miser, Repair Kit, Scanner Lock, Launcher and
Accelerator. $9,650, 425 program bytes; its row and its derived numbers are
in §7's two tables. It is the only tank in either field with a damage shift
of 2, and the only one carrying the Ion drive or the Repair Kit. The
hardware has not changed since `bf24894`: `efecb61` and `4cf31f6` are
changes of program only, and it is the program as `4cf31f6` leaves it that
this section reads. The 60 bytes between the two revisions are step 3.

**Parameters.**

| | |
|---|---|
| Tanks | `APEX OGRE EIDOLON PANDA MIRAGE BUSTER DINKY DUCKY INTREPID HUNTER SCOUT STRIKER WANDER VIPER`, in this order |
| Maps | `AUSTIN`, `HOUSTON`, `SMALL`, as in §1 |
| Battles | 200 per pairing per map: 91 pairings × 200 = 18,200 per map and 54,600 in all. Each tank fights 2,600 battles per map and 7,800 in all. |
| Seeds | AUSTIN 400000, HOUSTON 500000, SMALL 600000, kept from the earlier 14-tank run so the two sit on the same set-ups; each battle uses `seed + match_index` |
| Tick budget | 1,000,000, as in §1 |
| Runtime | 3 min 17 s wall clock: AUSTIN 94 s, HOUSTON 72 s, SMALL 31 s. Python 3.14.7, 16 worker processes, macOS. |
| Outcomes | 1,518 stalemates, 17 timeouts, no draws |

The set-up, the seeding and the slot alternation are §1's, and the run is the
same `run_rr.py` with the 14-tank roster in `TANKS` (§9).

These are different battles from §1's — the seeds differ — so the counts do
not have to match §3's, but the shape is the same. All 17 timeouts are OGRE
against STRIKER, 5 on AUSTIN and 12 on HOUSTON. The stalemates are the same
three stationary tanks: SCOUT vs STRIKER stalls in all 600, HUNTER vs SCOUT
in 352 and HUNTER vs STRIKER in 350. Slot 0 won 26,593 battles and slot 1
26,472.

`4cf31f6` changed APEX's program and nothing else, and the seeds and the
pairing order are unchanged, so every battle in this run that does not
involve APEX is the same battle the previous revision's run fought. Every
difference between this table and that one is therefore a battle APEX itself
turned round, and the thirteen other rows move only by the battles they lost
to it. There is exactly one: the MIRAGE battle of the last revision, traced
statement by statement in `APEX.CCL`, which is why MIRAGE drops from 5,875
wins to 5,874 and slot 0's total goes up by one. Nothing else in the run
differs by a single battle.

### The program

Labels are `APEX.CCL`'s own; the listing is
`python3 -m omega_sim.tools.disasm_cli APEX --sym disk/USER/APEX.SYM`.

1. **ENTRY — can it still see, and where is the enemy?** The first statement
   of the program is IF SCANDAMAGE > 95 THEN DO HEALSCN, and it is there
   because of the Gauss Gun. Six of APEX's thirteen opponents carry one
   (§7) and three of those — EIDOLON, PANDA and HUNTER — ever fire it, and
   its 61 scanner row is the tallest entry in its `hitdmg[]` column. At
   SCANDAMAGE 100 `doscan()` returns before it walks a single ray, so every
   later SCAN FOR ENEMY TANK answers "nothing", and `lokscan()` refuses a
   lock; `ifscan.c` reads the same 100 as "unlocked". ENTRY is the one line
   both ways out of a fight pass through — ARRIVE after every sweep, LOST
   after every dropped lock — so a tank that has just been blinded reaches
   it within a statement or two. The gate is 95 rather than 100 because at
   96 the scanner is one round from useless.

   Then: if no remote is left, go to PATROL. Otherwise LAUNCH REMOTE SCANNER
   and copy **ENEMYX and ENEMYY into UV0/UV1 and nothing else**. This is the
   whole of APEX's defence against the reproduced `launscn.c` bug (§2): the
   opcode's distance is measured to the incumbent rather than to the
   candidate, so a launcher in roster slot 0 always reads ENEMYDIST 0 and
   ENEMYTYPE 0 ("no tank found") while the square it stores is correct in
   both slots. APEX never branches on IF ENEMY TANK WAS FOUND or IF TANK
   BEYOND RANGE after a LAUNCH; it measures the range itself, at TRAVEL,
   with GET DISTANCE TO. That is why its slot-0 and slot-1 win rates are
   both 100 %, where EIDOLON, INTREPID and OGRE run two different
   programs from the two slots. Step 3 spends a remote for the same
   reason and reads the same two registers.
2. **TRAVEL — drive there, scanning every step, and give the waypoint up.**
   The loop's own second statement is step 3's alarm.
   GET DISTANCE TO UV0/UV1, which is `getdist()`'s Chebyshev distance in
   XYDIST (`fireops.c`); at XYDIST ≤ 1 go to ARRIVE. TURN TANK TO and ALIGN
   SCANNER WITH TANK are skipped when IF TANK FACING already answers yes,
   because `oprot()` and `opturn()` load 16 cycles into `tr_wait` and charge
   a `usefuel()` whether or not the head moves. Then SCAN FOR ENEMY TANK (a
   contact goes to ENGAGE) and DETECT OBSTRUCTION AT TANK DIRECTION; an
   obstacle in the next square calls CLEARWAY.
   * **The hop is capped.** MOVE only sets TANKDESTX/Y, and `simexec.c`
     fetches the next opcode **only** on the pass where TANKY/TANKX have
     reached TANKDESTY/TANKDESTX, so the program is blind for the whole hop.
     `stepto()` (`cansee.c`) changes each axis by at most one a step, so the
     Chebyshev distance falls by exactly one a square: a flat hop of 3 from
     XYDIST 2 lands on XYDIST 2 on the far side of the target, and
     `calcdir()` then turns the tank round for another hop back. APEX
     therefore takes 3 only while XYDIST > 3, and XYDIST − 1 otherwise,
     which lands on XYDIST 1 and is caught by the test at the head of the
     loop. A second cap at OBSTACLEDIST − 1 keeps a hop from ending inside
     whatever the detect saw. Within those caps the hop still pays: it costs
     the same fuel per square and amortises one scan and one detect over up
     to three of them.
   * **The loop is bounded.** UV8 counts turns of TRAVEL, and on the 31st
     the waypoint is abandoned — BRANCH TO PATROL, which hands out the next
     one. Thirty turns is 90 squares of hop, against the 61 that is the
     longest Chebyshev distance between two squares `fldrnd.c` may place a
     tank on (`rand(62) + 1` in each axis), so a waypoint is only given up
     after a detour has failed. Every other loop in the program counts too:
     SWEEP, WALLPROBE, CLEARWAY and PATROL all have a bound, and FIGHT is
     held by the lock, which `scnlock.c` drops the moment `cansee()` fails.
   * **A sidestep restarts the loop.** When the wall routine has stepped the
     tank round a wall it sets UV10, and TRAVEL branches to its own head
     instead of hopping on along the sidestep heading — see step 8.
   * The travel ends one square from the target, not at weapon range. A tank
     four squares off behind trees is invisible — `cansee()` fails on class-4
     terrain and up — so stopping at range and sweeping would only spend
     remotes.
3. **ALERT — something is shooting me.** This is what `4cf31f6` added, and
   it is the program's answer to the asymmetric line of sight (§2). The
   second statement of the TRAVEL loop is
   `IF ARMORDAMAGE > UserVar12 + 0 THEN DO ALERT`, and UV12 is the
   ARMORDAMAGE the last ALERT left behind.

   * **Why ARMORDAMAGE is the trigger.** It is the one register that
     cannot miss a hit. `hittnk()` applies the weapon's five `hitdmg[]`
     rows and `tnkhurt()` adds `rand(amt >> clsred) + 1` — at least one,
     whatever the shift, because `rand(n)` is 0 for n ≤ 1 — and no weapon
     in the shop has a zero in the armour row (§7). Nothing else raises
     it: the Turtle is amphibious, so `tnkmove.c` never charges it for
     water. A rise therefore means, with no false positives, that an armed
     enemy is inside `dofire()`'s four squares with a clear line *to*
     APEX — which, by §2, is not the same as APEX having a line back. It
     is also the only alarm the hardware can give: IF TANK IS BEING
     SCANNED needs the Listener *and* an enemy holding a lock on us
     (`ifscan.c`), and MIRAGE, PANDA, WANDER and DUCKY carry no Scanner
     Lock at all.
   * **What ALERT does.** `UserVar12 = ARMORDAMAGE` first, so rounds
     landing during the alert do not re-trigger it; then the step-7
     scanner gate; then it **spends a remote**. That is the point:
     `launscn.c` walks the roster and never calls `cansee()`, so it
     answers where the shooter is when no scan can. ENEMYX/ENEMYY are
     correct in both roster slots (step 1). The fix becomes the new
     waypoint and TRAVEL's turn counter is reset.
   * **If the fix is within weapon range, shoot at it.** ROTATE SCANNER TO
     the square, one SCAN FOR ENEMY TANK, and a contact goes straight to
     ENGAGE and the ordinary lock-and-brawl. If the scan still answers
     nothing — the asymmetric line again — two rounds go at the
     coordinates with FIRE WEAPON AT x y, which `firexy()` hands to
     `dofire()` with no scan, no lock and no `cansee()` anywhere. The
     round either lands on the tank or lands on whatever is in the way,
     and `hitfld()` turns anything that is not wall or water into
     TR_CRATER (79), class TT_ROAD — below both `cansee()`'s class 4 and
     `dofire()`'s class 3. **Shooting the obstruction is how the line of
     sight gets opened.**
   * With no remote left it sweeps the four cardinals instead (step 4).
     That is the weaker answer, for the reason in §2, but it is the only
     one left.

   ALERT sits in TRAVEL and nowhere else: FIGHT holds a lock and
   `scnlock()` keeps ENEMYX/ENEMYY current, and PATROL reaches TRAVEL
   within two statements. `APEX.CCL` measures the rule at 400,000 battles
   against the five opponents that account for every loss this tank has —
   40,000 each on AUSTIN and on HOUSTON — and records 321 losses for the
   previous revision, 224 with ALERT spending a remote only, and 198 once
   it also fires at the fix. It records two shapes that measured worse:
   sweeping from where APEX stands instead of spending a remote (which
   puts `cansee()` the question it has already refused, and stands still
   for four rotations and four scans while it does), and repairing more
   often.
4. **ARRIVE / SWEEP — four cardinals, by number.** Four SCAN FOR ENEMY TANK
   with ROTATE SCANNER TO headings 0, 2, 4 and 6, counted out in UV3. The
   headings are named rather than stepped on from wherever the scanner was
   left, and that is the whole point of this routine. `doscan()` puts
   SCANANGLE in the table row and SCANRANGE in the ray count, and **doubles
   the ray count on a diagonal** (`dir & DIR_DIAG`) — which does not make up
   the difference, because each ray is a chord across the cone and the walk
   stops once both ends of a ray clip to the same edge of the board. Walking
   the shipped `SCANTBL.DAT` out from the middle of a 64×64 board with
   SCANANGLE 4 and SCANRANGE 50 and counting the squares each heading
   touches:

   | N | E | S | W | NE | SE | SW | NW |
   |---:|---:|---:|---:|---:|---:|---:|---:|
   | 1,087 | 1,023 | 1,023 | 1,087 | 559 | 527 | 559 | 560 |

   Four cardinal scans reach 4,095 of the 4,096 squares — everything but the
   tank's own — and four diagonal scans reach 2,079, barely half the board.
   The revision before `efecb61` rotated right 2 from wherever ALIGN
   SCANNER WITH TANK had left the head, and `calcdir()` compares signs only, so a hull
   aimed at anything off both axes faces a diagonal and swept the
   2,079-square set. The fix costs nothing: `oprot()` charges one
   `usefuel()` per rotation either way. Then back to ENTRY for the next
   remote. (The row above is the ray walk of
   `omega_sim.sim.opcodes.scanning._scantbl.sweep`, a line-for-line port of
   `doscan.c`, counting every square it visits instead of stopping at the
   first hit.)
5. **PATROL — the snake.** With the fourth remote gone, ENTRY falls through
   to PATROL, which walks the board in rows: columns 4, 12, 20 … 60 on row 4,
   the same columns backwards on row 8, and so on to row 60, then round
   again. Eight columns by fifteen rows is **120 posts**, and because the row
   changes at the turn at each end the route is one continuous snake. UV4
   holds the column, UV5 the row and UV11 the direction; the tests `< 61` and
   `> 3` turn it round inside the class-6 wall that rings the field, which is
   also the 1..62 interior `fldrnd.c` draws a start square from. Each post is
   handed to TRAVEL as an ordinary waypoint, so the hop cap and the 30-turn
   bound apply to it too.

   This is also the difference from EIDOLON, INTREPID and OGRE, which only
   sweep in place once their remotes are gone (§6.1, §6.2) and stalemate when
   neither tank can see the other: `simctl.c` ends a battle once
   `simstat.stalltm` reaches STALL_MAX (5,120) passes, and only `dofire()`
   and `tnkmove()` clear that counter. A tank that keeps moving can never be
   stalled out. **APEX recorded no stalemate in 7,800 battles.**

   **What the snake is worth, honestly.** It is not what stopped the fuel
   losses. `APEX.CCL` records the control: put the two GET RANDOM TO 62 of
   the revision before `efecb61` back in place of PATROL and leave the
   three fixes above
   in, and over the same 104,000 confirmation battles the random roam also
   ends none of them dry and wins the same share, 99.98 and 99.96 per cent
   against the snake's 99.98 and 99.97. What the snake buys is margin: 61 of
   those battles finish on five units of fuel or less where the snake leaves
   eight. In this tournament no APEX win finished below 21 of its 70 units.
   The three bugs are what cost battles — the overshooting hop and the
   undone sidestep of steps 2 and 8, and the scanner nobody repaired of
   steps 1 and 7; the snake is the room that keeps them from coming back.
6. **ENGAGE / FIGHT / SHOOT.** LOCK SCANNER, then: inside weapon range go to
   SHOOT; if the lock has dropped go to LOST; otherwise turn to face the
   enemy and step toward it, clearing obstacles on the way. SHOOT fires twice
   at ENEMYX/ENEMYY, which `scnlock()` refreshes every pass, so no scan is
   needed between shots and none is taken — a scan would clear the lock
   (`doscan.c`). IF ENEMY TANK IS WITHIN WEAPON RANGE is
   `1 <= ENEMYDIST <= 4` (`shlddwn.c` enmnear), which is exactly the four
   squares `dofire()` walks (§2), so the range test and the weapon agree by
   construction.
7. **Repairs — the scanner first.** The four gates sit after the two shots,
   where the damage is, and their order is a priority order: `repair()` takes
   KITSLEFT down *before* it looks at the register (`repair.c`), so a kit is
   spent even on a register that is already 0, and there are only four of
   them. The scanner is first, at SCANDAMAGE > 75, for the reason in step 1 —
   a Gauss hit's 61 scanner row is the tallest entry in its `hitdmg[]` column
   (§7), and a tank `doscan()` will not let scan cannot find anything to
   shoot at however healthy the rest of it is. INTDAMAGE, ARMORDAMAGE and
   WEAPDAMAGE follow at **> 85**, where the revision before `efecb61` had
   > 55.
   `repair()` takes a flat `rand(16) + rand(16) + 5` off the register and
   parks the tank for CY_REPAIR, 60 cycles, so a kit spent at 56 throws most
   of its 5..35 away in the middle of a firefight. **That retune is a combat
   change and not part of the fuel work**: `APEX.CCL` measures it at 130,000
   AUSTIN battles a setting, and the gate costs 105 losses by destruction at
   > 55 against 68 at 85 — 56 once WEAPDAMAGE moves up with the other two.
   WEAPDAMAGE is worth watching beyond the two registers that kill, because
   at 100 the tank cannot fire (`dofire.c`), cannot lock (`lokscan.c`) and
   cannot even turn its scanner, `oprot()` being gated on the weapon rather
   than the scanner.
8. **CLEARWAY / WALL.** Water (class 2) and debris (class 3) are driven
   through. A wall (class 6) goes to WALL, which probes headings upward from
   TANKDIR and sidesteps to the first one that is clear or water, giving up
   after eight tries rather than looping. The probe counter runs past 7 on
   purpose: `doscan()` takes DETECT OBSTRUCTION AT *n* as `opval() &
   DIR_MASK` and `opturn()` masks TURN TANK TO *n* the same way, so 8 and 9
   are north and north-east with no wrapping arithmetic. Everything else —
   trees, houses, and OB_TANK 7, which is the enemy standing in the next
   square — is shot: `hitfld()` turns trees and houses into TR_CRATER (79),
   whose class is TT_ROAD.

   **The sidestep commits, then re-aims.** WALLGO moves three squares when
   the probe found nothing within its three-square reach and one when it did,
   and sets UV10. TRAVEL sees the flag and starts its loop over — a fresh GET
   DISTANCE TO and a fresh aim — instead of hopping on along the sidestep
   heading, which is what the revision before `efecb61` did and what walked
   it back into the same wall on the next pass. Going round a wall is one committed
   sidestep and then a fresh look at where the tank is going.

### Why it wins

* **The chassis.** `tnkhurt()` shifts every incoming amount right by
  `clsred[class − 1]` before rolling `rand(amt) + 1`, and only classes 4, 6
  and 8 shift by 2 (§7). A Gauss round that rolls 1–28 against a Bentley's
  armour rolls 1–14 here; a Nuke that rolls 1–30 against a Bentley rolls
  1–15. Of the three shift-2 hulls the M5 Turtle is the only amphibious one,
  so it never pays `tnkmove()`'s 2/25/4 for water — 25 on INTDAMAGE being a
  quarter of a kill — and it can cross the water the maps use to separate
  tanks.
* **The drive.** The Ion is the best entry in both of `operand.c`'s drive
  tables at once: `cpuadj[10]` is −20, the largest subtraction, which makes
  a move `40 + mvcost[8] + cpuadj[10]` = 25 cycles, faster than OGRE's 34;
  and `cpuspd[10]` is 159, tied for the longest clock refill, so with the
  Energy Miser one fuel unit buys 106 `usefuel()` charges (§7).
* **The weapon.** The Gauss Gun's `hitdmg[]` column is 15 / 56 / 15 / 15 /
  61. A tank dies when INTDAMAGE **or** ARMORDAMAGE reaches 100, so the 56
  armour row is what kills, and the 61 scanner row blinds the lock-and-chase
  tanks on the way: at SCANDAMAGE 100 `doscan.c` refuses to scan and
  `lokscan.c` refuses to lock. It costs CY_GAUSS, 40 cycles, against the
  Nuke's CY_SHELL 50 — and against a shift-2 hull the Nuke's 61 and the
  Gauss's 56 both come down to rolls of 1–15 and 1–14, so the heavier
  weapon buys almost nothing while the lighter one fires more often and is
  $900 cheaper.
* **The Accelerator.** `simexec.c` flips `simstat.simflip` after each pass
  and skips a tank entirely on a flip pass — its `tr_wait` is not even
  counted down — unless the tank carries SI_ACCEL and owes no more than
  CY_FASTPASS (10) cycles. So the item takes about ten passes off every
  action and runs the zero-cost statements twice as often. APEX's loops are
  almost all IFs and assignments.
* **It always has somewhere to be, and it always gets there.** The remotes,
  then the 120-post snake, then the lock — and every leg of it is a bounded
  loop with a capped hop, so no waypoint can hold the tank for longer than
  90 squares of driving; see steps 2 and 5.

### Ranking with APEX (all maps)

Each tank fought 7,800 battles. The columns are §3's.

| Rank | Tank | W | L | Stal. | T.out | Score | Win % |
|---:|---|---:|---:|---:|---:|---:|---:|
| **1** | **APEX** | **7800** | **0** | **0** | **0** | **7800.00** | **100.0 %** |
| 2 | OGRE | 6636 | 1063 | 84 | 17 | 6661.25 | 85.1 % |
| 3 | PANDA | 5958 | 1819 | 23 | 0 | 5963.75 | 76.4 % |
| 4 | MIRAGE | 5874 | 1916 | 10 | 0 | 5876.50 | 75.3 % |
| 5 | EIDOLON | 5684 | 2046 | 70 | 0 | 5701.50 | 72.9 % |
| 6 | INTREPID | 5084 | 2654 | 62 | 0 | 5099.50 | 65.2 % |
| 7 | DUCKY | 3497 | 4303 | 0 | 0 | 3497.00 | 44.8 % |
| 8 | HUNTER | 2899 | 4143 | 758 | 0 | 3088.50 | 37.2 % |
| 9 | WANDER | 2815 | 4982 | 3 | 0 | 2815.75 | 36.1 % |
| 10 | BUSTER | 2764 | 5023 | 13 | 0 | 2767.25 | 35.4 % |
| 11 | STRIKER | 1289 | 5499 | 995 | 17 | 1542.00 | 16.5 % |
| 12 | VIPER | 1198 | 6600 | 2 | 0 | 1198.50 | 15.4 % |
| 13 | DINKY | 1180 | 6619 | 1 | 0 | 1180.25 | 15.1 % |
| 14 | SCOUT | 387 | 6398 | 1015 | 0 | 640.75 | 5.0 % |

**Nothing else moves.** Drop APEX out of that table and the remaining
thirteen are in exactly the order of §3, place for place. A tank that takes
600 of every 600 changes the levels — OGRE falls from 92.6 % to
85.1 % — but it changes no place below its own.

### Map by map

| Tank | AUSTIN | HOUSTON | SMALL | Rank range |
|---|:-:|:-:|:-:|:-:|
| APEX | **1** (100.0 %) | **1** (100.0 %) | **1** (100.0 %) | 1 |
| OGRE | 2 (82.2 %) | 2 (83.1 %) | 2 (90.0 %) | 2 |
| PANDA | 3 (74.2 %) | 3 (78.7 %) | 4 (76.3 %) | 3–4 |
| MIRAGE | 5 (69.0 %) | 4 (78.6 %) | 3 (78.3 %) | 3–5 |
| EIDOLON | 4 (71.5 %) | 5 (73.7 %) | 5 (73.4 %) | 4–5 |
| INTREPID | 6 (65.5 %) | 6 (64.3 %) | 6 (65.7 %) | 6 |
| DUCKY | 7 (48.1 %) | 7 (43.4 %) | 8 (43.0 %) | 7–8 |
| HUNTER | 10 (28.7 %) | 8 (35.3 %) | 7 (47.5 %) | 7–10 |
| WANDER | 8 (35.3 %) | 10 (35.4 %) | 9 (37.5 %) | 8–10 |
| BUSTER | 9 (34.7 %) | 9 (37.6 %) | 10 (34.0 %) | 9–10 |
| STRIKER | 11 (28.1 %) | 11 (13.8 %) | 13 (7.7 %) | 11–13 |
| VIPER | 13 (11.5 %) | 12 (15.7 %) | 12 (18.9 %) | 12–13 |
| DINKY | 14 (10.7 %) | 13 (14.8 %) | 11 (19.9 %) | 11–14 |
| SCOUT | 12 (10.7 %) | 14 (4.2 %) | 14 (0.0 %) | 12–14 |

APEX is first on all three and perfect on all three: 2,600 of 2,600 a map.
The spread below it is §4's spread, one place lower, and it comes
from the same passive tanks. As in
§4 the places are scored, not won: on AUSTIN SCOUT's 452 stalemates put it
12th on 10.7 % while VIPER is 13th on 11.5 %.

### APEX head to head (APEX wins – opponent wins, 200 per map)

No APEX pairing produced a stalemate, a timeout or a draw, so the two numbers
always add to 200.

| Opponent | AUSTIN | HOUSTON | SMALL | Total |
|---|:-:|:-:|:-:|:-:|
| OGRE | 200–0 | 200–0 | 200–0 | 600–0 |
| EIDOLON | 200–0 | 200–0 | 200–0 | 600–0 |
| PANDA | 200–0 | 200–0 | 200–0 | 600–0 |
| MIRAGE | 200–0 | 200–0 | 200–0 | 600–0 |
| INTREPID | 200–0 | 200–0 | 200–0 | 600–0 |
| DUCKY | 200–0 | 200–0 | 200–0 | 600–0 |
| BUSTER | 200–0 | 200–0 | 200–0 | 600–0 |
| HUNTER | 200–0 | 200–0 | 200–0 | 600–0 |
| DINKY | 200–0 | 200–0 | 200–0 | 600–0 |
| VIPER | 200–0 | 200–0 | 200–0 | 600–0 |
| SCOUT | 200–0 | 200–0 | 200–0 | 600–0 |
| WANDER | 200–0 | 200–0 | 200–0 | 600–0 |
| STRIKER | 200–0 | 200–0 | 200–0 | 600–0 |

**How the battles end.** 7,799 of the 7,800 wins are kills; the one
exception is VIPER on AUSTIN at seed 402420, which emptied its own 30 units
after 12,200 ticks with 98 armour damage on it and APEX still on 44 of 70.
Every other tank that used to empty its fuel while APEX was hunting for it
is now found and destroyed first. The battles are by far the shortest in
the field: a mean of 495 ticks and a median of 358, against the next
shortest, EIDOLON's 1,519, and the longest APEX battle of all 7,800 ran
25,002 ticks, 2.5 % of the tick budget. On a win APEX has a median of 69 of
its 70 fuel units left and never finished below 21, and 50.4 % of its wins
end with ARMORDAMAGE 10 or less.

### What is left

**Nothing took a battle off it here, and nothing outlasted it.** All
thirteen opponents lost all 600 each — including MIRAGE, which took the one
battle the previous revision lost, STRIKER, which never moves, never scans
and never fires and so can never itself run out of fuel (§6.11), and
WANDER, which outlasts most of the field (§6.8). **No APEX battle ended
with APEX out of fuel, on any map, and none was a stalemate, a timeout or a
draw.** The fuel losses of two revisions ago were three program bugs — an
uncapped hop that overshot and bounced, a sidestep undone by the next hop,
and a blinded scanner nobody repaired — and with those fixed the fuel
column has stayed empty (steps 2, 7 and 8).

**A clean sheet over 7,800 battles is not a clean sheet.** These are the
seeds the design was tuned on, and most of the thirteen cannot take a
battle off this program however many are run. The honest measurement is
against the handful that can, and it is the one step 3 quotes from
`APEX.CCL`: fewer losses than the previous revision, but not none.

An independent probe run for this document confirms the shape at seeds
nothing was tuned on: 6,000 battles against each of the thirteen on
AUSTIN at +61,000,000 and 6,000 on HOUSTON at +62,000,000, **156,000 in
all, of which APEX lost 31** — 15 to OGRE, 11 to EIDOLON, 4 to PANDA, 1
to MIRAGE and **none at all to the other nine**. So the rate away from
the tuning seeds is about one battle in 5,000, not zero, and it is
concentrated on four opponents.

**Every one of those 31 has the same shape**, and it is the shape
`APEX.CCL` reports from replaying thirty of its own:

* **Killed, never dry.** All 31 ended by destruction, none by fuel. APEX
  finished each with between 63 and 69 of its 70 units, so fuel had
  nothing to do with any of them, and the median battle lasted 655 ticks
  — these are quick fights, not long hunts.
* **One or two rounds short.** The opponent finished on between 51 and 99
  armour damage, median 78. Against a Bentley the Gauss Gun's armour row
  is 56 ≫ 1 = 1–28 a round, so the median loss is one landed round from a
  win.
* **Which register reaches 100 follows the opponent's weapon.** 21 of the
  31 died on ARMORDAMAGE, including every loss to EIDOLON and PANDA, the
  two Gauss carriers, whose 56 armour row is the tallest thing they have.
  The remaining 10 died on INTDAMAGE with APEX's armour still short of
  100, and every one of them is to OGRE or MIRAGE, the two Nuke carriers:
  the Nuke's 61 internal row is the heaviest entry in this field, and
  INTDAMAGE is the register a Gauss Gun, internal row 15, is slowest to
  threaten back (§7). **A Nuke carrier that lands the first burst is
  still the one way past the hull**, which is what the previous
  revision's single lost battle was.

**And step 3 is a trade, not a free gain.** APEX now drives at whatever
shot it, so it fights more often rather than less. `APEX.CCL` records the
cost inside the same 400,000-battle measurement: EIDOLON on AUSTIN went
from 61 losses to 64 while the total fell from 321 to 198. Giving 3
battles back to an opponent that already engages APEX at range, to buy
123 elsewhere, is the trade this revision makes — and it is why the probe
above is topped by OGRE and EIDOLON, fights APEX now goes looking for,
rather than by the bounce that cost the last revision its one battle.

## 9. Reproducing

```bash
cd Omega_Python

# Parts and program of a tank
python -m omega_sim.tools.inspect_cli DUCKY --histogram
python -m omega_sim.tools.disasm_cli INTREPID
python -m omega_sim.tools.disasm_cli HUNTER --sym disk/USER/HUNTER.SYM

# The 13-tank tournament, one map at a time (sequential)
python -m omega_sim.tools.tournament_cli \
    OGRE EIDOLON PANDA MIRAGE BUSTER DINKY DUCKY INTREPID \
    HUNTER SCOUT STRIKER WANDER VIPER \
    --battlefield AUSTIN --rounds 200 --seed 100000 --matrix --quiet
#   ... --battlefield HOUSTON --seed 200000
#   ... --battlefield SMALL   --seed 300000

# The 14-tank tournament: APEX first, seeds 400000 / 500000 / 600000
python -m omega_sim.tools.tournament_cli \
    APEX OGRE EIDOLON PANDA MIRAGE BUSTER DINKY DUCKY INTREPID \
    HUNTER SCOUT STRIKER WANDER VIPER \
    --battlefield AUSTIN --rounds 200 --seed 400000 --matrix --quiet
```

The parallel runner, the aggregation scripts and the timeout re-run are in
`docs/tank_compare/`. The per-battle JSONL records are several MB per map and
are not kept in the repository; `run_rr.py` regenerates them, and every other
script reads them from the current directory, so run them all from
`docs/tank_compare/`:

```bash
cd Omega_Python/docs/tank_compare
python3 run_rr.py AUSTIN  100000 200 austin.jsonl
python3 run_rr.py HOUSTON 200000 200 houston.jsonl
python3 run_rr.py SMALL   300000 200 small.jsonl
python3 agg.py            # every table in §3, §4 and §5
python3 slots.py          # the slot-0 / slot-1 split
python3 check_timeouts.py # where OGRE is at tick 900,000 of each timeout
python3 rerun_timeouts.py # the same battles with a 10,000,000-tick budget
python3 equip.py          # one line per tank with everything §7's tables hold
```

The 14-tank tournament of §8 is the same runner with `TANKS` set. `run_rr.py`
finds the repository from its own path, so it can be driven from a scratch
directory outside the tree and the JSONL never lands in the repository —
which is how §8's run was made:

```bash
TC=$PWD/Omega_Python/docs/tank_compare      # from the repository root
SCRATCH=${TMPDIR:-/tmp}/tc14                # any directory outside the repo
mkdir -p "$SCRATCH" && cd "$SCRATCH"
export TANKS=APEX,OGRE,EIDOLON,PANDA,MIRAGE,BUSTER,DINKY,DUCKY,INTREPID,HUNTER,SCOUT,STRIKER,WANDER,VIPER
python3 $TC/run_rr.py AUSTIN  400000 200 austin.jsonl
python3 $TC/run_rr.py HOUSTON 500000 200 houston.jsonl
python3 $TC/run_rr.py SMALL   600000 200 small.jsonl
python3 $TC/agg.py "$TANKS" AUSTIN=austin.jsonl HOUSTON=houston.jsonl SMALL=small.jsonl
python3 $TC/slots.py        # the slot-0 / slot-1 split of §8

# §8's independent-seed check: the same three lines with 50 rounds and
# seeds 9400000 / 9500000 / 9600000, then the same agg.py

# §8's loss probe: APEX alone against each opponent at untuned seeds,
# 6,000 battles a map a pairing, 156,000 in all (about 90 s)
for O in OGRE EIDOLON PANDA MIRAGE BUSTER DINKY DUCKY INTREPID \
         HUNTER SCOUT STRIKER WANDER VIPER; do
    TANKS=APEX,$O python3 $TC/run_rr.py AUSTIN  61000000 6000 a_$O.jsonl
    TANKS=APEX,$O python3 $TC/run_rr.py HOUSTON 62000000 6000 h_$O.jsonl
done
```

* `run_rr.py MAP SEED ROUNDS OUT.jsonl` builds exactly the battles
  `run_tournament` builds: `seed + match_index`, the roster order swapped on
  odd rounds, `teams=[0, 0]` and no HQ.
* The three default file names `austin.jsonl`, `houston.jsonl` and
  `small.jsonl` are what `agg.py` and `slots.py` look for. `agg.py` takes a
  comma-separated tank list and `MAP=file.jsonl` pairs to override both.
* The `TANKS` environment variable (comma-separated) gives `run_rr.py` the
  14-tank field of §8, which the other scripts then need as `agg.py`'s first
  argument. `slots.py` reads its tanks from the records themselves.
* `check_timeouts.py` and `rerun_timeouts.py` import `run_rr` for its roster
  and its worker set-up, so they need it beside them, or `PYTHONPATH` set to
  `docs/tank_compare`. Both read `austin.jsonl` and `houston.jsonl` only,
  which is where all 16 timeouts of §3 and all 17 of §8 are.
* `NPROC` sets `run_rr.py`'s worker count; the runtimes in §1 and §8 are from
  16 workers.
* The loss probe runs `run_rr.py` with a two-tank `TANKS`, so `ROUNDS` is
  the battle count of the single pairing. `agg.py` reads the resulting
  files the same way, one `MAP=file.jsonl` pair at a time; §8's figure is
  APEX's `L` column summed over the 26 files.

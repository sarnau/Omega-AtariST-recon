# Tank Comparison

This is a round-robin tournament of the cybertanks shipped with the OMEGA
Python simulator, fought on every battlefield in the disk image, with an
analysis of how each tank's program plays.

It is the only tank-comparison document. A second page, `docs/tank_comparison.md`,
used to cover the nine shipped tanks separately; it was folded in here, because
the two restated the same rankings and the same program readings and had begun
to disagree. Every number below belongs to one tournament, and appears once.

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
* OGRE wins 92.6 % of its battles and is first on every map.
* PANDA, MIRAGE, EIDOLON and INTREPID follow.
* 1,417 battles (3.0 %) ended in a stalemate and 16 (0.03 %) hit the tick
  budget.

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
* A scan clears the lock and the four answer registers first.
* DETECT OBSTRUCTION looks at most **three squares** along one heading. It
  reports any terrain of class 2 or higher, including water, and reports a
  tank as type 7.
* IF OBSTRUCTED means "the obstacle is in the very next square".

### Scanner Lock

* LOCK needs the item, and a scan result to lock on to (`lokscan.c`).
* While the lock holds, `scnlock()` copies the target's square into
  ENEMYX/ENEMYY and turns the scanner toward it every pass, and `tnkdist()`
  updates ENEMYDIST (`simexec.c`).
* The lock drops as soon as the line of sight is lost. Dropping it costs a
  5-cycle wait.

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
  TANK BEYOND RANGE right after their LAUNCH, and APEX branches on the same
  answer in its opening; for slot 0 that answer is fixed before the battle
  starts, so the same program plays differently from the two roster slots
  (§6.1, §6.2, §8).
* **BUSTER launches too but is immune.** It reads only ENEMYX/ENEMYY, which
  the bug leaves correct in both slots, and measures the range itself with
  GET DISTANCE (§6.9).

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

### 6.1 OGRE — first everywhere (92.6 %: 89.3 / 91.5 / 96.8)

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

The columns are:

* **Move wait:** `40 + mvcost[chassis] + cpuadj[drive]`. The chassis adds 0
  for the Bentley, 5 for the Mercury and Britannia, and 10 for the Sherman.
  The drive adds +8 for Light and −6 for Dual-Turbo.
* **Fuel checks per unit:** `cpuspd[drive] / 3`, rounded up. Light and
  Dual-Turbo both have `cpuspd` 159, doubled by the Energy Miser.
* **Damage shift:** `clsred[chassis − 1]`, the number of bits every incoming
  hit is shifted right before the roll.
* **Amphibious:** `amphib[chassis]`. The Sherman M7, Mercury, Britannia and
  Bentley are amphibious; the Challenger (APEX) is not.

Weapon damage before the target's shift (`hitdmg[]`):

| Weapon | INT | ARM | TREAD | WEAP | SCAN | Wait |
|---|---:|---:|---:|---:|---:|---:|
| Explosive | 15 | 10 | 10 | 10 | 10 | 50 |
| Laser | 23 | 28 | 18 | 10 | 10 | 30 |
| Turbo Laser | 28 | 40 | 35 | 15 | 15 | 30 |
| Gauss Gun | 15 | 56 | 15 | 15 | 61 | 40 |
| Nuke | 61 | 61 | 45 | 45 | 45 | 50 |

**What the results say about the parts:**

* **The damage shift** is the biggest single factor. The top five all have
  a shift-1 hull (four Bentleys and the Britannia). Every tank with a zero
  shift (Mercury, Sherman) is below 50 %.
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
  stationary.
* **The nine shipped tanks use only four of the nine special items.** The
  Energy Miser is on OGRE, EIDOLON, PANDA, MIRAGE and DUCKY; the Launcher on
  OGRE, EIDOLON, INTREPID and BUSTER; the Scanner Lock on OGRE, EIDOLON and
  INTREPID; the Accelerator on OGRE, PANDA and MIRAGE. None of them carries
  the Comm-Link, Repair Kit, Listener, Jammer or Shield. Three of those five
  turn up only on the user tanks — the Comm-Link on SCOUT and STRIKER, the
  Repair Kit and Listener on APEX (§8) — and the Jammer and Shield are
  carried by no tank in this field at all.
* **Cost.** For the eight shipped .TN tanks, price order (OGRE, MIRAGE,
  PANDA, EIDOLON, INTREPID, DUCKY, BUSTER, DINKY) is the ranking exactly,
  once PANDA and MIRAGE are counted among the nine rather than over the whole
  field (§3). The exceptions are among the other tanks:
  * APEX ($8,950) places sixth (§8);
  * SCOUT and STRIKER ($4,675 each) rank below DUCKY ($3,500) and BUSTER
    ($2,975).

## 8. APEX vs the field

APEX (`disk/USER/APEX.TN`, rebuilt from `APEX.CCL` in `1025210`) was added
to the same field for a second 14-tank tournament.

**Equipment.** Challenger (damage shift 1, not amphibious), Ion drive, Nuke,
50 Hm/90° scanner, 700 units, Energy Miser, Repair Kit, Scanner Lock,
Listener, Launcher. $8,950. 138 bytes.

**Parameters.**

| | |
|---|---|
| Tanks | `APEX OGRE EIDOLON PANDA MIRAGE BUSTER DINKY DUCKY INTREPID HUNTER SCOUT STRIKER WANDER VIPER` |
| Battles | 200 per pairing per map; 91 pairings × 200 × 3 = 54,600 battles |
| Seeds | AUSTIN 400000, HOUSTON 500000, SMALL 600000 |
| Runtime | 4 min 10 s wall clock (675 s CPU) |
| Outcomes | 1,642 stalemates, 17 timeouts (all OGRE–STRIKER), no draws |

**Program.**

1. **Opening, run once.** Launch a remote. If the remote reports a tank,
   LOCK and go into the fire loop (step 4). Only slot 1 gets a "found"
   report (§2).
2. **Turret loop.** If the tank is being scanned (the Listener: another tank
   holds a lock on it), or its INTDAMAGE or ARMORDAMAGE is above 0, hunt
   (step 3). Otherwise:
   * rotate the scanner to heading UV0 and fire along it (four squares);
   * repair if INT, ARM or WEAP damage is above 50;
   * step UV0 through 0..7.
3. **Hunt.** Scan and rotate right 45°, up to 8 times. On contact, go to the
   fire loop. After 8 misses, go back to the turret loop.
4. **Fire loop.** LOCK, then FIRE AT TANK (ENEMYX/Y) over and over, with the
   same repair checks, until the lock drops. Then scan once more and either
   lock again or go back to the turret loop.

**How it plays.**

* **APEX never moves.** While undamaged it fires a Nuke into the next of the
  eight directions on every round of the turret loop. Each shot resets the
  stall timer and burns two fuel checks.
* **Once it has taken any internal or armour damage, it stops shooting
  blind.** The damage registers never return to 0 on their own, so every
  round of the turret loop turns into a hunt. APEX then only scans, and
  fires only when a scan finds the enemy.
* **Repairs happen only in the fire loop.** The repair checks in the turret
  loop come after the shot, which a damaged APEX no longer reaches. The four
  repair kits are spent when a register passes 50.
* **The call stack.** The DO calls never return; the call depth saturates
  harmlessly.

### Ranking with APEX (all maps)

| Rank | Tank | W | L | Stal. | T.out | Score | Win % |
|---:|---|---:|---:|---:|---:|---:|---:|
| 1 | OGRE | 7043 | 656 | 84 | 17 | 7068.25 | 90.3 % |
| 2 | EIDOLON | 6230 | 1500 | 70 | 0 | 6247.50 | 79.9 % |
| 3 | PANDA | 6201 | 1519 | 80 | 0 | 6221.00 | 79.5 % |
| 4 | MIRAGE | 6156 | 1567 | 77 | 0 | 6175.25 | 78.9 % |
| 5 | INTREPID | 5544 | 2194 | 62 | 0 | 5559.50 | 71.1 % |
| **6** | **APEX** | **4753** | **2923** | **124** | **0** | **4784.00** | **60.9 %** |
| 7 | DUCKY | 3689 | 4111 | 0 | 0 | 3689.00 | 47.3 % |
| 8 | HUNTER | 3045 | 3997 | 758 | 0 | 3234.50 | 39.0 % |
| 9 | BUSTER | 2814 | 4973 | 13 | 0 | 2817.25 | 36.1 % |
| 10 | WANDER | 2815 | 4982 | 3 | 0 | 2815.75 | 36.1 % |
| 11 | STRIKER | 1875 | 4913 | 995 | 17 | 2128.00 | 24.0 % |
| 12 | VIPER | 1205 | 6593 | 2 | 0 | 1205.50 | 15.4 % |
| 13 | DINKY | 1184 | 6615 | 1 | 0 | 1184.25 | 15.2 % |
| 14 | SCOUT | 387 | 6398 | 1015 | 0 | 640.75 | 5.0 % |

APEX is sixth on every map: 62.1 % on AUSTIN, 59.2 % on HOUSTON and 61.5 % on
SMALL. Among the other tanks, EIDOLON moves from fourth to second (places 2–4
are within 1 point of win rate in both runs), and BUSTER and WANDER swap
places.

### APEX head to head (APEX wins – opponent wins – stalemates, 200 per map)

| Opponent | AUSTIN | HOUSTON | SMALL | Total |
|---|:-:|:-:|:-:|:-:|
| OGRE | 71–129–0 | 57–143–0 | 65–135–0 | 193–407–0 |
| EIDOLON | 20–180–0 | 23–177–0 | 11–189–0 | 54–546–0 |
| PANDA | 99–71–30 | 73–100–27 | 128–72–0 | 300–243–57 |
| MIRAGE | 83–81–36 | 56–113–31 | 112–88–0 | 251–282–67 |
| INTREPID | 43–157–0 | 49–151–0 | 48–152–0 | 140–460–0 |
| DUCKY | 134–66–0 | 129–71–0 | 145–55–0 | 408–192–0 |
| BUSTER | 175–25–0 | 181–19–0 | 194–6–0 | 550–50–0 |
| HUNTER | 193–7–0 | 173–27–0 | 88–112–0 | 454–146–0 |
| DINKY | 199–1–0 | 197–3–0 | 200–0–0 | 596–4–0 |
| VIPER | 195–5–0 | 198–2–0 | 200–0–0 | 593–7–0 |
| SCOUT | 200–0–0 | 200–0–0 | 200–0–0 | 600–0–0 |
| WANDER | 200–0–0 | 200–0–0 | 200–0–0 | 600–0–0 |
| STRIKER | 2–198–0 | 3–197–0 | 9–191–0 | 14–586–0 |

**Observations:**

* **Tanks that walk in get killed.** APEX sweeps SCOUT and WANDER, and
  nearly sweeps DINKY, VIPER and BUSTER. Those tanks walk into its line of
  fire or, for SCOUT and WANDER, run dry while APEX still has fuel. 46 % of
  APEX's wins are opponents running dry (2,174 of 4,753).
* **The lock-and-chase tanks beat it.** EIDOLON (546–54) and INTREPID
  (460–140) close in while locked, and OGRE wins 407–193.
* **STRIKER beats APEX 586–14.** STRIKER sits still and burns nothing, while
  the undamaged APEX keeps shooting into empty directions until its own
  tank is empty.
* **PANDA and MIRAGE** are close matchups with many stalemates (57 and 67).
  In the stalemates that were traced (AUSTIN), PANDA had retreated to its
  corner at (1, 1) and only scanned there. APEX, damaged and out of sight,
  only hunted with its scanner. Neither tank moved or fired for 5,120
  passes.
* **The lagged remote shows here.** As slot 1, APEX's opening LAUNCH reports
  a tank it can lock on to; as slot 0 it never does.
  * On SMALL, APEX wins 69.2 % as slot 1 and 53.9 % as slot 0. That is the
    map where the opening lock most often finds a line of sight.
  * Over all maps the figures are 63.7 % and 58.1 %.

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

* `run_rr.py MAP SEED ROUNDS OUT.jsonl` builds exactly the battles
  `run_tournament` builds: `seed + match_index`, the roster order swapped on
  odd rounds, `teams=[0, 0]` and no HQ.
* The three default file names `austin.jsonl`, `houston.jsonl` and
  `small.jsonl` are what `agg.py` and `slots.py` look for. `agg.py` takes a
  comma-separated tank list and `MAP=file.jsonl` pairs to override both.
* The `TANKS` environment variable (comma-separated) gives `run_rr.py` the
  14-tank field of §8, which the other scripts then need as `agg.py`'s first
  argument.
* `check_timeouts.py` and `rerun_timeouts.py` import `run_rr` for its roster
  and its worker set-up, so they need it beside them. Both read
  `austin.jsonl` and `houston.jsonl` only, which is where all 16 timeouts
  are (§3).
* `NPROC` sets `run_rr.py`'s worker count; the runtimes in §1 and §8 are from
  16 workers.

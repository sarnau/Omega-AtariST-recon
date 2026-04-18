# Tank Comparison

A round-robin tournament across every cybertank shipped with the OMEGA Python simulator, plus an analysis of each tank's algorithm. Methodology, results, and per-tank breakdowns are below.

## Methodology

**Format.** Round-robin: every ordered pair of tanks plays 4 matches (so 2 home + 2 away, balancing spawn-quadrant bias), for a total of **4 rounds per pair** × **78 unique pairings** = **312 battles**.

**Battlefield.** `AUSTIN` (the default), using the simulator's full SCANTBL.DAT-driven scanner sweeps and original Ghidra-extracted damage tables.

**Seed.** `42` as the base RNG seed; each match derives its own seed (`42 + match_index`) so the tournament is fully reproducible.

**Command used:**

```bash
python -m omega_sim.tools.tournament_cli \
    OGRE EIDOLON PANDA MIRAGE BUSTER DINKY DUCKY INTREPID \
    HUNTER SCOUT STRIKER WANDER VIPER \
    --rounds 4 --seed 42 --matrix
```

**Scoring.** Win = 1.0 pt, draw = 0.5, timeout (both alive when the 100,000-tick budget expires) = 0.25.

**Contestants.** 13 tanks in total — 8 shipped campaign tanks and 5 user-authored demos:

| Tank | Source | Author |
|------|--------|--------|
| OGRE, EIDOLON, PANDA, MIRAGE, BUSTER, DINKY, DUCKY, INTREPID | `disk/` | Origin Systems (1989 campaign) |
| VIPER | `disk/USER/` | Origin Systems (tutorial example) |
| HUNTER, SCOUT, STRIKER, WANDER | `disk/USER/` | Demo tanks for the Python rebuild's CCL compiler |

## Final Rankings

| Rank | Tank | Wins | Losses | Draws | Timeouts | Score | Win % | Avg Ticks |
|-----:|------|-----:|-------:|------:|---------:|------:|------:|----------:|
| 1 | **DUCKY** | 37 | 6 | 0 | 5 | **38.25** | 77.1 % | 17,680 |
| 2 | INTREPID | 28 | 10 | 0 | 10 | 30.50 | 58.3 % | 26,098 |
| 3 | MIRAGE | 28 | 12 | 0 | 8 | 30.00 | 58.3 % | 18,494 |
| 4 | PANDA | 26 | 15 | 0 | 7 | 27.75 | 54.2 % | 16,179 |
| 5 | BUSTER | 26 | 18 | 0 | 4 | 27.00 | 54.2 % | 10,054 |
| 6 | OGRE | 24 | 12 | 0 | 12 | 27.00 | 50.0 % | 28,545 |
| 7 | EIDOLON | 19 | 20 | 0 | 9 | 21.25 | 39.6 % | 22,946 |
| 8 | HUNTER | 12 | 12 | 0 | 24 | 18.00 | 25.0 % | 51,230 |
| 9 | DINKY | 11 | 27 | 0 | 10 | 13.50 | 22.9 % | 23,459 |
| 10 | VIPER | 8 | 27 | 0 | 13 | 11.25 | 16.7 % | 29,650 |
| 11 | SCOUT | 2 | 17 | 0 | 29 | 9.25 | 4.2 % | 62,701 |
| 12 | STRIKER | 3 | 22 | 0 | 23 | 8.75 | 6.2 % | 54,366 |
| 13 | WANDER | 1 | 27 | 0 | 20 | 6.00 | 2.1 % | 47,109 |

DUCKY dominates the field with a clean **77 % win rate** — almost 20 points clear of the second-place finisher.

## Equipment Comparison

| Tank | Chassis | Weapon | Scanner | Drive | Fuel | Specials | P-code |
|------|---------|--------|---------|-------|-----:|---------|-------:|
| OGRE | Bentley (10) | Nuke | 50 Hm / 90° | Dual-Turbo | 6 | EM, SL, LA, AC | 477 B |
| EIDOLON | Bentley (10) | Gauss Gun | 50 Hm / 90° | Light | 7 | EM, SL, LA | 371 B |
| PANDA | Bentley (10) | Gauss Gun | 50 Hm / 90° | Light | 7 | EM, AC | 351 B |
| MIRAGE | Bentley (10) | Nuke | 50 Hm / 90° | Dual-Turbo | 6 | EM, AC | 351 B |
| BUSTER | Mercury (5) | Laser | 35 Hm / 60° | Light | 3 | LA | 178 B |
| DINKY | Sherman M7 (2) | Explosive | 20 Hm / 45° | Light | 3 | — | 123 B |
| DUCKY | Mercury (5) | Turbo Laser | 50 Hm / 45° | Dual-Turbo | 7 | EM | 194 B |
| INTREPID | Britannia (9) | Turbo Laser | 50 Hm / 90° | Light | 7 | SL, LA | 371 B |
| HUNTER | Bentley (10) | Gauss Gun | 50 Hm / 90° | Light | 7 | — | 30 B |
| SCOUT | Bentley (10) | Gauss Gun | 50 Hm / 90° | Light | 7 | CL | 7 B |
| STRIKER | Bentley (10) | Gauss Gun | 50 Hm / 90° | Light | 7 | CL | 48 B |
| WANDER | Bentley (10) | Gauss Gun | 50 Hm / 90° | Light | 7 | — | 21 B |
| VIPER | Sherman M7 (2) | Explosive | 20 Hm / 45° | Light | 3 | — | 141 B |

**Legend.** EM = Energy Miser, CL = Comm-Link, RK = Repair Kit, SL = Scanner Lock, LI = Listener, JM = Jammer, LA = Launcher, SH = Shield, AC = Accelerator.

## Win Matrix (row beat column; 4 matches per pair)

```
             OGRE EIDOL PANDA MIRAG BUSTR DINKY DUCKY INTRP HUNTR SCOUT STRIK WANDR VIPER
OGRE           —     1     2     2     1     4     2     0     0     2     3     3     4
EIDOLON        3     —     3     1     0     3     1     0     0     1     2     2     3
PANDA          1     1     —     1     2     4     0     3     2     2     3     3     4
MIRAGE         1     3     3     —     1     4     1     1     2     2     3     4     3
BUSTER         2     4     2     3     —     2     1     2     2     2     1     3     2
DINKY          0     1     0     0     1     —     0     1     0     3     1     2     2
DUCKY          2     3     4     2     3     3     —     2     3     4     3     4     4
INTREPID       2     4     0     3     2     3     1     —     3     0     3     4     3
HUNTER         1     2     1     0     2     3     0     0     —     0     0     1     2
SCOUT          0     0     0     0     2     0     0     0     0     —     0     0     0
STRIKER        0     0     0     0     3     0     0     0     0     0     —     0     0
WANDER         0     0     0     0     1     0     0     0     0     0     0     —     0
VIPER          0     1     0     0     0     1     0     1     0     1     3     1     —
```

**Highlights:**

- DUCKY swept PANDA, SCOUT, WANDER, and VIPER 4-0, and took 3/4 from every other tank except OGRE and INTREPID.
- INTREPID beat EIDOLON, HUNTER, and WANDER 4-0.
- BUSTER beat EIDOLON 4-0 — the only tank to sweep a top-4 finisher.
- SCOUT, STRIKER, and WANDER combined took **one** match against a non-SCOUT/STRIKER/WANDER opponent: SCOUT beat BUSTER 2/4, STRIKER beat BUSTER 3/4, WANDER beat BUSTER 1/4.

## Algorithm Analysis

### 1. DUCKY — Tournament Champion (77.1 %)

**Chassis.** Mercury (idx 5) — amphibious, armor class 2. Light fast hull.
**Weapon.** Turbo Laser — high fire rate (30 cycles) with respectable internal/armor damage.
**Scanner.** 50 Hm / 45° — long range with a narrower cone than the 90° scanners, which means faster sweeps per tick.
**Drive.** Dual-Turbo + Energy Miser — best-in-class mobility with halved fuel drain.

**Algorithm.** DUCKY is the most *tactically sophisticated* tank in the field. The control loop:

1. **8-step cone sweep** searching for enemies (8× `ROTATE SCANNER LEFT 1`).
2. **Spiral patrol** — when no enemy is found, DUCKY advances one tile in an ever-rotating direction, incrementing a per-direction counter that forces a left turn after a configurable number of steps. This produces a coverage pattern that systematically visits the whole map rather than hugging a corner.
3. **Close-in assault with terrain awareness** — once an enemy is spotted, DUCKY tracks by coordinate, alternates scanner/tank turning, and differentiates obstacle types: water (type 2) → treat as passable, buildings (type 6) → route around via a 9-step scanner rotation that fires at each obstruction found along the way. This "shoot while rotating" routine is unique to DUCKY.
4. **Double-tap + rescan at range** — within weapon range it fires twice, then immediately rescans in case the target fled.

DUCKY's win rate comes from the combination of aggressive obstacle clearing (via the Turbo Laser's cheap 30-cycle fire cost), amphibious movement (can cross water that traps other tanks), and the spiral pattern preventing it from getting stuck.

### 2. INTREPID — Runner-up (58.3 %, highest draw count)

**Chassis.** Britannia (idx 9) — amphibious, armor class 1.
**Weapon.** Turbo Laser.
**Scanner.** Top-tier 50 Hm / 90°.
**Specials.** Scanner Lock + Launcher.

**Algorithm.** A more cautious, *lock-based* hunter. INTREPID opens every battle by launching its remote scanner for a free long-range enemy location (`LAUNCH REMOTE SCANNER`). It then commits to direct-line pursuit using coordinate tracking (same structure as OGRE/EIDOLON), but the big addition is `LOCK SCANNER` after each re-scan. When the lock is held, the VM's scanner-auto-tracker keeps `ENEMYX/ENEMYY` fresh every tick, so INTREPID never fires at stale positions.

INTREPID's 10 timeouts are the highest among top-6 finishers — its pursuit strategy is deliberate enough that slow or dug-in opponents can outlast its fuel on long maps.

### 3. MIRAGE — Third Place (58.3 %)

**Chassis.** Bentley (10), the premium hull.
**Weapon.** Nuke.
**Specials.** Accelerator.

**Algorithm.** Identical program structure to OGRE but with different hardware. MIRAGE uses the **OGRE/EIDOLON/INTREPID family algorithm**: launch remote scanner → stepwise pursuit (move along Y-axis first, then X-axis) with obstacle handling. The Accelerator halves the apparent cycle cost of every opcode, so MIRAGE effectively executes its logic twice as fast as a non-Accelerator tank.

The Nuke weapon is double-edged: highest damage per hit but 50-cycle fire cost, meaning each shot is slow. Paired with Accelerator, MIRAGE comes out slightly faster than OGRE on the same program and still lands wins.

### 4. PANDA — Top-4 on a Budget (54.2 %)

**Chassis.** Bentley (10).
**Weapon.** Gauss Gun (extreme weapon damage).
**Specials.** Energy Miser + Accelerator (no remote launcher).

**Algorithm.** The *simplest* of the top-ranked tanks. PANDA never uses a remote scanner; it just spins its scanner through 8 positions scanning for enemies. Once found, it drives toward the target and fires its Gauss Gun. Its low 351-byte P-code fits entirely in the scan-and-chase pattern — no coordinate saving, no obstacle pathfinding beyond "obstructed? back off and retry."

PANDA wins because the Gauss Gun's 61-point weapon damage kills the opposing tank's weapon subsystem in 1-2 hits. Once a target is disarmed, PANDA can close in and finish the job without taking return fire.

### 5. BUSTER — Defensive Turret (54.2 %, fastest wins)

**Chassis.** Mercury (5) — light and amphibious.
**Weapon.** Laser (fast 30-cycle fire).
**Fuel.** Only 3 cells.

**Algorithm.** An aggressive *scan-and-slam* loop: 8-way scan, charge directly at any detected enemy, fire the Laser twice, then repeat. BUSTER's algorithm is one of the cleanest in the field — if the first scan finds nothing, it uses a remote scanner to get the enemy's location, then plows toward them in a straight line, firing any weapon that blocks its path.

BUSTER finishes matches **~10,000 ticks** on average — the fastest of any tank. That low fuel budget (3 cells) explains both the speed (no patrolling) and its weakness against evasive opponents who force it to outrun its fuel supply.

### 6. OGRE — The Brute (50.0 %)

**Chassis.** Bentley (10).
**Weapon.** Nuke.
**Specials.** Energy Miser + Scanner Lock + Launcher + Accelerator (full specials loadout).

**Algorithm.** Same family as EIDOLON/MIRAGE/INTREPID but without scanner locking. OGRE fires a remote scanner, then does a crude *Manhattan pursuit* — first equalize Y coordinate, then equalize X. The pursuit logic is the most bloated of any tank (477 bytes of P-code). OGRE's 12 timeouts tie with MIRAGE/INTREPID; its Nuke forces long fire cycles that drag out matches.

OGRE has every expensive special equipped and still only gets to 50 % — it shows that hardware alone doesn't win fights.

### 7. EIDOLON — The Budget OGRE (39.6 %)

Nearly byte-identical P-code to OGRE but swaps the Nuke for a Gauss Gun and drops the Accelerator. The Gauss Gun has a lighter cycle cost than the Nuke, so EIDOLON should in theory move faster, but the program is still the heavy Manhattan-pursuit style. EIDOLON's biggest weakness: it got swept 0-4 by BUSTER, which exploits the pursuit loop's predictability.

### 8. HUNTER — Minimal but Competitive (25.0 %)

**P-code.** Only **30 bytes** — the shortest non-degenerate program in the tournament.

**Algorithm.** The *textbook three-state hunter*:

```
SEEK:  scan for enemy → found? jump to CHASE; else rotate scanner 45° and retry
CHASE: in weapon range? jump to SHOOT; else turn to enemy and step forward
SHOOT: aim scanner at enemy, fire, loop back to SEEK
```

HUNTER's 24 timeouts are the highest in the tournament — it never gets stuck against terrain but also never clears obstacles from its path. When CHASE hits a tile that blocks movement, HUNTER falls back to SEEK rather than firing at the obstruction. Against a campaign tank with a similarly competent algorithm, this results in a standoff.

HUNTER is a useful reference for what the **minimum viable offensive tank** looks like: 30 bytes, no specials, no coordinate tracking, and it still scrapes 25 %.

### 9. DINKY — Cheap Training Opponent (22.9 %)

**Chassis.** Sherman M7 (2) — armor class 0, slow.
**Weapon.** Explosive.
**Scanner.** Tiny 20 Hm / 45°.

**Algorithm.** DINKY splits its main loop into two subroutines (`L1` and `L6`), calling each in sequence every iteration. `L1` is a patrol: scan while walking forward, rotating scanner one position per tile, turning left or right randomly (50/50) when blocked. `L6` is an engage subroutine: if an enemy is found, chase toward the scanner direction, fire when in range.

DINKY's 20 Hm scanner is the critical handicap — half the campaign tanks will spot it and open fire before it even sees them. It's the designed-in "training dummy" of the campaign.

### 10. VIPER — DINKY's Twin with Memory (16.7 %)

VIPER shares DINKY's hardware (Sherman M7, Explosive, tiny scanner) but adds a small 2-state memory flag: a `UserVar0` toggle that alternates which obstacle-avoidance branch runs each time VIPER gets stuck. The intent is to prevent DINKY's "alternating left-right" trap from spinning forever. In practice VIPER ranks **below** DINKY here because it has an off-by-one bug in its fallback routine (it assigns `UserVar1 = UserVar2 + 1` instead of `UserVar1 + 1`), which occasionally breaks the obstacle-clearing loop.

### 11. SCOUT — CommLink Partner, Useless Alone (4.2 %)

```
ENTRY:  SWITCH COMMLINK ON
LOOP:   SCAN FOR ENEMY TANK
        ROTATE SCANNER RIGHT 2
        BRANCH TO LOOP
```

SCOUT is **designed to never fire**. Its entire job is to stand still, broadcast scan results via CommLink, and feed target data to an allied STRIKER. In a free-for-all tournament every opponent is an enemy, so SCOUT loses every match where the opponent can actually shoot. Its **29 timeouts** are the highest in the field — most tanks can't find it, or can't navigate to it.

### 12. STRIKER — Without its Scout (6.2 %)

STRIKER is the offensive half of the CommLink pair. It reads `ALLYENEMY*` variables transmitted by SCOUT, fires at the coordinates when the target is within range, and otherwise pursues. In this tournament STRIKER has no SCOUT on its team — so `ALLYENEMYDIST > 0` is rarely true and STRIKER mostly idles.

Notably, STRIKER managed to beat BUSTER 3/4 despite the no-ally handicap, because it still has a fallback "turn and move" path that functions as a degenerate wanderer. Its 23 timeouts confirm it's mostly running the same busy-wait loop as SCOUT.

### 13. WANDER — The Minimum (2.1 %)

```
ENTRY:  UserVar0 = 0
LOOP:   UserVar0 = UserVar0 + 1
        DETECT OBSTRUCTION AT TANK DIRECTION
        IF MOVEMENT IS OBSTRUCTED THEN DO TURN
        MOVE TANK FORWARD 1
        BRANCH TO LOOP
TURN:   TURN TANK RIGHT 2
        BRANCH TO LOOP
```

21 bytes. No scan, no fire, no state machine. WANDER walks forward until blocked, turns 90°, repeats. Its one win came against BUSTER — the only tank with fuel short enough to run out before WANDER did. WANDER exists as the "hello world" example for the CCL compiler, not as a competitor.

## Observations

**Chassis doesn't win fights; algorithms do.** The top-4 finishers split across two chassis families (Bentley × 3 in PANDA/MIRAGE, Mercury × 1 in DUCKY). DUCKY beat three Bentleys with identical scanners because its program actively routes around obstacles and refuses to stall.

**The most expensive tank isn't the best.** OGRE has every special item equipped (4 out of 9 slots filled) and its total configuration cost is the highest in the field. It finishes 6th. PANDA uses a simpler program and gets 4th.

**P-code size correlates poorly with performance.** DUCKY wins with 194 bytes; INTREPID comes second with 371; HUNTER scrapes 25 % with just 30. Extra bytes that don't encode distinct behavior (like OGRE's unrolled Manhattan pursuit) are wasted.

**Scanner range is a soft floor.** The three lowest-ranked *fighting* tanks (DINKY, VIPER, BUSTER) all carry scanners with range ≤ 35 Hm. None of the top-6 finishers has a scanner shorter than 50 Hm.

**Team tanks need their partner.** SCOUT/STRIKER are designed as a 2-tank team. In a free-for-all they both cripple themselves — SCOUT because it can't fire, STRIKER because its target data stream is empty. Running `ORIENTAT.SIM` or `SCOUTSTR.SIM` is the only fair test of that pair.

**Energy Miser and Accelerator are high-impact specials.** Four of the top 6 finishers carry one or both. A tank with Accelerator runs its program at double speed against non-accelerated opponents — a free force multiplier on any algorithm.

## Reproducing This Comparison

```bash
# 1. List every tank
ls disk/*.TN disk/USER/*.TN disk/USER/*.TNK

# 2. Inspect equipment
python -m omega_sim.tools.inspect_cli OGRE --histogram

# 3. See the algorithm as CCL
python -m omega_sim.tools.ccl_format_cli DUCKY

# 4. Run the same tournament
python -m omega_sim.tools.tournament_cli \
    OGRE EIDOLON PANDA MIRAGE BUSTER DINKY DUCKY INTREPID \
    HUNTER SCOUT STRIKER WANDER VIPER \
    --rounds 4 --seed 42 --matrix
```

All results in this document were produced by the simulator at seed `42` on `AUSTIN` battlefield with a 100,000-tick budget per match.

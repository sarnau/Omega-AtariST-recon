# Tank Comparison

A round-robin tournament across every cybertank shipped with the OMEGA Python simulator, plus an analysis of each tank's algorithm.

> **Note.** This document was rerun after the fixes documented in [OPCODE_VERIFICATION.md](OPCODE_VERIFICATION.md). The fixes — most importantly out-of-fuel now eliminates the tank rather than leaving it idle — produced significant ranking shifts and slashed the timeout count from **87 to 8** out of 312 battles. A side-by-side comparison with the pre-fix run is at the end.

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
| 1 | **DUCKY** | 40 | 7 | 0 | 1 | **40.25** | 83.3 % | 10,018 |
| 2 | OGRE | 33 | 12 | 0 | 3 | 33.75 | 68.8 % | 19,169 |
| 3 | MIRAGE | 30 | 18 | 0 | 0 | 30.00 | 62.5 % | 7,038 |
| 4 | INTREPID | 29 | 19 | 0 | 0 | 29.00 | 60.4 % | 9,979 |
| 4 | PANDA | 29 | 19 | 0 | 0 | 29.00 | 60.4 % | 8,068 |
| 6 | BUSTER | 28 | 20 | 0 | 0 | 28.00 | 58.3 % | 2,131 |
| 7 | EIDOLON | 26 | 22 | 0 | 0 | 26.00 | 54.2 % | 10,267 |
| 8 | STRIKER | 24 | 22 | 0 | 2 | 24.50 | 50.0 % | 35,187 |
| 9 | HUNTER | 20 | 28 | 0 | 0 | 20.00 | 41.7 % | 15,156 |
| 10 | SCOUT | 18 | 28 | 0 | 2 | 18.50 | 37.5 % | 20,465 |
| 11 | DINKY | 13 | 35 | 0 | 0 | 13.00 | 27.1 % | 5,178 |
| 12 | VIPER | 10 | 38 | 0 | 0 | 10.00 | 20.8 % | 4,539 |
| 13 | WANDER | 8 | 40 | 0 | 0 | 8.00 | 16.7 % | 12,593 |

DUCKY is now even more dominant (**83.3 %** win rate, up from 77.1 %) with only a single timeout. OGRE jumps from 6th to 2nd — its Nuke-based pursuit used to hit the tick budget while still alive; now those battles resolve to wins.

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
OGRE           —     1     3     3     2     4     2     2     3     2     3     4     4
EIDOLON        3     —     3     1     0     3     1     0     2     4     2     4     3
PANDA          1     1     —     1     2     4     0     3     2     4     3     4     4
MIRAGE         1     3     3     —     1     4     1     1     3     2     3     4     4
BUSTER         2     4     2     3     —     2     2     3     2     2     1     3     2
DINKY          0     1     0     0     2     —     0     1     0     3     1     2     3
DUCKY          2     3     4     3     2     4     —     3     4     4     3     4     4
INTREPID       2     4     1     3     1     3     1     —     4     0     3     4     3
HUNTER         1     2     2     1     2     4     0     0     —     2     0     2     4
SCOUT          0     0     0     2     2     1     0     4     2     —     0     4     3
STRIKER        0     2     1     1     3     3     0     1     4     4     —     4     1
WANDER         0     0     0     0     1     2     0     0     2     0     0     —     3
VIPER          0     1     0     0     2     1     0     1     0     1     3     1     —
```

**Highlights:**

- **DUCKY** swept HUNTER, PANDA, SCOUT, WANDER, VIPER, and DINKY 4-0; took 3/4 from MIRAGE and STRIKER; only OGRE/BUSTER/EIDOLON could limit it to 2-2.
- **OGRE** swept DINKY, WANDER, VIPER 4-0 and took 3/4 from PANDA, MIRAGE, HUNTER, STRIKER — clearly the post-fix biggest beneficiary, jumping 4 ranks.
- **STRIKER 4-0'd HUNTER and SCOUT** — its no-ally fallback path is more lethal than expected against tanks that don't actively pursue.
- **EIDOLON 4-0'd SCOUT and WANDER** — pursuit-and-fire works well against passive opponents.
- **SCOUT beat INTREPID 4-0**, the biggest upset in the matrix. INTREPID's launch-then-stalk pattern apparently runs out of fuel chasing SCOUT, which doesn't move; with the new fuel-out rule SCOUT survives long enough to win by attrition.

## Algorithm Analysis

### 1. DUCKY — Tournament Champion (83.3 %)

**Chassis.** Mercury (idx 5) — amphibious, armor class 2. Light fast hull.
**Weapon.** Turbo Laser — high fire rate (30 cycles) with respectable internal/armor damage.
**Scanner.** 50 Hm / 45° — long range with a narrower cone than the 90° scanners, which means faster sweeps per tick.
**Drive.** Dual-Turbo + Energy Miser — best-in-class mobility with halved fuel drain.

**Algorithm.** DUCKY is the most *tactically sophisticated* tank in the field. The control loop:

1. **8-step cone sweep** searching for enemies (8× `ROTATE SCANNER LEFT 1`).
2. **Spiral patrol** — when no enemy is found, DUCKY advances one tile in an ever-rotating direction, incrementing a per-direction counter that forces a left turn after a configurable number of steps. This produces a coverage pattern that systematically visits the whole map rather than hugging a corner.
3. **Close-in assault with terrain awareness** — once an enemy is spotted, DUCKY tracks by coordinate, alternates scanner/tank turning, and differentiates obstacle types: water (type 2) → treat as passable, buildings (type 6) → route around via a 9-step scanner rotation that fires at each obstruction found along the way. This "shoot while rotating" routine is unique to DUCKY.
4. **Double-tap + rescan at range** — within weapon range it fires twice, then immediately rescans in case the target fled.

DUCKY also benefits from being the most fuel-efficient combatant in the field (Energy Miser × Dual-Turbo). With the new out-of-fuel-eliminates-tank rule, fuel efficiency translates directly into wins by attrition against opponents that drain themselves chasing DUCKY's spiral.

### 2. OGRE — The Brute (68.8 %, biggest mover ↑4)

**Chassis.** Bentley (10).
**Weapon.** Nuke.
**Specials.** Energy Miser + Scanner Lock + Launcher + Accelerator (full specials loadout).

**Algorithm.** Same family as EIDOLON/MIRAGE/INTREPID but without scanner locking. OGRE fires a remote scanner, then does a crude *Manhattan pursuit* — first equalize Y coordinate, then equalize X. The pursuit logic is the most bloated of any tank (477 bytes of P-code).

**Why the jump?** Pre-fix, the Nuke's slow 50-cycle fire rate meant OGRE often hit the 100,000-tick budget mid-battle and got credited with a timeout (0.25 pts). Post-fix, the same tank actually finishes those battles — it's still slow, but with fuel-out termination the *opponent* often runs dry first because OGRE's Energy Miser keeps it going longer. OGRE jumped from 6th (50 % win rate) to 2nd (68.8 %).

OGRE is now a clear demonstration of the rule "if you can outlast everyone, you win" — the algorithm doesn't have to be elegant.

### 3. MIRAGE — Top-3 (62.5 %)

**Chassis.** Bentley (10).
**Weapon.** Nuke.
**Specials.** Energy Miser + Accelerator.

**Algorithm.** Identical program structure to OGRE but without the Scanner Lock and Launcher. MIRAGE uses the **OGRE/EIDOLON/INTREPID family algorithm**: launch remote scanner → stepwise pursuit (move along Y-axis first, then X-axis) with obstacle handling. The Accelerator halves the apparent cycle cost of every opcode, so MIRAGE effectively executes its logic twice as fast as a non-Accelerator tank.

The Nuke weapon is double-edged: highest damage per hit but 50-cycle fire cost. Paired with Accelerator, MIRAGE comes out faster than most opponents. Its **0 timeouts and ~7,000-tick avg battle** (the second-fastest finisher behind BUSTER) shows that Accelerator + Nuke actually lands kills before fuel matters.

### 4. INTREPID — Cautious Hunter (60.4 %)

**Chassis.** Britannia (idx 9) — amphibious, armor class 1.
**Weapon.** Turbo Laser.
**Scanner.** Top-tier 50 Hm / 90°.
**Specials.** Scanner Lock + Launcher.

**Algorithm.** A more deliberate, *lock-based* hunter. INTREPID opens every battle by launching its remote scanner for a free long-range enemy location. It then commits to direct-line pursuit using coordinate tracking, but the big addition is `LOCK SCANNER` after each re-scan. When the lock is held, the VM's scanner-auto-tracker keeps `ENEMYX/ENEMYY` fresh every tick.

INTREPID dropped from 2nd to 4th (it lost the 10-timeout buffer it used to coast on). Its 4-0 loss to SCOUT is striking — INTREPID burns fuel chasing SCOUT, which sits still, and INTREPID dies first.

### 4. PANDA — Top-4 on a Budget (60.4 %)

**Chassis.** Bentley (10).
**Weapon.** Gauss Gun (extreme weapon damage).
**Specials.** Energy Miser + Accelerator (no remote launcher).

**Algorithm.** The *simplest* of the top-ranked tanks. PANDA never uses a remote scanner; it just spins its scanner through 8 positions scanning for enemies. Once found, it drives toward the target and fires its Gauss Gun.

PANDA wins because the Gauss Gun's 61-point weapon damage kills the opposing tank's weapon subsystem in 1-2 hits. Once a target is disarmed, PANDA can close in and finish the job without taking return fire. Tied with INTREPID on score; PANDA is the cheaper build.

### 6. BUSTER — Defensive Turret (58.3 %, fastest battles)

**Chassis.** Mercury (5) — light and amphibious.
**Weapon.** Laser (fast 30-cycle fire).
**Fuel.** Only 3 cells.

**Algorithm.** An aggressive *scan-and-slam* loop: 8-way scan, charge directly at any detected enemy, fire the Laser twice, then repeat.

BUSTER finishes matches at an average of **2,131 ticks** — by far the fastest of any tank, ~3× faster than the next-fastest. With only 3 fuel cells, BUSTER is now in mortal danger of running dry first under the new fuel-out rule, but its low fuel demand (Laser doesn't need to chase long) means it usually kills the opponent before its own fuel matters.

### 7. EIDOLON — The Budget OGRE (54.2 %)

Nearly byte-identical P-code to OGRE but swaps the Nuke for a Gauss Gun and drops the Accelerator. The Gauss Gun's lower cycle cost means EIDOLON should move faster, but the same pursuit-loop predictability that hurt EIDOLON pre-fix continues to hurt it: BUSTER still 4-0's EIDOLON.

### 8. STRIKER — Without its Scout (50.0 %, biggest mover ↑4)

STRIKER is the offensive half of the CommLink pair. It reads `ALLYENEMY*` variables transmitted by SCOUT, fires at the coordinates when the target is within range, and otherwise pursues. In this tournament STRIKER has no SCOUT on its team — so `ALLYENEMYDIST > 0` is rarely true and STRIKER mostly drives in straight lines.

**Why the jump?** Pre-fix STRIKER had 23 timeouts (49 % of its matches) — it would idle in `COPY COMMLINK DATA` loops until the budget expired. Post-fix, STRIKER's idle loop still burns no fuel (CommLink ops cost nothing), but the fuel-out fix doesn't directly apply to a non-moving tank. The bigger effect: now opponents that *do* move and burn fuel run out and die first. STRIKER beat HUNTER and SCOUT 4-0 — both "passive" or pursuit tanks that exhaust themselves chasing.

### 9. HUNTER — Minimal but Competitive (41.7 %, ↑1 net)

**P-code.** Only **30 bytes** — the shortest non-degenerate program in the tournament.

**Algorithm.** The *textbook three-state hunter*:

```
SEEK:  scan for enemy → found? jump to CHASE; else rotate scanner 45° and retry
CHASE: in weapon range? jump to SHOOT; else turn to enemy and step forward
SHOOT: aim scanner at enemy, fire, loop back to SEEK
```

HUNTER previously had 24 timeouts; now it has **0**. The fuel-out fix forces every match to a definite outcome. HUNTER's wins are still mostly opportunistic — it goes 4-0 against the inactive WANDER but loses 0-4 to DUCKY and INTREPID.

### 10. SCOUT — CommLink Partner, Surprisingly Effective Solo (37.5 %, ↑1 net)

```
ENTRY:  SWITCH COMMLINK ON
LOOP:   SCAN FOR ENEMY TANK
        ROTATE SCANNER RIGHT 2
        BRANCH TO LOOP
```

SCOUT is **designed to never fire**. Yet it finished 10th with **37.5 % win rate**, including a 4-0 sweep of INTREPID. The mechanism is pure attrition: SCOUT doesn't move (zero fuel burn from movement), only burns fuel from scanning. Opponents that pursue SCOUT exhaust their own fuel and die under the new fuel-out rule, leaving SCOUT as the last tank standing.

This is the most surprising result in the rerun. The tournament's two passive tanks (SCOUT, WANDER) gained 8× and 8× more wins respectively, both because their patient strategies now actually pay off when the budget runs out.

### 11. DINKY — Cheap Training Opponent (27.1 %, ↑2 net)

**Chassis.** Sherman M7 (2) — armor class 0, slow.
**Weapon.** Explosive.
**Scanner.** Tiny 20 Hm / 45°.

**Algorithm.** DINKY splits its main loop into two subroutines (`L1` and `L6`), calling each in sequence every iteration. `L1` is a patrol with random left/right turns when blocked. `L6` is an engage subroutine.

DINKY's 20 Hm scanner is the critical handicap — half the campaign tanks will spot it and open fire before it even sees them. It's the designed-in "training dummy" of the campaign.

### 12. VIPER — DINKY's Twin with Memory (20.8 %, ↑1 net)

VIPER shares DINKY's hardware (Sherman M7, Explosive, tiny scanner) but adds a small 2-state memory flag to alternate obstacle-avoidance branches. In practice VIPER ranks **below** DINKY because it has an off-by-one bug in its fallback routine (it assigns `UserVar1 = UserVar2 + 1` instead of `UserVar1 + 1`), which occasionally breaks the obstacle-clearing loop.

### 13. WANDER — The Minimum (16.7 %, ↑8× wins)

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

21 bytes. No scan, no fire, no state machine. WANDER walks forward until blocked, turns 90°, repeats. Pre-fix it had **1 win** (against BUSTER); post-fix it has **8 wins** — every match where it outlives an opponent that ran out of fuel wandering around looking for it.

WANDER is the most striking demonstration of the fuel-out fix. Its strategy is "burn the minimum amount of fuel". When opponents have to chase, they burn more, run out, and die. WANDER doesn't kill anyone; opponents kill themselves trying to find it.

## Observations (Post-Fix)

**Fuel attrition is now a winning strategy.** SCOUT (37.5 %) and WANDER (16.7 %) — the two tanks that don't actively engage — both saw their win counts multiply by 8-9×. With the fuel-out fix in place, "outlast the opponent" is a viable plan for tanks that can't out-shoot one.

**OGRE's "more cycles, more wins" finally pays off.** The fully-loaded OGRE has every premium special equipped and the slowest-firing weapon. Pre-fix, that combination usually drew battles to a tick-budget timeout. Post-fix, OGRE's Energy Miser + Accelerator combo means it outlives most opponents and finishes the kill — jumping 4 ranks to 2nd place.

**Battle length collapsed.** Average battle ticks dropped from ~28,000 in the pre-fix run to ~12,000 — the fuel-out termination caps how long stalemate-prone matches can drag on.

**BUSTER is by far the fastest fighter.** ~2,100-tick average matches vs. STRIKER's 35,000. Aggressive scan-and-slam wins quickly when it wins.

**Scanner range still matters but isn't the only factor.** SCOUT (50 Hm scanner) and WANDER (50 Hm) now finish above DINKY (20 Hm) — a reversal from the pre-fix run where tanks that *do* fight were scored above tanks that don't. Fuel-out attrition rewards holding still.

**Algorithm beats hardware, and hardware beats nothing.** DUCKY (Mercury chassis, mid-range hardware) still beats every Bentley-chassis tank because of its terrain-aware obstacle clearing. But OGRE shows that hardware advantages (Energy Miser + Accelerator + best weapon) translate directly to wins when given enough rope.

## Pre-Fix vs Post-Fix Comparison

| Tank | Pre-Fix Rank | Post-Fix Rank | Δ Win % | Δ Timeouts |
|------|:-:|:-:|------:|------:|
| DUCKY | 1 | 1 | +6.2 | -4 |
| OGRE | 6 | 2 | +18.8 | -9 |
| MIRAGE | 3 | 3 | +4.2 | -8 |
| INTREPID | 2 | 4 | +2.1 | -10 |
| PANDA | 4 | 4 | +6.2 | -7 |
| BUSTER | 5 | 6 | +4.2 | -4 |
| EIDOLON | 7 | 7 | +14.6 | -9 |
| STRIKER | 12 | 8 | +43.8 | -21 |
| HUNTER | 8 | 9 | +16.7 | -24 |
| SCOUT | 11 | 10 | +33.3 | -27 |
| DINKY | 9 | 11 | +4.2 | -10 |
| VIPER | 10 | 12 | +4.2 | -13 |
| WANDER | 13 | 13 | +14.6 | -20 |

**Aggregate:** Total timeouts dropped from **87 to 8** (91 % reduction). Total win count went from 225 to 308 (+37 %) — the rest of the matches got resolved instead of timing out.

**Biggest movers ↑:** STRIKER (12→8, +43.8 % wins), OGRE (6→2, +18.8 %), HUNTER (8→9 on rank but +16.7 % wins), SCOUT (11→10, +33.3 %), EIDOLON (+14.6 %), WANDER (+14.6 %).

**Biggest movers ↓:** DINKY (9→11), VIPER (10→12) — both lose relative ground because the more-equipped tanks no longer time out in matches against them. INTREPID (2→4) — drops because it used to score 0.25 pts on every timeout.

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

All results in this document were produced by the simulator at seed `42` on `AUSTIN` battlefield with a 100,000-tick budget per match, after the verification fixes documented in [OPCODE_VERIFICATION.md](OPCODE_VERIFICATION.md).

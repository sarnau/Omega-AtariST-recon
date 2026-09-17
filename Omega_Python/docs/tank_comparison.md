# OMEGA Bundled Cybertanks — Comparative Analysis

This compares the nine cybertanks that come with the game: the eight
`disk/*.TN` tanks and `disk/USER/VIPER.TNK`. It groups them by program and
ranks them.

**Sources.** The rules are those of the byte-identical C reconstruction in
`recon/omega/`, which the simulator follows:

* the equipment names and prices follow `dsgscr.c parts[]`;
* the behaviour follows the disassembly
  (`python3 -m omega_sim.tools.disasm_cli TANK`), read against the C;
* the ranking follows the tournament in `../TANK_COMPARE.md`.

An earlier version of this page was written from the Ghidra decompilation.
Its behaviour descriptions and its star ranking were wrong in several places
and have been replaced.

The nine tanks run **six distinct programs**:

* **INTREPID and EIDOLON** share one program, byte for byte.
* **PANDA and MIRAGE** share another, byte for byte.
* **OGRE** reuses EIDOLON's travel code and has its own engagement code.
* **DINKY and VIPER** are two versions of one small design.
* **BUSTER and DUCKY** each have a program of their own.

## Equipment

The names and prices come from `dsgscr.c parts[]`. The cost is what
`crdok.c` charges: the five part prices plus each special item. The program
size does not include the four zero bytes the game appends.

| Tank | Chassis | Drive | Weapon | Scanner | Fuel | Specials | Cost | Program |
|---|---|---|---|---|---|---|---:|---:|
| **DINKY** | Sherman M7 | Light | Explosive | 20 Hm - 45° | 300 units | — | $1,000 | 119 |
| **VIPER** | Sherman M7 | Light | Explosive | 20 Hm - 45° | 300 units | — | $1,000 | 137 |
| **BUSTER** | Mercury | Light | Laser | 35 Hm - 60° | 300 units | Launcher | $2,975 | 174 |
| **DUCKY** | Mercury | Dual-Turbo | Turbo Laser | 50 Hm - 45° | 700 units | Energy Miser | $3,500 | 190 |
| **INTREPID** | Britannia | Light | Turbo Laser | 50 Hm - 90° | 700 units | Scanner Lock, Launcher | $4,950 | 367 |
| **EIDOLON** | Bentley | Light | Gauss Gun | 50 Hm - 90° | 700 units | Energy Miser, Scanner Lock, Launcher | $5,850 | 367 |
| **PANDA** | Bentley | Light | Gauss Gun | 50 Hm - 90° | 700 units | Energy Miser, Accelerator | $6,575 | 347 |
| **MIRAGE** | Bentley | Dual-Turbo | Nuke | 50 Hm - 90° | 600 units | Energy Miser, Accelerator | $7,975 | 347 |
| **OGRE** | Bentley | Dual-Turbo | Nuke | 50 Hm - 90° | 600 units | Energy Miser, Scanner Lock, Launcher, Accelerator | $9,225 | 473 |

### What the parts do in battle

| Part | Effect | Source |
|---|---|---|
| **Chassis** | Every incoming hit is shifted right by `clsred[chassis − 1]` before the roll `rand(amt) + 1`. The shift is 1 for the Bentley and Britannia and 0 for the Mercury and Sherman M7. All four are amphibious (`amphib[]`). The chassis also adds to the move wait: 0 for the Bentley, 5 for the Mercury and Britannia, 10 for the Sherman. | `usefuel.c`, `tnkmove.c`, `operand.c` |
| **Drive** | The move wait is `40 + chassis cost + cpuadj[drive]`: +8 for Light, −6 for Dual-Turbo. Both drives refill the fuel clock with 159. | `tnkmove.c`, `usefuel.c` |
| **Fuel** | The fuel part × 10 is the fuel register: 30, 60 or 70 units. One unit burns every 53 `usefuel()` calls, or every 106 with the Energy Miser. A move or a shot is 2 calls; a scan, detect, turn or rotation is 1. | `batlset.c`, `usefuel.c` |
| **Weapon** | Every shot walks at most 4 squares (`dofire.c`). The wait and the damage rows for INT / ARM / TREAD / WEAP / SCAN are: Explosive 50 cycles, 15/10/10/10/10; Laser 30, 23/28/18/10/10; Turbo Laser 30, 28/40/35/15/15; Gauss Gun 40, 15/56/15/15/61; Nuke 50, 61/61/45/45/45. A tank dies when INT or ARM reaches 100. | `dofire.c`, `operand.c hitdmg[]` |
| **Scanner** | The arc part chooses the `SCANTBL.DAT` ray table. The range part (20/35/50) is the number of ray segments. An enemy tank needs a line of sight. | `batlset.c`, `doscan.c` |
| **Energy Miser** | Doubles the fuel clock, so the same fuel lasts for twice the actions. | `usefuel.c` |
| **Accelerator** | The tank also runs on the odd passes whenever its wait is 10 or less. Its zero-wait statements run twice as often. | `simexec.c` |
| **Scanner Lock** | After a scan finds a tank, LOCK keeps ENEMYX/Y/DIST and the scanner heading current on every pass, **as long as the line of sight lasts**. Losing the lock costs 5 cycles. A new scan clears the lock. | `lokscan.c`, `scnlock.c`, `doscan.c` |
| **Launcher** | 4 remote scanners. Each LAUNCH writes an enemy's square into ENEMYX/Y (with two tanks, the only enemy's), but the original's lagged search gives slot 0 of a two-tank battle ENEMYDIST 0 and "not found"; slot 1 gets the true distance. | `launscn.c` |

## The program families

In the listings below:

* "in range" means ENEMYDIST 1..4;
* DETECT looks at most 3 squares along one heading;
* OBSTRUCTED means the obstacle is in the very next square;
* obstacle types are 2 water, 3 debris, 4 trees, 5 house, 6 wall, 7 tank.

### Family A — sweep and walk (DINKY, VIPER)

```
search:
    SCAN FOR TANK; found -> return to the main loop, which calls approach
    ROTATE SCANNER LEFT 1
    DETECT ahead
    clear      -> MOVE FORWARD 1, repeat
    obstructed -> choose a side (DINKY: GET RANDOM TO 2; VIPER: flag UV0),
                  TURN 45° that way until the next square is clear, repeat
approach:
    SCAN FOR TANK; lost -> return
    in range -> FIRE AT TANK, repeat
    DETECT along the scanner heading; if obstructed:
        water -> nothing
        wall  -> probe headings from the scanner heading on until one is
                 clear or water, TURN there, MOVE 1
        other -> FIRE AT OBSTRUCTION
    ALIGN TANK (hull to scanner), MOVE FORWARD 1, repeat
```

Neither tank locks, launches or remembers where the enemy was. They fire
only when the enemy is within four squares.

**Where VIPER differs from DINKY:**

* **Obstacle turns.** VIPER toggles UV0 on every search and approach step
  and uses it instead of the random choice.
* **The wall probe.** VIPER's probe computes `UserVar1 = UserVar2 + 1` with
  UV2 never set, so after the first heading it always probes heading 1 (NE).
  When NE is blocked as well, it detects NE forever until its fuel runs out.
* **DINKY's probe** counts up correctly. DETECT masks the heading to 0..7,
  but the variable itself stops at 100, so a DINKY boxed in on every side
  ends up probing heading 4 forever.

### Family B — scan, hop and launch (BUSTER)

```
loop:
    up to 8 times: SCAN; in range -> FIRE, FIRE, restart
                   seen but out of range -> ALIGN TANK, MOVE 1
                   ROTATE SCANNER RIGHT 1
    no contact:
        if UV1 = 0: LAUNCH; remember ENEMYX/Y in UV2/UV3; UV1 = 1
        TURN TO UV2 UV3; GET DISTANCE
        <= 4 -> local search
        next square blocked:
            wall  -> turn to the first free heading from the hull on, MOVE 1
            water -> MOVE 1
            other -> FIRE AT OBSTRUCTION, MOVE 1
        otherwise MOVE FORWARD (OBSTACLEDIST - 1), or 3 if DETECT saw nothing
        restart
local search (up to 5 rounds, clears UV1):
    SCAN; found -> FIRE, FIRE (without a range check), restart
    SCAN FOR OBJECT; not a wall -> FIRE AT OBJECT
                     a wall     -> DETECT along the scanner and handle it
```

BUSTER hops up to three squares at a time between full 45° sweeps. It uses
GET DISTANCE, so the lagged remote does not mislead it.

After the fourth remote, LAUNCH does nothing. UV2/UV3 then take the zeros
that the last empty scan left in ENEMYX/Y, and BUSTER heads for the
north-west corner.

### Family C — spiral hunter (DUCKY)

```
search:
    8 x (SCAN; found -> combat; ROTATE SCANNER LEFT 1)
    turn to the first of hull .. hull+8 whose next square is clear or water
    MOVE 1; after UV1 steps (2, 3, 4, ...) TURN LEFT 1   -> expanding spiral
combat:
    in range -> fire loop
    GET DISTANCE > 15 -> return to the search (the enemy is ignored)
    up to 10 steps: TURN and ROTATE toward the remembered square
        clear or water -> MOVE 1
        wall  -> up to 9 x (ROTATE LEFT 1; FIRE along the scanner;
                 DETECT along the scanner) until clear or water,
                 then ALIGN TANK, MOVE 1
        other -> FIRE AT TANK DIRECTION, MOVE 1
        SCAN; found -> restart combat with the new position
fire loop:
    FIRE, FIRE, SCAN; lost -> search; in range -> again; else -> approach
```

DUCKY is the only tank that searches systematically, and the only one that
refuses targets more than 15 squares away (Chebyshev distance).

### Family D — lock and chase (INTREPID, EIDOLON; OGRE)

INTREPID and EIDOLON run the same 367 bytes:

```
main:
    sweep                                   (4 x SCAN + ROTATE RIGHT 2)
    no remotes left -> main                 (stand and sweep forever)
    LAUNCH
    slot 1 and in range -> face it, local search
    otherwise travel to the reported square (UV0/UV1):
        each step: sweep; GET DISTANCE <= 4 -> local search
        rows first (N/S), then columns (E/W); TURN, ALIGN SCANNER, DETECT
        water -> drive in; wall -> sidestep until the heading is clear;
        other -> FIRE AT OBSTRUCTION until the square is clear
local search (up to 6 rounds):
    SCAN (current heading); found -> LOCK -> engage
    SCAN FOR OBJECT; wall -> DETECT along the scanner, give up if clear,
                             else FIRE AT OBSTRUCTION
                     other (including the enemy tank) -> FIRE AT OBJECT
sweep, on contact:
    remember the square in UV6/UV7; LOCK; engage:
        in range -> FIRE, FIRE; repeat while locked and in range
        else     -> TURN to face, ALIGN SCANNER, DETECT, MOVE 1
                    (obstacles as above)
        lock lost -> UV0/UV1 = UV6/UV7, continue the sweep
```

**Two consequences:**

* **Slot 0 always travels.** Because of the lagged remote, a slot-0 tank
  never takes the "in range" branch after a launch.
* **The chase ends after four remotes.** Once the remotes are used up, the
  tank never moves again unless a sweep finds the enemy. That is why these
  tanks stalemate against opponents that stay out of sight.

**OGRE** has the same code up to the sweep. Only three branch targets
differ, all of them pointing at a RESUME. Its engagement is different:

```
engage (locked):
    enemy >= 7 away: measure the free squares behind the hull into UV9
                     (shoot a non-water obstacle there first)
    wait loop: in range -> FIRE, FIRE, then MOVE BACKWARD 1 while UV9 > 0
               lock lost -> continue the sweep
               enemy closer -> keep waiting
               enemy farther, or 90 unchanged checks -> advance:
                   ALIGN TANK (UV9 = 0), DETECT
                   clear or water -> MOVE 1, UV9 + 1
                   anything else (walls too) -> FIRE AT OBSTRUCTION
```

**How OGRE plays:**

* **It kites.** After each pair of shots it backs away by at most the
  squares it has advanced, plus any room it measured behind it.
* **It lets enemies come to it.** It waits while the enemy approaches.
* **It shoots walls.** It fires at a wall ahead without effect. In the
  tournament that is how OGRE and a stationary STRIKER can go on for more
  than a million ticks.

### Family E — sweep, charge, corner (PANDA, MIRAGE)

PANDA and MIRAGE run the same 347 bytes:

```
search:
    4 x (SCAN; found -> pursue; ROTATE SCANNER LEFT 2)
    INTDAMAGE >= 60 -> corner
    DETECT ahead; clear or water -> MOVE 1, repeat
    blocked: 4 more scans; TURN LEFT 1 (UV2 counts);
             after 8 turns also FIRE AT TANK DIRECTION first
pursue:
    in range -> close combat
    remember the square (UV4/UV5); TURN toward it; SCAN; in range -> close combat
    DETECT ahead:
        clear or water -> MOVE 1, 4-way sweep, turn back toward UV4/UV5
        blocked -> UV3 + 1; wall -> turn left until no wall, fire unless
                   clear or water, MOVE 1; 10th obstacle -> restart;
                   FIRE AT TANK DIRECTION; SCAN; MOVE 1; ...
close combat:
    INTDAMAGE >= 60 -> corner
    FIRE, FIRE, MOVE BACKWARD 1
    up to 15 scans: in range -> fire again; lost -> pursue
corner (never left again):
    drive to square (1, 1), firing ahead at obstacles and turning at walls
    loop: ROTATE TO 2, SCAN; ROTATE TO 4, SCAN
          found: in range -> FIRE x 4; otherwise up to 10 more scans
```

**The two traits of this family:**

* **Damage makes it retreat.** It is the only family whose behaviour
  changes with its own damage: INTDAMAGE 60 or more sends it to the corner.
* **It backs off after every pair of shots.** OGRE is not the only tank that
  retreats while fighting.

The corner loop only scans. Against an opponent that also stops acting, the
stall timer (5,120 passes without a move or shot) ends the battle with no
winner.

## Strength ranking

The ranking uses the 46,800-battle round-robin in `../TANK_COMPARE.md`:

* two no-team tanks per battle, as in the clearance evaluation;
* 200 battles per pairing on each of AUSTIN, HOUSTON and SMALL;
* seeds 100000, 200000 and 300000.

"All" is the win rate over all 7,200 battles, which include the four user
demo tanks. "Among the nine" counts only the 4,800 battles against the other
shipped tanks.

| # | Tank | All | Among the nine | Per map (AUS / HOU / SML) | Why |
|--:|---|---:|---:|---|---|
| 1 | **OGRE** | 92.6 % | 91.2 % | 1 / 1 / 1 | The Nuke (61/61 before the shift) on a Bentley, the Accelerator and the fastest move (34 cycles). Its engagement kites and waits for the enemy to come into range. It beats every other tank head to head, from 413–186 against EIDOLON to 599–1 against VIPER. |
| 2 | **PANDA** | 82.5 % | 76.3 % | 3 / 3 / 3 | Bentley and Gauss Gun, with the Accelerator driving a program that sweeps four headings between steps and backs off after each pair of shots. It beats EIDOLON 474–126 and INTREPID 537–55, and loses to MIRAGE 222–378. |
| 3 | **MIRAGE** | 81.8 % | 76.7 % | 4 / 2 / 2 | PANDA's program with a Nuke and the Dual-Turbo drive. It is stronger head to head than PANDA, but runs dry more often on AUSTIN (293 of its 609 losses there). |
| 4 | **EIDOLON** | 80.1 % | 71.3 % | 2 / 4 / 4 | Bentley and Gauss Gun with lock and chase. It gets short, decisive fights (99 % of its wins are kills). After four remotes it only sweeps where it stands. |
| 5 | **INTREPID** | 69.7 % | 56.4 % | 5 / 5 / 5 | EIDOLON's program without the Energy Miser, on a slower Britannia with the lighter Turbo Laser. It beats everything below it (DUCKY 596–4). |
| 6 | **DUCKY** | 48.6 % | 34.2 % | 6 / 6 / 7 | The spiral search finds enemies and the Turbo Laser fires every 30 cycles, but the Mercury has no damage shift. It loses 549–597 of 600 to each of the four Bentley tanks. |
| 7 | **BUSTER** | 38.3 % | 28.9 % | 8 / 8 / 9 | A weak Laser, no damage shift and only 300 units without a Miser (1,590 fuel checks). It beats DINKY and VIPER, and loses to DUCKY 242–358. |
| 8 | **VIPER** | 17.0 % | 8.0 % | 12 / 11 / 10 | The Explosive and a Sherman. It runs dry in about a quarter of its losses. It beats DINKY 350–250 despite its wall-probe bug. |
| 9 | **DINKY** | 15.9 % | 6.0 % | 13 / 12 / 11 | The same parts as VIPER, with random obstacle turns. |

The per-map ranks are places in the 13-tank field of `../TANK_COMPARE.md`.

## Patterns across the lineup

1. **Programs are reused.** The five tanks above $4,900 run only three
   programs:
   * INTREPID and EIDOLON share one, byte for byte;
   * PANDA and MIRAGE share one, byte for byte;
   * OGRE extends the first.

   DINKY and VIPER are two versions of one design. Only BUSTER and DUCKY
   have programs no other tank uses.
2. **Two advanced designs.**
   * **Lock and chase** (EIDOLON, INTREPID, OGRE): remote scanners plus the
     lock. The chase stops after four remotes, and the lock only tracks
     while the line of sight lasts.
   * **Sweep and back off** (PANDA, MIRAGE): no lock or remotes, but a
     four-way sweep between steps, a retreat step after each pair of shots,
     and a damage-triggered corner retreat.

   In the tournament, sweep-and-back-off with the Accelerator beats
   lock-and-chase without it: PANDA beats EIDOLON and MIRAGE beats EIDOLON.
   OGRE combines the lock with the Accelerator, a waiting loop and kiting,
   and beats both families.
3. **The chassis shift matters most.** Every Bentley and Britannia tank here
   ranks above every Mercury and Sherman tank. A shift of 1 halves every
   hit before the roll.
4. **Fuel decides the bottom half.** The three 300-unit tanks (DINKY, VIPER,
   BUSTER) have no Energy Miser and run dry in a large share of their
   losses. The Energy Miser is on OGRE, MIRAGE, PANDA, EIDOLON and DUCKY,
   but not on INTREPID ($4,950), which has half EIDOLON's endurance with the
   same program.
5. **Which items appear.**
   * The **Launcher** is on BUSTER, INTREPID, EIDOLON and OGRE.
   * The **Scanner Lock** is on INTREPID, EIDOLON and OGRE.
   * The **Accelerator** is on PANDA, MIRAGE and OGRE.
   * No shipped tank carries the Comm-Link, Repair Kit, Listener, Jammer or
     Shield.
6. **Price is almost the ranking.** Ordered by price, the shipped tanks are
   OGRE, MIRAGE, PANDA, EIDOLON, INTREPID, DUCKY, BUSTER, and DINKY/VIPER.
   Their tournament order differs only in PANDA ahead of MIRAGE overall
   (82.5 % against 81.8 %), while MIRAGE wins their head-to-head 378–222 and
   is ahead among the nine.

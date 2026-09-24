# The battle engine

Every rule below is read out of the byte-identical C reconstruction in
[`../recon/omega/`](../recon/omega/); the C file names are the citations.
An address in a C file's header is a text-segment offset; add 0x10000 for
Ghidra. A playable reimplementation of this engine, written from the same
C, is in [`../Omega_Python/`](../Omega_Python/) — its
`ARCHITECTURE.md` documents the same rules from the Python side.

## Where the engine sits

The three battle screens are one function, `runsim(prev, mode)`
(`runsim.c`), running an ordinary dialog loop. The engine is driven from
the loop's idle callback, `simidle()` (`simchar.c`):

```c
if (simrun) {
        simexec(simmode == SM_TEST);
        if (simover()) {
                endbatl();
                ... batlcur++ ... rstbatl() for the next battle ...
        }
}
```

So one idle tick is one `simexec()` call, and `simexec()` advances the
battle by at least one executed opcode.

## The cybertank record

`struct tnkrec` (`tnkrec.h`) is 170 bytes, and the tank's compiled program
is loaded directly behind it, starting at `tr_mem`:

| Offset | Field | Meaning |
|---|---|---|
| 9 | `tr_part[5]` | the five chassis choices (class, fuel, drive, weapon, scanner) |
| 14 | `tr_spcl[9]` | one flag per special item |
| 32 | `tr_pc` | the program counter |
| 36 | `tr_seg[8]` | the DO/GOSUB return stack |
| 68 | `tr_wait` | cycles still owed for the last opcode |
| 69 | `tr_depth` | how deep the return stack is |
| 70 | `tr_reg[98]` | the register file |
| 168 | `tr_mem` | the program's code and data area |

`tr_reg` holds registers 0–58, the system variables a program can name;
59–65, the simulator's own state (`R_SCANLOCK`, `R_SHIELDUP`, `R_ISDEAD`,
`R_DRAWDIR`, `R_SCANMODE`, `R_COMMLINK`); and 66–97, the 32 user
variables. Eight of the system registers are X/Y/DIST triples
(`distreg[]`, `operand.c`): OBJ, ENEMY, OBSTACLE, ALLY, ALLYENEMY, COPY,
COPYENEMY, ENEMYHQ.

`tnkptr[t]` points at tank *t*'s record and `tnkptr[t+1]` just past its
program, which is how `oplab()` bounds a branch target.

## The pass loop

`simexec(trace)` (`simexec.c`) walks the roster over and over until a pass
in which at least one tank actually acted:

1. `simstat.stalltm` goes up by one.
2. For each tank in roster order:
   - **skip** it if `R_ISDEAD` is set; and on the odd pass
     (`simstat.simflip`) skip it as well unless it carries the Accelerator
     **and** owes no more than `CY_FASTPASS` = 10 cycles. So an ordinary
     tank runs on every other pass and an accelerated one on both — that
     is the whole of the Accelerator.
   - if `tr_wait > 0`, decrement it and move on.
   - otherwise the tank acts: if it is standing on its destination square
     (`R_TANKY`/`R_TANKX` equal `R_TANKDESTY`/`R_TANKDESTX`) it fetches one
     opcode byte and dispatches it through `optab[]`. A byte outside
     0…107 is reported by `Error()` with the tank number and the offset
     and is not executed. Then a raised shield burns fuel; and with fuel
     left, the tank follows its scanner lock (`scnlock()`, only while
     `R_SCANDAMAGE` is under 100 and `R_SCANANGLE` is non-zero) and takes
     one step of its move (`tnkmove()`). If either changed anything, the
     eight tracked distances are recomputed (`tnkdist()`).
3. If any tank acted, `simkill()` carries out the pending deaths.
4. `simflip` flips; the call ends if any tank acted.

A tank is skipped *before* its wait is decremented, so a tank that never
gets the fast pass also counts its wait down at half speed.

## Cycle costs

`tr_wait` is loaded by the opcode and counted down by the loop. The costs
are `tnkrec.h`:

| Constant | Cycles | Statements |
|---|---:|---|
| `CY_DETECT` | 4 | DETECT OBSTRUCTION (all three) |
| `CY_LOCK` | 5 | LOCK SCANNER, UNLOCK SCANNER |
| `CY_LOWER` | 5 | LOWER SHIELD |
| `CY_SCAN` | 8 | SCAN FOR (all three) |
| `CY_JAM` | 8 | JAM SCANNER SIGNAL |
| `CY_RAISE` | 10 | RAISE SHIELD |
| `CY_REMOTE` | 15 | LAUNCH REMOTE SCANNER |
| `CY_ROTATE` | 16 | TURN TANK, ROTATE SCANNER, both ALIGNs |
| `CY_BEAM` | 30 | FIRE with a Laser or Turbo Laser |
| `CY_GAUSS` | 40 | FIRE with a Gauss or Plasma Gun |
| `CY_MOVE` | 40 | MOVE (plus the chassis and drive adjustments) |
| `CY_SHELL` | 50 | FIRE with Piercing, Explosive, HEAT or a Nuke |
| `CY_REPAIR` | 60 | REPAIR (any of the five) |

Everything else — every IF, BRANCH, DO, RESUME, the assignments, GET
RANDOM, GET DISTANCE, TRANSMIT, the CommLink statements, BEEP, BREAK,
SELF DESTRUCT — sets no wait at all and therefore costs nothing beyond the
pass it runs in. Note that `CY_ROTATE` and the cost of a refused TURN or
ROTATE are charged **before** the gates are tested (`oprot.c`), so a tank
with no treads still pays 16 cycles to try to turn.

`MOVE` costs `CY_MOVE + mvcost[class] + cpuadj[drive]` (`tnkmove.c`), so
the real figure runs from 20 to 58.

## Fuel

`usefuel()` (`usefuel.c`) takes `CLK_STEP` = 3 off the tank's interpreter
clock `tkclock[i]`. When the clock reaches zero or less it is refilled
from `cpuspd[drive]`, doubled if the tank carries the Energy Miser, and
one unit of `R_FUELLEVEL` is burnt:

```c
tkclock[simcur] -= CLK_STEP;
if (tkclock[simcur] <= 0) {
        tkclock[simcur] = cpuspd[curtnk->tr_part[PART_DRIVE]];
        if (curtnk->tr_spcl[SI_MISER])
                tkclock[simcur] = tkclock[simcur] << 1;
        ...
}
```

`cpuspd[]` (`operand.c`, 0x32eda) is the clock refill by drive system, and
`cpuadj[]` (0x32cfe) is what the drive takes off a move's cycle cost:

| Drive | `cpuspd` (fuel clock) | `cpuadj` (move cycles) |
|---|---:|---:|
| Light | 159 | +8 |
| Standard | 116 | +4 |
| Heavy | 95 | 0 |
| Turbo | 116 | −3 |
| Dual-Turbo | 159 | −6 |
| Gyro | 95 | −7 |
| Flux | 116 | −10 |
| Fission | 159 | −13 |
| Fusion | 116 | −17 |
| Ion | 159 | −20 |

A higher `cpuspd` means fuel lasts longer; a lower `cpuadj` means the tank
moves sooner. (These are two separate tables and neither is a "weight".)

Starting fuel is `tr_part[PART_FUEL] * 10` (`batlset.c`), so the seven
fuel-cell choices give 10 to 70 units.

`usefuel()` is called once per acting pass with the shield up, twice per
move step, twice per shot, twice per repair that fixes something, and once
each for a scan, a detect, a turn, a rotate, LOCK, JAM, LAUNCH, RAISE and
LOWER.

A tank that burns its last unit drops its shield and is booked out of the
battle — its side's `tmlive[]` count goes down, its number is appended to
`killist[]`, `numlive` goes down — but `R_ISDEAD` is **not** set. It stays
on its square, can still be hit, and keeps executing opcodes; it simply
can no longer move, turn, scan, fire or raise its shield, because every
one of those tests the fuel.

## Movement

`MOVE TANK FORWARD/BACKWARD n` sets a destination and returns
(`movshld.c` `setdest`): the destination is *n* squares along the heading
(`simdrow[]`/`simdcol[]`, north first and clockwise), clipped to 0…63, and
the wait is `CY_MOVE`. BACKWARD uses the heading plus `DIR_BACK` = 4,
masked to three bits.

Each later acting pass takes one step (`tnkmove.c`):

1. Equal position and destination — nothing to do.
2. `R_TREADDAMAGE` at 100 or more, or no drive part — the move is
   abandoned (`clrdest()` makes the destination the current square).
3. One square toward the destination on each axis (`stepto()`), the move
   sound, two `usefuel()` calls, `stalltm` reset to 0, and
   `tr_wait = CY_MOVE + mvcost[class] + cpuadj[drive]`.
4. If the destination square has `FM_TANK` set, both tanks take damage and
   the move is abandoned: the mover ARMOR 3 / INT 2 / TREAD 1, the tank
   already there ARMOR 7 / INT 4 / TREAD 2.
5. Otherwise the square's terrain class decides:

| Class | Damage to the mover | Result |
|---|---|---|
| `TT_ROAD`, `TT_GROUND` | none | moves on |
| `TT_DEBRIS` | none | a crash noise, moves on |
| `TT_WATER` | ARMOR 2, INT 25, TREAD 4 unless `amphib[class]` | moves on |
| `TT_TREES` | ARMOR 5, INT 2, TREAD 3 | `rand(4)`: non-zero abandons the move, zero flattens the square to `TR_STUMPS` (80) and the tank moves on |
| `TT_HOUSE` | ARMOR 3, INT 2, TREAD 2 | the same roll; on zero the square becomes `TR_CRATER` (79) |
| `TT_WALL` | ARMOR 9, INT 7, TREAD 6, SCAN 3, WEAP 3 | the move is abandoned |

`mvcost[]` and `amphib[]` by chassis (`operand.c`):

| Class | `mvcost` | amphibious |
|---|---:|---|
| Cougar X | 5 | no |
| Sherman M7 | 10 | yes |
| Olympia | 0 | no |
| Bradley M4 | 5 | no |
| Mercury | 5 | yes |
| Centaur | 0 | no |
| Challenger | 10 | no |
| M5 Turtle | 5 | yes |
| Britannia | 5 | yes |
| Bentley | 0 | yes |

TURN and ROTATE (`oprot.c`) set the wait to `CY_ROTATE` first and then
test their gates: a turn needs `R_TREADDAMAGE` under 100, a drive part and
fuel; a rotate needs `R_WEAPDAMAGE` under 100, a weapon part and fuel. On
success each burns one unit of fuel and writes `R_TANKDIR` or
`R_SCANDIR`. ALIGN TANK is `opturn(R_SCANDIR)` and ALIGN SCANNER is
`oprot(R_TANKDIR)` (`fireops.c`).

## Scanning

The three `SCAN FOR` and three `DETECT OBSTRUCTION` statements all call
`doscan(what, lastreg)` (`doscan.c`), with `what` one of `SK_OBJECT`,
`SK_ENEMY`, `SK_HQ`, `SK_OBSDIR`, `SK_OBSTANK`, `SK_OBSSCAN`. The answer
goes into four consecutive registers ending at `lastreg`: type, distance,
row, column.

- A detect costs `CY_DETECT` and sweeps a fixed three steps along a
  heading — the operand's, the hull's or the scanner's.
- A scan clears any lock, costs `CY_SCAN`, and refuses outright if
  `R_SCANDAMAGE` is 100 or more, no scanner is fitted, or the tank is dry.
  The scanner table entry is chosen by `R_SCANANGLE` (1–3 by part, 4 for
  the 90° scanner) and the number of steps by `R_SCANRANGE` (20, 35 or
  50) — **halved while the shield is up, doubled on a diagonal heading**.
- The rays come from `SCANTBL.DAT`: 40 word offsets indexed by
  `angle * 8 + heading`, then four-byte records of signed deltas that move
  the two ends of the current scan line. Each line is clipped to the board
  and walked square by square.
- A tank is reported as `t + FT_TANK` (its number plus 128) by a scan, or
  as `OB_TANK` (7) by a detect. A team tank ignores its own team-mates. An
  enemy scan additionally needs a clear line of sight; an object scan
  reports the first terrain class of `TT_DEBRIS` or higher and a detect
  the first of `TT_WATER` or higher.
- The distance stored is Chebyshev: `max(|dr|, |dc|)`.

`cansee(r, c, r2, c2)` (`cansee.c`) steps along the line and fails on a
square with a tank on it or of class `TT_TREES` or higher. It never tests
the square it starts from, so a tank standing in a wall can see out of it,
and the walk is computed backwards from the destination — line of sight is
not symmetric.

`calcdir()` compares signs only: one row north and forty columns east
still reads north-east.

### Locks, listener, jammer, remote

- **LOCK SCANNER** (`lokscan.c`) burns fuel, then needs the Scanner Lock
  item and both `R_SCANDAMAGE` and `R_WEAPDAMAGE` other than 100 — the
  weapon has to be alive to lock the scanner. It reads `R_OBJTYPE` after
  an object scan or `R_ENEMYTYPE` after an enemy scan, and does nothing
  for any other scan kind or an empty slot. `R_SCANLOCK` gets
  `(type & 15) | LK_OBJECT` or `| LK_ENEMY` for a tank, and `type | 0x80`
  for anything else. The wait is `CY_LOCK`.
- **Following it** (`scnlock.c`, once per acting pass): a non-tank lock is
  dropped; a tank lock is dropped when the scan's type register is now 0,
  the target is dead, or the line to it is blocked; otherwise the target's
  square is copied into the slot's X/Y and `R_SCANDIR` is pointed at it.
  Dropping a lock (`unlscn`, also the UNLOCK opcode) clears `R_SCANLOCK`
  and charges `CY_LOCK`, but only for a tank that carries the item.
- **IF TANK IS (NOT) BEING SCANNED** (`simthen.c` `notscan`, `ifscan.c`)
  need the Listener; without it both answer false. With it the tank is
  "being scanned" when some tank's `R_SCANLOCK` is non-zero and names this
  tank in its low nibble.
- **JAM SCANNER SIGNAL** (`jamscan.c`) burns fuel and, with a Jammer,
  clears every `R_SCANLOCK` whose low nibble is this tank, clears its own
  lock, and costs `CY_JAM`.
- **LAUNCH REMOTE SCANNER** (`launscn.c`) burns fuel, needs the Launcher
  and a remote left, uses one up, and fills `R_ENEMYX/Y/DIST/TYPE` and
  `R_SCANMODE` from a live enemy. See *Original bugs*.

## Firing

Every FIRE statement ends in `dofire(row, col)` (`dofire.c`):

1. Two `usefuel()` calls, then the shot is refused if `R_WEAPDAMAGE` is
   100 or more, no weapon is fitted, the tank is dry, **or the shield is
   up**.
2. `stalltm` is reset and `tr_wait` is charged by weapon class.
3. The target is clipped to the board, and the shot walks **at most four**
   `stpline` steps from the tank toward it, stopping on a square with a
   tank or with terrain of class `TT_DEBRIS` or higher. A target further
   than four squares away is never reached — that four is the weapon range
   every WITHIN/BEYOND WEAPON RANGE test compares against.
4. Wherever the walk stopped is hit: `hittnk()` if a tank is there,
   otherwise `hitfld()`.

What each statement aims at (`fireops.c`): CLOSEST OBJECT at `R_OBJY/X`,
ENEMY TANK at `R_ENEMYY/X`, OBSTRUCTION at `R_OBSTACLEY/X`, ENEMY HQ at
`R_ENEMYHQY/X`, TANK/SCANNER DIRECTION at the square four steps along that
heading, and `FIRE WEAPON AT x y` at the operand pair.

`hittnk(row, col)` (`usefuel.c`) applies five damage amounts in the order
`hitreg[]` = INT, ARMOR, TREAD, WEAP, SCAN, from `hitdmg[row][weapon]`
(0x32f7e):

| Register | Piercing | Explosive | HEAT | Laser | Turbo Laser | Gauss | Plasma | Nuke |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| INTDAMAGE | 10 | 15 | 18 | 23 | 28 | 15 | 40 | 61 |
| ARMORDAMAGE | 8 | 10 | 23 | 28 | 40 | 56 | 23 | 61 |
| TREADDAMAGE | 4 | 10 | 15 | 18 | 35 | 15 | 45 | 45 |
| WEAPDAMAGE | 4 | 10 | 15 | 10 | 15 | 15 | 61 | 45 |
| SCANDAMAGE | 4 | 10 | 15 | 10 | 15 | 61 | 61 | 45 |

If the target's shield is up, each amount is first shifted right by
`shldsft[weapon]` = 3 for Piercing/Explosive/HEAT, 2 for the two lasers, 1
for Gauss/Plasma/Nuke. There is no area effect, not even for the Nuke.

`hitfld(row, col)` changes the terrain the shot ended on: classes
`TT_WALL` and `TT_WATER` are left alone; `TR_HQ` (83) becomes `TR_HQRUIN`
(84) and zeroes one side's `tmlive[]`; the two bridge codes 90 and 91
become water 52; anything else becomes `TR_CRATER` (79). So a shot that
ends on open ground always leaves a crater.

## Damage and death

`tnkhurt(tank, reg, amt)` (`usefuel.c`) is the only way a register is
damaged:

```c
amt >>= clsred[tnkptr[tank]->tr_part[PART_CLASS] - 1];
amt = rand(amt) + 1;
amt = min(DMG_MAX, amt + INVGet(tank, reg));
```

`clsred[]` (0x32d0a) is the chassis's damage shift, one entry per class:

| Class | shift | | Class | shift |
|---|---:|---|---|---:|
| Cougar X | 0 | | Centaur | 2 |
| Sherman M7 | 0 | | Challenger | 1 |
| Olympia | 0 | | M5 Turtle | 2 |
| Bradley M4 | 2 | | Britannia | 1 |
| Mercury | 0 | | Bentley | 1 |

So the amount is quartered, halved or untouched and then rolled down to
somewhere in 1…amt: a single hit is always at least 1 point.

`R_INTDAMAGE` or `R_ARMORDAMAGE` reaching `DMG_MAX` = 100 sets `R_ISDEAD`
to `DEAD_HIT`, and so does SELF DESTRUCT. Nothing happens immediately:
`simkill()` (`simkill.c`) runs at the end of the pass, writes `DEAD_GONE`
(−1), calls `explode()`, and books the tank out of the live counts unless
it had already run dry. The tank's own program therefore finishes its turn
first, and the pass loop will not run it again because it skips any tank
with a non-zero `R_ISDEAD`.

`explode()` (`explode.c`) turns the square into `TR_BLAST` (81) unless its
class is water, then flashes tile 81 and the tank five times, 80 ms apart
(`delay(6L)`, in 75 Hz ticks), if the square is on screen. `TR_BLAST` is class
`TT_DEBRIS`: tanks can drive over the wreck, but it stops shots.

`fldset()` (`fldset.c`) is the one way terrain is written: it bounds the
code to 0…95, checks the square is on the map, restores the tank bit if a
tank still stands there — never on code 83 — and repaints.

## Repair, shield, CommLink

- **REPAIR** (`repair.c`, five opcodes in `repops.c`): with a kit left,
  one kit is used up. If the chosen register is non-zero it drops by
  `rand(16) + rand(16) + 5`, not below 0, and that costs `CY_REPAIR` and
  two fuel burns. A repair of an undamaged system still consumes the kit.
  `R_KITSLEFT` starts at 4 with a Repair Kit.
- **RAISE SHIELD** (`movshld.c`) burns fuel, then needs the Shield item
  and fuel, and costs `CY_RAISE`; **LOWER SHIELD** burns fuel, needs the
  item, and costs `CY_LOWER`. While the shield is up the tank burns a unit
  of fuel every acting pass, cannot fire, scans half as far, and takes
  reduced damage.
- **SWITCH COMMLINK ON/OFF** (`comlink.c`) set `R_COMMLINK`, for a tank
  with the item, at no cost. Team tanks start with it on whether or not
  they have the item (`batlset.c`).
- **TRANSMIT CODE n TO TEAM** needs the item, `R_COMMLINK` on and a team.
  Every live team-mate with the item and `R_COMMLINK` on receives the
  sender's square as ALLYX/Y, the direction to it, the sender's
  ENEMYX/Y as ALLYENEMYX/Y and its direction, the sender's ENEMYHQX/Y if
  it has one, `R_ALLYCODE` = the code and `R_ALLYNUM` = the sender's place
  in the team; its distances are then recomputed.
- **COPY COMMLINK DATA** (`fireops.c` `comcpy`) copies registers 29–36 to
  48–55 plus ALLYCODE and ALLYNUM. **CLEAR COMMLINK DATA** zeroes ten
  registers from `R_ALLYX` — see *Original bugs*.

## Operands and control flow

`operand.c` holds the whole of it.

**Values.** One byte: bit 7 clear is a literal; bit 7 set names a
register — `v & 0x7f` below `VAR_SYS` (48) is user variable *n*
(`tr_reg[R_USER + n]`), and from 48 up it is system register *n* − 48.

**Assignment.** `opset()` clamps to 0…100 and always stores into
`tr_reg[R_USER + (reg & 31)]`, so an assignment to a system variable in
fact writes a user variable. `INVSet()` clamps the same way.

**Labels.** Two bytes, high byte first. The low 14 bits are checked
against the size of the tank's program and a target past the end is
reported. `branch()` jumps there; bit 15 of the target makes it a call, so
a `BRANCH TO` a subroutine label comes back. `opcall()` pushes `simpc`
onto `tr_seg[]`; the stack is 8 deep and a ninth call shifts the oldest
entry out rather than failing. `RESUME` pops one, and does nothing at
depth 0. Opcode 0 (`OP_END`, `opresum` in `rotscn.c`) returns if the depth
is above 0 and otherwise sets `simpc` back to `tr_mem` — a program that
runs off its end starts over.

**Conditions.** Every IF opcode calls `simthen(cond)`, which branches when
`cond` is true and otherwise steps `simpc` over the two target bytes.
`oprel(a, rel, b)` applies the six operator codes 0…5: `==`, `!=`, `<`,
`>`, `>=`, `<=`, both operands masked to a byte.

**Random.** `rand(n)` (`rand.c`) is
`rseed = rseed * 27941 + 1` on 32 bits, with
`(rseed & 0x3fffffff) / ((0x3fffffff + n) / n)`; `n <= 1` returns 0
without advancing the seed. The seed is taken once from XBIOS `Random()`
and never reseeded. `GET RANDOM` stores `rand(99) + 1` and `GET RANDOM TO
n` stores `rand(n) + 1`.

## Setting a battle up

`batlset()` (`batlset.c`), for each tank in roster order:

- point `tr_pc` at `tr_mem`, clear `tr_wait` and `tr_depth`, wipe all 98
  registers except `R_WINS` (the only thing that survives a battle);
- place it: on `simstat.posrow/poscol[i]` if that row is below 64,
  otherwise through `fldrnd()`;
- derive the registers the parts decide — `R_SCANANGLE` (4 for scanner
  10, else `(n - 1) % 3 + 1`), `R_SCANRANGE` (20 for scanners 1–3, 35 for
  4–6, 50 for 7–10), `R_FUELLEVEL` = fuel cells × 10, `R_TANKNUM` = the
  place nibble, `R_TANKWEAPON`, `R_KITSLEFT` = 4 with a Repair Kit,
  `R_REMOTESLEFT` = 4 with a Launcher;
- fill the fuel clock from `cpuspd[drive]` (not doubled here, even with
  the Energy Miser), and set the destination to the tank's own square;
- for a team tank, set ALLYHQX/Y to its own team's start square, switch
  `R_COMMLINK` on and count it into `tmlive[team]`; a tank with no team is
  counted into `tmlive[0]`.

Then `numlive` = `numtank`, and `stalltm`, `simflip`, `simkey`, `delrow`
and `delcol` are cleared. A failure from `fldrnd()` returns false and the
screen reports "Invalid Battlefield".

Each battle starts from a freshly loaded map. `rstbatl()` (`rstbatl.c`)
reads it — `<fldname>.FL` from the Operations disk for an evaluation,
`<fldname>.FLD` from the `.SIM` file's own folder otherwise — paints
`TR_HQ` (83) on each of the two start squares whose row is non-zero, and
calls `batlset()`. A line-up with no start squares therefore has no HQs at
all, and the evaluation zeroes its start squares deliberately
(`neweval.c`).

`fldrnd()` (`fldrnd.c`) tries up to 500 random squares — `rand(62) + 1`
for each axis — and then falls back to the first acceptable square in
row-major order within rows and columns 1…62. `fldok()` (`fldok.c`)
rejects a square that holds another tank, is one of the two HQ start
squares, carries one of the twenty `noenter` codes, or (for a start
square) one of the eleven `nostart` codes — water 44…52 and the two
bridges 70, 71.

## Ending and scoring

`simover()` (`simctl.c`) ends the battle when any of these holds:

```c
simstat.numlive <= 1
|| simstat.stalltm >= STALL_MAX
|| (simstat.tmlive[TEAM_NONE] <= 0
    && (simstat.tmlive[TEAM_1] <= 0 || simstat.tmlive[TEAM_2] <= 0))
```

`STALL_MAX` is 5120 (`status.h`). Only two things reset `stalltm`: a move
step and a shot that gets past its gates.

`endbatl()` (`endbatl.c`) scores in two passes:

1. **Wins.** Unless the battle stalled, every tank whose `R_ISDEAD` is
   clear, that still has fuel, and whose side's count is non-zero gets
   `R_WINS + 1`. A stalemate pays nobody.
2. **Places.** `killist[]` is the roll of the dead in the order they left
   the battle. A tank that is not in it finished first (place 0); the
   *j*-th to leave finished `min(6, numtank - j - 1)`, so the first to die
   comes last. The cap is 6 because `tkranks` has seven columns.

Then `simcpu.numbatl++`. `simidle()` writes the `.SIM` file back with the
new placings after each battle of a player simulation, steps `batlcur`,
and either reloads for the next battle (`rstbatl()`) or finishes the run —
into `SCR_PROMO` for an evaluation, or "Simulation Completed" otherwise.

## Original bugs

These are in the shipped binary; the reconstruction reproduces them
because it reproduces the bytes.

- **`IF FUEL IS REMAINING`, `IF FUEL IS EMPTY`, `IF WEAPON IS
  FUNCTIONAL`, `IF WEAPON IS NOT FUNCTIONAL` never branch.** None of the
  four calls `simthen()`, so the two label bytes are not stepped over and
  are executed as p-code (`simthen.c` `hasfuel`/`nofuel`, `ifops.c`
  `wpnok`, `ifnot.c` `nwpnok`).
- **`IF ALLY TANK n IS ACTIVE/INACTIVE` lands two bytes past its label.**
  Every matching team-mate calls `branch()`, and `simpc += 2` runs anyway
  afterwards (`simthen.c` `alyact`/`alyinac`). The guard
  `if (n != 0 || n < 8 || team)` is always true.
- **`CLEAR COMMLINK DATA` zeroes ten registers from `R_ALLYX`**
  (`fireops.c` `comclr`), and the last two are `R_KITSLEFT` and
  `R_REMOTESLEFT` — the tank throws away its repair kits and remote
  scanners.
- **`LAUNCH REMOTE SCANNER` does not pick the nearest enemy.** Its
  distance test measures `tank`, the candidate already chosen, instead of
  `i` (`launscn.c`), so it settles on the first live enemy in roster order
  and reports a distance belonging to another tank.
- **Driving over an HQ makes a plain crater.** `tnkmove.c`'s
  `if (t == TR_HQ)` runs after `t` has been overwritten with the terrain
  *class*, which is never above 6, so the test can never be true and no
  team loses its HQ that way. Only a shot counts (`usefuel.c` `hitfld`).
- **`chg` is read before it is written** in `simexec()` whenever the
  scanner test fails, so a stale value can trigger the `tnkdist()`
  recompute.

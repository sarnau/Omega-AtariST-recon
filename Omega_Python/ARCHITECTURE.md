# Architecture

This document covers how the simulator is organised, the file formats it
reads and writes, and the battle rules as it implements them. For usage,
see [README.md](README.md).

The reference for every rule is the byte-identical C reconstruction in
[`../recon/omega/`](../recon/omega/); file names such as `simexec.c`
refer to it. The C function names (`simexec`, `doscan`, `tnkhurt`, ...)
are the names used here and in the code's docstrings. The address in a C
file's header is an offset into the text segment of `OMEGA.PRG`. The same
function in Ghidra sits 0x10000 higher.

## Layout

```
main.py                    CLI: battle, .SIM line-up, tournament, replay
omega_sim/
  config.py                part tables, terrain classes, register names, tile codes
  data/
    file_readers.py        .TN/.TNK, .SYM, .DSN, .FL/.FLD, .SIM, SCANTBL.DAT,
                           NEW_SYN.DAT, SYNTAX.DAT, .BTX, OMEGA.FON, .TLB
    game_data.py           GameData: loads the disk once; finds files by name
  sim/
    rng.py                 rand.c: the game's generator (rseed, rand(n))
    tank.py                TankState: struct tnkrec (registers, program, stack, wait, fuel clock)
    battlefield.py         the 64x64 map bytes (terrain code + tank bit)
    sim_state.py           SimState: the roster, simstat (live counts, stall timer,
                           kill list), batlset/fldrnd/fldok, simover/endbatl,
                           fldset/hitfld/explode
    vm.py                  run_one_tick = simexec(): passes, lock following, moves, simkill
    opcodes/
      table.py             the 108-slot dispatch table (optab)
      _helpers.py          opval/opset, simthen/branch, usefuel, tnkhurt, dirto,
                           calcdir, cansee, stpline, tnkdist, operand.c byte tables
      movement.py          tnkmove (the step), MOVE, TURN, ALIGN TANK          (9 opcodes)
      combat.py            dofire, hittnk, the FIRE opcodes                    (7)
      scanning/            doscan (_scantbl.py, with a built-in copy of SCANTBL.DAT
                           in _scantbl_data.py), ROTATE, LOCK/UNLOCK, DETECT    (14)
      conditionals.py      all IF opcodes                                      (50)
      control.py           END, BRANCH, DO, RESUME, assignments, GET, SELF DESTRUCT,
                           BEEP, BREAK                                         (13)
      special.py           shield, repair, CommLink, jammer, launcher, keys   (15)
  tools/
    battle.py              build_state, run_headless_battle, BattleResult
    sim_runner.py          a series over a .SIM line-up; tkranks/numbatl updates
    tournament.py          round robin (+ tournament_cli.py)
    replay.py              BattleRecord JSON (seed, tanks, hashes, start
                           squares, outcome, winners, places); record and verify
    trace.py               opcode tracer (+ trace_cli.py)
    disasm.py              listing (shwcode.c, NEW_SYN.DAT) (+ disasm_cli.py)
    inspect_cli.py         parts and opcode histogram
    ccl/                   the compiler: tokenizer, symbols, compiler (the game's
                           parser), keywords, tank_writer (.TNK), formatter, sourcemap (.MAP)
    ccl_compile_cli.py, ccl_format_cli.py
  render/
    renderer.py            SDL2 window
    web_renderer.py        PIL frames; web_server.py serves them over HTTP
    _layout.py             shared layout constants
    code_trace.py          LiveCodeTrace for --show-code
verification/              C-style model of scan/lock/IF handlers + brute-force comparison
tests/                     the test suite (978 tests); tests/opcodes/ unit tests
```

The display, the tournament, the replay records, the tracer and the
`.MAP` source maps are this project's own additions. Everything under
`sim/` follows the C.

## Data layer

`GameData(disk_path, load_assets=True)` reads `SCANTBL.DAT`,
`NEW_SYN.DAT` and the `.BTX` texts. With `load_assets`, it also reads the
`.TLB` tile libraries and `OMEGA.FON`, which need Pillow. It finds files
as follows:

- **Case.** Names match regardless of letter case.
- **`load_tank(name)`** tries `NAME.TN`, then `NAME.TNK`, each first in
  the disk folder and then in `USER/`.
- **`load_battlefield(name)`** tries `.FL`, then `.FLD`, in the same two
  folders.
- **`load_roster_tank(sim, name)`** loads `NAME.TNK` from the `.SIM`
  file's own folder, as `simstrt.c` does. The runner falls back to
  `load_tank` when that file doesn't exist.

### .TN / .TNK: authorized tank

The game writes the file in `prserr.c` wrttnk and reads it in `ldtnk.c`.
Byte 0 is the start of the file.

| Offset | Size | Field |
|--------|------|-------|
| 0x00 | 2 | Written as 0. `ldtnk.c` leaves both bytes out of the checksum |
| 0x02 | 5 | Parts: class, fuel cells, drive (the CPU part), weapon, scanner |
| 0x07 | 9 | Special items (non-zero means fitted), in `SI_*` order: Miser, CommLink, Repair Kit, Scanner Lock, Listener, Jammer, Launcher, Shield, Accelerator |
| 0x10 | 2 | File length including the header, **little-endian** |
| 0x12 | 1 | Checksum: bytes 2 to the end of the file sum to 0 mod 256 |
| 0x13 | 1 | Version, must be 1 |
| 0x14 | 108 | Zero |
| 0x80 | length − 128 | Program |

The program ends with the **four zero bytes** that `authscr.c` appends
after compiling. An `END` (opcode 0) at nesting depth 0 restarts the
program, so a program that runs off its end starts over.

Taking that pad off again is not a matter of counting zeros: a program
whose last statement is `BRANCH TO` the start ends in a zero operand and
*then* the pad, and a few files in the wild store a length that stops
inside the pad. `PcodeDisassembler.program_end` walks the statements
instead — the parser never emits opcode 0 (SYNTAX.DAT has no entry for
it), so a zero the walk lands on, with nothing but zeros to the end and
no more than four of them, is where the pad begins.

Opcode 0 is the one opcode `SYNTAX.DAT` never emits: its 117 `SY_PCODE`
entries cover 1 to 107 and nothing else, so a zero byte inside a tank the
game wrote is always an operand or one of those four pad bytes, never a
statement. (`RESUME` written as a statement compiles to slot 51,
`repops.c` `opret`.) Two other invariants come out of the parser the same
way: a program's user variables are numbered 0..n−1 (`ptokstr.c` `pemit`
does `varmap[idx] = numlbl++`, and `pvarset.c` resets `numlbl` at every
`parsinit`), and an assignment's destination is always a user variable
0x80..0x9F (`pargs.c` `parg` case `SY_ASSIGN` calls `pasgvar`, which
takes `TC_NAME` or a one-letter `TC_VALUE` and refuses a system
register). `tests/test_ccl_game_corpus.py` `NotGameOutputTest` checks all
three against the 404-tank corpus; the ten files that break the first
rule, the one (`chas1.tnk`) that lost its first statement instead, and
the one (`CONTROLL.TNK`) that breaks the other two are listed there with
what happened to each.

`ldtnk.c` refuses a file whose version isn't 1 ("Wrong version of tank
file") or whose checksum is wrong ("Bad checksum"). `parse_tank(strict=True)`,
the default, raises `TankFileError` for those two cases and for a file
shorter than its stored length. With `strict=False` the problems are
listed in `TankData.problems` instead.

The game loads O.S.I. tanks as `.TN` from the game disk, and user tanks
as `.TNK` from the folder that holds the `.SIM` file.

### .SYM: symbol table

`wrtsym.c` writes the file when a tank is authorized, and `rdsym.c` reads
it. It is laid out as follows:

- **Byte 0:** the number of user variables (`numlbl` in the C).
- **Byte 1:** the number of labels, `count`.
- **`count + 1` big-endian words:** the label offsets in ascending
  order. The first is 0; if no label sits at offset 0, a `START` entry is
  added for it. The last word is the program length (with the four zero
  bytes).
- **One 14-byte, NUL-padded name per user variable**, in slot order.
- **`count` 14-byte names**, one per label, in offset order.

The game refuses a test run or a clearance evaluation when the tested
tank has no `.SYM` file (`simstrt.c`). Python code: `parse_symbols`, and
`CCLCompiler.sym_file` for writing.

### .SIM: simulation image

A `.SIM` file is `struct simcpu` from `commons.h`, 272 bytes, which
`rdsim.c` and `wrtsim.c` read and write whole.

| Offset | Size | Field |
|--------|------|-------|
| 0 | 1 | `numtank` (signed byte) |
| 1 | 1 | Pad |
| 2 | 1 | `numbatl`: battles fought so far. It is not the number of battles to run |
| 3 | 1 | Pad |
| 4 | 135 | `tanknam`: 15 × 9 names, NUL-padded |
| 139 | 15 | `tkteams`: team in the low nibble (0 none, 1, 2), place within the team in the high nibble |
| 154 | 9 | `fldname`: map name |
| 163 | 2 | `strty`: HQ start row of team 1 and of team 2 (0 = no HQ) |
| 165 | 2 | `strtx`: their columns |
| 167 | 105 | `tkranks`: 15 × 7, how often each tank finished in places 1-7 |

The file doesn't say how many battles to run. That is a setting in the
game: 1 by default, 10 for a clearance evaluation (`runsim.c`); here it
is `--battles`.

When the editor saves a line-up, `savesim.c` numbers each team's tanks
1, 2, ... in roster order, and clears `tkranks` and `numbatl`. After each
battle the game rewrites the file with the new placings
(`simchar.c` simidle).

Python code: `load_sim`/`save_sim`, and `prepare_sim_for_save`, which is
`savesim.c`.

### Maps: .FL / .FLD

A map is 4096 bytes, row-major, one terrain code (0-95) per square.
Loading clears bit 7 of every square (`fldclr.c`).

During a battle, bit 7 (`FM_TANK`) marks a square with a tank on it.
`terrtyp[]` (`operand.c`) sorts the codes into classes:

| Class | Name | Effect |
|-------|------|--------|
| 0 | TT_ROAD | Open |
| 1 | TT_GROUND | Open |
| 2 | TT_WATER | Damages hulls that can't swim. Shots don't change it; detects report it |
| 3 | TT_DEBRIS | Passable, stops shots |
| 4 | TT_TREES | Stops shots and sight; can be crushed (becomes 80, stumps) |
| 5 | TT_HOUSE | Stops shots and sight; can be crushed (becomes 79, crater). Code 83 is the HQ |
| 6 | TT_WALL | Impassable; shots don't damage it |

Special codes (`tile.h`):

| Code | Name | Meaning |
|------|------|---------|
| 52 | | Water left by a destroyed bridge |
| 79 | TR_CRATER | Crater |
| 80 | TR_STUMPS | Stumps |
| 81 | TR_BLAST | Wreck |
| 83 | TR_HQ | HQ |
| 84 | TR_HQRUIN | Ruined HQ |
| 90, 91 | | Bridges |

### SCANTBL.DAT

The file is 1024 bytes (`rdscan.c`):

- **Bytes 0-79:** 40 big-endian word offsets, indexed by
  `angle * 8 + heading`. `angle` is the `SCANANGLE` register (1-4 for a
  scanner); detects use entry group 0. Each offset is counted from
  byte 80.
- **From byte 80:** each entry is a stream of 4-byte records,
  `(dr1, dc1, dr2, dc2)`, signed deltas that move the two ends of the
  current scan line. A record whose first byte is 0x80-0x8F instead
  restarts the stream `n` bytes (its low nibble) into the entry.

See *Scanning* below for how the lines are walked. If a `SimState` has no
table, the built-in copy in `scanning/_scantbl_data.py` is used.

### SYNTAX.DAT and NEW_SYN.DAT

- **`SYNTAX.DAT`**, 1364 bytes: the compiler's parse table. It holds 952
  bytes of state data followed by 206 big-endian offsets (205 states and
  the end of the last). The meaning of the state bytes is documented at
  the top of `tools/ccl/compiler.py`.
- **`NEW_SYN.DAT`**, 1024 bytes: 109 big-endian offsets (108 opcodes and
  an end mark), followed by each opcode's text for listings (`shwcode.c`).
  `load_newsyn` returns the 108 texts; the disassembler and the code view
  use them.

## Simulation engine

### Objects

- **`TankState`** is one `struct tnkrec`:
  - registers 0-63 in `vars`, R_COMMLINK (64) in `commlink`, and the 32
    user variables (`tr_reg[66..97]`) in `user_vars`;
  - `pcode` and `pc`;
  - `call_stack` (8 deep), `needed_cycles` (`tr_wait`) and
    `fuel_cycle_weight` (`tkclock[i]`);
  - `team` (TEAMOF) and `place` (PLACEOF).

  `reg(n)` reads a register as the C's signed byte. Because the program
  follows the 98 registers in the record, `reg(98 + k)` reads program
  byte k.
- **`SimState`** holds the map, the roster, the start squares
  (`strty`/`strtx`) and `simstat`:
  - `stalltm`, the stall timer;
  - `tmlive[0..2]` and `numlive`, the live counts;
  - `killist`, the tanks in the order they left the battle;
  - `toggle_flag` (`simflip`) and `simkey`.

  It also has the map helpers `fldset`, `hitfld`, `explode`, `tnkat` and
  `find_tank_at` (`tnkhere`).
- **Register names.** Python's names are in `config.SYSVAR`. Two differ
  from `tnkrec.h`: `LOCKEDSTATE` is R_SCANLOCK (59) and `GUNDIR` is
  R_DRAWDIR (62).

### Operands and program flow (`operand.c`, `branch.c`, `simthen.c`)

**Values.** A value operand is one byte:

| Byte | Meaning |
|------|---------|
| 0x00-0x7F | A literal (0-127) |
| 0x80 + n, n < 48 | User variable n (`tr_reg[66 + n]`) |
| 0x80 + n, n ≥ 48 | Register n − 48 |

Registers are read as signed bytes.

**Assignments.** Every assignment goes through `opset`: the value is
clamped to 0-100 and stored in user variable `reg & 31`, even when the
target byte names a system register. Registers written through `INVSet`
are clamped to 0-100 as well.

**Labels.** A label is two bytes, big-endian. `branch()` jumps to it; if
bit 15 is set, the jump is a call, which pushes the return address.
`simthen(cond)` takes the branch when `cond` is true and otherwise skips
the two bytes. Every IF opcode goes through it, except the four listed in
the README.

**Calls.**

- **Stack.** The call stack is 8 deep. A call on a full stack drops the
  oldest entry (`opcall`).
- **`RESUME`** returns from a call and does nothing at depth 0.
- **`END` (opcode 0)** returns when the depth is above 0 and otherwise
  restarts the program at offset 0 (`opresum`).

**Randomness.** `GET RANDOM` stores `rand(99) + 1`, and `GET RANDOM TO n`
stores `rand(n) + 1`.

### The battle loop (`simexec.c`)

`run_one_tick(state)` is one `simexec()` call, and `state.tick_count`
counts these calls. One call runs passes over the roster until a pass in
which at least one tank acted. Each pass works as follows:

1. **Stall timer.** `stalltm` goes up by one.
2. **Each tank in roster order:**
   - **Skip it** if its R_ISDEAD is set. On the fast pass (`simflip`
     set), also skip it unless it carries the Accelerator and its wait is
     at most `CY_FASTPASS` (10). A tank without the Accelerator therefore
     runs only on every other pass.
   - **If its wait is above 0,** decrement the wait and go on to the next
     tank.
   - **Otherwise the tank acts:**
     - If it stands on its destination, it fetches one opcode and runs
       it. A byte of 108 or more is reported (`Error()`, printed for the
       first few) and skipped.
     - If its shield is up, it burns fuel (`usefuel`).
     - If it has fuel, and its scanner is under 100% damage with a
       non-zero `SCANANGLE`, it follows its scanner lock (`scnlock`).
       With fuel, it also takes one move step (`tnkmove`). If the lock
       was followed or the tank moved, and the scanner test holds, the
       eight tracked distances are recomputed (`tnkdist`).
3. **Death sweep.** If any tank acted, `simkill` runs.
4. **Fast-pass flag.** `simflip` flips. The call ends if any tank acted.

After each call the driver asks `state.simover()`, as `simidle()`
(`simchar.c`) does.

**Stall limit.**

- **Reset.** Only two things reset `stalltm` to 0: a move step (reached
  whenever a tank still has a destination to go to, even if the step then
  bounces off something) and a shot that passes its gates.
- **Limit.** At `STALL_MAX` = 5120 passes the battle ends as a
  stalemate.
- **Tick budget.** The Python tick budget (`--max-ticks`) only guards
  against runaway loops; a battle that hits it isn't scored.

### Setup (`batlset.c`, `fldrnd.c`, `fldok.c`, `simstrt.c`, `rstbatl.c`)

Every battle starts from a freshly loaded map. The HQ code 83 is painted
on each start square whose row isn't 0. Then, for each tank in roster
order:

- **Registers.** All registers are cleared except R_WINS. The program
  counter, stack depth and wait are reset. The heading is 0 (north).
- **Start square.** A fixed start square (`positions=`) is used if one is
  given. Otherwise `fldrnd` places the tank:
  1. Up to 500 tries of `rand(62) + 1` for the row, then the same for the
     column.
  2. If none of those squares is valid, the first valid square in
     row-major order within rows and columns 1-62.

  `fldok` rejects a square that:
  - holds another tank,
  - is one of the two start squares,
  - has a code in the `noenter` list, or
  - has a code in the `nostart` list.

  If no square is valid, setup fails with `InvalidBattlefield` (the
  game's "Invalid Battlefield").
- **Part-derived registers:**
  - `SCANANGLE`: 4 for scanner 10, otherwise `(n-1) % 3 + 1`.
  - `SCANRANGE`: 20, 35 or 50 for scanners 1-3, 4-6 and 7-10.
  - `FUELLEVEL`: fuel cells × 10.
  - `TANKNUM`: the place nibble.
  - `TANKWEAPON`: the weapon part.
  - `KITSLEFT`: 4 with a Repair Kit.
  - `REMOTESLEFT`: 4 with a Launcher.
- **Fuel clock.** It starts at `cpuspd[drive]` and is not doubled for the
  Energy Miser.
- **Destination.** Set to the tank's own square (`clrdest`).
- **Team tanks** (team 1 or 2): `ALLYHQX/Y` is set to the own team's
  start square and R_COMMLINK is switched on, with or without a CommLink
  item. The tank is counted into `tmlive[team]`.
- **Tanks without a team** are counted into `tmlive[0]`.

After the roster, `numlive` is set to the number of tanks, and `stalltm`,
`simflip` and `simkey` are cleared.

**Teams.** A `SimState` accepts only teams 0, 1 and 2. The `places=`
argument sets the place nibbles. Without it, team tanks are numbered 1,
2, ... per team as `savesim.c` numbers them, and tanks without a team get
place 0.

**Series.** In a series, `wins=` carries R_WINS over from the previous
battle, and the RNG runs on without being reseeded.

### Fuel (`usefuel.c`)

Each `usefuel()` call subtracts 3 from the tank's clock. When the clock
reaches 0 or less:

1. The clock is refilled from `cpuspd[drive]`, doubled with the Energy
   Miser.
2. One unit of fuel is burnt.

A tank that burns its last unit drops its shield and is booked out of the
battle: `tmlive[team]` goes down, the tank is appended to `killist`, and
`numlive` goes down. R_ISDEAD is not set. Such a tank:

- stays on its square and can still be hit;
- keeps executing opcodes;
- can no longer move, turn, rotate, scan, fire or raise its shield,
  because all of those check the fuel.

Where `usefuel()` is called:

| Call site | Calls |
|-----------|-------|
| Each acting pass with the shield up | 1 |
| Move step | 2 |
| Shot | 2 |
| Scan or detect | 1 |
| Turn or rotate | 1 |
| LOCK, JAM, LAUNCH | 1 each |
| RAISE or LOWER SHIELD | 1 |
| A repair that fixes something | 2 |

### Damage (`usefuel.c` tnkhurt, hittnk)

`tnkhurt(tank, reg, amt)` damages one register:

1. `amt >>= clsred[class - 1]`, using the class table
   `0 0 0 2 0 2 1 2 1 1`.
2. The hit is `rand(amt) + 1`, so 1 to `amt`.
3. The hit is added to the register, and the total is capped at 100.

When INTDAMAGE or ARMORDAMAGE reaches 100 and R_ISDEAD is still clear,
R_ISDEAD becomes DEAD_HIT.

A shot that hits a tank (`hittnk`) calls `tnkhurt` once for each of the
registers INT, ARMOR, TREAD, WEAP and SCAN, in that order. The amount
comes from `hitdmg[row][weapon]`:

| Register | Piercing | Explosive | HEAT | Laser | Turbo laser | Gauss | Plasma | Nuke |
|----------|---------:|----------:|-----:|------:|------------:|------:|-------:|-----:|
| INTDAMAGE | 10 | 15 | 18 | 23 | 28 | 15 | 40 | 61 |
| ARMORDAMAGE | 8 | 10 | 23 | 28 | 40 | 56 | 23 | 61 |
| TREADDAMAGE | 4 | 10 | 15 | 18 | 35 | 15 | 45 | 45 |
| WEAPDAMAGE | 4 | 10 | 15 | 10 | 15 | 15 | 61 | 45 |
| SCANDAMAGE | 4 | 10 | 15 | 10 | 15 | 61 | 61 | 45 |

If the target's shield is up, each amount is first shifted right by
`shldsft[weapon]`: 3 for weapons 1-3, 2 for 4-5 and 1 for 6-8. A nuke
has no area effect. (The row comments on `HIT_DAMAGE_RAW` in `config.py`
name the rows in a different order; the code applies them in the order of
this table.)

### Deaths (`simkill.c`, `explode.c`, `fldset.c`)

A tank dies through damage or through `SELF DESTRUCT`, which only sets
DEAD_HIT. It keeps running until the end of the pass. The sweep after a
pass in which a tank acted then handles each tank marked DEAD_HIT:

1. R_ISDEAD becomes DEAD_GONE.
2. The tank's square becomes TR_BLAST (81), unless its class is water, in
   which case it keeps its code. The rewrite also drops the tank bit.
3. The tank is booked out of the live counts, unless it had already run
   dry.

The wreck (81) is class 3: tanks can drive over it, but it stops shots.

`fldset` writes a terrain code and then restores the tank bit if a tank
whose R_ISDEAD isn't negative still stands on the square. It never
restores the bit on code 83. `tnkhere` finds a tank on a square unless its
R_ISDEAD is negative, so DEAD_HIT tanks and tanks without fuel are still
found.

### Movement and turning (`tnkmove.c`, `movshld.c`, `oprot.c`)

`MOVE FORWARD/BACKWARD n` sets the destination n squares along the
heading, clipped to 0-63, and costs a wait of 40 (`setdest`). After that,
each acting pass with fuel takes one step (`tnkmove`):

1. **Can it move?** If TREADDAMAGE is 100 or more, or the tank has no
   drive part, the move is cancelled (`clrdest`).
2. **Step.** One square toward the destination on each axis.
3. **Costs.** Two `usefuel()` calls; `stalltm` is reset. The wait becomes
   `40 + mvcost[class] + cpuadj[drive]`:
   - `mvcost` = `0 5 10 0 5 5 0 10 5 5 0`
   - `cpuadj` = `0 8 4 0 -3 -6 -7 -10 -13 -17 -20`
4. **Another tank on the square:** the mover takes ARMOR 3, INT 2 and
   TREAD 1; the tank already there takes ARMOR 7, INT 4 and TREAD 2. The
   move is cancelled.
5. **Otherwise, by the square's terrain class:**

| Class | Damage to the mover | What happens |
|-------|---------------------|--------------|
| 3 | None | The tank moves on |
| 2 | ARMOR 2, INT 25, TREAD 4, unless `amphib[class]` (classes 2, 5, 8, 9, 10) | The tank moves on |
| 4 | ARMOR 5, INT 2, TREAD 3 | Then `rand(4)`: 1-3 cancels the move; 0 crushes the trees to 80 and the tank moves on |
| 5 | ARMOR 3, INT 2, TREAD 2 | Then `rand(4)`: 1-3 cancels; 0 turns the square into crater 79, **HQs included**, with no change to the live counts (the original's dead `t == TR_HQ` test) |
| 6 | ARMOR 9, INT 7, TREAD 6, SCAN 3, WEAP 3 | The move is cancelled |

When the tank moves, the new square gets the tank bit before the old
square loses it.

**TURN, ALIGN TANK, ROTATE and ALIGN SCANNER.**

- **Cost.** Each costs a wait of 16, even when refused.
- **Turning the tank** needs TREADDAMAGE under 100, a drive part and
  fuel. It then burns fuel once and sets TANKDIR, and also R_DRAWDIR (the
  drawn turret).
- **Rotating the scanner** needs WEAPDAMAGE under 100, a weapon part and
  fuel. It then burns fuel once and sets SCANDIR and R_DRAWDIR.
- **Headings.** They are taken mod 8. Headings toward a square come from
  `dirto()`, masked with 7, so the tank's own square counts as heading 7.

### Firing (`dofire.c`, `fireops.c`, `usefuel.c` hitfld)

Every FIRE opcode ends in `dofire(row, col)`:

1. **Gates.** Fuel is burnt twice. The shot is then refused if
   WEAPDAMAGE is 100 or more, the tank has no weapon, has no fuel, or has
   its shield up.
2. **Stall and wait.** `stalltm` is reset, and the wait is set by weapon:
   50 for weapons 1-3 and 8, 30 for 4-5, 40 for 6-7.
3. **Walk.** The target is clipped to the map, and the shot walks at most
   **four** `stpline` steps from the tank toward it. It stops on a square
   with a tank on it, or with terrain of class 3 or higher. A target
   further away is never reached.
4. **Hit.** The square where the walk ends is hit: `hittnk` if a tank is
   there, otherwise `hitfld`. So a shot that ends on open ground always
   leaves a crater.

What each FIRE opcode aims at:

| Opcode | Target |
|--------|--------|
| FIRE AT TANK DIRECTION / SCANNER DIRECTION | The square 4 steps along the heading |
| FIRE AT ENEMY | ENEMYX/Y |
| FIRE AT CLOSEST OBJECT | OBJX/Y |
| FIRE AT OBSTRUCTION | OBSTACLEX/Y |
| FIRE AT ENEMY HQ | ENEMYHQX/Y |
| FIRE AT x y | The given square |

`hitfld(row, col)` changes the terrain the shot ended on:

- class 6 (walls) and class 2 (water): no change;
- code 83 (HQ): becomes 84, and a team loses its HQ (see *HQs*);
- bridges 90 and 91: become water 52;
- anything else: becomes crater 79.

### HQs

HQs exist only where a `.SIM` file gives start squares. Ad-hoc line-ups,
`--eval` and tournaments have none, and the game's evaluation zeroes its
start squares as well (`simstrt.c`). The rules:

- **Placement.** Each start square gets code 83 at setup, and no tank is
  placed on a start square.
- **Team registers.** Team tanks start with `ALLYHQX/Y` set to their own
  team's start square.
- **Losing an HQ.** A **shot** that ends on code 83 sets `tmlive[1] = 0`
  if the square is team 1's start square. For any other square with code
  83, including one drawn into the map, it sets `tmlive[2] = 0`.
- **Crushing an HQ.** Driving into an HQ square only makes a crater (see
  *Movement*); the team keeps its HQ.
- **Scanning.** `SCAN FOR ENEMY HQ` finds a code-83 square in line of
  sight. For a tank without a team any such square counts; a team tank
  accepts only the other team's start square.
- **IF tests.** `IF CLOSEST OBJECT / OBSTRUCTION IS ENEMY / ALLY HQ`
  compare OBJX/Y or OBSTACLEX/Y with the matching start square, and are
  always false for a tank without a team (`ifobj.c`).
- **End of battle.** A team whose live count is 0 ends the battle only
  when no tank without a team is still in it (see *End and scoring*). Its
  surviving tanks get no win. If the count went negative, because a tank
  of that team left the battle in the same pass, they do get a win.

This replaces the old "HQ ownership" logic: the simulator has no nearest-
tank assignment of HQs and no team renumbering.

### Scanning (`doscan.c`, `cansee.c`)

The three `SCAN FOR` and three `DETECT OBSTRUCTION` opcodes all call
`doscan(what, lastreg)`. The answer goes into four registers, from
`lastreg` downward:

| Opcode | `lastreg` | Type | Distance | Row | Column |
|--------|-----------|------|----------|-----|--------|
| SCAN FOR CLOSEST OBJECT | OBJTYPE | OBJTYPE | OBJDIST | OBJY | OBJX |
| SCAN FOR ENEMY TANK | ENEMYTYPE | ENEMYTYPE | ENEMYDIST | ENEMYY | ENEMYX |
| SCAN FOR ENEMY HQ | RANDOMNUM | (not written) | ENEMYHQDIST | ENEMYHQY | ENEMYHQX |
| DETECT OBSTRUCTION (all three) | OBSTACLETYPE | OBSTACLETYPE | OBSTACLEDIST | OBSTACLEY | OBSTACLEX |

1. **Before the sweep:**
   - SCANMODE is set to the scan kind (1-6).
   - A detect costs a wait of 4. A scan costs 8 and also clears the lock.
   - The four answer registers are cleared; an HQ scan leaves RANDOMNUM
     alone.
   - Fuel is burnt once.
   - A scan then stops if the scanner is at 100% damage, isn't fitted, or
     the tank has no fuel. Detects have no such check.
2. **Heading and number of lines:**
   - Scans use SCANDIR. They walk `SCANRANGE` lines of table
     `SCANANGLE`, halved with the shield up and doubled on a diagonal
     heading.
   - Detects walk 3 lines of table 0. The heading is the operand (mod 8),
     TANKDIR, or SCANDIR, depending on the opcode.
   - R_DRAWDIR is set to the heading.
3. **The walk.** Both ends of each line start at the tank's square and
   are moved by the table deltas, clipped to the map. The line is then
   walked one square at a time from end 1 to end 2. The **first**
   qualifying square in walk order is the answer. It need not be the
   nearest one. The sweep stops early once both ends lie on the same
   map edge.
4. **What qualifies:**
   - **A square with a tank on it** (not the scanning tank) counts only
     for object scans, enemy scans and detects:
     - A detect accepts any tank and reports type 7 (`OB_TANK`).
     - An object or enemy scan skips team-mates; a tank without a team
       treats every other tank as an enemy. It reports
       `tank number + 128`.
     - An enemy scan also needs a clear line (`cansee`): no tank and no
       class 4 or higher on the squares the walk visits between the two,
       the scanner's own square excepted. Which squares those are depends
       on which end the line is drawn from — see *Line of sight is not
       symmetric* below.
   - **Squares without a tank:**
     - An object scan accepts class 3 or higher and reports the class.
     - An HQ scan accepts code 83, as described under *HQs*, and needs a
       clear line.
     - A detect accepts class 2 or higher and reports the class.
     - An enemy scan ignores terrain.
5. **The answer:** the Chebyshev distance from the tank, the row and the
   column.

`tnkdist` recomputes eight distances after moves and lock updates:
OBJDIST, ENEMYDIST, OBSTACLEDIST, ALLYDIST, ALLYENEMYDIST, COPYDIST,
COPYENEMYDIST and ENEMYHQDIST. Each is measured from the matching X/Y
pair; if the X register is 0, the distance is 0.

The `IF ... WITHIN WEAPON RANGE` tests for the enemy tank, the closest
object and the enemy HQ are true for a distance of 1-4. The matching
`BEYOND` tests are true for 0 (nothing found) or more than 4.

### Line of sight is not symmetric (`cansee.c`, `dofire.c`)

**`cansee(a, b)` and `cansee(b, a)` are different questions, and on a
wooded map they give different answers about one pair of squares in
eleven of those that are visible at all.** This is not a rounding
nicety; it decides battles, and the tank in §8 of `TANK_COMPARE.md` is
built around it.

`cansee` does not walk a line of its own. It calls `stpline`, and
`stpline` computes the next square **from the destination**, not from
the point it is at. Along the major axis it places the moving point
`n - 1` squares back from the destination, and it rounds the minor axis
with

```c
m = (n * dx + (dy >> 1)) / dy;      /* dy >= dx; the other arm swaps them */
```

where `dy = abs(sr - dr)` and `dx = abs(sc - dc)` are the whole span of
the line. The `(dy >> 1)` is a round-to-nearest, and it is measured from
the destination end. Swap the two squares and the same line is rounded
from the other end, so the walk visits a different set of squares. There
is no tie-break that makes the two agree.

The worked case, from AUSTIN and from the battle that prompted the rule:

| From | To | First square walked | Tile | Class | Answer |
|---|---|---|---|---:|---|
| (row 45, col 52) | (44, 50) | (45, 51) | 54 | 4 | **blocked** |
| (row 44, col 50) | (45, 52) | (44, 51) | 24 | 1 | **clear** |

Both are `dy = 1`, `dx = 2`, so the column is the major axis and
`m = (1*1 + 1) / 2 = 1` either way — but `m` is added to the
destination's row, and the two destinations are one row apart. Two
squares apart, and one tank can see the other while the other cannot see
back.

**How common it is.** Sampling the five offsets (0,3), (1,2), (2,5),
(3,3) and (1,7) from every square of the 62x62 interior that the offset
keeps on the board — 17,574 square pairs per map, each tested both ways
with an empty board, so only terrain blocks:

| Map | Asymmetric pairs | Share of all sampled pairs | Share of the pairs visible at least one way |
|---|---:|---:|---:|
| AUSTIN | 1,015 of 17,574 | **5.78 %** | 9.12 % (of 11,131) |
| HOUSTON | 224 of 17,574 | **1.27 %** | 1.41 % (of 15,861) |
| SMALL | 68 of 17,574 | **0.39 %** | 1.28 % (of 5,330) |

AUSTIN is the wooded map and the worst of the three; SMALL blocks most
lines both ways (only 30.1 % of the sampled pairs are clear at all), so
it has few lines left to disagree about. The rate rises with the density
of class-4-and-up terrain, not with the size of the board.

**What this does to the opcodes.** Every way a tank has of *finding*
another tank goes through `cansee`, and the one way it has of *hitting*
one does not:

- **SCAN FOR ENEMY TANK** reports a tank only when
  `cansee(scanner, target)` clears the line (`doscan.c`); SCAN FOR ENEMY
  HQ has the same gate.
- **LOCK SCANNER** never calls `cansee` itself (`lokscan.c`); it locks
  whatever ENEMYTYPE or OBJTYPE holds, which for an enemy lock is what
  such a gated scan put there.
- **The per-pass lock tracking** re-runs
  `cansee(TANKY, TANKX, target y, target x)` from the holder's own
  square on every acting pass and drops the lock the moment it fails
  (`scnlock.c`).
- **`dofire` walks its own `stpline` from the firer** and stops at the
  first tank or terrain of class `TT_DEBRIS` (3) or above — a *lower*
  bar than `cansee`'s `TT_TREES` (4), on a line drawn from the other
  end.

So **a tank can be shot from a square it cannot see out of**, and no
number of scan headings will help it: sweeping asks the question that
has already been refused. The one route to an enemy's square that never
asks `cansee` is the remote: `launscn.c` walks the roster for a live
non-team-mate and writes its true square into ENEMYX/ENEMYY, with no
line-of-sight test anywhere in the function.

Reproduce with a port of `stpline` and `cansee` straight out of
`cansee.c` over `load_battlefield('disk/AUSTIN.FL')`; the simulator's own
`omega_sim.sim.opcodes._helpers.cansee` agrees with such a port on all
35,148 calls per map.

### Scanner lock, listener, jammer (`lokscan.c`, `scnlock.c`, `trnface.c`, `simthen.c`, `ifscan.c`, `jamscan.c`)

- **LOCK.** It burns fuel, then needs the Scanner Lock item and
  SCANDAMAGE and WEAPDAMAGE other than 100. It reads OBJTYPE after an
  object scan or ENEMYTYPE after an enemy scan, and does nothing for
  other scan kinds or an empty type. The lock value in R_SCANLOCK is:
  - for a tank: `(type & 15) | 0x10` after an object scan, or `| 0x20`
    after an enemy scan;
  - for anything else: `type | 0x80`.

  A successful LOCK costs a wait of 5.
- **Following the lock.** Each acting pass, a tank that holds a lock
  checks it:
  - A non-tank lock is dropped.
  - A tank lock is dropped if the scan's type register is now 0, the
    target's R_ISDEAD is set, or the line to the target is blocked.
  - Otherwise the target's square is copied into ENEMYX/Y (or OBJX/Y),
    and SCANDIR is pointed at it (`calcdir`).

  Dropping a lock (`unlscn`, also UNLOCK) clears R_SCANLOCK and sets the
  wait to 5, but only if the tank has the Scanner Lock item.
- **IF BEING SCANNED and IF NOT BEING SCANNED** both need the Listener;
  without it, both answer false. With it, the tank counts as being
  scanned when some tank's R_SCANLOCK is non-zero and has this tank's
  number in its low nibble.
- **JAM** burns fuel. With a Jammer, it clears every R_SCANLOCK whose low
  nibble names this tank, clears the tank's own lock, and costs a wait of
  8.

### CommLink (`comlink.c`, `fireops.c`)

- **ON/OFF** set R_COMMLINK, but only for a tank with the CommLink item.
  They cost no wait. Team tanks start with it on.
- **TRANSMIT code.** The sender needs the item, R_COMMLINK on and a team.
  Every other team-mate that has the item, has R_COMMLINK on and has
  R_ISDEAD clear receives:
  - ALLYX/Y (the sender's square) and ALLYDIR;
  - ALLYENEMYX/Y and ALLYENEMYDIR (the sender's ENEMYX/Y);
  - ENEMYHQX/Y, if the sender has a non-zero ENEMYHQX;
  - ALLYCODE = code, and ALLYNUM = the sender's **place**.

  The receiver's distances are then recomputed.
- **COPY DATA** copies registers 29-36 to 48-55, ALLYCODE to COPYCODE,
  and ALLYNUM to COPYNUM.
- **CLEAR DATA** zeroes registers 29-38, which includes KITSLEFT and
  REMOTESLEFT. This is an original bug.

All three need the CommLink item.

### Other items

| Item | Rule |
|------|------|
| **Shield** (`movshld.c`) | RAISE burns fuel, then needs the item and fuel; costs a wait of 10. LOWER burns fuel, needs the item, costs 5. While up: fuel is burnt each acting pass, the tank can't fire, scans walk half the lines, and incoming hits are reduced (see *Damage*). |
| **Repair Kit** (`repair.c`) | With a kit left: one kit is used up. If the chosen register is non-zero, it drops by `rand(16) + rand(16) + 5` (not below 0); this costs a wait of 60 and 2 fuel burns. |
| **Launcher** (`launscn.c`) | Burns fuel, then needs the item and a remote left. Uses one up and picks an enemy (a tank not on the caller's team, or on no team, with R_ISDEAD clear). Sets SCANMODE to 2, ENEMYX/Y, ENEMYDIST and ENEMYTYPE (`tank + 128`, or 0 if the distance is 0); costs a wait of 15. The choice has the lagged-distance bug described in the README. |
| **Energy Miser** | Doubles the fuel clock on each refill. |
| **Accelerator** | Also runs on the fast pass (see *The battle loop*). |

### End and scoring (`simctl.c`, `endbatl.c`, `simchar.c`)

`simover()` ends the battle when any of these is true:

- `numlive <= 1`;
- `stalltm >= 5120`;
- no tank without a team is still in the battle (`tmlive[0] <= 0`), and
  team 1's or team 2's count is at most 0.

`endbatl()` scores the battle in two steps:

1. **Wins.** Unless the battle stalled, every tank whose R_ISDEAD is
   clear, that has fuel, and whose team count is non-zero gets R_WINS + 1,
   capped at 100. A stalemate pays nobody.
2. **Places.** A tank that is not in `killist` finishes first (place 0).
   The j-th tank to leave the battle, by death or by running dry,
   finishes `min(6, numtank - j - 1)`.

`SimState.endbatl()` returns the places. `sim_runner.update_sim_rankings`
adds them to `tkranks` and increments `numbatl`.

In the game, a series continues until the battle count reaches the
setting. The next battle reloads the map and runs `batlset` again
(`rstbatl.c`); only R_WINS carries over.

### RNG (`rand.c`)

The generator is `rseed = rseed * 27941 + 1` on 32 bits. `rand(n)`
returns `(rseed & 0x3fffffff) / ((0x3fffffff + n) / n)`; for `n <= 1` it
returns 0 and doesn't advance the seed. `n` is a signed 16-bit value.

The game seeds the generator once, from XBIOS `Random()`, and never
again. Accordingly:

- **Without `--seed`,** `rng.seed()` takes 24 random bits from the
  system.
- **With `--seed`,** the generator is seeded once, before the first
  battle.
- **Tournaments** reseed it for every match (`seed + k`) so that matches
  are independent. The game has no tournaments; this is the tool's own
  choice.

Draws from the generator happen in:

- `tnkhurt`: one per damaged register;
- the `rand(4)` after hitting trees or a house in `tnkmove`;
- `fldrnd` at setup;
- `repair`: two;
- `GET RANDOM` and `GET RANDOM TO`.

Their order matches the C, and the tests check it.

## Compiler and listings

`tools/ccl/compiler.py` ports the game's parser, and the table at the top
of the file maps each Python method to its C file (`prserr.c`, `pline.c`,
`pstep.c`, `pargs.c`, `ptokstr.c`, `plabref.c`, `plabfix.c`,
`wrtsym.c`).

**How a statement is parsed.**

- **State walk.** A statement starts in state 0 of `SYNTAX.DAT`. The
  parser takes the first entry that fits the current token and never
  backtracks.
- **Operands.** Operand classes check and emit their operands: CONST8,
  CONST64, VARNUM, VAR, ASSIGN, COND, KEY, LABEL and XY pairs.
- **Numbers.** Numbers are stored as `atoi & 0x7f`.
- **User variables** get slots in the order they first appear. A 33rd
  variable is an error.
- **System variables** are stored as `0x80 | (48 + register)`.

**Labels and program size.**

- **Calls.** `THEN DO` and `THEN GOSUB` set bit 15 of the label.
- **Forward references** are chained through their placeholder bytes and
  patched when the label is defined.
- **Limits.** A program may be up to 2048 bytes. The symbol table holds
  112 entries of 14 bytes, shared by labels and variables.
- **Numeric labels.** The game's quirk is kept: a reference to a numeric
  label of two or more digits is never resolved.

**Writing the tank.** `tank_writer.build_tank_file` appends the four zero
bytes and writes the header. `check_credits` applies `crdchk` from
`authscr.c`: all five parts must be chosen, and the parts and special
items must fit the budget of 1000 credits per clearance level (15000 from
level 10 on).

**Corpus checks.**

- **Designs.** The shipped `.DSN` designs compile to the shipped `.TNK`
  files. The one exception is two variable bytes in CONTROLL
  (`test_ccl_game_corpus.py`), and the two cannot be reconciled. Its
  one-letter variables `D` and `I` are stored as `0x9F` and `0xDC` where
  a clean compile of the shipped source gives `0x80` and `0x81`; the 23
  operand bytes that carry those two variables are the only difference
  in the program, and the header follows only through the checksum byte.
  Neither stored byte is one this parser can produce:
  `0x9F` is user variable 31 where `pemit` numbers the first variable 0,
  and `0xDC` is `ENEMYHQDIST` in six assignment slots, which `pasgvar`
  refuses outright. The same 406 bytes ship on the ST, Amiga and
  Macintosh disks, so CONTROLL.TNK is one master asset built by
  something that is not this parser, and the `.DSN` beside it is a
  later, cleaner transcription of the same program. At run time the
  mismatch bites: `opval` reads `0xDC` as `tr_reg[0x5C − VAR_SYS]`
  (`ENEMYHQDIST`) but `opset` writes it to `tr_reg[R_USER + (0xDC & 31)]`
  (user variable 28), so CONTROLL's `I = n` statements and its
  `IF I = n` tests never meet and its repair routine never repairs.
- **Round trip.** Every shipped `.TN` recompiles from its own listing to
  the same program (`test_ccl_tn_roundtrip.py`).

**Listings.** `tools/disasm.py` ports `shwcode.c`. It prints each
opcode's `NEW_SYN.DAT` text, with the operand and system-variable names
from `txtres.c`. Branch targets get `L####` labels (or `LABL-n`, as in
the game), and a `.SYM` file supplies real names. `formatter.py` turns a
listing back into CCL source that compiles to the same program. It names
only the offsets the program actually branches to, offset 0 included: a
label nothing references would still take one of `plabela.c`'s 112
symbol-table slots, and `moretanks/rafkiss5.tnk` is written right up to
that limit (93 branch targets and 19 user variables).

## Tools

- **`battle.build_state`** loads the tanks and the map and builds a
  `SimState`. With a seed, it reseeds the game RNG (and Python's
  `random`, which the simulation doesn't use).
- **`battle.run_headless_battle`** runs `run_one_tick` until `simover()`
  or the tick budget. On a normal end it calls `endbatl()` and returns a
  `BattleResult`:
  - `winners`: the roster slots that got a win;
  - `placings`: the finishing places;
  - `stalled`: the battle ended at the stall limit;
  - `timed_out`: the tick budget ran out; the battle wasn't scored;
  - `winner_team`: 1 or 2 if all winners are on that team, −1 if nobody
    won, and 0 for a timeout or winners without a team;
  - a `TankOutcome` per tank, with its `alive` (still in the battle),
    `destroyed`, `fuel`, damage, `won`, `place` and `wins`.
- **`sim_runner.run_sim_file`** runs a series over a `.SIM` line-up. It
  seeds the generator once, carries R_WINS over and updates the
  `SimConfig` in memory. `main.py` doesn't save the file.
- **`tournament.run_tournament`** plays each unordered pair `rounds`
  times, swapping the roster order in odd rounds.
- **`replay`** saves the seed, line-up, tick budget, a hash of each
  tank's program and the outcome, and checks that a re-run matches.
- **`trace.VmTracer` and `render/code_trace.LiveCodeTrace`** attach to
  `state.trace_hook`. The VM calls the hook before each opcode it
  dispatches, and only when the hook is set.

## Rendering

- **`renderer.py`** (SDL2) and **`web_renderer.py`** (PIL) draw the same
  layout from `_layout.py`: the tactical view, per-tank status (fuel,
  damage, special items, scan data), a minimap or satellite view, and the
  optional code panel.
- **Shots and explosions.** The simulator queues visual events for them:
  `SimState.add_visual_event` and `add_visual_trail`, advanced once per
  tick. These events are for display only.
- **`web_server.py`** serves the page and its endpoints:
  - `GET /` (the page), `GET /frame.png` and `GET /state.json`;
  - `POST /control` for pause, tank selection, satellite view, speed and
    the code view.

  It runs the battle in a background thread and moves on to the next
  battle of a series by itself.

See [PLAYFIELD_RENDERING.md](PLAYFIELD_RENDERING.md) for details.

## Verification and tests

- **`verification/cfull.py`** is a second, independent model of the scan,
  detect, lock and conditional handlers, written from `recon/omega/*.c`.
  It uses signed byte registers and the raw bytes of the image's tables.
- **`verification/brute4.py`** runs random scenarios through both that
  model and `omega_sim`. After each handler it compares every register,
  the wait, the stack, the program counter, the live counts, the key and
  the map; a match prints `bad 0`.
- **`verification/brute_lock.py`** does the same for the per-pass lock
  step.
- **`tests/test_c_*.py`** check the loop, setup, end and scoring
  (`test_c_battle_loop.py`); the RNG, damage and deaths
  (`test_c_foundations.py`); movement and combat
  (`test_c_move_combat.py`); and scanning and the remaining handlers
  (`test_c_scan_cond.py`, which includes its own port of `doscan.c`
  working on the raw `SCANTBL.DAT` bytes).
- **The rest of the suite** covers per-opcode behaviour and cycle costs,
  the file readers, the compiler and disassembler against the shipped
  corpus, `.SIM` scoring, tournaments, replays, golden battles at fixed
  seeds, and the front ends.
- **Unit-test helpers.** `tests/opcodes/_common.py` builds small
  synthetic states.
- **Seeding.** `tests/conftest.py` reseeds the RNG before each test.

## Differences from the game

These are the places where the Python code knowingly differs:

- **Reading past the program.** `read_byte` wraps the program counter to
  0 at the end of the program; the C would read on into the memory that
  follows. Programs end with four zero bytes, and `END` (opcode 0)
  restarts the program at depth 0, so a program normally never gets that
  far.
- **`Error()`** reports are printed (the first 10 of each battle) and
  counted, and the battle continues. The game waits for a key.
- **A lock on a tank number the roster doesn't have** is treated as a
  lost lock. The game would read past its roster; no program can produce
  such a lock.
- **Additions.** The tick budget, visual events, trace hooks, tournaments
  with per-match seeds, and replay records are not part of the game.

# OMEGA Python Simulator

A Python reimplementation of the battle simulator of **OMEGA** (Origin
Systems, 1989, Atari ST). In OMEGA you design a cybertank (chassis, fuel,
drive, weapon, scanner and special items) and program it in CCL, the
Cybertank Command Language; the compiled program then fights other tanks
on its own. This package runs those programs against each other, with or
without graphics, so tanks can be compared in large numbers of battles.

## Where the rules come from

The rules follow the C reconstruction of `OMEGA.PRG` in
[`../recon/omega/`](../recon/omega/), which rebuilds the original program
byte for byte. That C code is the reference for everything the simulator
does; the handlers and the tests cite the C file they follow (for example
`simexec.c`, `doscan.c`, `usefuel.c`). The simulator started out from a
Ghidra decompilation and the player manual. Where either of those
disagrees with the C, the C is what counts.

The simulator also keeps the original's bugs, because they change how
tanks behave. The notable ones:

- **`IF FUEL IS REMAINING`, `IF FUEL IS EMPTY`, `IF WEAPON IS FUNCTIONAL`
  and `IF WEAPON IS NOT FUNCTIONAL` never branch.** Their handlers don't
  step over the two label bytes, so those bytes run next as opcodes
  (`simthen.c` hasfuel/nofuel, `ifops.c` wpnok, `ifnot.c` nwpnok).
- **`IF ALLY TANK n IS ACTIVE/INACTIVE` lands two bytes past its label**
  when it branches: every matching team-mate calls `branch()`, and then the
  program counter is advanced by 2 anyway (`simthen.c`). `n` is the ally's
  place within the team.
- **`CLEAR COMMLINK DATA` zeroes ten registers**, starting at ALLYX. The
  last two are KITSLEFT and REMOTESLEFT, so the tank loses its remaining
  repair kits and remote scanners (`fireops.c` comclr).
- **`LAUNCH REMOTE SCANNER` doesn't pick the nearest enemy.** Its distance
  test measures the tank already chosen instead of the candidate. In
  practice it settles on the first live enemy in roster order and reports
  a distance that belongs to a different tank (`launscn.c`).
- **A tank that drives over an HQ turns it into a plain crater** (79). No
  team loses its HQ that way, because the HQ test compares the terrain
  class, not the terrain code (`tnkmove.c`). Only a shot that hits the HQ
  counts (`usefuel.c` hitfld).

## Features

- All 108 opcodes (0-107). Opcode bytes 108-255 are reported and
  skipped, as in the game.
- The game's battle loop: passes over the roster, the Accelerator's fast
  pass, the stall limit, fuel clocks, the death sweep, and the end test and
  scoring (`simexec.c`, `simctl.c`, `endbatl.c`).
- The game's random number generator (`rand.c`). With `--seed`, runs are
  reproducible.
- Scanning and detection that walk the rays in `SCANTBL.DAT`
  (`doscan.c`), plus scanner locks, the jammer, the listener and CommLink.
- Teams 0 (no team), 1 and 2, with HQ squares from a `.SIM` file.
- Series of battles, in which the win counter (R_WINS) and the `.SIM`
  finishing-place table carry over from battle to battle; a
  clearance-evaluation mode; round-robin tournaments.
- A CCL compiler that follows the game's parser, driven by `SYNTAX.DAT`.
  It writes `.TNK` and `.SYM` files. A disassembler and a formatter turn a
  compiled tank back into CCL.
- Three front ends: an SDL2 window, a browser view and a headless mode.
  Both graphical front ends can show the opcodes each tank is running
  (`--show-code`).

## Requirements

- Python 3 (tested with 3.14 and 3.15).
- **Pillow**, for the tile graphics and the font. `main.py` loads them in
  every mode except tournaments, including `--headless`.
- **PySDL2** and **pysdl2-dll**, only for the SDL2 window.
- The original game files in `disk/` (included).

The tests need none of those: they run on the standard library alone.

```bash
pip install -r requirements.txt   # PySDL2, pysdl2-dll, Pillow
pip install pytest                # optional; the tests also run under unittest
```

All commands below run from the `Omega_Python/` directory.

## Quick start

```bash
# SDL2 window
python3 main.py --tank1 OGRE --tank2 EIDOLON --battlefield AUSTIN --speed 5 --scale 3

# Browser view: open http://127.0.0.1:8765
python3 main.py --tank1 OGRE --tank2 EIDOLON --web --web-port 8765

# Headless, reproducible
python3 main.py --headless --tank1 OGRE --tank2 EIDOLON --seed 42

# Two teams
python3 main.py --headless --tank1 OGRE --tank2 EIDOLON --tank3 PANDA --tank4 MIRAGE \
    --teams 1,1,2,2 --battlefield AUSTIN --seed 7

# A series of battles, and the clearance evaluation (2 tanks, 10 battles)
python3 main.py --headless --tank1 OGRE --tank2 EIDOLON --battles 20 --seed 1
python3 main.py --headless --tank1 OGRE --tank2 EIDOLON --eval --seed 1

# A .SIM line-up (roster, teams, HQ squares, battlefield)
python3 main.py --sim SCOUTSTR --headless --battles 3 --seed 7

# Round-robin tournament
python3 main.py --tournament OGRE,EIDOLON,PANDA,MIRAGE --tournament-rounds 2 --tournament-matrix

# Record a battle, then check that it replays identically
python3 main.py --headless --tank1 OGRE --tank2 EIDOLON --seed 42 --record battle.json
python3 main.py --replay battle.json
```

A headless battle prints the number of ticks, the winners and, for each
tank, one of three states: `ALIVE`, `DEAD` (destroyed) or `EMPTY` (out of
fuel, which also takes a tank out of the battle). The line also shows the
tank's finishing place and its win count.

### Controls

The SDL2 window and the browser view take the same keys, except where the
table says otherwise. In a series, both views move on to the next battle
by themselves after a short pause.

| Key | Action |
|-----|--------|
| Space | Pause/resume. In the SDL2 window, after a battle in a series: go on to the next battle at once |
| Tab | Follow the next tank |
| S | Satellite (whole-map) view |
| C | Show or hide the code view (needs `--show-code`) |
| + / = and - | Faster / slower |
| Esc | Quit (SDL2 only) |

With `--show-code`, the code view replaces the minimap with the most recent
opcodes of the tank being followed, disassembled as they run. Both views
also have a **CODE: ON/OFF** button for it.

## main.py options

`main.py` has four modes: a battle, a `.SIM` line-up, a tournament and a
replay.

**Line-up**

| Option | Default | Meaning |
|--------|---------|---------|
| `--disk-path DIR` | `./disk` | Game files |
| `--tank1` ... `--tank8 NAME` | | Tanks for an ad-hoc battle (at least two). Names have no extension |
| `--teams T1,T2,...` | all `0` | One team per tank: `0` (no team), `1` or `2` |
| `--battlefield NAME` | `AUSTIN` | Map, without extension |
| `--sim NAME` | | Take the roster, teams, HQ squares and map from `NAME.SIM` instead. Can't be combined with `--tankN` or `--teams` |
| `--battles N` | `1` | Battles in a row. R_WINS, and a `.SIM` file's placings, carry over |
| `--eval` | off | Clearance evaluation: `--tank1` and `--tank2` only, no teams, no HQs, 10 battles |

**Running**

| Option | Default | Meaning |
|--------|---------|---------|
| `--headless` | off | No display. Prints the result: the last battle's for `--tankN`, a scoreboard for `--sim` |
| `--seed N` | random | Seeds the game's RNG once, before the first battle |
| `--max-ticks N` | `1000000` | Safety limit per headless battle (the game has none). A battle that reaches it isn't scored |
| `--record FILE` | | Write a replay record: `--headless`, `--tankN`, one battle; needs `--seed` |
| `--replay FILE` | | Re-run a record and compare the results: every tank's state, the winners, the finishing places, the stall flag, the start squares and the placement; exits 1 on any difference |
| `--speed N` | `5` | Ticks per frame in the SDL2 and browser views |
| `--scale N` | `3` | Pixel scale in the SDL2 and browser views |
| `--web`, `--web-host`, `--web-port` | off, `127.0.0.1`, `8765` | Serve the battle to a browser instead of opening a window |
| `--show-code` | off | Enable the code view |

**Tournament** (always headless)

| Option | Default | Meaning |
|--------|---------|---------|
| `--tournament A,B,...` | | Tanks for a round robin |
| `--tournament-all` | off | Every `*.TN` in the top level of `--disk-path` |
| `--tournament-rounds N` | `2` | Matches per pair. Roster order alternates between rounds |
| `--tournament-matrix` | off | Also print who beat whom |

Tournament details:

- **Map.** Matches use `--battlefield`.
- **Setup.** Each match is set up like an evaluation battle: two tanks,
  neither on a team, and no HQs.
- **Seeding.** Match `k` reseeds the RNG with `seed + k`. The seed is 42
  unless `--seed` is given.
- **Scoring.** A win scores 1 point and a battle nobody wins scores ½.
  A stalemate (the stall limit) or a timeout (`--max-ticks`) scores ¼.

### Finding tank files

- **By name.** A name given with `--tankN` or `--tournament` is looked up
  as `NAME.TN`, then as `NAME.TNK`. Each is searched for in `--disk-path`
  first, then in its `USER/` folder. Letter case doesn't matter.
- **In a `.SIM` roster.** Each tank is loaded as `NAME.TNK` from the
  `.SIM` file's own folder (the game's rule). If that file doesn't exist,
  the tank is looked up by name as above.
- **Checks.** Every tank file is checked as `ldtnk.c` checks it. A wrong
  version byte, a file shorter than its stored length or a bad checksum
  stops the run with an error.

## Tools

```bash
# Listing of a compiled tank (the NEW_SYN.DAT texts the game prints)
python3 -m omega_sim.tools.disasm_cli OGRE
python3 -m omega_sim.tools.disasm_cli HUNTER --sym disk/USER/HUNTER.SYM   # names from a .SYM
python3 -m omega_sim.tools.disasm_cli EIDOLON --game-labels --no-labels   # LABL-n labels, as the game prints them
#   --optional: also print optional words;  --with-pad: also list the 4 trailing zero bytes

# Tank -> CCL source that compiles back to the same program
python3 -m omega_sim.tools.ccl_format_cli OGRE > ogre.ccl

# CCL (.CCL/.CAP) or a design (.DSN) -> NAME.TNK + NAME.SYM
python3 -m omega_sim.tools.ccl_compile_cli disk/USER/HUNTER.CCL -o /tmp/HUNTER.TNK -v --emit-map
python3 -m omega_sim.tools.ccl_compile_cli disk/USER/VIPER.DSN -o /tmp/VIPER.TNK
python3 -m omega_sim.tools.ccl_compile_cli --tank-class 10 --fuel-cells 7 --drive-system 1 \
    --weapon 6 --scanner 10 --special-items 1,0,2 --clearance 10 MYTANK.CCL

# Parts, special items and an opcode histogram
python3 -m omega_sim.tools.inspect_cli OGRE --histogram

# Opcode trace of a short battle, optionally with the CCL source line next to each opcode
python3 -m omega_sim.tools.trace_cli --tank1 OGRE --tank2 EIDOLON --ticks 300 --only OGRE --seed 1
python3 -m omega_sim.tools.trace_cli --tank1 HUNTER --tank2 EIDOLON --source HUNTER=disk/USER/HUNTER.MAP

# Tournament (same engine as main.py --tournament; the seed defaults to 42)
python3 -m omega_sim.tools.tournament_cli OGRE EIDOLON PANDA MIRAGE --rounds 4 --matrix
python3 -m omega_sim.tools.tournament_cli --all --rounds 2 --quiet
```

[`TANK_COMPARE.md`](TANK_COMPARE.md) is a round robin of every tank on the
disk — 46,800 battles among the thirteen Origin designs, then a second
54,600-battle run that adds APEX, this project's own tank — with how each
tank's program plays and what the parts do. Its scripts are in
[`docs/tank_compare/`](docs/tank_compare/).

Compiler notes:

- **Output.** The compiler adds the game's four trailing zero bytes and
  writes the `.SYM` beside the `.TNK`; `--no-sym` skips the `.SYM`. The
  game needs that `.SYM` to test-run or evaluate a tank.
- **Parts.** A `.DSN` design supplies its own parts. Without one, the
  compiler uses class 10, 7 fuel cells, drive 1, weapon 6, scanner 10 and
  no special items, and the `--tank-class` ... `--special-items` options
  override single parts.
- **Budget.** `--clearance` checks the chassis against that clearance
  level's budget, as the game does.
- **Includes.** `INCLUDE` capsules are searched for in the source's folder
  and in each `--include-dir`.
- **Source map.** `--emit-map` writes a `.MAP` file that maps each
  program offset to its source line. The format is this project's own and
  is what `trace_cli --source` reads.

## Tests

```bash
python3 -m unittest discover                  # 978 tests, standard library only
python3 -m pytest -q -p no:cacheprovider      # the same suite, where pytest is installed
python3 verification/brute4.py 300 1          # prints "bad 0" when the simulator matches the C
python3 verification/brute_lock.py 300 1      # scanner-lock step
```

**The suite.** The `tests/test_c_*.py` files check the battle loop,
setup, movement, combat, scanning and the conditionals against the C. The
rest of the suite covers:

- every opcode's operands and cycle cost
- the file readers
- the compiler: the shipped `.DSN` designs compile to the shipped `.TNK`
  files, and the shipped tanks compile back from their listings
- the disassembler, the `.SIM` scoring, tournaments and replays
- golden battles at fixed seeds
- the front ends

`tests/conftest.py` reseeds the RNG before every test.

**Verification scripts.** `verification/` holds a C-style model of the
scan, detect, lock and conditional handlers, written directly from
`recon/omega/`. The two scripts compare that model with `omega_sim` on
random scenarios; see [verification/README.md](verification/README.md).

## Game data

| Location | Contents |
|----------|----------|
| `disk/*.TN` | O.S.I. tanks: BUSTER, DINKY, DUCKY, EIDOLON, INTREPID, MIRAGE, OGRE, PANDA |
| `disk/*.FL`, `disk/USER/*.FLD` | Maps AUSTIN, HOUSTON, SMALL (64×64) |
| `disk/USER/` | Example tanks APEX, HUNTER, SCOUT, STRIKER and WANDER (`.CCL` source plus the compiled `.TN`, `.SYM` and `.MAP`). Also VIPER (`.DSN`, `.TNK`), `.CAP` capsules, and the line-ups `ORIENTAT.SIM` and `SCOUTSTR.SIM` |
| `disk/RESOURCE/` | `.DSN` designs next to the `.TNK` files the game built from them |
| `disk/SCANTBL.DAT` | Scan rays |
| `disk/SYNTAX.DAT`, `disk/NEW_SYN.DAT` | Compiler parse table; opcode texts for listings |
| `disk/*.TLB`, `OMEGA.FON`, `*.BTX` | Graphics, font, texts |
| `moretanks/` | 382 further `.tnk` files, used by the listing tests |

For the file formats, the code structure and the simulation rules, see
[ARCHITECTURE.md](ARCHITECTURE.md).

## License

This is a reverse-engineering project for preservation and research. OMEGA
is copyright Origin Systems, Inc. (1989); the files in `disk/` come from the
original Atari ST release.

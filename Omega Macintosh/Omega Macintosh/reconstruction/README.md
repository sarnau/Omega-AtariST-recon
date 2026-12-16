# Omega source reconstruction (Macintosh)

**What this covers.** An incremental, evidence-led reconstruction of the
Macintosh Omega executable, currently the core of the cybertank p-code virtual
machine, its scheduler, its fuel model, the battlefield map, the mover's whole
decision, the damage routine, deaths, the stall counter, the scanning half of
a battle pass, firing -- what a round does, from the two fuel charges to the
crater -- the seven FIRE statements that order one, the sweep engine
`doscan()` with the six scan statements over it, the end of a battle --
`endbatl()` and the driver that scores it -- the thirteen heading statements,
what sets a battle up and what happens between battles --
`batlset()`, the random placer `fldrnd()`, `savesim()`, `simval()`,
`rstbatl()` and the series through `batlcur`/`batltot` -- plus a host harness
that runs a real `.TNK` file over a real battlefield through a RUN of battles
and prints the scoreboard, **the whole of the opcode table** (the last two
slots, 66 and 67 in decimal, closed it, so a tank's program can ASK about what
the rest of it already does and say it in every form the editor can emit),
and now **the geometry the simulation depends on and the sound contract**:
the tactical viewport's arithmetic -- `vwtop`, `vwleft`, `inview`, `fldvis`,
`fldxy`, `fldin`, the option word behind them and `setclip`'s own clamping --
together with `sndfx`'s return answer. It is a partial reconstruction: **all
108 opcodes are implemented**, which is the battle engine's whole statement
table but still not the engine.

**THE VIEWPORT SLICE IS NOT A RENDERER.** What went in is the arithmetic the
SIMULATION turns on -- whether a square is visible (which is what decides
whether both movers animate and therefore whether `tnkfire()` does anything at
all), where a square sits on the pane, and what
`if (!sndfx(SFX_BLAST)) delay(32L)` is answered with. **All the drawing is
still untouched**: the screen scaler `scalexy`, the display size `scrhigh` and
`scrwide`, `mapcell`, `mapset`, `drwdisp`, `fldrdw`, `shwtank`, `drwtank`,
`drwshot`, `Tdraw`, the tile blitter, the menus and the sound samples are all
named host seams, and QuickDraw is not reconstructed anywhere. What else
remains unlifted is the UI, the rest of sound, and the `.SIM` file write.

**What it is based on.** Originally: a Ghidra decompilation of
`../OMEGA_flat.bin`. As of this revision, also: direct 68000 disassembly of
that image, and `recon/omega/` — the byte-identical C reconstruction of the
Atari ST `OMEGA.PRG`, which `make -C recon omega-prg` rebuilds exactly.

**How much is verified.** Every Macintosh address the code cites has been
disassembled and compared with its Atari ST counterpart; the correspondence is
line for line. That is recorded in
[`GHIDRA_TRUTH_AUDIT.md`](GHIDRA_TRUTH_AUDIT.md), which also lists the **five
defects the re-audit found in `src/`** — most importantly that the system
variable indices for X and Y were swapped in `include/omega_ccl_vm.h`, which
sent every `MOVE` to the wrong square. All of them are now fixed, and each one
fails a test if it comes back; that file records what they were.

This directory is deliberately separate from `../files/omega_src`, an earlier
draft that contains useful hypotheses but is not buildable or verified. That
draft also carries the swapped drive/fuel fields corrected in
`../OMEGA_Bytecode_Reference.md`.

## The ST reconstruction is evidence about the Macintosh

The two releases are the same C program with different back ends. This is
established, not assumed — the Macintosh string pool contains 695 of the ST
binary's 903 literals verbatim, the Macintosh tank record has exactly the ST's
`struct tnkrec` offsets, and routine after routine in CODE 7 disassembles to
the ST module body. `../OMEGA_Extraction_Report.md` sets out the evidence.

The practical consequence for this directory: a behaviour question should be
answered by reading `recon/omega/` and then confirming the answer at the
corresponding Macintosh address, rather than by reading decompiler output. The
ST work showed decompiler output misleading on exactly this kind of question —
inverted boolean returns, and a wrong model of the Comm-Link — and the same
traps are present here. The five defects the re-audit found were all of that
shape.

## First implemented boundary: the p-code VM core

`src/ccl_vm.c` implements the parts with a direct Macintosh basis:

* operand decoding (`0x2A1E8`);
* big-endian label decoding (`0x2A28A`);
* conditional true/false PC handling (`0x2B572`);
* branch-or-gosub (`0x2B53E`) and the `DO` push with its overflow shift
  (`0x2B4BE`);
* explicit `DO` and `RESUME` control flow (`0x2B530`, `0x2C4EE`);
* assignment, add and subtract (`0x2C120`, `0x2C148`, `0x2C17C`) over the
  original's clamp-and-mask store (`0x2A24C`);
* the general conditional (`0x2BDF6`) and its comparison helper (`0x2A336`);
* distance and bounded random (`0x2B434`, `0x2B490`, `0x2B4A6`) — the first
  operand of `GET DISTANCE` is the **column**, and `rand()` answers 0..n-1, so
  `GET RANDOM` is 1..99 and never 100;
* movement destination (`0x2C2A8`) and **all thirteen heading statements** --
  turning (`0x2C8BA`..), scanner rotation (`0x2C53A`..), the two "turn to a
  square" forms (`0x2C972`, `0x2C5D2`), the three "face a stored pair" forms
  (`0x2C932`, `0x2C952`, `0x2C5B2`) and the two ALIGN forms -- over `opturn`
  (`0x2AAAE`) and `oprot` (`0x2AA5A`) with the original's own guards on the
  part, the damage register and fuel, and over `dirto()` (`0x2EA20`), whose
  answer is 8 for due north and -1 for the same square and is folded with
  `& 7` by both movers, so a tank told to face its own square faces
  north-west;
* raising and lowering the shield (`0x2C384`, `0x2C286`);
* the two ALIGN forms (`0x2B1CA`, `0x2B1DE`), which read the *other* mover's
  heading register and hand it to `opturn` / `oprot`; both movers also write
  `R_DRAWDIR`, the drawn turret heading, because `tnkturn` (`0x5BF4`) and
  `tnkrot` (`0x5B42`) put every `INVSet` outside their visibility guard;
* the two Comm-Link data statements (`0x2B266`, `0x2B236`), with the shipped
  game's bug where CLEAR runs over ten registers and so wipes the repair kits
  and the remote scanners;
* four of the original's defective conditional handlers as compatibility
  behaviour.

`src/ccl_vm.c` also carries `operand.c`'s per-part tables, each by raw index:
`cpuspd[]`, `mvcost[]`, `cpuadj[]`, `amphib[]`, `clsred[]`, and -- new with
firing -- `hitdmg[]`, `hitreg[]` and `shldsft[]`, the three a hit is computed
from. Those three, and `distreg[]` with them, were confirmed against the
Macintosh **DATA resource** (`../files/omega_extract_all/other/DATA_0.bin`)
rather than taken from the ST on trust; earlier revisions recorded that A5
initialised data was unavailable, which is true of `../OMEGA_flat.bin` and
false of the extraction beside it.

Not implemented, and therefore an error rather than invented logic: everything
else. **All 108 opcodes** are in -- the table is COMPLETE as of this
revision -- and they are reached through two
functions rather than one: `omega_ccl_execute_opcode` covers those a register
file and the special-item array are enough for, and the scheduler in
`src/simulation.c` covers the seven FIRE statements, the six scan statements,
`BEEP`/`BREAK`, `TRANSMIT` and the eight predicate IF forms that need the
roster, the start squares or the keyboard, which need the grid, the roster or
the display. In the original all 108 are one `optab[]`; the split is the
host's. ~~The two slots still out are 66 and 67 in decimal~~ -- those two are
**in as of this revision**: `ifadd` (`0x2BE34`, ST `0x1A8A2`) and `ifsub`
(`0x2BE7E`, ST `0x1A8FA`), optab entries 571 and 572.  They carry **no
defect**: `ifops.c` writes the add form with both operand fetches inside one
expression and the subtract form with a temporary, because subtraction is not
commutative and the evaluation order would change the answer -- and both
compilers chose LEFT TO RIGHT, so the two releases agree and the only
observable half of that asymmetry, `ifsub`'s minuend, is pinned.  The defect
the defects row names under `66`, `67` is the ALLY TANK pair, which is
hexadecimal for slots 102 and 103 and has been in since the predicate-IF
revision; reading that row as decimal is what once put a phantom defect
against these two.

`optab[]` itself is now readable. It is 108 longs at A5 `-524`, indexed with
`asll #2` at `0x2D450`, and every long is a jump-table pointer, so
`../omega_symbols.txt` numbers them: **`optab[i]` is jump-table entry
505 + i**. Entry 505 is `0x2C51C` (`RESUME`, slot 0), entry 612 is `0x2B204`
(`opbreak`, slot 107) and entry 613 is outside the table -- 108 entries
exactly. All nineteen of `recon/omega/fireops.c`'s statements land on the slot
that module's header gives them, and so does every handler this directory had
already identified by other means. A slot number here no longer rests on the
ST source alone. The six scan slots -- 10, 13, 20, 36, 37 and 58 -- were read
straight out of it: the 108 longs are in the DATA resource at file offset
`0x106C`, `0x00000FEA` up to `0x00001342` in steps of eight, which are the
jump-table displacements of entries 505..612 and nothing else. That run is
perfectly regular, so it identifies itself without the neighbouring-table
trick the DATA resource usually needs.

## The sweep engine and the six scan statements

`doscan()` (`0x2AB06`, 1350 bytes, one `link %fp,#-38` frame) is the body of
all six, and the largest single routine in `src/`. `src/simulation.c` carries
it and the six one-line statements over it:

| slot | optab entry | address | statement | call |
| --- | --- | --- | --- | --- |
| 10 | 515 | `0x2B2BC` | `DETECT OBSTRUCTION AT <n>` | `doscan(4, 16)` |
| 13 | 518 | `0x2C5F2` | `SCAN FOR ENEMY HQ` | `doscan(3, 45)` |
| 20 | 525 | `0x2C602` | `SCAN FOR THE CLOSEST OBJECT` | `doscan(1, 8)` |
| 36 | 541 | `0x2B2DC` | `DETECT OBSTRUCTION AT TANK DIRECTION` | `doscan(5, 16)` |
| 37 | 542 | `0x2B2CC` | `DETECT OBSTRUCTION AT SCANNER DIRECTION` | `doscan(6, 16)` |
| 58 | 563 | `0x2C612` | `SCAN FOR THE ENEMY TANK` | `doscan(2, 12)` |

Those six are the ONLY callers of `0x2AB06` in the whole Macintosh image --
six `jsr %pc@` and no jump-table entry at all, so it is private to its file,
exactly as `recon/omega/scnfor.c` says of the ST. Three things came out of the
slice worth putting here:

* **`SCANTBL.DAT` is the same file on both platforms**, byte for byte (md5
  `7aba2b1aeda0618ced5febe1c4b3724f`, 1024 bytes, and the Amiga's too). So
  the ray book needed no re-derivation -- only `rdscan()` (`0x26E16`) and the
  walk. The suite reads both copies and compares them.
* **A DETECT is not a scanner statement.** Every refusal in the engine is
  inside the `what < 4` arm, so `DETECT OBSTRUCTION` answers with the scanner
  wrecked, with no scanner fitted and with the tank dry. It charges 4 cycles
  against a scan's 8, leaves the scanner lock alone, sweeps a fixed three
  rays of angle row 0, and never scrolls the tactical view.
* **Registers 2 and 3 are not what `doscan.c`'s local names suggest.**
  `batlset` (`0x2D0BA`, the derivation at `0x2D1B2`) derives both from the
  SCANNER part: register 3 gets
  `4` for part 10 and `(n - 1) % 3 + 1` otherwise, an ANGLE CODE of 1..4, and
  register 2 gets 20, 35 or 50, a RANGE. `doscan` then scales register 3 by
  `asll #4` to pick one of `scantbl[]`'s five fan rows and uses register 2 as
  the ray COUNT. The ST module calls the first `range` and the second `n`,
  which is what reads backwards; the registers are named for what the player
  sees.

`tnkrot()` (jump-table entry 102, `0x5B42`) and `drwstep()` (entry 78,
`0x5CE4`) are the animation the sweep plays and are seams here -- but
`tnkrot`'s closing `INVSet(tank, 62, dir)` is outside its drawing guard, so
`R_DRAWDIR` is written on every sweep and is reproduced. It is the one
register a `DETECT OBSTRUCTION AT <n>` changes besides its own answer block,
and it is not `R_SCANDIR`. The same `INVSet` is reached from the heading
statements, and as of the heading revision all thirteen of them write it too;
`tnkturn` (`0x5BF4`, entry 92) has two of its own at `0x5CB6` and `0x5CD2`,
registers 19 and 62, also outside its guard.

## The end of a battle: `endbatl()` and the driver

Everything above steps a battle; this is what finishes and scores one.
`endbatl()` (`0x2D56A`, 272 bytes, one `linkw %fp,#-4` frame) sits between
committed `simover()` (`0x2D540`) and `simval()` (`0x2D67A`), which is the
file order `recon/omega/endbatl.c` records for the ST's `0x1c7a4`. It has
**one caller in the whole image** and it is not in the jump table: the single
`jsr %pc@(0x2d56a)`, at `0x26D5C`, inside `simidle()`
(`0x26D36`..`0x26E14`), the battle screen's idle step. `omega_simidle()` is
that routine's scoring half --

```
simexec()                                        0x26D4C
if (simover())                                   0x26D52
        endbatl()                                0x26D5C
        batlcur = batlcur < 99 ? batlcur + 1 : 0  0x26D60
```

-- and the rest of it is in as of the series revision:
`simval(3)` (`0x26D72`), the `.SIM` rewrite behind
`prtkind == PK_SIM && simmode != SM_TEST` (`0x26D80`), and the branch at
`0x26DAA` -- `rstbatl()` for another battle, or `nxtscr = SCR_PROMO` on the
evaluation screen, or the message box that clears `simrun` and `simstep`.
`statdrw()`, `drwdisp()`, `mapblnk()`, the message box itself and `nxtscr`
stay seams. `src/main.c` drives that loop and prints the scoreboard, so
`make run` plays a three-battle RUN rather than stepping a fixed number of
passes.

What `endbatl()` does is two passes and a counter:

* **the win** -- unless the stall counter has reached `STALL_MAX`, every tank
  still standing, still fuelled, and whose side still has a tank alive
  collects one `R_WINS` (register **40**, what `promo.c` prints as "%d out of
  10 victories"). The write goes **through `INVSet`**, so a victory count is
  clamped to 0..100 exactly like a damage register;
* **the place** -- `killist[]` is the roll of the dead in the order they died,
  and `memchr()` says where a tank is in it. Not in it means it survived and
  finished first; otherwise the tank that died j-th finished
  `min(6, numtank - j - 1)`, so **the first to die comes last** and everybody
  past seventh shares the seventh of `tkranks[]`'s columns;
* **the battle** -- `numbatl++`.

Three things came out of the slice worth putting here:

* **`memchr()` here is Origin's, not the C standard's, and the difference
  decides every tank's rank.** `0x15036`, jump-table entry 369: it takes
  `(pointer, LENGTH, value)` -- `moveal %fp@(8)`, `movew %fp@(12)`,
  `moveb %fp@(15)` -- and answers an **index**, or the length when the value
  is absent. That last part is the whole trick: "not in the roll" has to come
  back as a number past the end, or nothing can tell a survivor from the first
  casualty. A reconstruction written against `<string.h>` compiles, runs and
  ranks everybody wrongly. `memset` in the same module is `(p, n, c)` for the
  same reason.
* **A stalemate pays nobody, against the same number that declared it one.**
  The guard at `0x2D56E` reads the same `simstat.stalltm` and the same `5120`
  that `simover()` reads at `0x2D548`. The ranking pass is outside the guard,
  so a draw is still ranked and still counted.
* **`commons.h`'s `simcpu` record is now confirmed outright.** Four of its
  fields appear in these 272 bytes and all four A5 offsets agree: `numtank`
  at `-2176` (+0), `numbatl` at `-2174` (+2), `tkteams[]` at `-2037` (+139)
  and `tkranks[15][7]` at `-2009` (+167), the stride read off `mulsw #7,%d0`.
  Before this slice the directory had only ever needed the record's first
  byte.

`endbatl()` **resets nothing** -- `stalltm`, `numlive`, `tmlive[]` and
`killist[]` all survive it, because `rstbatl()` is what clears them for the
next battle and `rstbatl()` is a seam. Calling it twice scores the same battle
twice, which is the original, and the driver test does exactly that.

## The tactical viewport: the geometry, not the drawing

`src/viewport.c` is the arithmetic of the 9x9 tactical window and `sndfx`'s
answer, and it is where this directory's boundary with rendering now sits.
Twelve routines, all in CODE 2 except `setclip` and the metrics behind it, all
matched against the `recon/omega` module of the same name:

| routine | Macintosh | entry | ST module | what it answers |
|---|---|---|---|---|
| `optinit` | `0x5034` | — | `optinit.c` | the display options at battle start |
| `optchk` | `0x5060` | — | `optchk.c` | are ALL of these option bits set |
| `optset` | `0x5098` | — | `optset.c` | turn option bits on or off |
| `inview` | `0x5134` | — | `inview.c` | is a square inside the 9x9 window |
| `vwleft` | `0x51E0` | 100 | `vwleft.c` | `max(curcol - MAPVIEW / 2, -3)` |
| `vwtop` | `0x51F6` | 76 | `vwtop.c` | `max(currow - MAPVIEW / 2, -3)` |
| `fldxy` | `0x5250` | — | `fldxy.c` | a square's screen pixel origin |
| `fldvis` | `0x542E` | — | `fldvis.c` | `!optchk(OPT_NOGRAPH) && inview(y, x)` |
| `fldin` | `0x5636` | — | `fldin.c` | is a screen point inside the map pane |
| `sndfx` | `0x4EA4` | 80 | `sndfx.c` | 0 when sound is off, `(BYTE) -1` when it played |
| `setclip` | `0xA930` | 285 | `setclip.c` | the clip rectangle's clamp and its empty rule |
| `max` | `0x14DC2` | 386 | `minmax.c` | Origin's `max`, read at last |

Four things are worth knowing before reading the code.

**The window is clamped at the near edge only.** `vwtop` and `vwleft` are
`max(centre - 4, -3)` and nothing else -- eight instructions each, no second
compare -- so the window may start three squares above and left of the board
and may also run off its bottom and right without limit. Adding the far clamp
is the likeliest "correction" anyone will make here, and
`test_the_viewport_clamps_only_at_the_near_edge` is written to fail when they
do.

**`fldxy` adds one to the row and nothing to the column**, so it answers a
square's LOWER edge vertically and its LEFT edge horizontally. That is why
`tnkfire` builds a centre as `(y - 4, x + 4)` and then puts the two 4s back the
other way round for the glyph it finishes with.

**With animation off nothing is ever visible.** `fldvis` tests
`optchk(OPT_NOGRAPH)` first and branches past `inview`, so with the bit set it
answers 0 for every square on the board. That single fact is why both movers
skip their animation, why `explode()`'s five frames never run and why
`tnkfire()` returns at once -- it is the routine the whole "a headless
reconstruction IS the original with animation off" argument rests on, and
`tnkfire` consults it directly. Note that `optinit`, the game's own battle
start, leaves the bit CLEAR: the equivalence is with the original as the
player sets it.

**`sndfx`'s answer has exactly one reader, and it is not reachable headless.**
Five of the six callers in either image discard it; the sixth is
`if (!sndfx(SFX_BLAST)) delay(32L)` inside `tnkfire`, inside
`if (fldvis(row, col))`. The contract is reconstructed because it is the
routine's whole content, and it is named as a seam rather than claimed as a
rule. An unrecognised effect number reports an error and still answers that it
played.

`setclip` went in as far as its own arithmetic goes -- the two clamps at zero,
the two at the screen edge and the degenerate rule that stores four zeroes
rather than an inverted rectangle -- while `scalexy` (`0xE5E2`), `scrhigh`
(`0x9B50`) and `scrwide` (`0x9B62`) are the screen scaler and the display size
and stay named seams behind `OmegaScreenSeams`. The scaler is deliberately not
reconstructed.

## Third boundary: the battlefield, the mover and the damage

`src/field.c` is `fldmap[64][64]` and the routines over it: `onmap`
(`0x510A`), `fldclr` (`0x5182`), `clrtnks` (`0x505A`), `tnkat` (`0x545C`),
`fldset` (`0x558E`), `tnkmov` (`0x5DF0`), `fldok` (`0x63BE`), `fldocc`
(`0x6BDE`), `tnkhere` (`0x2A976`), `fldclip` (`0x2A6EE`), `terrtyp[]` and
`rdfld`. The first eight
addresses are in **CODE 2**, not CODE 7 — the Macintosh build put the
battlefield engine there and `tnkmove` calls into it through the A5 jump
table, which is how `jsr %a5@(666)` became `fldset`. The audit explains the
arithmetic.

A cell holds the terrain code in bits 0..6 and "a cybertank stands here" in
bit 7. `fldset` bounds the code to 0..95 and the square to the map, rewrites
the whole byte -- which clears the occupancy bit -- and then puts the bit back
by asking `tnkat`, except for code 83, the start marker, whose squares must
not be left flagged. `fldok` answers whether a tank may stand on a square, and
its third argument chooses between the mover's question (a tank number, whose
own square is allowed) and the placer's stricter one (-1, which also refuses
`nostart[]`). `fldok` is **not** in the battle mover's path on either
platform; `tnkmove` reads the occupancy bit and `terrtyp[]` itself.

`omega_simulation_advance_tank` is now the whole of `tnkmove` (`0x2CBE8`): the
two refusals that cost nothing, `stepto`, the two fuel charges, the `tr_wait`
recharge from `mvcost[]` and `cpuadj[]`, the tank-on-tank collision, the five
terrain classes with their damage, the one-in-four crush, and `tnkmov` to
carry the occupancy bit across. The `try_move` sink it used to inject all of
that through is gone. `omega_tnkhurt` is `tnkhurt` (`0x2A4B8`), which is what
makes the damage registers move at all: the amount is shifted by the target's
chassis class, randomised to 1..amt, added and capped, and `R_ISDEAD` is
marked only for the internals and the armour. `omega_simkill` is what acts on
that mark, at the end of the pass -- see below.

**One original defect is reproduced on purpose.** `tnkmove`'s `t == TR_HQ`
test can never match, because by then `t` holds the terrain class and not the
code, so a crushed headquarters becomes an ordinary crater and the strength
word behind it is never wiped. `test_crushed_hq_becomes_a_plain_crater` fails
if anybody repairs it.

The battlefields are real: `AUSTIN.FL`, `HOUSTON.FL` and `SMALL.FL` on the
Macintosh disk are byte-identical to the Atari ST's, and both `make run` and
the suite load them.

## Second boundary: the fuel model

`omega_ccl_use_fuel` is `usefuel` (`0x2A3C6`), disassembled and matched against
`recon/omega/usefuel.c` line by line: three ticks off the tank's interpreter
clock per call, a refill from `cpuspd[]` by the **drive** part when the clock
runs out — doubled by the Energy Miser — and one unit of `FUELLEVEL` burnt
then and only then. `omega_ccl_vm_load_fuel` is `batlset.c`'s setup, where the
level is the fuel part times ten and the *first* clock is **not** doubled.

The charge that empties the tank drops the shield and books the tank out of
`tmlive[]`, `killist[]` and `numlive` — the same three lines `simkill()` uses,
and the reconstruction has them once — but
it does **not** kill it. The tank stays on the map, still blocks and can be
shot, and the interpreter keeps running its program. It simply stops moving
and scanning, which (because an opcode is fetched only at the destination)
freezes a program that was part way through a move. Getting this wrong for
years is why the audit spells it out.

The simulation drives the two points `simexec.c` has: a raised shield spends
one charge on every pass the tank acts, and the whole movement and scanning
block sits inside `if (FUELLEVEL)`. The mover's step spends two charges, and
spends them before the square is examined, so a refusal from the world layer
costs the same as a step that lands.

The roster bookkeeping is the world layer's, so it reaches the VM as a
callback, in the same style as the movement and turning sinks.

The VM uses program-relative offsets rather than host pointers, which keeps it
deterministic and safe on a 64-bit host while preserving the observable
program-counter behaviour.

Note on naming: the original calls this language OCPL, and the compiled form
p-code. "CCL" throughout this directory is a reconstruction name, coined before
the ST work; it is kept only so the C identifiers stay stable.

## Fourth boundary: deaths and the stall counter

`omega_simkill` is `simkill` (`0x2C9B0`), the death sweep the scheduler runs
once at the end of every productive pass (`0x2D4E4`), after the whole roster
has had its turn. A tank whose `R_ISDEAD` is **positive** — `DEAD_HIT`, the
mark `tnkhurt()` leaves — gets `DEAD_GONE` written straight into the register,
is blown up through `omega_explode` (`explode`, `0x5F34`, in **CODE 2**), and
is booked out of `tmlive[]`, `killist[]` and `numlive` if it was still
operational. The direct store matters: `INVSet` clamps to 0..100 and would
turn -1 into 0, so the original does not use it there and neither does this.

`omega_explode` is the map half of `explode.c`: the square comes out of the
tank's own registers 23 and 22, becomes `TR_BLAST` 81 unless its terrain class
is water, and is written through `fldset()` — which is what frees the square,
because `fldset()` rewrites the whole cell byte and then asks `tnkat()`
whether to put the occupancy bit back, and `DEAD_GONE` went in first. The
five-frame explosion animation behind it is rendering and is a seam.

**`R_ISDEAD` is now the only death state there is.** `OmegaSimTank::dead`, the
host flag an earlier revision kept beside it, is gone. The register's two
readers disagree on purpose and both are reproduced: the scheduler (`0x2D36C`)
skips any non-zero value, so a doomed tank stops running at once, while
`tnkat()`/`tnkhere()` skip only a negative one, so the same tank goes on
blocking its square and taking hits until the sweep.

`simstat.stalltm` (A5 `-846`, and the word that located the whole 48-byte
status record) counts passes since anything happened: cleared at battle start
(`0x2D326`), bumped once a pass (`0x2D34A`), cleared by a move (`0x2CC88`) —
after the fuel is spent and before the square is read, so a step a wall turns
back still counts. `omega_simover` is `simover` (`0x2D540`), the test against
`STALL_MAX` 5120. The battle **driver** that would act on it — `runsim.c`'s
loop and `endbatl()` (`0x2D56A`) — is out of scope and is not reconstructed,
and so is `dofire()`, the other routine that clears the counter.

## Fifth boundary: firing

`omega_dofire` is `dofire` (`0x2B04C` = `recon/omega/dofire.c`), the body the
seven FIRE statements share. It burns **two** fuel charges before it tests
anything, so a refused shot still costs them; then it refuses outright, with
nothing else spent, if the weapon is at `DMG_MAX` (`0x2B05C` -- a signed
`cmpib`/`bge`, so a weapon at 99 still fires at full effect), the weapon part
is absent, the tank is dry, or **its own shield is up**. A tank cannot shoot
out from behind its shield, and that is the trade `RAISE SHIELD` buys.

Past the refusals it clears `simstat.stalltm` -- a shot counts as something
happening -- and charges `tr_wait` by weapon class: weapons **1, 2, 3 and 8**
cost `CY_SHELL` 50 and fire shot kind 0, **4 and 5** cost `CY_BEAM` 30 and
fire kind 3, **6 and 7** cost `CY_GAUSS` 40 and fire kinds 1 and 2. The nuke
sharing an arm with the three shells is read off the switch table at
`0x2B09C`, not guessed from the weapon list.

**The range is a walk, not a test, and this is the thing to know about
firing.** `fldclip` (`0x2A6EE`) pulls the asked-for square onto the board --
so a FIRE off the map is not refused, it is aimed at the edge -- and then the
round walks at most **four** `stpline` steps from the tank's own square and
lands wherever it got to. A FIRE ten squares away craters the square four
along the line; the target is never touched and the shot is charged in full.
The walk stops early at a tank or at terrain of class `TT_DEBRIS` or above, so
a wreck or a wood is cover and water is not. One consequence falls out of the
same shape and is reproduced: a tank that fires at its **own** square shoots
itself, because `stpline` writes nothing once the walk has arrived.

`omega_hittnk` is `hittnk` (`0x2A56A`) and `omega_hitfld` is `hitfld`
(`0x2A64A`), the other two functions of `usefuel.c` -- which is now complete.
A round on a tank applies the five rows of `hitdmg[]` for the **firing** tank's
weapon to registers 17, 25, 24, 28 and 4 through `tnkhurt`, each shifted right
by `shldsft[wpn]` when the **target's** shield is up. A round on terrain
leaves walls and water exactly as they are, turns codes 90 and 91 into water,
and craters everything else.

**`hitfld` is the crushed-HQ line written correctly.** The mover's `t ==
TR_HQ` can never match; `hitfld`'s switch dispatches on the frame slot that
still holds the terrain *code*, so shelling a headquarters really does turn it
into the ruin and really does wipe its side's strength word. Driving over one
does not. Both are in, and
`test_hitfld_shells_the_headquarters_down` sits beside
`test_crushed_hq_becomes_a_plain_crater`.

`tnkfire` -- jump-table entry 88, `0x57C0` in CODE 2, 782 bytes, =
`recon/omega/tnkfire.c` (ST `0x20b44`; note that that file's header is
*titled* `DRWSHOT.C`, which is a different module in the same tree, at
`0x209c2`) -- is rendering and is a **sink**, not a stub: a host or a test is
handed the firing tank, the square the round reached and the shot kind.

And the sink is **correct for a headless host**, which is a stronger claim
than "not implemented". Its first instruction after the link is
`optchk(OPT_NOGRAPH)` (`0x57C4`), branching to its own `unlk`, so the whole
routine -- animation and all -- is skipped when the game's own "no animation"
option is set. Its one effect on register state is the `tnkrot(tank, dir)` at
`0x5834`, which turns the turret to face the shot, i.e. a write of
`R_DRAWDIR` that the no-animation option already suppresses in the original;
`INVSet` (`0x8410`) is reached from nowhere else in the routine. So a
headless reconstruction whose `tnkfire` does nothing **is** the original with
animation switched off. `test_a_fire_leaves_the_drawn_heading_alone` sends a
round due south while the drawn heading is east, so a seam that later started
writing register 62 anyway would fail.

## Sixth boundary: the seven FIRE statements

`recon/omega/fireops.c`'s seven FIRE forms, which are where the target square
comes from, and which this revision added. None of them tests anything,
charges anything or writes a register: every refusal and every cost is
`dofire()`'s.

| Function | Macintosh | optab slot | Statement |
|---|---|---|---|
| `omega_firobj` | `0x2B30C` | 3 | FIRE WEAPON AT CLOSEST OBJECT |
| `omega_firetnk` | `0x2B3A0` | 30 | FIRE WEAPON AT ENEMY TANK |
| `omega_firexy` | `0x2B414` | 53 | FIRE WEAPON AT `<n>` `<n>` |
| `omega_firetdr` | `0x2B3C0` | 90 | FIRE WEAPON AT TANK DIRECTION |
| `omega_firscn` | `0x2B34C` | 91 | FIRE WEAPON AT SCANNER DIRECTION |
| `omega_firobs` | `0x2B32C` | 92 | FIRE WEAPON AT OBSTRUCTION |
| `omega_firehq` | `0x2B2EC` | 99 | FIRE WEAPON AT ENEMY HQ |

Four hand over a square a `SCAN` or a `DETECT` left behind -- registers 6/5,
10/9, 14/13 and 43/42 -- and **nothing checks that anything was ever
scanned**: a pair still at `(0, 0)` aims the round at the board's top-left
corner, which `test_a_fire_form_with_nothing_scanned_aims_at_the_corner`
pins. The two direction forms have no stored square and build one four squares
along a heading -- register 1 for the scanner head, register 19 for the hull
-- out of `simdrow[]`/`simdcol[]`, the same two WORD tables `setdest` reads
(A5 `-772` and `-756`), which this revision read out of the game's DATA
resource instead of inheriting from the ST.

**`FIRE AT <n> <n>` fetches the COLUMN first.** The Macintosh handler parks
the first `opval()` in `fp@(-2)` (`0x2B41C`), fetches the second into `d0`,
then pushes the temp (`0x2B424`) *before* `d0` (`0x2B428`) -- and the last
push is parameter one, which `dofire`'s own body fixes as the row. So the
second operand is the row and the first is the column.
`GET DISTANCE TO <n> <n>` next door says the same thing from its own
instruction stream (`0x2B448` subtracts the second operand from register 23
and `0x2B45C` the first from register 22). That is what the temporary in the
ST source is *for*: C does not order the evaluation of two arguments, so the
original sequences the fetches by hand.
`test_firexy_fetches_the_column_first` fails if the two are swapped.

**Firing from the edge of the board.** The handlers clamp nothing, so a tank
on row 2 firing North hands `dofire()` row `-2`; `fldclip()` pulls it to 0 and
the walk arrives there in two of its four steps. There is no refusal anywhere
in that path. Note what is *not* claimed: whether the handler clamps is
**inert**, because `fldclip()` applies the same `0..MAPLAST` clamp to the same
two axes that `setdest()` applies to a MOVE destination, so no test can
separate the two spellings -- the code says so beside the line. What is
observable, and tested, is that the shot happens at all: into an open square
it craters the edge, and into the `TR_EDGE` border a shipped battlefield
actually has, `hitfld()` leaves the wall alone and the round is thrown away at
full price.

## Confidence policy

Every implemented behaviour must identify either its original function address
or the helper it relies on. Since the re-audit, an address alone is no longer
considered sufficient: a behaviour should also either be disassembled or be
matched against the corresponding `recon/omega` module, because a Ghidra name
and a plausible decompilation were what produced the defects now listed in the
audit.

## Build and test

```
make test
```

241 tests, all passing as of this revision
(`CCL VM control-flow, fuel, movement, battlefield, damage, death, scanning,
firing, scoring, lock and viewport tests passed`); 228 before it.
Do a `rm -rf build` first: a stale binary has produced a false pass here
before. What the suite covers:

* control flow, operands, labels, the `DO` stack and its overflow, the
  assignments and the general conditional, plus a control-flow fixture taken
  from the real `OMEGA_USER/ALPHA.TNK`, so it expects to run from this
  repository;
* **the tactical viewport's geometry**: the near clamp at -3 from both sides
  of it and on the tie, and the ABSENCE of a far clamp asserted as such on
  both axes separately; `inview`'s four bounds each probed from both sides of
  itself, with the window deliberately not square -- rows 16..24 against
  columns 36..44 -- so that (16, 44) is inside and (44, 16) is not and no
  exchange of axes can pass anywhere in the family; `fldvis` answering 0 for
  every one of the window's eighty-one squares while the graphics bit is set,
  and the satellite-view bit NOT gating it; `fldxy`'s +1 on the row and not
  the column, checked as "the column answer is the pane's left edge exactly
  while the row answer is one whole square below the pane's top"; `fldin`'s
  four pixel bounds with both uppers exclusive; `optchk` refusing a two-bit
  mask with one bit set, and `optinit` leaving OPT_NOGRAPH clear; `setclip`'s
  two clamps each way with a height and a width that differ, its one-unit
  rectangle surviving where a zero-unit one is emptied, and all four words
  checked after an empty one; `sndfx` asking item 7 in a simulation and item 3
  everywhere else, answering 0 and playing nothing when the menu says no, all
  nine effect numbers arriving at the player with their own number, and an
  unrecognised number still answering that it played; and the window following
  the running tank through `omega_simulation_advance_tank()`, the real caller,
  with the two other arms of `tnkmov`'s repaint exercised as well;
* **the three comparison forms**, slots 64, 66 and 67, over the shared
  `oprel`: all six relations against a sum and against a difference; the
  minuend being the operand fetched FIRST; the byte mask that makes
  `5 - 10` compare as 251 and `255 + 1` as 0; an unknown relation answering
  FALSE and still stepping the label; the relation being a raw byte that is
  neither decoded as an operand nor masked to seven bits; and both new slots
  driven as opcode bytes through the scheduler with false arms that land on a
  byte the scheduler refuses, so an exchanged pair cannot pass quietly;
* the movement destination for **all eight headings**, forward and backward,
  read back by raw register index so a swapped header cannot pass, and the
  0..63 clamp on each axis independently;
* the mover's own step (`stepto`) for all eight relative directions, and a
  whole `MOVE TANK FORWARD 3` walked square by square to its destination;
* the fuel clock and its refill table by raw part index, the Energy Miser
  doubling the refill but not the first fill, running dry (shield down, out of
  the counts, **not** dead, program still running), the double-booking that
  must not happen on an already-empty tank, the two shield opcodes, the
  turn/rotate guards and their single charge, the per-pass shield drain, the
  mover's two charges and the fuel gate on the whole movement block;
* the cooldown each opcode charges, the mover's own recharge from `mvcost[]`
  and `cpuadj[]`, and the two scheduler rules;
* the battlefield: `terrtyp[]` by raw code for all 96 entries, `onmap`'s four
  bounds, `fldocc`/`fldclr`/`clrtnks`, `tnkat` against `tnkhere` including the
  signed `R_ISDEAD` test, `fldset`'s three gates and its code-83 exception,
  `fldok`'s two questions with `noenter[]`, `nostart[]` and the start squares,
  and a real `AUSTIN.FL` read through `rdfld`;
* the mover's decision: the tank collision and its asymmetric damage, water
  against an amphibious hull and a plain one, debris, the one-in-four crush of
  trees and buildings, the wall's five registers, and the HQ defect;
* `tnkhurt`'s shift, roll, addition and cap, and the `R_ISDEAD` rule;
* `rand()` by its own output, `INVGet`'s sign extension and `INVSet`'s clamp,
  and the fetch gate reading the position registers rather than a flag.

* deaths: `simkill` wrecking a square and booking the tank out, its water
  exception, the occupancy bit returning for a second live tank, the
  `R_FUELLEVEL` guard, the sweep's idempotence, the two `R_ISDEAD` readers
  disagreeing inside one pass, and a tank doomed by a wall dying at the end of
  that same pass;
* the stall counter over a run of passes, the three places it is or is not
  cleared, and `simover()`'s five tests;
* the scanning half of a pass: `stpline()`'s walk
  pinned square by square in both of its arms and in both directions, so the
  line it draws cannot drift; `cansee()`'s blockers, its untested starting
  square and its **asymmetry**; `scnlock()`'s four refusals, its two
  found-object records, `unlscn()`'s item gate, and the view scroll it writes
  only for the followed tank; `distreg[]` by raw index and `tnkdist()`'s eight
  ranges; and the pass wiring — the scanner gate in both of its copies, the
  `chg` flag's OR, and the mover's own `0` / `(BYTE) -1` answer;
* firing: the three hit tables by raw index and out of
  range; `fldclip` on each axis in both directions; the **four-square landing
  square** and a target inside four; a target clipped in off two different
  edges; the first blocker for a tank, a wood, a wreck (`TT_DEBRIS`, the
  lowest class that stops a round) and water (which does not stop one); all
  four refusals, each with the two fuel charges still spent and the stall
  counter untouched; the 99-against-100 boundary on the weapon; `tr_wait` and
  the shot kind for **all eight weapons**; `hittnk`'s five rows in order, the
  target's shield shifting every one of them, the *firing* tank's weapon being
  the one that counts, and the empty-square path still spending its five
  rolls; firing at your own square; `hitfld`'s two exemptions, the
  headquarters shelled down with the right side wiped, and codes 90 and 91
  leaving water; and the join to deaths, where a round that caps the internals
  dooms the tank and the sweep wrecks it;
* and **the seven FIRE statements**: the four stored-square forms against
  mirrored targets written by raw register index, so that reading a pair
  backwards craters another form's square; `simdrow[]`/`simdcol[]` by raw
  compass point; both direction forms for all eight headings, each from a
  fresh field, with the three squares in front of the round left untouched;
  `FIRE AT <x> <y>`'s operand order, which fails if the column and the row are
  swapped; a FIRE along a heading off the edge of the board, both into an open
  square and into the `TR_EDGE` border that absorbs it; a form whose register
  pair was never scanned aiming at the corner; and all seven slots driven as
  opcode bytes through the scheduler.

and, with the revision before this one, the sweep engine and its six
statements:
`SCANTBL.DAT` against the Atari ST's own copy and against the format
`doscan()` assumes; the two costs and the lock; the HQ scan's surviving top
register; the three refusals a scan has and a detect has not; which heading
each DETECT form takes and the `R_DRAWDIR` each writes; angle against range,
including the two registers swapped; the shield halving the ray count and a
diagonal doubling it; the `0x84` restart four bytes into the stream; the three
terrain thresholds; `FT_TANK | n` against `OB_TANK`; a team-mate, a dead
tank's stale occupancy bit and the scanner's own square; which kinds ask
`cansee()`; the HQ scan's enemy start square, a building of the same class and
a tank parked on top; the nearest answer ending the whole sweep;
`delrow`/`delcol` for the followed tank and only for a scan; the
both-ends-off-the-edge stop; and all six slots driven as opcode bytes through
the scheduler.

With the revision before that, scoring a finished battle: `memchr`'s five
differences from the standard function, including that it answers the LENGTH
when the value is absent and that a length of zero reads nothing; the three
win guards isolated one from another, with a wreck, a tank that merely ran dry
and a tank whose whole side is gone; the stalemate boundary on both sides of
`STALL_MAX`, with the ranking pass shown to run inside a draw; a four-tank
roster whose kill roll is `2, 0, 3`, so the survivor finishes first and the
first casualty finishes last, each tank's whole row checked to be exactly one
cell; a ten-tank roster where the first **four** to die all land in the
seventh column; `R_WINS` read and written by raw index 40 and `INVSet`'s clamp
holding a tank at 100 victories; `numbatl` counted and then wrapped as the
original's BYTE does; and the driver -- two tanks alive scoring nothing, a
tank killed during the pass making `simover()` true on that same call, and
`batlcur` stepping and wrapping at 99.

New with **this** revision, the last nine statements of `fireops.c`:
`GET DISTANCE`'s operand order asked from two tank positions, so that neither
the operand swap nor the register swap nor the pair of them together can pass,
and its unclamped byte store shown with a distance of 120; `GET RANDOM` driven
500 times through the real generator to show the ceiling of **99** is reached
and never passed, `GET RANDOM TO <v>` likewise topping out at v, and
`GET RANDOM TO 0` and `TO 1` both answering 1 with the generator never
consulted; both forms run inside a battle pass, which they could not do before;
each ALIGN form shown to move the *other* mover's register and to be gated by
that mover's own part and damage register; the `oprot` asymmetry in all four
directions -- a wrecked scanner and a missing scanner part do **not** stop a
turret turn, a wrecked weapon and a missing weapon part do, and the hull mover
is the mirror image, with the cycles charged and the fuel kept on a refusal;
`COPY COMMLINK DATA`'s eight-plus-two checked against register 57, which a
ten-long loop would reach; `CLEAR COMMLINK DATA`'s run of ten shown to wipe
the repair kits and the remote scanners and to leave the ally code and number
standing, named as the shipped game's defect; both statements refused without
the Comm-Link item; `BEEP` heard only by the followed tank, with the follow
moved to prove it both ways; `BREAK` inert for an unwatched tank and on both
the simulation and evaluation screens, and on the test screen setting both
flags and ticking the right menu line; the four literals `BREAK` carries
checked by value; and both statements driven as opcode bytes through the
scheduler.

From the heading revision: `dirto()`'s nine answers by raw number, the 8 for
due north and the -1 for the same square included, with two probes one square
off the axis to show that only signs are compared and `calcdir()` asked the
same two questions so the two heading tests cannot be confused; the `& 7`
fold on both movers, so that north comes out right and a tank ordered to its
own square comes out north-west; the operand order of `TURN TANK TO <x> <y>`
and `ROTATE SCANNER TO <x> <y>` run from **two** tank squares against one
asymmetric target, so that an operand swap, a register swap and the double
swap that cancels out all fail, with the program counter checked so exactly
two operands are consumed; the three stored-pair forms against **mirrored**
squares written by raw register index, with slot 57 shown to be gated on the
weapon where slots 11 and 12 are gated on the treads; `R_DRAWDIR` written by
both movers and both ALIGN forms, left alone when the guard refuses the turn,
and written anyway when the host sink vetoes, on both movers; all thirteen
heading slots driven as opcode bytes through the scheduler, which is what
fails if either turn sink is taken out of `omega_simulation_add_tank()`; and
a FIRE sent due south while the drawn heading is east, which pins `tnkfire`'s
seam.

This revision's own eleven cover the last nine statements: a REPAIR on an
INTACT part burning a kit and charging neither fuel nor cycles, and doing the
same with no kit at all; what one kit is worth at both ends of the generator
(5 and 35) and the floor that keeps three points of damage less five from
wrapping to 253; the five REPAIR slots naming five different registers by RAW
index, so a pairwise exchange of any two forwarders fails; the two RESUME
slots told apart at depth zero, where slot 51 stands still and slot 0 goes to
the top of the program; the same restart driven as a BYTE in a running
program, which is what an opcode 0 mid-program in the `moretanks` tanks does;
both Comm-Link switches behind the item and spending nothing; TRANSMIT
consuming its operand under all three refusals, with a fit team-mate standing
by in every trial so that a refusal taken out really does deliver; the ally's
mailbox field by field by raw register index, with the five reasons a
team-mate is passed over; the headquarters sent only when the COLUMN register
is set; `tnkdist()` measured from the RECIPIENT, with two recipients at
different distances in one call; and all nine slots driven as opcode BYTES
through the scheduler with the pc and five damage registers checked after
EVERY pass. Forty-two rules were revert-checked one at a time and every one
is caught by a named test; three fixtures had to be strengthened first.

The previous revision's twenty-one cover the forty predicate IF statements: the
treads pair as one register and no part; the shield pair ignoring the shield
ITEM; the obstruction pair pinned to `== 1` and not `!= 0`; the align pair
comparing registers 19 and 1 and not the drawn heading; the four stored-pair
facing forms reading the row first; `dirto`'s eight-for-north and
minus-one-for-here inherited by the whole facing family over eight cases; `IF
TANK FACING <row>,<col>` fetching the COLUMN first, against an asymmetric
target so a double swap cannot pass; the three found pairs with `IF ENEMY HQ
WAS FOUND` pinned to register 42, the COLUMN, and not to a latch; nothing
sighted counting as BEYOND weapon range in all three range families; the
repair-kit pair reading only the count; the four defective slots never
stepping their label; the four headquarters forms pairing the row register
with `strty[]`; a tank with a place and no team still being asked; the ally
guard letting EVERY operand through; two matching allies branching twice and
overshooting; the ally pair counting the asking tank itself; a key read by
slot 93 and consumed only by a matching slot 94; the slot-94 operand as a raw
masked byte; `batlset` clearing the key; all forty slots driven as opcode
BYTES through the scheduler; and each of the eight scheduler-layer slots told
apart from the slot it could be confused with, which is what fails if two
`optab` cases are exchanged. Eighty-three rules were revert-checked one at a
time and every one is caught by a named test.

It also covers what sets a battle up and what happens between battles, which
is the previous revision's nineteen: the register wipe with `R_WINS` kept and the
user variables going with it; the scanner's angle and range over all ten
scanner parts; the saved square marked with `fldocc()` against the random
placer; a failed placement leaving the roster half-initialised; four kits and
four remotes behind their items; the team branch on the RAW roster byte, the
ally headquarters and the Comm-Link; the tail's counters and `curtank`; the
unclamped fuel store; `fldrnd`'s hand-set occupancy bit, its `rand(62) + 1`
pinned at both ends and over three hundred real rolls, its negative argument
writing a team's start square with no occupancy bit, its five hundred darts,
its fallback sweep, and the literal `-1` it hands `fldok()` in BOTH loops;
`savesim`'s two independent place counters, its 105-byte wipe and its
`numbatl` clear, shown to be the only reset of either; the place nibble
reaching register 26; a raw roster byte whose two nibbles disagree, driven
through `batlset` and `launscn`; `simval`'s three reads, its default and its
case-3 reset; `rstbatl`'s two stamps, its guard on each, its flags and its
doing nothing at all when the battlefield cannot be read; and the series --
the comparison with `batltot`, the two endings, and the `.SIM` rewrite's two
gates. What it does **not** cover is the `.SIM` FILE: see the seam note in
`include/omega_simulation.h`. `recon/omega/fireops.c` is complete, all nineteen
statements, and what is left of it is the two sinks `BEEP` and `BREAK` hang
on. The `R_DRAWDIR` write the two ALIGN forms share with the TURN and ROTATE
statements, which earlier revisions reported and did not close, **is closed**:
all thirteen heading statements write it, and the turn sink that had been
stopping every one of them inside a battle is installed.

`make run` builds the host integration entry point, reads the tank's parts and
special items out of the `.TNK` header, loads
`../Omega/OMEGA_DATA/AUSTIN.FL` through `rdfld` and
`../Omega/OMEGA_DATA/SCANTBL.DAT` through `rdscan`, calls **`batlset()`** --
which is what places the tank, wipes its registers, arms its scanner and fuels
it -- and then runs the **battle driver** over
`../Omega/OMEGA_USER/ALPHA.TNK` through a three-battle run, printing the
scoreboard `endbatl()` leaves. With one tank on the roster each battle is over
on its first pass (`numlive <= 1`), which is what the original would do with
the same roster, and `R_WINS` comes out at three across three register wipes.
A second argument caps the number of passes, a third names
another battlefield and a fourth another scanner table. It is not a claim that
the classic Macintosh Toolbox `main` has been recovered. **The harness no
longer places its own tanks**, which is this revision's own demonstration: it
used to write the four position registers and set the occupancy bit itself
because `batlset()` was a seam.

`make app` builds `build/Omega-Reconstruction.app`: a native macOS shell using
the original main-window dimensions and the OSI menu naming. Both are verified
against the resource fork — `WIND` 1 and 2 are each 480 x 300, and `MENU` 2 is
titled `Organization of Strategic Intelligence`. It is the beginning of the
host UI, not a claim of pixel-perfect rendering.

## Suggested next step

The map, the mover, `tnkhurt()`, deaths, the stall counter, the pass's own
scanning, the whole of what a round does, the seven statements that order one,
the sweep engine with its six statements and now the end of a battle and its
scoring are in.
`recon/omega/usefuel.c`, `recon/omega/cansee.c`, `recon/omega/doscan.c` and
`recon/omega/scnfor.c`'s three SCAN wrappers are all complete here; measured
against `simexec.c` a battle pass is complete, opcodes included, bar the
`trace`/`shwcode` argument and the `Error()` report, which are display.

**THERE IS NO GAP: 108 of 108.** The last-two revision put in the last two
slots and closed the table; **this revision adds no opcode at all** -- none of
the viewport routines is in `optab[]` -- so the number stands, and what it
added instead is the geometry section above. The table below is the record of
how the 108 were closed.

* ~~the two comparison forms with an operand pair~~ — **done as of the
  last-two revision, and they are the last two of the 108**: slots 66 and 67
  (`ifadd` `0x2BE34`, `ifsub` `0x2BE7E`, ST `0x1A8A2` and `0x1A8FA`, optab
  entries 571 and 572), both one-liners over `oprel` (`0x2A336`) and
  `simthen` (`0x2B572`). The relation is a RAW byte, never an operand and
  never masked to seven bits, and `oprel` masks BOTH sides to 255 before
  comparing, so a sum or difference that leaves 0..255 wraps first: 5 - 10
  compares as 251. An unknown relation answers FALSE and still steps the
  label. Reading `oprel`'s dense switch also put right two defects of this
  directory's own in the slot-64 handler — a missing mask and a
  bad-relation error where the original has none. See the ledger;
* ~~RESUME, the five REPAIR forms, TRANSMIT and the two Comm-Link
  switches~~ — **done as of the last-nine revision**: slots 0 (`opresum` `0x2C51C`),
  81..85 (`repintl` `0x2C4BE`, `reparmr` `0x2C4B2`, `reptred` `0x2C4D6`,
  `repscan` `0x2C4CA`, `repweap` `0x2C4E2`, all over the private helper
  `repair` `0x2C41C`), 86 (`transmit` `0x2C662`) and 61 and 87 (`comoff`
  `0x2C638`, `comon` `0x2C64C`). A REPAIR spends a kit even on an undamaged
  part and then charges nothing; slot 0 is the fall-off-the-end RESUME and is
  a DIFFERENT routine from slot 51's; TRANSMIT fetches its operand before
  every guard and measures the ally's ranges from the RECIPIENT. The cooldown
  table is complete with `CY_REPAIR`. See the ledger;
* ~~the forty predicate IF statements~~ — **done as of the predicate-IF
  revision**, the biggest single step this table has taken: slots 14, 15, 16, 17, 18, 19, 31,
  32, 39, 40, 41, 42, 43, 44, 47, 48, 59, 60, 63, 65, 68, 69, 70, 71, 72, 73,
  74, 75, 76, 79, 93, 94, 95, 96, 97, 98, 100, 101, 102 and 103, over
  `simthen()` (`0x2B572`), `branch()` (`0x2B53E`) and the two private helpers
  `facing` (`0x2B58A`) and `nfacing` (`0x2B5D6`). Four of the forty are a bare
  `rts` on both platforms and so answer nothing; `IF TANK FACING <row>,<col>`
  fetches the COLUMN first; `IF ENEMY HQ WAS FOUND` reads a coordinate and not
  a latch; the two key statements are not a pair; and the ally pair ships five
  defects, all reproduced. See the ledger;
* ~~the heading statements~~ — **done as of this revision**, and the count
  turns out to be **thirteen** rather than the twelve this file and the ledger
  had been carrying: seven that turn the chassis (slots 5, 6, 7, 8, 11, 12,
  38) and six that turn the turret (21, 22, 23, 56, 57, 80). Five were new
  (`trntoxy` `0x2C972` slot 8, `trnehq` `0x2C932` slot 11, `trnenm` `0x2C952`
  slot 12, `rottoxy` `0x2C5D2` slot 56 and `rotenm` `0x2C5B2` slot 57, over
  the two private helpers `turnxy` `0x2C8FC` and `rotxy` `0x2C57C`); the
  other eight had been written and **could not run inside a battle**, because
  nothing installed a turn sink. The count is exhaustive and comes out of the
  image: neither mover is in the jump table, no absolute long anywhere in
  `../OMEGA_flat.bin` equals any of the four addresses, and the fifteen
  pc-relative `jsr`s that reach them are the thirteen statements plus the two
  helpers. There is no `ROTATE SCANNER TO FACE ENEMY HQ`;
* ~~`LOCK` / `UNLOCK SCANNER`, the Listener, the Jammer and remote
  scanners~~ — **done in the revision before it**, all thirteen of them: `LOCK`
  (`0x2C1B2` slot 24) and `UNLOCK` (`0x2C992` slot 25, whose body was already
  in as `scnlock()`'s helper and is now one function with the opcode),
  `jamscan` (`0x2BEE0` slot 33), the Listener's `scanned` (`0x2BC96` slot 34)
  and `notscan` (`0x2B93C` slot 9), `launscn` (`0x2BF48` slot 35) with
  `remavl` (`0x2BC52` slot 45) and `remunav` (`0x2B924` slot 46), and the four
  scanner-state IF forms (`0x2BC66` 26, `0x2BD20` 27, `0x2BCFA` 28,
  `0x2B9A6` 29). `launscn` is where the Macintosh and the ST turn out to
  disagree on BEHAVIOUR for the first time in this project: the ST measures
  its candidates to the incumbent and the Macintosh to the candidate, and the
  Macintosh is followed;
* ~~`SELF DESTRUCT` (`scnfor.c` `selfdst`, opcode 4), the third writer of
  `R_ISDEAD`~~ — **done in the same revision** (`0x2C622` slot 4). It writes
  `DEAD_HIT` 1 and not -1, costs nothing, and `simkill()` grants the request
  at the end of the pass, so register 61 now has all three of its writers;
* ~~the other nine statements of `fireops.c`~~ — **done two revisions
  before**,
  so all nineteen of the module's statements are in (`0x2B1CA`..`0x2B4BC`, in
  the ST source's own order): the two ALIGN forms (`0x2B1CA` slot 38,
  `0x2B1DE` slot 80), which cross the two movers over; the two Comm-Link data
  statements (`0x2B236` slot 88, `0x2B266` slot 62), including the shipped
  bug where CLEAR wipes ten registers and COPY copies eight; `BEEP`
  (`0x2B1F2` slot 106) and `BREAK` (`0x2B204` slot 107), whose guards are
  reconstructed and whose tone and menu tick are sinks; and `GET DISTANCE`
  (`0x2B434` slot 89) and the two `GET RANDOM` forms (`0x2B490` slot 104,
  `0x2B4A6` slot 105), which were already in and were re-derived — the first
  had its operand order confirmed, the other two had an off-by-one fixed.

Below the opcodes, ~~the two routines that *fill* the map and the
between-battle work~~ are **done as of the series revision**: `batlset()`
(`0x2D0BA`), the random placer `fldrnd()` (`0x6074`), `savesim()`'s in-memory
half (`0x80C8`), `simval()` (`0x2D67A`), `rstbatl()`'s simulation half
(`0x27902`) and `simidle()`'s series branch (`0x26DAA`). What is left below
the opcodes is the `.SIM` FILE itself (`wrtsim`, `0x80A4` -- one 272-byte
`Fwrite` of `struct simcpu`, whose record is documented in
`include/omega_simulation.h` and whose two name fields this directory has no
business holding), the two SCREENS the scoreboard feeds -- `promo.c`'s
promotion board and `statdrw()`'s battle panel, which between them are the
only two readers of `R_WINS` in the game -- `prnsim.c`'s rankings table over
`tkranks[]`, and then DRAWING, which has not started -- though as of the
viewport revision the geometry drawing would be built on, `vwtop`/`vwleft`/
`inview`/`fldvis`/`fldxy`/`fldin`/`setclip` and `sndfx`'s answer, is in and
tested. The audit lists the whole gap.

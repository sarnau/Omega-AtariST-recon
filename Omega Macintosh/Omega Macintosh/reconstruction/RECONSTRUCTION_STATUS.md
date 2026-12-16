# Reconstruction status

**What this covers.** A work ledger for the Macintosh reconstruction in
`src/`: what is implemented, what it rests on, and what comes next. It is not
a claim that the original source has been recovered.

**What it is based on.** Ghidra work on `../OMEGA_flat.bin` (2026-09-15), plus,
as of this revision, direct 68000 disassembly of that image and comparison with
`recon/omega/`, the byte-identical C reconstruction of the Atari ST
`OMEGA.PRG`. "Verified" below now means *disassembled and matched against the
ST module*, which is a stronger claim than the decompiler-only "verified" this
table used before.

**How much is verified.** Every Macintosh address cited here has been
disassembled. The correspondence with the ST C is exact in every case bar
**one**, and that one is behaviour rather than code generation: `launscn`
measures its candidates differently in the two builds -- see the lock
revision below -- so the two really were compiled from different source
there, and where they part the MACINTOSH is what this directory follows.
Everywhere else the binaries differ only in code generation. The 2026-09-15
re-audit also found five defects in the code this ledger describes; all are
now fixed, each pinned by a test, and
[`GHIDRA_TRUTH_AUDIT.md`](GHIDRA_TRUTH_AUDIT.md) records what they were. The
fuel model was added afterwards on the same footing — `usefuel` (`0x2A3C6`),
the two shield opcodes and the scheduler's two fuel points were disassembled
and matched against `recon/omega` before any of it was written — and every new
rule was then checked by reverting it and watching a test fail.

**This revision** finishes **the heading statements — all THIRTEEN of them —
closes the `R_DRAWDIR` gap, installs the turn sink that was stopping every one
of them inside a battle, and settles `tnkfire`**. Five statements are new;
the other eight were in and could not run. Every address was disassembled
before it was written and matched against its `recon/omega` module. **The
opcode count moves from 52 of 108 to 57**, and the test count from 164 to
**171**.

| slot | Macintosh | statement | ST name | where |
|---|---|---|---|---|
| 8 | `0x2C972` | TURN \<the\> TANK TO \<x\> \<y\> | `trntoxy` (`trnface.c`) | `src/ccl_vm.c` |
| 11 | `0x2C932` | TURN \<the\> TANK TO FACE ENEMY HQ | `trnehq` (`trnface.c`) | `src/ccl_vm.c` |
| 12 | `0x2C952` | TURN \<the\> TANK TO FACE \<the\> ENEMY TANK | `trnenm` (`trnface.c`) | `src/ccl_vm.c` |
| 56 | `0x2C5D2` | ROTATE \<the\> SCANNER TO \<x\> \<y\> | `rottoxy` (`rotface.c`) | `src/ccl_vm.c` |
| 57 | `0x2C5B2` | ROTATE \<the\> SCANNER TO FACE \<the\> ENEMY TANK | `rotenm` (`rotface.c`) | `src/ccl_vm.c` |

Every address was re-derived from `optab[]` and not taken from the ST. The
108 longs at `../files/omega_extract_all/other/DATA_0.bin + 0x106A` were read
out and **all 108 checked against the rule** — `(d - 34) / 8` is exactly
`505 + i` for every slot, not just the ones this revision needed — and
`../omega_symbols.txt` then resolves entry 513 to `0x2C972`, 516 to
`0x2C932`, 517 to `0x2C952`, 561 to `0x2C5D2` and 562 to `0x2C5B2`. Two
private helpers came with them and are in neither `optab[]` nor the jump
table: `turnxy` (`0x2C8FC`) and `rotxy` (`0x2C57C`).

**Six things came out of it worth putting at the top.**

* **THE REAL NUMBER OF HEADING STATEMENTS IS THIRTEEN, and the figure is now
  proved rather than counted.** This ledger said *twelve* ("the ten
  TURN/ROTATE statements and the two ALIGN forms"), and ten undercounts the
  TURN/ROTATE family by one: it is seven chassis statements and six scanner
  ones. The proof is exhaustive and comes out of the image. Neither mover is
  in the jump table, **no absolute long anywhere in `../OMEGA_flat.bin`
  equals `0x2AAAE`, `0x2AA5A`, `0x2C8FC` or `0x2C57C`**, and there is no
  `bsr` to any of the four, so every reference is a pc-relative `jsr` and
  there are exactly fifteen: `0x2B1D6`, `0x2C8CC`, `0x2C8E6`, `0x2C8F4` and
  `0x2C928` reach `opturn`; `0x2B1EA`, `0x2C54C`, `0x2C566`, `0x2C574` and
  `0x2C5A8` reach `oprot`; `0x2C94A`, `0x2C96A` and `0x2C988` reach `turnxy`
  and `0x2C5CA` and `0x2C5E8` reach `rotxy`. Slots 5, 6, 7, 8, 11, 12 and 38
  turn the chassis; 21, 22, 23, 56, 57 and 80 turn the turret. There is **no
  ROTATE SCANNER TO FACE ENEMY HQ**: the scanner half has two "face" forms
  where the chassis half has three, which `recon/omega/rotface.c` also says.
* **NONE OF THE THIRTEEN COULD RUN INSIDE A BATTLE, and eight of them were
  implemented.** `omega_simulation_add_tank()` installed the ran-dry and
  random sinks and no turn sink, so `turn_tank()`/`turn_scanner()` answered
  `OMEGA_CCL_NO_TURN_SINK` and stopped the pass. Both sinks are now
  installed, and `test_the_thirteen_heading_slots_run_from_the_opcode_stream`
  drives all thirteen as opcode bytes through `omega_simulation_step()` --
  which is what fails if either is taken out again.
* **`R_DRAWDIR`'S GAP IS CLOSED, and the register writes are reconstructed
  without moving the movers.** `opturn` (`0x2AAAE`) ends in `tnkturn`
  (`0x5BF4`, entry 92) with `#-1` pushed as `turret` at `0x2AAE6`, and
  `oprot` (`0x2AA5A`) in `tnkrot` (`0x5B42`, entry 102); both movers put
  **every** `INVSet` outside their visibility guard. In `tnkrot` the `beqw
  0x5BDE` at `0x5B60` (not on screen) and the `beqw 0x5BDE` at `0x5B6C`
  (already facing that way) land on the same `movew #62 / jsr %pc@(0x8410)`
  the animation loop falls through to; in `tnkturn` the `beqw 0x5CB6` at
  `0x5C12` and at `0x5C32` land on `movew #19` and the `movew #62` behind the
  turret flag follows it. So an off-screen tank's registers move exactly as a
  watched tank's do, which is why the write belongs in the VM layer beside
  the heading it accompanies and the roster was never needed: register 62 is
  the RUNNING tank's own. The sink keeps its veto over the heading register
  the statement is named for and has none over register 62 -- the same
  division `doscan()`'s own `tnkrot()` call already records.
* **`dirto()` IS NOT `calcdir()`, AND BOTH OF ITS ODD ANSWERS REACH PLAY.**
  `dirto` (`0x2EA20`, entry 180, reached as `jsr %a5@(1474)`) answers 1..8
  clockwise from NORTH-EAST: `moveq #8` at `0x2EA4E` for **due north** and
  `moveq #-1` at `0x2EA9A` for **the same square**. `opturn`/`oprot` then
  fold with `andiw #7,%fp@(8)` (`0x2AADC`, `0x2AA88`), so 8 becomes `DIR_N`
  and **north is right by accident**, while -1 becomes 7 and **a tank ordered
  to turn to its own square faces NORTH-WEST**. Nine separate assertions pin
  the raw answers and two more pin the fold; the north-west one is exactly
  the kind a reader would "fix".
* **`trntoxy` AND `rottoxy` FETCH THE COLUMN FIRST, decoded from the
  Macintosh frame.** Both are `linkw %fp,#-2`, both park the first `opval()`
  in `%fp@(-2)` (`0x2C97A`, `0x2C5DA`) and push it **second** (`0x2C982`,
  `0x2C5E2`), and the helper's first parameter is the ROW -- `turnxy`
  (`0x2C8FC`) pushes `%fp@(10)` then `%fp@(8)` then register 22 then register
  23 into `dirto`, so the call is `dirto(reg 23, reg 22, row, col)`. The
  two-byte frame is the only reason it can be read at all, because C does not
  order the evaluation of two arguments. That is the trap `firexy`
  (`0x2B414`) and `getdist` (`0x2B434`) both set, and `getdist`'s version once
  hid here behind a double swap that cancelled out, so
  `test_turn_and_rotate_to_xy_fetch_the_column_first` runs an asymmetric
  target from **two** tank squares: the first catches an operand swap, the
  second catches a register swap, and both catch the double.
* **`tnkfire`'s SEAM IS CORRECT FOR A HEADLESS HOST, which is a stronger
  statement than "not implemented".** `0x57C0` (CODE 2, entry 88) opens
  `movew #1,%sp@- / jsr %pc@(0x5060) / tstw %d0 / bnew 0x5ACA` --
  `optchk(OPT_NOGRAPH)`, branching to the routine's own `unlk`, so **the
  whole of it** is skipped when animation is off. Its one effect on register
  state is the `jsr %pc@(0x5B42)` at `0x5834`, `tnkrot(tank, dir)`, turning
  the turret to face the shot; `0x8410` (`INVSet`) is reached from nowhere
  else in its 782 bytes, the only other calls into the register file being the
  two `INVGet`s at `0x57F2` and `0x5804`. So with the game's own "no
  animation" option set the original writes nothing at all, and a headless
  reconstruction whose `tnkfire` does nothing **is** the original with that
  option on. The right outcome was therefore to document the sink rather
  than implement it, and `test_a_fire_leaves_the_drawn_heading_alone` sends a
  round due south while the drawn heading is east, so a seam that later
  started writing register 62 would fail.

Of the 35 distinguishable new rules, **all 35 were revert-checked one at a
time with `build/` removed first**, and each was caught by a NAMED TEST rather
than by the compiler: five of the mutations had to be re-spelled as pairwise
exchanges of two `optab` cases, and two sink mutations as a `(void)` of the
function, because orphaning a `static` function makes `-Werror` do the
catching and that is not a test. One rule needed the fixture strengthened
before it was caught: `oprot`'s register-62 write was only shown to survive a
host veto on the HULL mover, and moving it inside the turret mover's
`applied` arm still passed, so `test_both_movers_write_the_drawn_heading` now
vetoes both movers. **One thing that looks like a rule is not one and is
named here rather than counted**: dirto's "the row decides the band first" is
spelling, not behaviour -- the function is a nine-case truth table over the
two sign comparisons, so any correct ordering is the same function and the
nine per-answer checks are already exhaustive. **Three casts are inert and
named in the code**: the `extw` on `turnxy`/`rotxy`'s two position reads and
on the three stored forms' six pair reads (a square is written only through
`INVSet`, which clamps to 0..100), and `INVSet`'s own clamp on both
register-62 writes (`andiw #7` has already folded the heading to 0..7).
**One write is unobservable and is deliberately not reconstructed**:
`tnkturn`'s nested `tnkrot(tank, tnkhul)` at `0x5C24` writes register 62 with
the OLD hull heading from inside the visibility guard, and `tnkturn`'s own
closing write overwrites it with `dir` on the way out.

**One seam is named and left, and it is the next stage's**: `dirto()` has
exactly five call sites in the image -- `jsr %a5@(1474)` at `0x5722`,
`0x2B5AE`, `0x2B5FA`, `0x2C5A0` and `0x2C920` -- and only the last two are
this revision's. `0x2B58A` and `0x2B5D6` are the shared tails of **IF TANK IS
FACING** and **IF TANK IS NOT FACING**, three callers each (`0x2B802`,
`0x2B822`, `0x2B840` and `0x2B8A0`, `0x2B8C0`, `0x2B8DE`), so there are six
more statements of this family and none of them is reconstructed. They are
**independent corroboration of `turnxy`'s argument order**: both read
`%a0@(92)` and `%a0@(93)` and push them in the same order into the same
`dirto`, then fold with their own `andiw #7,%d0` (`0x2B5B4`, `0x2B600`) and
compare against register 19. The fifth site, `flddir` (`0x56DE`, CODE 2, =
`recon/omega/flddir.c`), does NOT use `DIR_MASK`: it maps 8 to `DIR_N` with an
explicit compare at `0x5734` and keeps -1, which is what `tnkfire` tests to
decide whether to print "Bad Shot". **Also left as seams, unchanged:** the
map's two placement fillers (`batlset.c`'s per-tank loop and the random placer
at `0x6074`) and everything between battles (`savesim`, `rstbatl`, the
series).

**Two comment errors in `recon/omega/` are reported and not edited**, both
contradicted by a committed module in the same tree as well as by the
Macintosh:

* **`recon/omega/tnkfire.c`'s header is titled `DRWSHOT.C`**, which is the
  name of a *different* committed module in the same directory. The file
  defines `tnkfire` at `0x20b44` (858 bytes); `recon/omega/drwshot.c` defines
  `drwshot` at `0x209c2` (144 bytes) and carries the same title line. Two
  files cannot both be `DRWSHOT.C`, and `tnkfire.c`'s own "Names coined here"
  block lists `0x209c2 drwshot` as a separate routine three paragraphs below
  the title, so the header contradicts itself; `recon/omega/dofire.c` calls
  the name "`tnkfire.c`'s". The title line looks like a stale copy of its
  neighbour's. It matters because a reader looking for the module behind
  jump-table entry 88 is sent to the 144-byte painter instead of the routine
  that actually owns the `optchk(OPT_NOGRAPH)` guard and the `tnkrot()` call
  -- which is the mistake this revision's own brief inherited.
* **`recon/omega/rotface.c` names the wrong register for `oprot`'s own
  store.** Its second paragraph has "`0x18da0` (opturn, which ends in
  `tnkturn()` `0x20ff0` and INVSets register 19, the hull heading) against
  `0x18d26`, which ends in `tnkrot()` `0x20f16` and INVSets register 62, the
  SCANNER facing" -- pairing opturn's own write (19) against tnkrot's (62)
  and so leaving out the register `oprot` itself writes. It is **register 1**,
  `R_SCANDIR`. Committed `recon/omega/oprot.c` says so in two places: "the
  register written back (1 / 19)" and "`tnkrot()` INVSets 62 **on top of
  that**, the turret facing `tnkturn.c` caches in `tnkdir`". The Macintosh
  bytes agree -- `moveb %fp@(9),%a0@(71)` at `0x2AAA4` is register 1 for
  `oprot` against `moveb %fp@(9),%a0@(89)` at `0x2AAFC`, register 19, for
  `opturn`, and `0x5BDE`'s `movew #62` belongs to `tnkrot`. The sentence is
  a compressed summary rather than a wrong claim about the code, but as it
  stands it reads as "the scanner statements write 62 and not 1", which is
  the one thing about this family a reader must not believe: the FIRE
  statements aim along register 1.

**The revision before it** added **the lock group — thirteen statements — and
with them the last writer of `R_ISDEAD`**. Every one was disassembled before
it was written and matched against its `recon/omega` module. **The opcode
count moved from 39 of 108 to 52**, and the test count from 146 to **164**.

| slot | Macintosh | statement | ST name | where |
|---|---|---|---|---|
| 4 | `0x2C622` | SELF DESTRUCT | `selfdst` (`scnfor.c`) | `src/ccl_vm.c` |
| 9 | `0x2B93C` | IF TANK IS NOT BEING SCANNED | `notscan` (`simthen.c`) | `src/simulation.c` |
| 24 | `0x2C1B2` | LOCK \<the\> SCANNER | `lokscan` (`lokscan.c`) | `src/ccl_vm.c` |
| 25 | `0x2C992` | UNLOCK \<the\> SCANNER | `unlscn` (`trnface.c`) | `src/ccl_vm.c` |
| 26 | `0x2BC66` | IF \<the\> SCANNER IS LOCKED | `scnlckd` (`ifobstr.c`) | `src/ccl_vm.c` |
| 27 | `0x2BD20` | IF \<the\> SCANNER IS UNLOCKED | `scnunlk` (`ifscan.c`) | `src/ccl_vm.c` |
| 28 | `0x2BCFA` | IF SCANNER IS FUNCTIONAL | `scnfunc` (`ifscan.c`) | `src/ccl_vm.c` |
| 29 | `0x2B9A6` | IF SCANNER IS NOT FUNCTIONAL | `nscnfnc` (`ifnot.c`) | `src/ccl_vm.c` |
| 33 | `0x2BEE0` | JAM SCANNER SIGNAL | `jamscan` (`jamscan.c`) | `src/simulation.c` |
| 34 | `0x2BC96` | IF TANK IS BEING SCANNED | `scanned` (`ifscan.c`) | `src/simulation.c` |
| 35 | `0x2BF48` | LAUNCH \<the\> REMOTE SCANNER | `launscn` (`launscn.c`) | `src/simulation.c` |
| 45 | `0x2BC52` | IF REMOTE SCANNER IS AVAILABLE | `remavl` (`ifobstr.c`) | `src/ccl_vm.c` |
| 46 | `0x2B924` | IF REMOTE SCANNER IS UNAVAILABLE | `remunav` (`simthen.c`) | `src/ccl_vm.c` |

Every address was re-derived here and not taken from the ST. **`optab[]` is
readable in the DATA resource and this revision pins its base**: the 108
longs begin at `../files/omega_extract_all/other/DATA_0.bin + 0x106A` and
`optab[i]` is the jump-table DISPLACEMENT `0xFEA + 8i`, which under the
project's own rule — entry `(d - 34) / 8` — is entry **505 + i** exactly, as
the FIRE revision inferred. `../omega_symbols.txt` then resolves entry 509 to
`0x2C622`, 514 to `0x2B93C`, 529 to `0x2C1B2`, 530 to `0x2C992`, 531 to
`0x2BC66`, 532 to `0x2BD20`, 533 to `0x2BCFA`, 534 to `0x2B9A6`, 538 to
`0x2BEE0`, 539 to `0x2BC96`, 540 to `0x2BF48`, 550 to `0x2BC52` and 551 to
`0x2B924`. Slot 25 resolved to `0x2C992`, which was **already
reconstructed** as `scnlock()`'s helper, so slot 25 needed no body — only the
table entry; `unlscn()` has moved from `src/simulation.c` into
`src/ccl_vm.c` as `omega_ccl_unlscn()` so that the opcode and the helper are
one function, as they are in the original.

Six things came out of it worth putting at the top:

* **THE MACINTOSH AND THE ST DISAGREE ON BEHAVIOUR, for the first time in
  this project, and it is `launscn`.** `recon/omega/launscn.c` records a
  defect in the shipped ST: the candidate loop measures its distance with
  `INVGet(tank, R_TANKX)` / `INVGet(tank, R_TANKY)` — the tank already chosen,
  0 before anything is — where the accept test, the cached square and the
  store into `tank` itself all use `i`. The ST bytes confirm it:
  `movew %fp@(-16),%sp@-` at `0x1aad8` and `0x1ab08` of `OMEGA.PRG`. **The
  Macintosh pushes `%fp@(-8)` at both sites** (`0x2BFEA`, `0x2C010`), which is
  `i`, in a frame whose `-16` is written from `-8` at `0x2C054` and read back
  for `x` and `y` at `0x2C064` and `0x2C076` — so the slot numbering is the
  same and the two builds really were compiled from different source. Five
  previous revisions have been able to say "no Macintosh/ST divergence beyond
  code generation"; this one cannot. Following the standard, the
  reconstruction follows the Macintosh, so a remote finds the NEAREST enemy
  rather than the first live one in roster order, and
  `test_launscn_measures_the_candidate_and_not_the_incumbent` fails if the
  ST's spelling is put back — on either axis separately.
* **The `lokscan` asymmetry HOLDS on the Macintosh, read off the bytes.**
  LOCK SCANNER is gated on the **WEAPON's** damage register as well as the
  scanner's: `cmpib #100,%a0@(74)` at `0x2C1CA` is register 4 and
  `cmpib #100,%a0@(98)` at `0x2C1D8` is register 28, and nothing in the 212
  bytes reads `tr_part[PART_SCANNER]` at all. So a tank whose weapon is
  wrecked cannot take a lock, and a tank built with no scanner can — and that
  same tank then answers FALSE to IF SCANNER IS LOCKED, which *does* ask about
  the part, while register 59 holds the lock. This is the same shape as the
  `oprot` asymmetry the `fireops.c` revision pinned, and
  `test_lock_is_gated_on_the_weapon_and_not_on_the_scanner_part` fails either
  way round.
* **LOCK burns fuel before any test; UNLOCK burns none.** `jsr
  %pc@(0x2A3C6)` is `lokscan`'s first instruction after the link (`0x2C1B6`),
  ahead of the load of `curtnk`, exactly as `lowshld`/`raishld` have it;
  `unlscn` (`0x2C992`) has no `link`, no frame and no `jsr` in its nine
  instructions. So dropping a lock is free and taking one is not, while both
  charge the same `CY_LOCK` 5. `jamscan` (`0x2BEE4`) and `launscn`
  (`0x2BF4C`) pay the same way — ahead of the Jammer and Launcher tests — so
  a tank without the item burns the fuel for a statement that does nothing.
* **LOCK HAS NO OPERAND: it locks whatever the last sweep left.** The switch
  at `0x2C1EC` (`jsr %a5@(58)`, jump-table entry 3) has an inline table at
  `0x2C1F0` of bounds 1 and 2, a default displacement of `0x8E` to the exit
  and two cases — so `SK_OBJECT` takes register 8, `SK_ENEMY` register 12, and
  SK_HQ, all three obstruction sweeps and a tank that has never scanned lock
  nothing. What goes into register 59 is the type byte **requalified**: with
  `FT_TANK` set the number survives in `FT_WHO` and the high nibble becomes
  `LK_OBJECT` or `LK_ENEMY`; with it clear — terrain — the whole value is
  tagged `FT_TANK` instead, which is the one lock `scnlock()` refuses, so
  locking a tree drops itself next pass and charges `CY_LOCK` a second time.
* **SELF DESTRUCT writes 1, not -1, and it is a request.** `0x2C622` is
  twenty bytes with no frame: `tstb %a0@(131) / bnes` and then `moveq #1 /
  moveb %d0,%a0@(131)`. No fuel, no cooldown, no item and no part. It is
  register 61's **third and last writer** — `tnkhurt()` and `simkill()` are
  the other two — and the deaths machinery already in place grants it at the
  end of the pass, so the tank's own program finishes its turn, stops running
  on the next pass (the scheduler's non-zero test) and goes on blocking its
  square until the sweep (`tnkat()`'s negative test).
* **The Listener gates the ANSWER, not the lock.** `tstb %a0@(18)` is
  `tr_spcl[SI_LISTENER]`, and without the item neither slot 34 nor slot 9
  searches the roster at all: `scanned` hands `simthen` the 0 it initialised
  and `notscan` the 0 of its other arm. So the two statements are **not** each
  other's negation on a tank that cannot hear — which is the port
  disagreement `recon/omega/simthen.c` records against the IBM version — and
  `test_the_listener_gates_both_scanned_answers` fails on either arm. The
  search itself accepts any NON-ZERO lock word whose `FT_WHO` nibble names us,
  mode ignored, so an object lock counts as much as an enemy one and the bare
  `FT_TANK | terrain class` a terrain lock leaves names whichever tank has
  that class as its number.

Of the 77 distinguishable new rules, **all 77 were revert-checked one at a
time with `build/` removed first**, and each was caught by a named test.
Four needed the fixture strengthened before they were: `launscn`'s two
`abs()` calls and its `i != simcur` are rescued by the `best == 0` escape
hatch on a roster whose candidates all lie one way along one axis, and its
row measurement is invisible on a roster that shares a row — so
`test_launscn_measures_the_candidate_and_not_the_incumbent` now puts four
enemies east, south, north and west of the launcher, and
`test_launch_skips_the_dead_the_self_and_team_mates` runs a second roster
with the launcher LAST. **Two rules are inert by construction and are named
as such in the code**: `lokscan`'s `!= DMG_MAX` where every other member of
the FUNCTIONAL family writes `>= DMG_MAX` (a damage register is clamped to
0..100, so only 100 can satisfy either), and the `extw` on `lokscan`'s mode
and type reads (the mode is 0..6 and a type byte is tested for zero, tested
for bit 7 and then masked). **A third is inert and named**: `scanned` and
`notscan` write `found = -1` where `simthen` takes a BYTE and tests it for
zero, so any non-zero value would do. **One rule cannot be separated at
all**: `jamscan` clears the roster's locks through `INVSet` and its own
directly, and both store 0.

**Three comment errors in `recon/omega/` were reported by that revision and
have since been CORRECTED by the parent session** (`1d76a65`, comments only;
`OMEGA.PRG` still builds byte-identical). They are kept here because the
third is a fact about the two releases rather than a slip, and because the
first is what this revision's slot 8 confirms. All three were contradicted by
a committed module in the same tree as well as by the Macintosh:

* `ifobstr.c`'s boundary paragraph gives the wrong optab slot for **both** of
  the negative twins it names: "`0x1a0da` (slot 8, IF MOVEMENT IS NOT
  OBSTRUCTED) and `0x1a106` (slot 40, IF REMOTE SCANNER IS UNAVAILABLE)".
  `0x1a0da` is **slot 40** and `0x1a106` is **slot 46**, which is what
  `recon/omega/simthen.c`'s own table says for `notobst` and `remunav`, and
  **slot 8 is `trntoxy`**, TURN THE TANK TO \<n\> \<n\>, which
  `recon/omega/trnface.c` places at `0x1b7b6`. Confirmed from the Macintosh
  optab: entry 545 (slot 40) is `0x2B90A`, `simthen(tr_reg[15] != 1)` —
  `cmpib #1,%a0@(85) / sne`, the OBSTRUCTED test; entry 551 (slot 46) is
  `0x2B924`, the bare register 38 with `seq`; and entry 513 (slot 8) is
  `0x2C972`, two `opval()`s with the first parked and a call to `turnxy` at
  `0x2C8FC`. The two numbers look like one table read a row short.
* `trnface.c`'s opening says "`0x1b80e` is `tnkdead()`, which `simexec.c`
  declares", where `scnfor.c` calls the same address `simkill.c`'s.
  `scnfor.c` is right: ST `0x1b80e` is `linkw %fp,#0 / clrw 0x36f02` and then
  a roster walk that reads `tr_reg[61]`, tests it `> 0` and writes `#-1` over
  it -- `simkill()`, not a predicate. The Macintosh agrees by position as
  well as by content, `simkill` (`0x2C9B0`) being the function that follows
  `unlscn` (`0x2C992`) there exactly as `0x1b80e` follows `0x1b7dc` here.
* `launscn.c`'s header states as fact that "the original really did index the
  wrong variable". That is true of the Atari ST and **false of the
  Macintosh**, which indexes `i` -- see this revision's first finding, the
  Macintosh/ST divergence, above. The sentence
  is correct about the binary it was written against; it is listed here
  because a reader who takes `recon/omega` as the account of "the original"
  will carry the defect onto the wrong platform.

**The revision before it** finished **`fireops.c`: the nine statements the
FIRE and DETECT work left behind**. With it every one of the module's
nineteen statements is in. Each was disassembled before it was written and
matched against `recon/omega/fireops.c`, and so were the two rotation
routines the ALIGN forms reach (`recon/omega/oprot.c`) and Origin's `abs`,
`max` and `rand`. **The opcode count moved from 33 of 108 to 39**, and the
test count from 134 to 146.

| slot | Macintosh | statement | ST name | where |
|---|---|---|---|---|
| 38 | `0x2B1CA` | ALIGN TANK WITH SCANNER | `algntnk` | `src/ccl_vm.c` |
| 62 | `0x2B266` | COPY COMMLINK DATA | `comcpy` | `src/ccl_vm.c` |
| 80 | `0x2B1DE` | ALIGN SCANNER WITH TANK | `algnscn` | `src/ccl_vm.c` |
| 88 | `0x2B236` | CLEAR COMMLINK DATA | `comclr` | `src/ccl_vm.c` |
| 89 | `0x2B434` | GET DISTANCE TO \<x\> \<y\> | `getdist` | `src/ccl_vm.c` |
| 104 | `0x2B490` | GET RANDOM | `getrand` | `src/ccl_vm.c` |
| 105 | `0x2B4A6` | GET RANDOM TO \<value\> | `getrndt` | `src/ccl_vm.c` |
| 106 | `0x2B1F2` | BEEP | `opbeep` | `src/simulation.c` |
| 107 | `0x2B204` | BREAK | `opbreak` | `src/simulation.c` |

Every address was re-derived here and not taken from this ledger:
`optab[i]` is jump-table entry 505 + i, and `../omega_symbols.txt` resolves
entry 543 to `0x2B1CA`, 567 to `0x2B266`, 585 to `0x2B1DE`, 593 to `0x2B236`,
594 to `0x2B434`, 609 to `0x2B490`, 610 to `0x2B4A6`, 611 to `0x2B1F2` and
612 to `0x2B204`. BEEP and BREAK are in `src/simulation.c` rather than the VM
layer for the same reason the FIRE and scan statements are: they are gated on
`simcur == curtank`, so they need the roster and the display.

Five things came out of it worth putting at the top:

* **`getdist`'s operand order is settled from the Macintosh stream, and three
  of the nine statements were already wrong here.** `0x2B43C` parks the FIRST
  `opval()` in `%fp@(-2)` and `0x2B462` subtracts it from register 22,
  `TANKX`, while the SECOND stays in `%d0` and goes against register 23,
  `TANKY`, at `0x2B44E`. So the first operand is the **column** — the same
  convention `firexy` (`0x2B414`) was settled on next door, and the frame temp
  is the tell in both, because C does not order the evaluation of two
  arguments. `getdist` itself was already right;
  `test_getdist_fetches_the_column_first` now pins it with an asymmetric
  square checked from two tank positions, so that exchanging the operands
  *and* the registers — the double swap that cancels out and that has hidden
  this bug class here before — cannot pass either.
* **A DEFECT IN THIS DIRECTORY, fixed: GET RANDOM could roll 100.** `rand()`
  is Origin's (jump-table entry 186, `0x2EAAC`) and answers **0..n-1**:
  `cmpiw #1,%fp@(8) / bgt` and `moveq #0,%d0` is the shortcut, then
  `lim = (0x3FFFFFFF + n) / n` and `(seed & 0x3FFFFFFF) / lim`. So
  `rand(99) + 1` tops out at **99**. The handler had been passing its limit
  straight to a seam whose contract is 0..limit *inclusive*, so GET RANDOM
  could answer 100 and GET RANDOM TO \<v\> could answer v + 1. Both are fixed,
  and `test_get_random_tops_out_at_99` drives the real generator 500 times to
  show the ceiling is reached and never exceeded. A second gap went with it:
  the VM's random seam was **never wired to the simulation's `rand()`**, so a
  program containing either statement stopped the pass with
  `OMEGA_CCL_NO_RANDOM_SOURCE`. The original has one `rand()` over one seed
  and both statements now go through it.
* **The `oprot` asymmetry HOLDS on the Macintosh, read off the bytes rather
  than taken from the ST.** `oprot` (`0x2AA5A`) tests register **28** — the
  WEAPON's damage — at `0x2AA6C` and `tr_part[3]` at `0x2AA78`, where
  `opturn` (`0x2AAAE`) tests register **24**, the treads, and `tr_part[2]`.
  Neither looks at the scanner's own damage register or at the scanner part at
  all. So a tank whose weapon is wrecked **cannot turn its scanner**, and a
  tank whose scanner is wrecked **can** — which is right, because what
  `0x2AA5A` swings is the turret that carries the gun, and the FIRE statements
  aim along register 1, the very register it writes. Both charge `CY_ROTATE`
  unconditionally before the guard and spend fuel only inside it, and both
  mask with `DIR_MASK` in place on the parameter before `usefuel()`.
  `test_the_scanner_mover_is_gated_on_the_weapon` fails either way round.
* **`comclr`'s bug is reproduced and named.** The Comm-Link mailbox is eight
  coordinates plus the code and the number — registers 29..36, 39 and 47 — and
  COPY (`0x2B266`) moves exactly those ten. CLEAR (`0x2B236`) runs over **ten
  consecutive** registers from 29 (`cmpiw #10,%fp@(-2)` at `0x2B25A` against
  COPY's `cmpiw #8` at `0x2B294`), so it reaches 37 and 38 — `KITSLEFT` and
  `REMOTESLEFT` — and throws away the tank's repair kits and its remote
  scanners, while leaving the ally code and number it was meant to clear
  standing. `test_comclr_clears_ten_registers_and_that_is_the_bug` asserts all
  four halves of that. Neither statement charges a cycle, and both refuse
  outright without the Comm-Link item (`tstb %a0@(15)`, `tr_spcl[1]`).
* **`simrun` and `simstep` are no longer provisional.** `recon/omega/fireops.c`
  could only guess which of `0x38f18` and `0x38f1c` was which on the ST; the
  Macintosh settles it outright. `0x27A1E` is `simstep = mnuqry(2, 6, 18)`, so
  A5 `-1817` **is** the state of the very Single Step menu item BREAK ticks,
  and `0x26D36` gates `simidle()` on A5 `-1818`, so that one is the run flag.
  `simmode` (A5 `-1750`, a WORD) is compared against 1, 2 and 3 and nothing
  else at twenty-three sites in the whole image, which is what fixes
  `SM_TEST = 3` without a symbol — `0x26D3E`, inside `simidle`, being the
  `simexec(simmode == SM_TEST)` that names it.

Of the 32 distinguishable new rules, **all 32 were revert-checked one at a
time with `build/` removed first**, and each was caught by a named test. **One
rule is inert by construction and is named as such in the code**: whether
`comcpy`'s loop runs eight times or nine, because a ninth step would store
register 37 into register 56 and the code's own line immediately overwrites 56
with register 39 — only the tenth step reaches anything observable (register
57, `R_ALLYHQX`), and that is what the test checks. Three more casts are inert
and named: the `extw` on both ALIGN register reads, the `extw` on `curtank`,
and the sign extension on `getdist`'s two register reads. **One gap in the
existing reconstruction is reported and not fixed** — see below: `oprot` and
`opturn` both reach `tnkrot` (`0x5B42`), whose closing
`INVSet(tank, 62, dir)` at `0x5BDE` is outside its drawing guard, so the ten
TURN/ROTATE statements and the two ALIGN forms should all write `R_DRAWDIR`
and none of them does. (**Closed by the heading revision, and both of its
figures were wrong**: it is eleven TURN/ROTATE statements and thirteen in all,
and the remedy was not to move the movers -- see the top of this file.) **Three comment errors in `recon/omega/` are reported
and not edited**, all of them counting slips:

* `fireops.c`'s `BYTE-IDENTICAL:` paragraph still carries the figures from
  before the ALIGN/BEEP/BREAK half was prepended — "950 bytes" and "three of
  the thirteen". The module is **1120** bytes (`0x19ae2 - 0x19682`), which the
  header's own opening paragraph gives, and **nineteen** statements, which its
  own table lists; 950 is `0x19ae2 - 0x1972c`, the run from `comclr` on, and
  thirteen is nineteen less the six. The second paragraph's alphabet, "CLEAR,
  COPY, DETECT, FIRE, GET", is the same stale list.
* `fireops.c`'s `THE MAILBOX.` paragraph says it is "`tr_reg[29..39]` plus
  `[47]`" and "eleven for eleven". The range 29..39 includes 37 and 38, which
  the **same header** says four paragraphs earlier are `KITSLEFT` and
  `REMOTESLEFT` and nothing to do with the Comm-Link; and the paragraph's own
  list of what `transmit` writes — 29, 30, 32, 33, 34, 36, 39, 47 plus the 31
  and 35 `tnkdist` recomputes — is **ten**, which is also how many registers
  COPY writes (48..55, 56 and 46). So the mailbox is ten registers, 29..36, 39
  and 47, not eleven and not a range.
* `tnkrec.h`'s comment on `R_COPYX` reads "COPY DATA's copy of 29..39,
  48..58". COPY writes 48..55, 56 and 46; registers **57 and 58 are
  `R_ALLYHQX`/`R_ALLYHQY`**, named two lines below in the same file, and are
  never written by COPY at all. Confirmed from the Macintosh: `comcpy`'s loop
  bound is 8 (`0x2B294`) and its only other two stores are 56 and 46.

**The revision before it** added **the end of a battle: `endbatl()`
(`0x2D56A`) and the driver that reaches it**. With it the reconstruction can finish and score a
battle instead of only stepping passes. `endbatl` was disassembled before it
was written and matched against `recon/omega/endbatl.c`, and so was
`simidle()` (`0x26D36`), the idle step that calls it; `src/main.c` now runs a
battle to its end and prints the scoreboard. **This revision adds no opcode**
— `endbatl()` is not a handler and has no `optab[]` slot, so the count stays
at **33 of 108** — and the test count goes from 127 to **134**. Four things
came out of it worth putting at the top:

* **`0x2D56A` is `endbatl`, re-derived and not taken from this ledger.**
  `simover()`'s `rts` is at `0x2D568`, the next `linkw %fp,#-4` is at
  `0x2D56A`, the body runs to the `rts` at `0x2D678` (272 bytes, where the ST
  has 322), and the function at `0x2D67A` that follows is `simval` — the same
  neighbours `recon/omega/endbatl.c` records for `0x1c7a4` between `0x1c754`
  and `0x1c8e6`. **It has exactly one caller and it is not in the jump
  table**: the only `jsr %pc@(0x2d56a)` in the whole image is at `0x26D5C`,
  inside `simidle` (`0x26D36`..`0x26E14`), which ends where committed
  `rdscan` (`0x26E16`) begins.
* **`memchr()` here is Origin's, not the C standard's, and the difference
  decides every tank's rank.** Jump-table entry 369, `0x15036`: it takes
  `(pointer, LENGTH, value)` and answers an **index**, or the length when the
  value is absent (`moveal %fp@(8)` / `movew %fp@(12)` / `moveb %fp@(15)`,
  then `moveq #0,%d5` and `movew %d5,%d0` on the way out). So the one call in
  `endbatl` asks "where in the kill roll is tank *i*, and is it in it at
  all?". A reconstruction written against `<string.h>`'s `memchr` compiles,
  runs, and ranks everybody wrongly; `test_memchr_answers_an_index_and_not_a_pointer`
  pins all five of its differences. `memset` in this tree is `(p, n, c)` for
  the same reason — `savesim()` uses it on `tkranks[]` — and has no caller
  here.
* **The three A5 offsets `endbatl` touches confirm `commons.h`'s `simcpu`
  record outright.** With `numtank` at A5 `-2176`, `tkteams` (+139) is
  `-2037`, `tkranks` (+167) is `-2009` and `numbatl` (+2) is `-2174`, and
  all four appear in these 272 bytes — the first time this directory has
  needed more of `simcpu` than its first byte. `tkranks[]`'s stride is read
  off `mulsw #7,%d0` at `0x2D652`, which is where the seven places come from
  rather than from `prnsim.c`'s column headings.
* **A stalemate pays nobody, and it is the same number both ways.** The guard
  at `0x2D56E` compares `simstat.stalltm` with `5120` — the same word and the
  same literal `simover()` compares at `0x2D548`. So the test that ends a
  battle for want of anything happening is the test that refuses to pay for
  it. The **ranking pass is outside that guard**, so a draw is still ranked
  and still counted as a battle fought.

Of the 24 distinguishable new rules, **all 24 were revert-checked one at a
time with `build/` removed first**, and each was caught by a named test. One
rule is **inert by construction and is named as such in the code**: `memchr`'s
truncation of its value argument to a byte, which cannot bite when the only
caller passes a tank number in 0..14. No new defect in `src/`, and no
Macintosh/ST divergence beyond code generation — the ST branches straight off
the condition codes `jsr INVGet` left behind (`bnes` at `0x1c7ca`) where the
Macintosh emits an explicit `tstw %d0` first (`0x2D58E`). **Two comment errors
in `recon/omega/` are reported and not edited**, both in `endbatl.c`'s own
header: it says `-1` is the only value ever written to register 61, citing
`tnkat.c`, which `tnkrec.h`, `simkill.c` and `tnkhurt()` all contradict —
`DEAD_HIT` is 1, which is why the test here is a **non-zero** test and not a
negative one; and its account of `stalltm` names three of the counter's four
sites and omits the fourth, `0x1bc08` in `tnkmove`, which is the very clear
that makes its own conclusion ("it counts passes since the last real move")
true. The site it does name, `0x194de`, it calls "a tank opcode with seven
call sites ... whenever a live tank acts": that is `dofire`, which is not an
opcode but the shared body of `fireops.c`'s seven FIRE statements, and the
clear sits *after* its four refusals, so a refused shot leaves the counter
standing. All four ST sites were confirmed by scanning the ST text for
`clr.w 0x392aa` and `addq.w #1,0x392aa`, which occur at `0x194de`, `0x1bc08`,
`0x1c46a` and `0x1c4a2` and nowhere else.

**Two revisions before that** came **the sweep engine `doscan()` (`0x2AB06`) and
the six scan statements over it**: `detobs()` (`0x2B2BC`, optab 10), `scnehq()`
(`0x2C5F2`, 13), `scnobj()` (`0x2C602`, 20), `dettnk()` (`0x2B2DC`, 36),
`detscn()` (`0x2B2CC`, 37) and `scnenm()` (`0x2C612`, 58), plus `rdscan()`
(`0x26E16`) and the `SCANTBL.DAT` ray book behind them. Every one was
disassembled before it was written and matched against `recon/omega/doscan.c`,
`recon/omega/scnfor.c` and `recon/omega/fireops.c`. **The opcode count moves
again: 27 of 108 becomes 33 of 108**, and the test count 110 to 127. At 1350
bytes and one `link %fp,#-38` frame, `doscan` is the largest single routine
this directory has taken on, and the six handlers are the ONLY callers of it
in the whole image -- six `jsr %pc@` and no jump-table entry, so it is private
to its file exactly as `scnfor.c` says of the ST. Four things came out of it
worth putting at the top:

* **`SCANTBL.DAT` is byte-identical across platforms.** The Macintosh copy in
  `../Omega/OMEGA_DATA/`, the Atari ST's and the Amiga's are all the same
  1024 bytes (md5 `7aba2b1aeda0618ced5febe1c4b3724f`). So the ray book needed
  no re-derivation at all -- only the reader and the walk -- and
  `test_scantbl_dat_is_the_file_the_st_ships` reads both copies and compares
  them so the claim is in the suite.
* **Registers 2 and 3 were settled from the image, not from the ST's local
  names, which read backwards.** `batlset` (`0x2D1B2`) derives both from the
  SCANNER part `tr_part[4]`: register 3 (tank + 73) gets `4` for part 10 and
  `(n - 1) % 3 + 1` otherwise, so 1..4, an ANGLE CODE; register 2 (tank + 72)
  gets 20, 35 or 50 in three bands, a RANGE. `doscan` then scales register 3
  by `asll #4` to index `scantbl[]`'s forty-word header (`0x2AC0C`,
  `0x2AC5C`) -- five fan shapes of eight headings -- and uses register 2 as
  the ray COUNT (`0x2AC1A`, `0x2AFAC`). The ST's `doscan.c` calls the first
  `range` and the second `n`; the registers are named for what the player
  sees, and it is the locals that mislead.
  `test_the_angle_picks_the_fan_and_the_range_counts_the_rays` fails if the
  two are swapped.
* **A DETECT is not a scanner statement**, and that settles against the
  manual a point this project has met before. All three refusals sit inside
  the `what < 4` arm (`0x2ABE2`..`0x2AC04`), so `DETECT OBSTRUCTION` answers
  with the scanner wrecked, with no scanner fitted and with the tank bone
  dry. It also charges 4 cycles against a scan's 8, leaves `R_SCANLOCK`
  standing, sweeps a fixed three rays of angle row 0, reports a tank as the
  flat `OB_TANK` rather than `FT_TANK | n`, and never touches
  `simstat.delrow`/`delcol`.
* **`R_DRAWDIR` is written on every sweep**, and it is not `R_SCANDIR`.
  `doscan` calls `tnkrot()` (jump-table entry 102, `0x5B42`) whose closing
  `INVSet(tank, 62, dir)` at `0x5BE2` is OUTSIDE its drawing guard, so a
  `DETECT OBSTRUCTION AT <n>` swings the drawn turret to the operand heading
  while leaving the scanner head alone. The drawing itself, and `drwstep()`
  (entry 78, `0x5CE4`), are seams.

Of the 76 distinguishable new rules, **72 were revert-checked one at a time
with `build/` removed first**, and each was caught by a named test. **Two are
inert by construction and are named as such in the code**: which of the two
axes the inner walk steps first (both are stepped every pass and the loop
leaves only when both have arrived), and the `what != SK_ENEMY` guard in front
of the terrain switch (the switch's own table sends case 2 to the default, so
the guard is belt and braces -- the ST writes both). **Two more cannot be
revert-checked on a host at all and are named as such too**: the two
`fldclip()` calls. They are not inert in the original -- they are what keeps
the `fldmap[]` index in range -- but on the board they change nothing, because
a ray with one end off an edge still passes through that edge's square on its
way to the other end. The only states that separate clipped from unclipped are
out-of-bounds reads of `fldmap[]`, which the 68000 performs harmlessly and a C
host may not perform at all. No new defect in `src/`, and no Macintosh/ST
divergence beyond code generation -- the Macintosh compiler left the `link`
out of all six wrappers where the ST's gave the three SCAN forms a
`link a6,#0`. **Two comment errors in `recon/omega/tnkrot.c` are reported and
not edited**: its header is titled `TNKTURN.C` when `tnkturn.c` is a different
module (`0x20ff0`, the chassis half) and this one is `tnkrot` at `0x20f16`;
and it places `drwstep`'s call site `0x18ff4` "inside the simulated-CPU move
opcode", which is the same mistake `scnfor.c` already flagged in `drwstep.c`
and which was fixed there but not here -- `0x18ff4` is inside the sweep engine
`doscan` (`0x18e22`..`0x19484`), as this revision's own disassembly of the
Macintosh twin confirms.

**Three revisions before that** came **the seven FIRE statements**, which are what joins
`dofire()` to play: `firobj()` (`0x2B30C`, optab 3), `firetnk()` (`0x2B3A0`,
30), `firexy()` (`0x2B414`, 53), `firetdr()` (`0x2B3C0`, 90), `firscn()`
(`0x2B34C`, 91), `firobs()` (`0x2B32C`, 92) and `firehq()` (`0x2B2EC`, 99).
Each was disassembled before it was written and matched against
`recon/omega/fireops.c`. **The opcode count moves for the first time in three
revisions: 20 of 108 becomes 27 of 108**, and the test count 103 to 110. Three
things came out of it worth putting at the top (the counts above supersede
these):

* **`optab[]` is readable, so a slot number no longer rests on the ST source.**
  It is 108 longs at A5 `-524` (`asll #2` at `0x2D450`), each a jump-table
  pointer, and `../omega_symbols.txt` numbers the jump table: **`optab[i]` is
  entry 505 + i**. Entry 505 is `0x2C51C` (`RESUME`, slot 0), entry 612 is
  `0x2B204` (`opbreak`, slot 107), entry 613 is outside the table -- 108
  exactly. All nineteen of `fireops.c`'s statements land on the slot its header
  gives them, and so does every handler already identified here by other means.
* **`FIRE AT <n> <n>` fetches the COLUMN first**, settled from the instruction
  order at `0x2B414`..`0x2B42A` and cross-checked against `getdist`
  (`0x2B434`) next door. See the audit; `test_firexy_fetches_the_column_first`
  fails if the two are swapped.
* **`simdrow[]`/`simdcol[]` are no longer inherited from the ST.** The two
  WORD tables at A5 `-772` and `-756`, which `setdest` and the two direction
  FIRE forms share, are in the DATA resource at file offsets `0xF92` and
  `0xFA2` -- sixteen apart as the A5 offsets are, and followed by `terrtyp[]`
  at `0xFB2` (A5 `-740`) and `cpuspd[]` at `0x1012` (A5 `-644`), which is the
  run that identifies them. `src/ccl_vm.c` now holds one copy of each,
  `omega_ccl_simdrow()`/`omega_ccl_simdcol()`, read by both callers, which is
  what `recon/omega/fireops.c` says the originals are.

Of the 25 distinguishable new rules, **all 25 were revert-checked one at a
time with `build/` removed first**, and each was caught by a named test. One
rule in the slice is **inert by construction and is named as such in the
code**: the direction forms clamp nothing, but `dofire()`'s own `fldclip()`
applies exactly the same `0..MAPLAST` clamp to the same two axes, so a
handler-side clamp would be indistinguishable. No new defect in `src/`, and no
Macintosh/ST divergence beyond code generation -- the two compilers even order
`firexy`'s pushes differently and arrive at the same argument order. One
comment error in `recon/omega/fireops.c` is reported and not edited: its
statement table gives `getrndt`'s ST address as `0x19a20+`, which is
`getdist`'s; the ST text puts `getrndt` at **`0x19aba`**.

**And before that** came **firing**: `dofire()` (`0x2B04C`), `hittnk()`
(`0x2A56A`), `hitfld()` (`0x2A64A`), `fldclip()` (`0x2A6EE`) — the one routine
of `cansee.c` the scanning revision named and left out — and the three tables
behind a hit, `hitdmg[]`, `hitreg[]` and `shldsft[]`. Every one of them was
disassembled before it was written and matched against `recon/omega/dofire.c`
and `recon/omega/usefuel.c`. **The range rule is the headline**: the walk from
the tank's own square runs at most **four steps** and then fires at wherever
it got to, so a FIRE at a square ten away lands four squares along the line —
no refusal, and the full cost paid. Of the 52 distinguishable new rules, 45
were revert-checked one at a time against a named test with `build/` removed
first; **six are inert by construction and are named as such in the code**
(`fldclip()`'s `> MAPLAST` spelling, three sign extensions whose registers
cannot go negative, `hitfld()`'s unmasked cell read, and the shield being
asked once per row rather than once), and **one is untestable** -- the weapon
switch's missing default arm, which a tank built in the designer cannot
reach. One genuine **limit of evidence was
lifted**: the three hit tables, and `distreg[]` with them, really are readable
from the Macintosh — not from `../OMEGA_flat.bin`, but from
`../files/omega_extract_all/other/DATA_0.bin`, the game's own DATA resource.
The test count went from 85 to 103. The opcode count did **not** move at the
time: `dofire()` is the shared body of the seven FIRE statements and not an
opcode handler, and none of those seven optab slots was implemented until this
revision.

**Before that** came **the scanning half of a battle pass**: `scnlock()`
(`0x2CA42`), `tnkdist()` (`0x2CFA8`), the sight geometry they rest on —
`cansee()` (`0x2A8F4`) over `stpline()` (`0x2A79E`) — and the pass wiring that
joins them to the mover, the `chg` flag, with the original's own
read-before-write of it reproduced. The mover now answers the original's
`0` / `(BYTE) -1` instead of a host result code, which is the seam the
previous revision deliberately left open. Every routine was disassembled
before it was written. Of the 56 new rules, 52 were revert-checked one at a
time against a named test, each with `build/` removed first; the other **four
are inert by construction and are named as such in the code** — `stpline()`'s `dy >= dx` (the two spellings
differ only on a pure diagonal, where both arms draw the same squares),
`scnlock()`'s two direct register stores (INVSet's 0..100 clamp cannot reach a
0..63 square), the sign extension on the lock word, and the uninitialised
`chg` itself. No Macintosh/ST divergence turned up beyond code generation, and
no new defect in `src/`. One limit of evidence is recorded below: `distreg[]`'s
eight values are the ST table's, because the Macintosh A5 initialised data is
not in `../OMEGA_flat.bin`. The test count goes from 64 to 85.

**Before that again** came **deaths and the stall counter**: `simkill()`
(`0x2C9B0`), `explode()` (`0x5F34`, CODE 2), the sweep's single call site in
the scheduler (`0x2D4E4`), `simstat.stalltm` and `simover()` (`0x2D540`), and
it unified `R_ISDEAD` — the host flag `OmegaSimTank::dead` is **gone** and
death is register 61 and nothing else. All 17 of its rules were revert-checked
one at a time; the count went from 55 to 64.

**Earlier still** came the battlefield map, the mover's real
decision and
`tnkhurt()`, on the same footing: every routine below was disassembled before
it was written, and 54 of the 55 new rules were then revert-checked one at a
time against a named test (the one exception is named where it belongs, in the
`tnkhurt()` row). The map routines turned out **not** to be in CODE 7 at all
— the Macintosh build put the battlefield engine in **CODE 2**, flat base
`0x1000`, and CODE 7's `tnkmove` reaches `fldset` through the A5 jump table
rather than pc-relative. That jump table is `../omega_symbols.txt`: entry *n*
is reached as `jsr %a5@(32 + 8n + 2)`, which is how `jsr %a5@(666)` was
resolved to `fldset` at `0x558E`.

Addresses are offsets into `../OMEGA_flat.bin`. Unless a row says otherwise
they are in CODE 7, whose flat base is 0x26000; the battlefield engine,
`explode()` included, is in CODE 2, base 0x1000.

| Subsystem | State | Evidence / next boundary |
|---|---|---|
| p-code dispatcher | verified | `0x2D33E`. Accepts opcode `00..6B` and indexes the 108-entry table at A5 `-524`; the bound is `cmpib #108` at `0x2D410`. Identical to `recon/omega/simexec.c`, including its uninitialised read of `chg`. |
| Operands and labels | verified, implemented, tested | `0x2A1E8`, `0x2A28A` = `recon/omega/operand.c` `opval`, `oplab`. Bit 7 selects a variable; below 48 a user variable, from 48 a system register. Neither original bounds-checks the read. |
| Control flow | verified, implemented, tested | `0x2B572`, `0x2B53E`, `0x2B530`, `0x2C4EE` = `simthen`, `branch`, `opdo`, `opret`. `0x2C51C` is the second `RESUME` (opcode `0x00`), which restarts the program when the `DO` stack is empty; **not implemented**. |
| `DO` stack overflow | verified, implemented | `0x2B4BE` = `recon/omega/branch.c` `opcall`. Eight frames at tank offset 36; on overflow the oldest is discarded, the depth stays 8, and 32 bytes are moved where 28 would do — an original off-by-one, harmless because the last slot is overwritten immediately. No longer "deferred until emulator validation". |
| Variable arithmetic | verified, implemented, tested | `0x2C120`, `0x2C148`, `0x2C17C` over the store at `0x2A24C` = `asgops.c` + `operand.c` `opset`. The destination is masked to five bits and the value clamped to 0..100. |
| General conditional | verified, implemented, tested | `0x2BDF6` = `ifrange.c` `ifrel`: operand, operator byte, operand, then the `THEN` helper. |
| Comparison operators | **verified directly** | `0x2A336` = `operand.c` `oprel`. Both operands masked with 255; the inline jump table at `0x2A34E` (bounds 0/5) reaches `seq`, `sne`, `slt`, `sgt`, `sge`, `sle` and a default of 0. The previous entry said the switch was unreadable and the codes were correlated from `.DSN`/`.TNK` pairs; that correlation was right, and is no longer needed. |
| Distance and random | **verified, implemented, tested**, one defect fixed | `0x2B434` = `fireops.c` `getdist`, optab slot 89: the Chebyshev distance into register 41 (`XYDIST`), stored as a bare `moveb %fp@(-1)` so nothing clamps it. The **FIRST operand is the column** — `0x2B43C` parks it in `%fp@(-2)` and `0x2B462` subtracts it from register 22 while the second goes against register 23 at `0x2B44E`. `0x2B490` / `0x2B4A6` = `getrand` / `getrndt`, slots 104 and 105: `rand(99)+1` and `rand(n)+1` into register 45 (`RANDOMNUM`), also a bare `moveb`. **Both tops were one too high here until this revision** — `rand()` answers 0..n-1, so GET RANDOM is 1..99 and GET RANDOM TO \<v\> is 1..v, and `rand()`'s `n <= 1` shortcut makes TO 0 and TO 1 both answer 1. |
| Direction geometry | verified, implemented, tested | `0x2A9D6` is the original `calcdir` (`recon/omega/cansee.c`), 0..7 with North for the same square. It is **not** `dirto`, the other direction routine, which returns 1..8 with 8 for North and -1 for the same square; `dirto` is reached through A5 `1474` from `0x2B58A` and is not reconstructed. |
| Movement destination | implemented, fixed | `0x2C2A8` = `movshld.c` `setdest`: cooldown 40, row from register 23 via the row table at A5 `-772`, column from register 22 via the column table at A5 `-756`, each clamped to 0..63 and stored to registers 21 and 20. The reconstruction had `TANK_X`/`TANK_Y` and `DESTINATION_X`/`DESTINATION_Y` swapped, so it added the column step to the row and vice versa; corrected, and the register numbers are now pinned by raw index in the tests. The two delta tables are `simdrow`/`simdcol`, and as of the FIRE revision they are no longer inferred, no longer private to this function and no longer duplicated in `src/`: see the `simdrow[]` / `simdcol[]` row. |
| Turning | verified, implemented, tested | `0x2AAAE` = `oprot.c` `opturn`: cooldown 16 unconditionally, then guards on tread damage < 100 (`cmpib #100,%a0@(94)`, register 24), the drive part being present (`tstb %a0@(11)`, `tr_part[2]`), and fuel remaining (`tstb %a0@(88)`), and only inside those guards the mask (`andiw #7,%fp@(8)`) and the single `usefuel()` call, then `tnkturn(simcur, dir, -1)` and the write of register 19. `0x2C8BA`, `0x2C8D4`, `0x2C8EE` are the three operand forms and `0x2B1CA` (optab slot 38) is ALIGN TANK WITH SCANNER. |
| Scanner rotation | verified, implemented, tested | `0x2AA5A` = `oprot.c` `oprot`: cooldown 16, guarded on *weapon* damage (`cmpib #100,%a0@(98)`, register 28), the weapon part (`tstb %a0@(12)`, `tr_part[3]`) and fuel — the original really does gate a scanner rotation on the weapon, on both platforms, and it never looks at the scanner's own damage register or part at all. Read off the two routines side by side this revision, not inherited. `0x2C53A`, `0x2C554`, `0x2C56E` are the three operand forms and `0x2B1DE` (optab slot 80) is ALIGN SCANNER WITH TANK. |
| Shield opcodes | verified, implemented, tested | `0x2C384` = `movshld.c` `raishld` and `0x2C286` = `lowshld`. Both charge a `usefuel()` **before** their own tests; raising needs the Shield item and fuel and costs 10 cycles, lowering needs only the item and costs 5. |
| Fuel clock | verified, implemented, tested | `0x2A3C6` = `usefuel.c` `usefuel`, disassembled line by line (the audit tabulates the correspondence). Three ticks a call off the clock, refill from `cpuspd[]` by the **drive** part, doubled by the Energy Miser, one unit of register 18 burnt only when the clock runs out. `batlset.c`'s first fill is `omega_ccl_vm_load_fuel` and is **not** doubled. |
| Running dry | verified, implemented, tested | The charge that empties the tank clears register 60 and runs `simkill()`'s three booking lines — `tmlive[]`, `killist[]`, `numlive` — and does **not** set `R_ISDEAD`. The tank stays on the map and keeps running its program; it loses movement and scanning, and with them the fetch, because an opcode is fetched only at the destination. An already-empty tank keeps ticking, burns nothing and is never booked out twice. |
| Cooldowns | partly implemented | `CY_MOVE`, `CY_ROTATE`, `CY_RAISE` and `CY_LOWER` are charged into the byte at tank offset 68 and counted down by the scheduler, **and the mover's per-step recharge is now in**: `0x2CC8C`..`0x2CCBE` loads `CY_MOVE + mvcost[tr_part[0]] + cpuadj[tr_part[2]]` over `setdest`'s flat 40, from the tables at A5 `-92` and A5 `-81`. The rest of `recon/omega/tnkrec.h`'s `CY_*` belong to opcodes that are not implemented. The full table is in `../OMEGA_Bytecode_Reference.md`. |
| Scheduler | implemented, fixed | `0x2D33E` = `simexec.c`. Two earlier divergences, both corrected: the alternate-pass test needs *both* special item 8 and a cooldown of ten or less (`cmpib #10` at `0x2D38A`), and the pass flag flips at the end of every pass, not only a productive one (`0x2D4E8`). The opcodes charge the cooldown the scheduler counts down, a raised shield spends a charge on every pass the tank acts (`0x2D466`) and the movement/scanning block is inside `if (FUELLEVEL)` (`0x2D474`). The stall counter is bumped at the top of every pass (`0x2D34A`) and the death sweep runs at the end of a productive one (`0x2D4E4`). **New this revision:** the scanning half (`0x2D480`..`0x2D4CA`) is in, so the only thing a pass still lacks against `simexec.c` is the 56 opcodes that are still unimplemented (69 before the lock group), the `trace`/`shwcode` argument and the `Error()` report. |
| Deaths | **verified, implemented, tested** | `0x2C9B0` = `simkill.c` `simkill`, disassembled line by line (the audit tabulates it). Walk the roster; a tank whose `R_ISDEAD` is **positive** — the signed `tstb/bles` at `0x2C9CE`, so `DEAD_HIT` only — gets `DEAD_GONE` written **straight into the register** (`0x2C9D8`; `INVSet`'s 0..100 clamp would make it 0), is blown up through `explode()` with the crater flag, and is booked out through the same three lines `usefuel()` uses — but only `if (R_FUELLEVEL)` (`0x2C9F0`), so a tank that had already run dry is not booked out twice. |
| What a wreck leaves | **verified, implemented, tested** | `0x5F34` = `explode.c` `explode`, **CODE 2**, jump-table entry 82 (`jsr %a5@(690)` at `0x2C9DE`). The square comes out of registers 23 and 22 through `INVGet`; with the crater flag it becomes `TR_BLAST` 81 unless its terrain **class** is `TT_WATER` (`0x5F88`), and either way the write goes through `fldset()` (`0x5FC0`). That is what frees the square: `fldset()` rewrites the whole cell byte and then asks `tnkat()` whether to put `FM_TANK` back, and `simkill()` has already written `DEAD_GONE`. The five-frame animation from `0x5FC6` on — `fldvis`, `fldxy`, `Tdraw`, `delay`, `shwtank` — is rendering and is a seam. |
| `R_ISDEAD` | **verified, implemented, tested** | One register, two readers that disagree on purpose, and both are now in as they are. The scheduler (`0x2D36C`, `tstb/bne`) skips any **non-zero** value, so a `DEAD_HIT` tank stops running immediately; `tnkat()` (`0x545C`) and `tnkhere()` (`0x2A976`) skip only a **negative** one, so the same tank still blocks its square and still takes hits until the sweep. `OmegaSimTank::dead` is **gone**: there is no host death flag any more. `DEAD_HIT` is written by `tnkhurt()` and by the SELF DESTRUCT opcode (`recon/omega/scnfor.c` `selfdst`, optab slot 4, Macintosh `0x2C622`, **in as of the lock revision**); `DEAD_GONE` only by `simkill()`. All three writers are now reconstructed, and the register is closed. |
| Stall counter | **verified, implemented, tested** | `simstat.stalltm`, A5 `-846`, which is simstat + 0 and so located the whole 48-byte record (`tmlive[0]` `-844`, `numlive` `-838`, `simkey` `-832`, `simflip` `-831`). `batlset` clears it at `0x2D326`, `simexec` bumps it once a pass at `0x2D34A` — at the top of the `while` body, so it counts passes and not tanks — and `tnkmove` clears it at `0x2CC88`, which is *after* the two `usefuel()` calls and *before* the cell is read, so a step a wall turns back still counts as something happening. `dofire` clears it too, at `0x2B08A`, and that is in as of the firing revision -- but only on a shot that is not refused, because the clear sits *after* the four refusals. |
| End of battle | **verified, implemented, tested** | `0x2D540` = `simctl.c` `simover`, a leaf with no frame reading five words of simstat: `numlive <= 1`, `stalltm >= 5120`, and with `tmlive[TEAM_NONE]` empty either team wiped out, the three words read separately at `0x2D550`/`0x2D556`/`0x2D55C`. The **battle driver** that calls it is in as of this revision — see the two rows below; `setkey` (`0x2D502`) and `picktnk` (`0x2D510`), `simctl.c`'s other two, are UI. |
| Scoring a battle | **verified, implemented, tested** | `0x2D56A`..`0x2D678` = `endbatl.c` `endbatl`, 272 bytes and one `linkw %fp,#-4` frame, disassembled line by line (the audit tabulates it). Two passes and a counter. **The win**: unless the battle was a stalemate — `cmpiw #5120,%a5@(-846) / bgew` at `0x2D56E`, the same word and the same literal `simover()` tests at `0x2D548` — every tank that is still standing (`R_ISDEAD` clear, the **non-zero** test at `0x2D58E`, so `DEAD_HIT` counts as dead here), still has fuel (`0x2D5A0`) and whose side still has a tank alive (`simstat.tmlive[TEAMOF(i)]`, `0x2D5C2`) collects one `R_WINS`, register **40**, read and written **through** `INVGet`/`INVSet` — so the 0..100 clamp applies to a victory count. **The place**: `memchr(killist, numtank - numlive, i)` (`0x2D608`) says where the tank is in the roll of the dead; not in it means it survived and finished **first**, place 0 (`0x2D62C`), otherwise the tank that died j-th finished `min(6, numtank - j - 1)` (`0x2D640`), so the **first to die comes last** and everybody past seventh shares the seventh column. `simcpu.tkranks[i][n]++` (`0x2D660`, stride 7 from `mulsw #7`), then `simcpu.numbatl++` (`0x2D672`). It **resets nothing** — `stalltm`, `numlive`, `tmlive[]` and `killist[]` are left as the battle left them, because `rstbatl()` is what clears them and `rstbatl()` is a seam. Out of scope and named as seams: `savesim()` and the `.SIM` file, the between-battle screens, all rendering. |
| The battle driver | **verified, implemented, tested** | `0x26D36`..`0x26E14` = `simchar.c` `simidle`, ending where committed `rdscan` (`0x26E16`) begins. Only the scoring half is reconstructed and it is four instructions' worth: `simexec()` (`0x26D4C`), `simover()` (`0x26D52`), and only on yes `endbatl()` (`0x26D5C`) and `batlcur = batlcur < 99 ? batlcur + 1 : 0` (`0x26D60`, A5 `-1824`). **It is `endbatl()`'s only caller in either image** — the single `jsr %pc@(0x2d56a)` in `OMEGA_flat.bin`. The order is what makes it work: a tank killed during the pass is booked out by `simkill()` at the END of that pass, which is why `simover()` answers yes on the very call that killed it. Seams: `simval(3)` (`0x2D67A`), `statdrw()` (`0x273D4`), the `.SIM` write through `wrtsim`, `rstbatl()`/`drwdisp()` for the next battle, the `SCR_PROMO` / "Simulation Completed" ending at `batltot` (A5 `-1826`), `mapblnk()`, and the `simrun` gate (A5 `-1818`) around all of it, which is the host's loop here. |
| Origin's `memchr` | **verified, implemented, tested** | `0x15036`, jump-table entry 369 (`jsr %a5@(2986)` at `0x2D612`). **NOT the C standard's.** `(pointer, LENGTH, value)` — `moveal %fp@(8),%a4`, `movew %fp@(12),%d6`, `moveb %fp@(15),%d7` — and the answer is an **index**, `movew %d5,%d0`, or the length itself when the value is absent. `n <= 0` answers 0 without reading the pointer (the signed `cmpw %d6,%d5 / bges` at `0x15050` is made before the first load), which is what a battle nobody died in hands it. One rule of it is inert here and said so in the code: the value is truncated to a byte, and the only caller passes a tank number. `memset` in the same module is `(p, n, c)` and has no caller here; `savesim()` is what uses it, on `tkranks[]`. |
| `simcpu`'s own record | **verified** | `commons.h`'s 272-byte `struct simcpu`, confirmed outright by the four A5 offsets `endbatl` touches: `numtank` at `-2176` (+0, a BYTE), `numbatl` at `-2174` (+2, a BYTE), `tkteams[]` at `-2037` (+139) and `tkranks[15][7]` at `-2009` (+167). Before this revision only the first byte was needed. `killist[]` at `-798` is simstat + 48, immediately past the status record, which is a Macintosh layout accident — on the ST the two are `0x36eee` and `0x392aa` — and corroborates the record's 48-byte size rather than being a rule. |
| Per-tick movement geometry | **verified, implemented, tested** | `0x2CBE8` (`tnkmove.c`) over `0x2A742` (`cansee.c` `stepto`), disassembled in full for this revision and matched statement by statement. All of it is now in: the two refusals (treads at `DMG_MAX`, no drive part) which spend nothing, `stepto`, the two `usefuel()` calls *before* the square is examined, the `tr_wait` recharge, the tank-on-tank collision with `tnkhere()` (`0x2A976`), the five terrain classes and their damage, and `tnkmov()` (`0x5DF0`) to carry the occupancy bit over. The `try_move` sink is **gone**, `simstat.stalltm = 0` (`0x2CC88`) is in, and as of this revision so is the routine's own answer: `0` at `0x2CF78` and the rest, `(BYTE) -1` at `0x2CFA2` after `tnkmov()` and the two register writes. That answer is what `chg` is or-ed with. The one seam left is `simsfx()`. |
| The battlefield | **verified, implemented, tested** | `fldmap[64][64]` at A5 `-23402`, and in CODE 2: `onmap` `0x510A`, `fldclr` `0x5182`, `clrtnks` `0x505A`, `tnkat` `0x545C`, `fldset` `0x558E`, `tnkmov` `0x5DF0`, `explode` `0x5F34`, `fldok` `0x63BE`, `fldocc` `0x6BDE`; `tnkhere` `0x2A976` in CODE 7. Each matched against `onmap.c`, `fldclr.c`, `clrtnks.c`, `tnkat.c`, `fldset.c`, `tnkmov.c`, `explode.c`, `fldok.c`, `fldocc.c`. `terrtyp[96]` (A5 `-740`) is in by raw code. Seams: every repaint the originals end with — `fldrdw()` from `fldset`, `mapcell()`/`drwdisp()`/`fldvis()`/`shwtank()`/`delay()` from `tnkmov`. |
| Scanner lock tracking | **verified, implemented, tested** | `0x2CA42` = `scnlock.c` `scnlock`, disassembled line by line (the audit tabulates it). Register 59 carries the scan mode in its high nibble and the locked tank in `FT_WHO`; a clear register answers 0 and costs nothing. The switch at `0x2CA76` (jump-table entry 3, inline table bounds **2..2**) has one case, `LK_ENEMY`, so a `SCAN FOR OBJECT` lock and every other mode fall to the default and use the OBJ record. Four refusals — `FT_TANK` set, an empty type register, a dead tank, a blocked line — all go through `unlscn()` (`0x2C992`), which clears register 59 and charges `CY_LOCK` **only if** `tr_spcl[SI_LOCK]` is set. `unlscn()` is ALSO optab slot 25's whole body, and as of the lock revision the opcode table reaches it: the function has moved into `src/ccl_vm.c` as `omega_ccl_unlscn()` so that one function serves the opcode and this helper, as in the original (three call sites inside `scnlock()` at `0x2CB54`, `0x2CB5C` and `0x2CB64`, plus the table entry). Otherwise the square goes into `slot - 3` and `slot - 2` as **direct** stores (`0x2CB0A`, `0x2CB18`) and `calcdir()` points the head (`0x2CB8C`). |
| The scan distances | **verified, implemented, tested** | `0x2CFA8` = `tnkdist.c` `tnkdist`. Eight `(X, Y, DIST)` triples through `distreg[]` (A5 `-59`), the Chebyshev distance from registers 22 and 23, zero wherever the X register is zero, all of it through `INVGet`/`INVSet` — `abs()` is jump-table entry 365 (`0x14DE4`) and `max()` entry 386 (`0x14DC2`), with the **column** difference pushed first. **Evidence limit:** the Macintosh pins the shape — a `BYTE` array walked to its zero, each entry's X at `- 2` and Y at `- 1` — but the eight values could not be read out of `../OMEGA_flat.bin`, because the A5 initialised data is a separate DATA resource. **Retired by the firing revision:** that resource is extracted beside the image, as `../files/omega_extract_all/other/DATA_0.bin`, and `distreg[]`'s nine bytes `07 0b 0f 1f 23 32 36 2c 00` occur in it exactly once, at `0x123B`. The values are the ST's and the Macintosh now says so too. |
| Sight geometry | **verified, implemented, tested** | `cansee.c` is six routines and the Macintosh keeps them in the ST's order: `fldclip` `0x2A6EE`, `stepto` `0x2A742`, `stpline` `0x2A79E`, `cansee` `0x2A8F4`, `tnkhere` `0x2A976`, `calcdir` `0x2A9D6`. **All six are now in**: `fldclip` came with firing, which is its other caller, and is twelve instructions that clamp each axis to 0..`MAPLAST` on its own. Note what it is *not* — it asks nothing about the grid, so a FIRE off the board is not refused, it is aimed at the edge square. `cansee`'s loop steps **before** it judges, so the square it starts on is never tested — a tank in a wood sees out of it — and `stpline` walks in from the destination, rounding the minor axis towards it, which makes `cansee` **asymmetric**: A can see B while B cannot see A. Both are deliberate and pinned. |
| The `chg` flag | **verified, implemented, tested** | `0x2D496`..`0x2D4CA`. `chg` is one byte of `simexec`'s own frame (`fp@(-2)`), live across every tank of every pass of one call. It is written **only inside** the scanner gate and OR-ed into unconditionally (`orb %d0,%fp@(-2)` at `0x2D4A2`), so **the original reads it before it is written** — reproduced, and deliberately not initialised here either. It cannot be observed: the gate on `tnkdist()` repeats the same two scanner tests that gate the write, and nothing between them can turn a failing test into a passing one. `test_chg_is_read_before_it_is_written_on_purpose` names it; `test_nothing_changed_means_no_distance_refresh` shows that a working scanner that finds nothing writes its own 0 rather than reading stale. |
| Firing | **verified, implemented, tested** | `0x2B04C` = `dofire.c` `dofire`, disassembled line by line. Two `usefuel()` charges **before** anything is tested; then four refusals that spend nothing more and leave the stall counter alone — weapon at `DMG_MAX` (`0x2B05C`, signed `cmpib`/`bge`, so 99 still fires), no weapon part (`0x2B06A`), a dry tank (`0x2B076`) and **its own shield up** (`0x2B082`). Then `simstat.stalltm = 0` (`0x2B08A`), the `tr_wait` charge from the switch at `0x2B09C`, `fldclip()` on dofire's **own** two parameters (`0x2B112`, two `pea`s), the four-step walk, `tnkfire()` (`0x2B19A`, jump-table entry 88 = `0x57C0` in CODE 2, a seam, and **the right one**: see the firing item in the gap list -- the whole of it is behind `optchk(OPT_NOGRAPH)`) and then `hittnk()` or `hitfld()` on the same `FM_TANK` bit the walk broke on. Its seven callers are in as of this revision; see the FIRE-statement row below. |
| Weapon range | **verified, implemented, tested** | **The four squares are a cap, not a test.** `clrw %fp@(-10)` at `0x2B120` and `cmpiw #4,%fp@(-10) / blts` at `0x2B182`: the walk runs at most four `stpline()` steps and then fires at wherever it got to. A FIRE ten squares away lands four squares along the line, at full cost and with no refusal — the `WITHIN` / `BEYOND WEAPON RANGE` opcodes test the same 4 from the other side, and neither is reconstructed. A target inside four is reached and the spare iterations write nothing, because `stpline()` returns untouched once the walk has arrived — which is also why **firing at your own square shoots yourself**. |
| Weapon classes | **verified, implemented, tested** | The switch at `0x2B09C` is the dense form, bounds 1 and 8: weapons **1, 2, 3 and 8** cost `CY_SHELL` 50 and fire shot kind 0, **4 and 5** cost `CY_BEAM` 30 and fire kind 3, **6 and 7** cost `CY_GAUSS` 40 and fire kind `wpn - (WP_GAUSS - SH_GAUSS)`, which is 1 and 2. The nuke sharing an arm with the three shells is the entry no reading of the weapon list would predict. The default displacement jumps past both arms, so a weapon part outside 1..8 — only reachable from a corrupt `.TNK` — leaves `tr_wait` and the shot kind as the frame found them; that arm is reproduced and is **untestable**, and is said so in the code. |
| What a hit does | **verified, implemented, tested** | `0x2A56A` = `usefuel.c` `hittnk`. `tnkhere()` names the target; the five rows of `hitdmg[]` for the **firing** tank's weapon go into registers 17, 25, 24, 28 and 4 in that order, each through `tnkhurt()`, and each shifted right by `shldsft[wpn]` when the **target's** shield is up — once per row, as the image asks it. A square with no live tank is reported through `Error()` and **looked up again** (`0x2A5BC`), which answers the same -1; all five rows then run anyway with a tank of -1, damaging nothing but still spending five rolls of `rand()`. Reproduced, because the generator is shared. |
| What a round does to terrain | **verified, implemented, tested** | `0x2A64A` = `usefuel.c` `hitfld`. Classes `TT_WALL` and `TT_WATER` are left alone — tested for **equality** at `0x2A670` and `0x2A680`, so a wall is the one thing a round neither passes nor marks. The switch at `0x2A688` is the **sparse** helper (`jsr %a5@(42)`, entry 1): a count of three, a default displacement and three (displacement, value) pairs, each relative to its own word, which resolves 83 to `0x2A6A0`, 90 and 91 both to `0x2A6CA` and the default to `0x2A6D2`. Code 83 becomes 84 and wipes a side's `tmlive[]` word; 90 and 91 become 52, which `terrtyp[]` makes water; everything else becomes `TR_CRATER`. **This is `tnkmove`'s broken HQ line written correctly** — see the defect list. |
| The hit tables | **verified, implemented, tested** | `hitdmg[5][8]` A5 `-574` (the row scaled by `asll #3` at `0x2A5E4`, which is what fixes the stride at eight), `hitreg[5]` A5 `-534`, `shldsft[8]` A5 `-592`, all read by raw index. **The evidence limit the scanning revision recorded is lifted.** The values are not in `../OMEGA_flat.bin`, but they are in `../files/omega_extract_all/other/DATA_0.bin`, the game's DATA resource: `shldsft`, `clsred`, `hitdmg` and `hitreg` sit there as one contiguous 63-byte run at `0x102A`, whose internal spacing (8, 10, 40) matches the four A5 offsets (-592, -584, -574, -534) exactly, and each matches the ST byte for byte and occurs exactly once in the resource. `distreg[]`'s nine bytes are there too, at `0x123B`, which retires that limit as well. The resource is **not** a flat A5 image — the 30-byte `tkclock[]` gap between `cpuspd[]` and `shldsft[]` is only two bytes in the file — so file offsets do not map to A5 offsets by one constant; the corroboration is the contiguous runs and their internal spacing. |
| The seven FIRE statements | **verified, implemented, tested** | `recon/omega/fireops.c`'s seven FIRE forms, all seven now in: `firobj` `0x2B30C` (optab 3), `firetnk` `0x2B3A0` (30), `firexy` `0x2B414` (53), `firetdr` `0x2B3C0` (90), `firscn` `0x2B34C` (91), `firobs` `0x2B32C` (92), `firehq` `0x2B2EC` (99). None tests anything, charges anything or writes a register: every refusal and every cost is `dofire()`'s. Four hand over a stored square (registers 6/5, 10/9, 14/13, 43/42, read DIRECTLY and sign-extended, and the X register pushed first so it is the SECOND parameter) and **nothing checks that anything was ever scanned** — a pair still at `(0, 0)` aims the round at the board's corner. The two direction forms build a square four along a heading (register 1 the scanner head, 19 the hull) out of `simdrow[]`/`simdcol[]`; the `* 4` is `fireops.c`'s own literal and not `dofire`'s walk cap, though the two agree. `firexy` fetches the **column** first — see the row below. Each handler's optab slot is read out of the Macintosh `optab[]` itself, not assumed. |
| `optab[]` itself | **verified** | 108 longs at A5 `-524`, indexed `asll #2` at `0x2D450`, every long a jump-table pointer — so `../omega_symbols.txt` numbers them and **`optab[i]` is jump-table entry 505 + i**. Entry 505 `0x2C51C` is `RESUME` (slot 0), entry 612 `0x2B204` is `opbreak` (slot 107) and entry 613 is outside the table: 108 entries exactly. All nineteen `fireops.c` statements land on their declared slot, as do `0x2C36A`/`0x2C34A` (1, 2), `0x2C8BA`/`8D4`/`8EE` (5..7), `0x2C53A`/`554`/`56E` (21..23), `0x2C992` (25, `unlscn`), `0x2C384`/`0x2C286` (77, 78) and `0x2B490`/`4A6` (104, 105). A slot number in this directory no longer rests on the ST source alone. **The lock revision pins the table's own location**: the 108 longs are in `../files/omega_extract_all/other/DATA_0.bin` at `0x106A`, each one the jump-table DISPLACEMENT `0xFEA + 8i`, which under this directory's own `(d - 34) / 8` rule is entry 505 + i -- so the numbering is now read rather than inferred. Thirteen more slots were resolved that way this revision: 4, 9, 24, 25, 26, 27, 28, 29, 33, 34, 35, 45 and 46, and three slots the tree had wrong or unstated were settled with it -- 40 is `notobst` (`0x2B90A`), 46 is `remunav` (`0x2B924`) and 8 is `trntoxy` (`0x2C972`). |
| `FIRE AT <n> <n>`'s operand order | **verified, implemented, tested** | `0x2B414`: `jsr opval / movew %d0,%fp@(-2)` parks the FIRST operand, the second `jsr opval` leaves the SECOND in `d0`, then `movew %fp@(-2),%sp@-` (`0x2B424`) pushes the temp BEFORE `movew %d0,%sp@-` (`0x2B428`) pushes `d0`. The last push is parameter one, which `dofire`'s own `asll #6` at `0x2B146` fixes as the ROW. So **the first operand fetched is the column**. `getdist` (`0x2B434`) agrees from its own stream — second operand against register 23, first against register 22 — and so does the ST (`0x199FA`), which pushes the temp even earlier. The temporary in the ST source is there because C does not order two arguments' evaluation. `test_firexy_fetches_the_column_first` fails on a swap. |
| `simdrow[]` / `simdcol[]` | **verified, implemented, tested** | The two 8-WORD compass-step tables, A5 `-772` (row) and `-756` (column), shared by `setdest` (`0x2C2A8`) and both direction FIRE forms (`0x2B34C`, `0x2B3C0`) — which is the question `recon/omega/movshld.c` left open and `fireops.c` answers: they are global and no reader owns them. **The evidence limit is lifted**: the thirty-two bytes are in `../files/omega_extract_all/other/DATA_0.bin` at `0xF92` and `0xFA2`, sixteen apart exactly as the A5 offsets are, and the run continues with `terrtyp[]` at `0xFB2` (A5 `-740`) and `cpuspd[]` at `0x1012` (A5 `-644`) — the four tables in A5 order, which is what identifies them. (The same 32 bytes also occur at `0xB6`, with nothing resembling `terrtyp[]` behind them.) Both match the ST. One copy of each now lives in `src/ccl_vm.c` and both callers read it. |
| `doscan()` -- the sweep engine | **verified, implemented, tested** | `0x2AB06`..`0x2B04C`, 1350 bytes, one `link %fp,#-38` frame, ending where committed `dofire()` begins = `recon/omega/doscan.c`. `what` in `R_SCANMODE` (`0x2AB0E`); `CY_DETECT` or `CY_SCAN` plus the lock clear off `what >= 4` (`0x2AB14`); the answer block `lastreg`..`lastreg - 3` cleared, except that `lastreg` survives an HQ scan (`0x2AB3A`); `delrow`/`delcol` zeroed for the followed tank on a scan only (`0x2AB72`); one `usefuel()` (`0x2AB8E`) before every refusal; the three refusals, all a scan's alone (`0x2ABE2`); the heading from `R_SCANDIR`, `opval() & 7` or `R_TANKDIR`; angle row and ray count from registers 3 and 2, halved by the shield and doubled on a diagonal (`0x2AC2E`, `0x2AC32`); `tnkrot()`/`drwstep()`, of which only `INVSet(tank, 62, dir)` is reproduced; the ray stream `scantbl + 80 + *(WORD *)(scantbl + (row << 4) + (dir << 1))` with its `0x8n` restart (`0x2AC56`, `0x2ACC0`); both ends clipped and the squares between them walked (`0x2AD32`, `0x2AF1C`); and the early stop when both ends leave the same edge (`0x2AF6C`). |
| `rdscan()` and `SCANTBL.DAT` | **verified, implemented, tested** | `0x26E16` = `recon/omega/rdscan.c`: `scantbl = mempool` (A5 `-18744` into the pointer at A5 `-528`) and one 1024-byte read, true only on a full-length one. The read happens before the length check, so a short file leaves the table part-written -- reproduced. The file itself is **byte-identical to the Atari ST's and the Amiga's**: forty big-endian WORD offsets, five scanner-angle rows of eight headings, then four-byte signed delta records from byte 80 on. `../../../Scripts/SCANTBL_DAT_reader.py` reads the same format and was used as a cross-check, not as an authority. |
| The six scan statements | **verified, implemented, tested** | `recon/omega/scnfor.c` and `recon/omega/fireops.c`. Two pushes and a call each, no `link` at all on this platform: `0x2B2BC` `doscan(4, 16)` slot 10, `0x2C5F2` `doscan(3, 45)` slot 13, `0x2C602` `doscan(1, 8)` slot 20, `0x2B2DC` `doscan(5, 16)` slot 36, `0x2B2CC` `doscan(6, 16)` slot 37, `0x2C612` `doscan(2, 12)` slot 58. Every slot read out of `optab[]` in the DATA resource (108 longs at file offset `0x106C`, `0xFEA`..`0x1342` in steps of eight = jump-table entries 505..612), not assumed. The three DETECT forms had been left as named seams at these addresses by the FIRE revision; all three are confirmed, and which is which is fixed by the immediates in the handlers themselves. |
| The two ALIGN statements | **verified, implemented, tested** | `recon/omega/fireops.c` `algntnk` (`0x2B1CA`, optab slot 38) and `algnscn` (`0x2B1DE`, slot 80), six instructions each and no frame. They cross the two movers over: the one named for the TANK reads register 1, the SCANNER head (`moveb %a0@(71)`), and calls `opturn`, the chassis mover; the one named for the SCANNER reads register 19, the hull (`moveb %a0@(89)`), and calls `oprot`. Every test, charge and register write belongs to the callee, which is why they are handlers of three lines. |
| The two Comm-Link statements | **verified, implemented, tested**, one original bug reproduced | `recon/omega/fireops.c` `comclr` (`0x2B236`, slot 88) and `comcpy` (`0x2B266`, slot 62). Both refuse outright without the Comm-Link item (`tstb %a0@(15)`, `tr_spcl[1]`) and neither charges a cycle. COPY moves registers 29..36 into 48..55 (`moveb %a1@(99),%a0@(118)` with both pointers stepped by `i`, `cmpiw #8` at `0x2B294`), then 39 into 56 and 47 into 46. **CLEAR runs over ten consecutive registers from 29** (`cmpiw #10` at `0x2B25A`), so it also wipes `KITSLEFT` (37) and `REMOTESLEFT` (38) and never reaches the code or the number — the shipped game's bug, reproduced and pinned. |
| BEEP and BREAK | **verified, implemented, tested** | `recon/omega/fireops.c` `opbeep` (`0x2B1F2`, slot 106) and `opbreak` (`0x2B204`, slot 107). Both are gated on `simcur == curtank` — a BYTE at A5 `-19304` sign-extended and compared with a WORD at A5 `-782`, each at the width `commons.h` and `operand.c` declare — so **only the tank the display is following** is heard or can stop the battle. BREAK adds `simmode == SM_TEST` (`cmpiw #3,%a5@(-1750)`), then `simstep = -1`, `simrun = 0` and `mnuitem(2, 6, 18)`. The tone (jump-table entry 136, `0x8546`) and the menu call (entry 350, `0x1350C`) are seams. |
| Scan statement fixtures | implemented, tested | 17 tests came with this revision, which took the suite from 110 to **127**. `SCANTBL.DAT` against the ST's own copy byte for byte and against the format the walk assumes; the two costs, the lock and `R_SCANMODE` by literal register number; the HQ scan's surviving top register, on the found path as well as the empty one; each of the three refusals separately, with the fuel clock and the cycles checked so that a refused scan is not a free one; a DETECT answering with no scanner and no fuel; the three DETECT headings against three different obstructions, the `R_DRAWDIR` each writes and the `R_SCANDIR` none of them writes, plus a diagonal DETECT that is the only way to show angle row 0; angle against range and the two swapped; the shield halving and the diagonal doubling, each isolated on a square only the other count can reach; the `0x84` restart four bytes into the 45-degree fan's stream; the three terrain thresholds; `FT_TANK | n` against `OB_TANK` by literal 7; a team-mate invisible to a scan and visible to a detect, a `DEAD_GONE` tank's stale occupancy bit hiding the terrain under it, and the scanner's own square reached by `fldclip()` from column 0; which kinds ask `cansee()`; the HQ scan's enemy start square, its raw-code test against a building of the same class and against a ruin, and a tank parked on top of it; the nearest answer ending the whole sweep; `delrow`/`delcol` written, cleared and left alone in each of the three cases; the both-ends-off-the-edge stop and the horizontal ray that proves the walk finishes its column; and all six slots driven as opcode bytes through `omega_simulation_step()`. |
| FIRE statement fixtures | implemented, tested | 7 tests came with this revision, which took the suite from 103 to **110**: `simdrow[]`/`simdcol[]` by raw compass point and out of range; the four stored-square forms against **mirrored** targets written by raw register index, so that a pair read backwards craters another form's square and the wrong pair craters a square nothing asked for; a form whose pair was never scanned aiming at the corner; `firexy`'s operand order, by literal operands and by a variable reference, with the program counter checked so that exactly two operands are consumed; both direction forms for all eight headings from a fresh field each time, with the hull pointed the opposite way from the scanner throughout so that reading the other register lands elsewhere, and the three squares in front of the round left untouched to pin the `* 4`; a FIRE along a heading off the edge of the board, into an open square and into the `TR_EDGE` border that absorbs it; and all seven slots driven as opcode bytes through `omega_simulation_step()`, which is what catches a slot wired to the wrong number. |
| Firing fixtures | implemented, tested | 18 tests came with the firing revision, which took the suite from 85 to 103: the three hit tables by raw index and out of range; `fldclip` on each axis in both directions; the four-step landing square and a target inside four; the clip on a target off two different edges; the first blocker for a tank, trees, a wreck (`TT_DEBRIS`, the lowest class that stops a round) and water (which does not); all four refusals with the two charges still spent; the 99-against-100 boundary; the stall clear and the stall non-clear; `tr_wait` and the shot kind for all eight weapons; `hittnk`'s five rows in order, the target's shield shifting every one of them, the firing tank's weapon rather than the target's, and the empty-square path's five rolls; firing at your own square; `hitfld`'s two exemptions, the HQ shelled down with the right side wiped, and codes 90 and 91 leaving water; and the join to deaths — a round that caps the internals dooms the tank and the sweep wrecks it. |
| Scanning fixtures | implemented, tested | 21 tests came with the scanning revision, which took the suite from 64 to 85: `stpline`'s walk square by square in both arms and both directions (and the bent line a wrong source end would draw), `cansee`'s blockers, its untested starting square, its asymmetry and which way round `scnlock` asks it, `scnlock`'s four refusals, its two records and the switch default, `FT_WHO`'s four bits over a ten-tank roster, `calcdir`'s four arguments in order, `unlscn`'s item gate, `delrow`/`delcol` for the followed tank only, `distreg[]` by raw index, `tnkdist`'s eight ranges off the diagonal, the mover's `0` / `(BYTE) -1`, both copies of the scanner gate, the `chg` OR, and the wall hit that cancels a refresh. |
| Battlefield files | implemented, tested | `rdfld.c` is one read of the whole 4096-byte grid, true only on a full-length read. `AUSTIN.FL`, `HOUSTON.FL` and `SMALL.FL` on the Macintosh disk are byte-identical to the Atari ST's (md5-checked for all three this revision), so `make run` and the suite both load original battlefields. The border really is one code, `TR_EDGE` 82, whose class is `TT_WALL`, and no shipped file carries `FM_TANK`. |
| Register accessors | verified, implemented, tested | `0x83AC` / `0x8410` = `invget.c` `INVGet` / `INVSet`. The getter **sign-extends** `tr_reg[r]`, which is what makes `DEAD_GONE` readable as -1 and `tnkat()`'s signed test work; the setter stores `max(0, min(v, 100))`. |
| Random numbers | verified, implemented, tested | `0x2EAAC` = `rand.c` `rand`: `seed = seed * 27941 + 1` (0x6D25 at `0x2EADC`, seed at A5 `-17508`), answer `(seed & 0x3fffffff) / ((0x3fffffff + n) / n)`, so 0..n-1, and 0 for `n <= 1`. The simulation layer uses it directly over its own `rseed`; `rndinit()`'s seeding from XBIOS `Random()` is a host step. The VM's `random_bounded` callback is a second handle to that single generator, and as of this revision `omega_simulation_add_tank` wires it to it — before, the two GET RANDOM statements could not run inside a battle at all. The seam's argument is the *inclusive max*, so it is `rand()`'s own `n` minus one; the `n <= 1` shortcut is applied by both callers before the seam is reached. |
| Damage | **verified, implemented, tested** | `0x2A4B8` = `usefuel.c` `tnkhurt`, disassembled line by line (the audit tabulates it). Shift right by `clsred[tr_part[0] - 1]` (A5 `-584`, the -1 folded into the load), `rand(amt) + 1`, add, cap at `DMG_MAX`, and `R_ISDEAD = DEAD_HIT` only for `R_INTDAMAGE` or `R_ARMORDAMAGE`, only at the cap, only while it is clear. `simkill()` now acts on that mark, at the end of the pass. The one line with no test is the `min(DMG_MAX, ...)`, which `INVSet`'s own clamp makes redundant in the original too — said so in the code. |
| Live counts | implemented, tested | `simstat.numlive`, `simstat.tmlive[]` and `killist[]`, which takes a tank's number at slot `numtank - numlive`. **Both** writers are now in and share one function: `usefuel()`'s running-dry path (`0x2A466`..`0x2A49A`) and `simkill()`'s booking (`0x2C9F6`..`0x2CA2A`) are the same three lines. The clamps at zero are host adaptations, where the original's `WORD`s could in principle go negative; `simover()`'s `<= 0` tests give the same answer either way. |
| Original-bytecode fixtures | started | The suite runs the first two nested `DO` instructions from the real `ALPHA.TNK`, and `make run` now reads that file's parts and special items out of its header (`.TNK` bytes 0x02..0x06 and 0x07..0x0F) and arms its fuel, so the harness exercises the clock on real data. |
| Battlefield and damage fixtures | implemented, tested | 21 tests came with the map and damage revision: `terrtyp[]` by raw code for all 96 entries, `mvcost[]`/`cpuadj[]`/`amphib[]`/`clsred[]` by raw part index, `onmap`'s four bounds, `fldocc`/`fldclr`/`clrtnks`, `tnkat` against `tnkhere` including the signed `R_ISDEAD` test, `fldset`'s three gates and its code-83 exception, `fldok`'s two questions, a real `AUSTIN.FL`, `rand()`'s own output, `tnkhurt`'s shift/roll/cap and its `R_ISDEAD` rule, the `tr_wait` recharge from both tables, the tank collision, water against an amphibious hull, debris, the one-in-four crush, the HQ defect, the wall's five registers, and the fetch gate reading the registers rather than a flag. |
| Death and stall fixtures | implemented, tested | 9 tests came with the death revision, which took the suite from 55 to 64: `simkill` wrecking a square and running the three booking lines, its `TT_WATER` exception, the occupancy bit going back when a second live tank is on the square, the `R_FUELLEVEL` guard on the booking, the sweep passing over both `DEAD_NO` and `DEAD_GONE` (so it is idempotent), the two readers disagreeing in one pass, a tank doomed by a wall dying at the end of that same pass, the stall counter over seven passes and the three places it is or is not cleared, and `simover()`'s five tests. All 17 of that revision's rules were revert-checked one at a time against a named test in this list or an older one. |
| Movement fixtures | implemented, tested | `MOVE TANK FORWARD n` and `BACKWARD n` from a known square for all eight headings, checked against `movshld.c` `setdest` and read back by raw register index; the 0..63 clamp on each axis; `stepto` for all eight relative directions; and a whole three-square move walked to its destination one pass at a time. Each heading is load-bearing: breaking one table entry fails the fixture. |
| Host entry point | implemented, tested | `src/main.c` loads a real `.TNK`, a real `.FL` and the real `SCANTBL.DAT` and drives **the battle driver**, not the bare scheduler: it calls `omega_simidle()` until the battle is over and then prints the scoreboard — the battle number, `numbatl`, tank 0's `R_WINS` and its seven `tkranks[]` columns. With one tank on the roster `simover()` is true on the first pass (`numlive <= 1`), so `make run` scores a one-tank battle, which is what the original would do with the same roster. An integration harness, not the Toolbox entry point. |
| Scoring fixtures | implemented, tested | 7 tests came with this revision, which took the suite from 127 to **134**. `memchr`'s five differences from the standard function, including that it answers the LENGTH when the value is absent and that `n <= 0` reads nothing; the three win guards isolated one from another, with a `DEAD_GONE` tank, a tank that merely ran dry and a tank whose whole side is gone; the stalemate boundary on both sides of `STALL_MAX`, with the ranking pass shown to run inside a draw; a four-tank roster whose kill roll is `2, 0, 3`, so that the survivor finishes first, the first to die finishes last, and every tank's whole row is checked to be exactly one cell; a ten-tank roster that died in order, where the first FOUR to die all land in the seventh column; `R_WINS` read and written by **raw index 40** and `INVSet`'s clamp holding a tank at 100 victories; `numbatl` counted and then wrapped as the original's BYTE does; and the driver itself — two tanks alive scoring nothing, a tank killed during the pass making `simover()` true on that same call, and `batlcur` stepping and wrapping at 99. |
| `fireops.c` statement fixtures | implemented, tested | 12 tests came with this revision, which took the suite from 134 to **146**: `getdist`'s operand order checked from two tank positions so that the double swap cannot pass, and its unclamped byte store shown with a distance of 120; GET RANDOM driven 500 times through the real generator to show the ceiling of 99 is reached and never passed, and GET RANDOM TO 0 and TO 1 shown to answer 1 with no generator consulted at all; both GET RANDOM forms run inside a battle pass, which they could not do before; each ALIGN form shown to move the *other* mover's register and to be gated by that mover's own part and damage register; the `oprot` asymmetry checked in all four directions (wrecked scanner and no scanner part do not stop a turret turn, a wrecked weapon and no weapon part do, and the hull mover is the mirror image); `comcpy`'s eight-plus-two shown against register 57, which a ten-long loop would reach; `comclr`'s ten-register run shown to wipe the repair kits and the remote scanners and to leave the ally code and number standing; BEEP heard only by the followed tank and silent for the others, with the follow moved to prove it both ways; BREAK inert for an unwatched tank and on both the simulation and evaluation screens, and on the test screen setting both flags and ticking the right menu line; and both statements run through the scheduler so the two optab slots themselves are exercised. |
| Heading statement fixtures | implemented, tested | 7 tests came with this revision, which took the suite from 164 to **171**. `dirto()`'s nine answers each checked by RAW NUMBER, including the 8 for due north and the -1 for the same square that no heading can be, plus two probes one square off the axis to show that only signs are compared, and `calcdir()` asked the same two questions to show the two really do differ; the fold checked on both movers, so that north comes out right and a tank ordered to its own square comes out NORTH-WEST; the operand order of slots 8 and 56 run from TWO tank squares against one asymmetric target, the first catching an operand swap, the second a register swap and both the double swap that has hidden this bug class here before, with the program counter checked so that exactly two operands are consumed; the three stored-pair forms driven against MIRRORED squares written by raw register index, so that reading the other triple or reading a pair backwards lands somewhere else in every case, with slot 57 shown to be gated on the WEAPON where slots 11 and 12 are gated on the TREADS -- which is what proves it is `oprot`'s and not `opturn`'s; `R_DRAWDIR` shown to be written by both movers and by both ALIGN forms, NOT written when the guard refuses the turn, and written anyway when the host sink vetoes -- on both movers, which the first draft of the fixture did not do; all thirteen slots driven as opcode bytes through `omega_simulation_step()`, which is what fails if either turn sink is taken out of `omega_simulation_add_tank()` again; and a FIRE sent due SOUTH while the drawn heading is EAST, pinning `tnkfire`'s seam as correct rather than outstanding. |
| Lock statement fixtures | implemented, tested | 18 tests came with this revision, which took the suite from 146 to **164**. LOCK's fuel charge shown to come before every one of its three gates and UNLOCK's shown not to exist, with both charging the same five cycles; the WEAPON gate checked in all four directions, including the tank with no scanner part that locks and then denies it; the mode switch driven over both named cases and seven others, with both type registers full, so neither case can be the other and the default is shown to cost the fuel and nothing else; the requalification checked in both arms for a tank and for terrain, the `FT_WHO` mask checked at 15, and an empty slot shown to leave a standing lock alone in both arms; the four scanner-state IF forms over four states, including the wrecked scanner that reads as UNLOCKED while register 59 still holds the lock and the 99-against-100 boundary; the two remote IF forms shown to read register 38 and nothing else, the Launcher item included; SELF DESTRUCT shown to write 1, to cost nothing and to refuse twice, and then driven through a real pass so that the statement runs, the pc advances, the sweep at the END of that pass craters the square and books the tank out, and the next pass passes it over; the Listener gate shown to make both answers FALSE and then to let the two disagree properly; the search shown to accept every lock mode that names us, a tank locked on itself included, and to ignore the subject's own scanner; JAM's fuel shown to go ahead of the Jammer test and its clear shown over a five-tank roster with two modes, a lock on somebody else and a terrain lock; LAUNCH's fuel and remote shown to go before anything and only with both items; its measurement pinned with four enemies east, south, north and west so that the ST's incumbent bug, either missing `abs()`, `min()` for `max()` and either half of the accept test all change the answer; its three refusals with the launcher placed LAST so that `i != simcur` can bite; the winner at range 0 reported as type 0; `SK_ENEMY` set whether or not anybody was found, with a LOCK run straight afterwards to show the join; delrow/delcol written row-first and only for the followed tank; and all thirteen slots driven as opcode bytes, nine through `omega_ccl_execute_opcode()` and four through the scheduler. |
| Opcode handlers | **57 of 108** | This revision adds **five**: slots 8, 11, 12, 56 and 57 (`08 0B 0C 38 39`), the five heading statements that needed `dirto()` or an operand pair, and with them all THIRTEEN heading statements now run -- the other eight were already written and were stopped by the missing turn sink, not by the table. The revision before added thirteen: slots 4, 9, 24, 25, 26, 27, 28, 29, 33, 34, 35, 45 and 46 (`04 09 18 19 1A 1B 1C 1D 21 22 23 2D 2E`), the whole lock group plus SELF DESTRUCT. The one before that added six: slots 38, 62, 80, 88, 106 and 107 (`26 3E 50 58 6A 6B`), the last of `fireops.c`'s nineteen statements. Implemented: `01 02 03 04 05 06 07 08 09 0A 0B 0C 0D 14 15 16 17 18 19 1A 1B 1C 1D 1E 21 22 23 24 25 26 2D 2E 31 32 33 34 35 36 37 38 39 3A 3E 40 4D 4E 50 58 59 5A 5B 5C 63 68 69 6A 6B`, plus `10 11 1F 20` as no-ops. All five of this revision's slots live in `omega_ccl_execute_opcode()`, because a heading statement is the running tank's OWN register file from end to end -- its position, one stored pair or two operands, and registers 1, 19 and 62 -- so closing the `R_DRAWDIR` gap did not need the roster and the two movers did not have to move out of the VM layer. Nine of the lock revision's thirteen live in `omega_ccl_execute_opcode()` because the whole of each is the running tank's own register file, parts and special items; the four that need the ROSTER -- slots 9, 33, 34 and 35, which walk every tank through `INVGet()` -- are reached through the scheduler in `src/simulation.c` like the FIRE and scan statements. In the original all 108 are one `optab[]` and that split is the host's. The full 108-entry table, with statement text and cooldowns, is in `../OMEGA_Bytecode_Reference.md`. |
| Known original defects | preserved where applicable | `10`, `11`, `1F`, `20` leave their labels unconsumed — confirmed on both platforms (`recon/omega/simthen.c` for the fuel pair, `ifops.c` and `ifnot.c` for the weapon pair). `66`, `67` branch inside a loop and then advance the PC by 2 anyway (`simthen.c`), still untested here. `58` clears ten registers where `COPY` copies eight, destroying `KITSLEFT` and `REMOTESLEFT` (`fireops.c`) — not implemented here at all. **From the map revision:** `tnkmove`'s `t == TR_HQ` test can never match, because `t` holds the terrain *class* by then and not the code — the Macintosh compares 83 against the frame slot at `-8` at `0x2CEBA`, the same slot the switch dispatched on at `0x2CD82`. A crushed headquarters therefore becomes crater 79 like any other building and `simstat.tmlive[]` is left alone. Reproduced deliberately and pinned by `test_crushed_hq_becomes_a_plain_crater`. **From the scanning revision:** `cansee()` (`0x2A8F4`) is not symmetric — `stpline()` (`0x2A79E`) walks in from the destination and rounds the minor axis towards it, so one tree can leave A able to see B while B cannot see A. Reproduced and pinned by `test_cansee_is_not_symmetric`; `scnlock()` asks it watcher-to-target, which `test_scnlock_asks_whether_the_watcher_can_see_the_target` pins. And `simexec`'s `chg` is read before it is written (`0x2D4A2`) — reproduced, unobservable, and named by `test_chg_is_read_before_it_is_written_on_purpose`. **From the firing revision:** nothing new, and that is the finding — `hitfld()` (`0x2A64A`) turns out to be the *correct* twin of the crushed-HQ line, so a headquarters that is shelled really does fall and wipe its side out while one driven over does not; both are now in and `test_hitfld_shells_the_headquarters_down` sits beside `test_crushed_hq_becomes_a_plain_crater`. Two further original behaviours are reproduced without being defects: a tank can shoot **itself** by firing at its own square (`test_firing_at_your_own_square_hits_yourself`), and `hittnk()` on an empty square reports the miss, asks the same question again, and then runs all five rows with a tank number of -1, spending five rolls of `rand()` on nothing (`test_hittnk_on_an_empty_square_still_runs_its_five_rows`). **From the FIRE-statement revision:** no new defect either, and a third behaviour of the same kind — a FIRE form whose register pair was never written aims the round at the board's top-left corner, because the handler is three instructions and a call with no test in it and `dofire()`'s four refusals are about the weapon and the tank, never about the square (`test_a_fire_form_with_nothing_scanned_aims_at_the_corner`). **From the lock revision:** the first Macintosh/ST BEHAVIOURAL divergence this project has found, and it is a defect that exists on the ST and NOT on the Macintosh -- `launscn`'s candidate loop measures its distance with `INVGet(tank, ...)` in `OMEGA.PRG` (`movew %fp@(-16)` at `0x1aad8` and `0x1ab08`) and with `INVGet(i, ...)` in the Macintosh image (`movew %fp@(-8)` at `0x2BFEA` and `0x2C010`), so the ST locks onto the first live enemy in roster order and reports somebody else's range while the Macintosh finds the nearest. The Macintosh is followed, and `test_launscn_measures_the_candidate_and_not_the_incumbent` fails if either axis is put back to the ST's spelling. Three behaviours are reproduced without being defects: LOCK SCANNER is gated on the WEAPON's damage register, so a wrecked gun stops a lock and a missing scanner does not (`test_lock_is_gated_on_the_weapon_and_not_on_the_scanner_part`); a LAUNCH winner standing on the launching tank's own square is reported as type 0, i.e. as nothing found, with its square written anyway (`test_a_launch_winner_at_distance_zero_reports_type_zero`); and a tank with no Listener answers FALSE to IF TANK IS BEING SCANNED *and* to IF TANK IS NOT BEING SCANNED (`test_the_listener_gates_both_scanned_answers`). **From the heading revision:** two behaviours that are `dirto()`'s and that look like defects in this directory until the bytes are read. `dirto` (`0x2EA20`, entry 180) answers `DIR_COUNT` 8 for **due north** (`moveq #8` at `0x2EA4E`) and **-1 for the same square** (`moveq #-1` at `0x2EA9A`), and `opturn`/`oprot` fold with `andiw #7` (`0x2AADC`, `0x2AA88`): so TURN TANK TO <x> <y> aimed straight up comes out right only BY ACCIDENT, and aimed at the tank's own square faces it NORTH-WEST. Both are reproduced; `test_dirto_answers_eight_for_north_and_minus_one_for_here` pins the raw answers and `test_turning_to_your_own_square_faces_north_west` pins the fold, on both movers. A third behaviour is reproduced without being a defect, and it is the FIRE forms' shape again: none of the three stored-pair heading statements checks that anything was ever scanned, so a triple still at (0, 0) turns the tank towards the board's top-left corner -- and from that corner lands on the -1 and faces north-west. |
| Tank and file formats | draft, **known wrong** | `../files/omega_src/file_formats.c` has the drive-system and fuel-cell bytes swapped in both the `.TNK` and `.DSN` headers and misreads the file-length word. The corrected layouts, with evidence from Macintosh files, are in `../OMEGA_Bytecode_Reference.md`. `Scripts/Tank_reader.py` is a working reader and decodes all 22 Macintosh tank files. |
| Simulation | partly reconstructed | The scheduler, the whole mover, the fuel model, the battlefield, `tnkhurt()`, deaths, the stall counter, the pass's own scanning, the whole of what a round does, the whole of what a sweep does, the end of a battle and its scoring, the whole lock group -- LOCK and UNLOCK SCANNER, the Jammer, the Listener's two IF forms, the remote scanners and their two IF forms, the four scanner-state IF forms and SELF DESTRUCT -- and now **all THIRTEEN heading statements**, with `R_DRAWDIR` reachable from every one of them and the turn sink installed so that they run inside a battle at all. What `recon/omega` still holds byte-identically for the ST and this directory has not lifted is the repair statements, the Comm-Link transmit half and the between-battle machinery. The count of heading statements was **twelve** in this table and is thirteen: see the top of this file for the exhaustive caller scan that settles it. |
| Rendering, UI, sound | not started | Needs resource-by-resource analysis. The Macintosh art (`.TLB`) is genuinely new; the `.CTL` set is near-identical to the ST tile libraries. |

## What a battle pass still does not do

Measured against `recon/omega/simexec.c`, the one file the scheduler is a
reconstruction of. The fuel model closed one of these, the map revision two
more, the death revision two, the scanning revision the first, the firing
revision the third, the lock revision the second and this one the
fourth; what is left of a pass is **the
51 opcodes that are not implemented**, and the reconstruction does not claim
otherwise. Note that
firing never was part of a pass -- `simexec.c` does not call `dofire()`; the
seven FIRE statements do, and the sweep engine is the same shape: `simexec.c`
does not call `doscan()` either, its six statements do, and this revision put
those six in. What is missing is the remaining statement groups below.

1. ~~**Scanning.**~~ **Done, for the pass.** `scnlock()` (`0x2CA42`),
   `tnkdist()` (`0x2CFA8`), `cansee()` (`0x2A8F4`) over `stpline()`
   (`0x2A79E`), and the `chg` flag with the original's own bug — reading it
   before it is written — reproduced and pinned. The mover's `0` /
   `(BYTE) -1` answer is now carried out of
   `omega_simulation_advance_tank()`, which is the seam the death revision
   left open.
   ~~**What is left is the player-facing half:**~~ **Done as of this
   revision.** `doscan()` (`0x2AB06`) and its six statements are in, with
   `rdscan()` (`0x26E16`) and `SCANTBL.DAT` behind them; `R_SCANRANGE`,
   `R_SCANANGLE`, `R_SCANMODE` and `R_DRAWDIR` are all reachable from play,
   and `fldclip()`'s three references in the image -- `doscan`'s two and
   `dofire`'s one -- now all have callers here. What is left of scanning is
   only the lock group below.
2. ~~**Locks.**~~ **Done as of this revision, and the item is closed.** All
   thirteen statements are in: `LOCK` (`0x2C1B2`, slot 24) and `UNLOCK`
   (`0x2C992`, slot 25 -- the opcode table now reaches the `unlscn()` the
   scanning revision had already built as `scnlock()`'s helper, and one
   function serves both); the Jammer, `jamscan` (`0x2BEE0`, slot 33); the
   Listener's two IF forms, `scanned` (`0x2BC96`, slot 34) and `notscan`
   (`0x2B93C`, slot 9); the remote scanners, `launscn` (`0x2BF48`, slot 35)
   with `remavl` (`0x2BC52`, slot 45) and `remunav` (`0x2B924`, slot 46); and
   the four scanner-state IF forms, `scnlckd` (`0x2BC66`, 26), `scnunlk`
   (`0x2BD20`, 27), `scnfunc` (`0x2BCFA`, 28) and `nscnfnc` (`0x2B9A6`, 29).
   `R_SCANLOCK` now has every writer the game has: `scnlock()` and
   `doscan()`, LOCK, UNLOCK and JAM.
   **One seam is named and left:** `launscn`'s team test reads the RAW
   `simcpu.tkteams[]` byte for its "has no team" half, and this
   reconstruction keeps only the team nibble, so the two halves of
   `tkteams[i] == 0 || TEAMOF(i) != TEAMOF(simcur)` cannot be separated here
   -- the same limit `doscan()` already records at `0x2ADB4`.
3. ~~**Firing.**~~ **Done, and now complete.** `dofire()` (`0x2B04C`) with
   its two charges, its four refusals, the weapon classes, the four-square
   walk, `hittnk()` (`0x2A56A`) and `hitfld()` (`0x2A64A`) — `usefuel.c` is
   complete, all four of its functions — plus `fldclip()` (`0x2A6EE`) and the
   three hit tables came with the firing revision. `usefuel.c`'s fourth
   function, `hitfld`, is the crushed-HQ line written *correctly*, in a frame
   slot nothing has overwritten, which is why both behaviours are in.
   **And the seven FIRE statements are in as of this revision** — optab slots
   3, 30, 53, 90, 91, 92 and 99, Macintosh `0x2B2EC`, `0x2B30C`, `0x2B32C`,
   `0x2B34C`, `0x2B3A0`, `0x2B3C0` and `0x2B414` — so a tank's own program can
   now order a round. `tnkfire()` (`0x57C0`, CODE 2, entry 88 = `recon/omega/tnkfire.c`,
   ST `0x20b44`) is the one seam left in firing, and as of the heading
   revision it is established as **correct for a headless host** rather than
   outstanding: its first act is `optchk(OPT_NOGRAPH)` (`0x57C4`) with the
   branch going to its own `unlk`, so the whole routine is skipped when
   animation is off, and its one effect on register state is the
   `tnkrot(tank, dir)` at `0x5834` -- a write of `R_DRAWDIR` that the
   no-animation option already suppresses in the original. `INVSet`
   (`0x8410`) is reached from nowhere else in the routine's 782 bytes. So
   **a headless reconstruction matches the original with animation switched
   off**, and the sink stays a sink. The animation itself is deliberately
   not reconstructed.
   ~~**What is left of `fireops.c`** is its other nine statements.~~
   **Done as of this revision: all nineteen of `fireops.c`'s statements are
   in.** The two ALIGN forms (`0x2B1CA` slot 38, `0x2B1DE` slot 80) over
   `opturn`/`oprot`, the two Comm-Link data statements (`0x2B236` slot 88,
   `0x2B266` slot 62, with the shipped bug where CLEAR wipes ten registers and
   COPY copies eight, reproduced and pinned), and `BEEP` (`0x2B1F2` slot 106)
   and `BREAK` (`0x2B204` slot 107), whose guards are reconstructed and whose
   tone and menu tick are sinks. `GET DISTANCE` (`0x2B434` slot 89) and the
   two `GET RANDOM` forms (`0x2B490` slot 104, `0x2B4A6` slot 105) were
   already in and were re-derived: the first had its operand order confirmed
   and pinned, the other two had an off-by-one corrected. The three DETECT
   forms (`0x2B2BC` slot 10, `0x2B2DC` slot 36, `0x2B2CC` slot 37) came in
   with the sweep engine. Every address is read off the `optab[]` numbering;
   the module runs `0x2B1CA`..`0x2B4BC` and keeps the ST source's own
   nineteen-function order.
   ~~**The one gap this left is not in `fireops.c`:**~~ **Closed as of this
   revision, and the diagnosis was right.** `oprot` and `opturn` both reach
   `tnkrot` (`0x5B42`, CODE 2, entry 102) -- `opturn` by way of `tnkturn`
   (`0x5BF4`, entry 92), which calls it whenever its third argument is
   non-zero, and `opturn` always passes `(BYTE) -1` -- and `tnkrot`'s closing
   `INVSet(tank, 62, dir)` at `0x5BDE` is **outside** its drawing guard,
   exactly as `doscan`'s call site shows; `tnkturn` has two of its own at
   `0x5CB6` and `0x5CD2`, also outside, writing registers 19 and 62. What
   was wrong was the *remedy*: the movers did not have to move into
   `src/simulation.c`, because register 62 belongs to the RUNNING tank and
   the VM layer has its own register file. `turn_tank()`/`turn_scanner()`
   write it where they stand, and `INVSet`'s clamp is inert on a 0..7
   heading. The two sinks keep their veto over registers 19 and 1 and have
   none over 62.
4. ~~**The heading statements.**~~ **Done as of this revision, and the family
   is closed.** All **thirteen** are in -- seven that turn the chassis (slots
   5, 6, 7, 8, 11, 12, 38) and six that turn the turret (21, 22, 23, 56, 57,
   80) -- over `opturn` (`0x2AAAE`) and `oprot` (`0x2AA5A`) and their two
   private helpers `turnxy` (`0x2C8FC`) and `rotxy` (`0x2C57C`), with
   `dirto()` (`0x2EA20`, entry 180) behind the five "face a square" forms.
   The count is proved by an exhaustive scan of the image for every reference
   to those four addresses; see the top of this file. Eight of the thirteen
   had been written by earlier revisions and **none of the thirteen could run
   inside a battle** until `omega_simulation_add_tank()` installed the turn
   sinks this revision adds. What is left of the two movers is the animation
   -- `drwtank()`, `dirstep()`, `sndfx()` and `delay()` -- which is rendering
   and is the sink.
5. ~~**Damage.**~~ **Done.** `tnkhurt()` (`0x2A4B8`) and `clsred[]` are in,
   wired to the mover's collision and terrain outcomes exactly as
   `tnkmove.c` wires them. `TREADDAMAGE`, `WEAPDAMAGE` and `SCANDAMAGE` are
   now reachable from play: a wall is the one terrain that touches the last
   two, and enough wall hits immobilise a tank, which is what
   `test_wall_damage_eventually_immobilises_the_tank` walks through. `hitdmg[]`,
   `hitreg[]` and `shldsft[]` came in with firing, so nothing is missing here
   any more.
6. ~~**Deaths.**~~ **Done.** `simkill()` (`0x2C9B0`) runs at the end of every
   productive pass (`0x2D4E4`), turns a `DEAD_HIT` tank into `DEAD_GONE`,
   wrecks its square through `explode()` (`0x5F34`, CODE 2) and books it out
   of `tmlive[]`/`killist[]`/`numlive` if it was still operational. The two
   readers of `R_ISDEAD` still differ on purpose and both are in as they are:
   `tnkat()`/`tnkhere()` skip a tank only when the register is **negative**,
   so a `DEAD_HIT` tank still blocks its square until the sweep, while the
   scheduler skips any non-zero one, so it stops running at once.
   `OmegaSimTank::dead` is **gone** — death is the register. Running out of
   fuel is still not death: it books a tank out and leaves it running.
   ~~What is left of deaths is the **SELF DESTRUCT opcode**~~ **Done as of
   the lock revision.** `selfdst` (`recon/omega/scnfor.c`, optab slot 4,
   Macintosh `0x2C622`) is in: twenty bytes, no frame, no fuel and no
   cooldown, writing `DEAD_HIT` -- 1, not -1 -- only while register 61 is
   still clear. It is a REQUEST, and the machinery already here grants it:
   the tank finishes the pass it asked in, `simkill()` turns the mark into
   `DEAD_GONE` at the end of that same pass, and the scheduler's non-zero
   test keeps it from running again.
   `test_a_self_destructing_tank_finishes_its_pass_and_is_swept` walks the
   whole of it. **Register 61 now has all three of its writers**, so what is
   left of deaths is only `explode()`'s animation, which is rendering.
7. ~~**The map.**~~ **Done.** `fldmap[]`, `terrtyp[]`, `fldset()`, `onmap()`,
   `tnkat()`, `tnkhere()`, `fldok()`, `fldocc()`, `fldclr()`, `clrtnks()`,
   `tnkmov()`, the occupancy bit, the terrain damage and the per-step
   `tr_wait` recharge are all in, and `try_move` is gone. What is left of the
   map is: the repaints (`fldrdw`, `mapcell`, `drwdisp`, `fldvis`, `shwtank`),
   which are rendering; and the two things that *fill* the map — `batlset.c`'s
   per-tank placement loop, which is where `fldocc()`'s single original caller
   is, and the random placer at `0x6074`, which is `fldok()`'s — `rand(62) + 1` in both axes, 500 tries, then a sweep of the whole interior. Without them a
   host has to load the grid with `omega_rdfld()`, put its tanks on their
   squares and mark them with `omega_fldocc()` itself, and name the two start
   squares; `src/main.c` shows the shape of it.
8. ~~**The stall counter.**~~ **Done.** `simstat.stalltm` (A5 `-846`) is
   cleared at battle start (`0x2D326`), counted up once a pass (`0x2D34A`)
   and cleared by a move (`0x2CC88`); `omega_simover()` (`0x2D540`) is the
   test against `STALL_MAX` 5120. `OmegaSimulation::rounds` sits beside it,
   counts passes and is never reset, so it is still not that counter.
   The shot that also clears the
   counter, `dofire()` (`0x2B08A`), is in as of the firing revision, so all
   three writers of `stalltm` are now reconstructed.
   ~~**Out of scope and not reconstructed:** the battle driver that would act
   on the answer.~~ **Done as of this revision.** `simidle()` (`0x26D36`) and
   `endbatl()` (`0x2D56A`) are in: the driver steps a pass, asks
   `simover()`, and on yes awards `R_WINS`, turns `killist[]` into finishing
   places in `simcpu.tkranks[]`, counts the battle and steps `batlcur`. The
   same stall counter is what makes a draw pay nobody.
9. **Between battles.** What is left past the end of a battle, and all of it
   is a seam: `savesim()` and `wrtsim` — the `.SIM` file, which is also the
   only thing that ever clears `tkranks[]`/`numbatl` — `rstbatl()` and the
   per-tank placement that would set the next battle up, `simval(3)` and
   `statdrw()`, and the `SCR_PROMO` / "Simulation Completed" ending when
   `batlcur` reaches `batltot`. `promo.c`'s screen is the one reader of
   `R_WINS`.

## Guardrails

* Do not promote decompiler pseudocode into the reference core without a
  Macintosh address **and** either a disassembly or a matching `recon/omega`
  module. An address alone was not enough: every defect above had one.
* Do not use host pointers for original 68k program counters or return frames.
* Do not "fix" known original behaviour in compatibility mode.
* A C function name here is a reconstruction name. Original symbol names are
  absent from both binaries; where `recon/omega` has settled on a spelling for
  the same routine, prefer it, so the two halves of the project stay
  cross-referenceable.
* `rm -rf build` before trusting a test result. A stale binary has produced a
  false pass in this directory, most recently while the fuel rules were being
  revert-checked one at a time. The map revision rebuilt from scratch for
  every one of its 54 revert checks for that reason.
* An address in CODE 7 is not the only kind of address this reconstruction
  needs. The battlefield engine is in CODE 2, and CODE 7 calls into it through
  the A5 jump table; resolve `jsr %a5@(d)` as jump-table entry `(d - 34) / 8`
  and look the entry up in `../omega_symbols.txt`, whose labels carry the
  index. An offset that is not a multiple of 8 after subtracting 34 is a data
  reference, not a call.
* Every new rule has to be shown to be load-bearing: revert it by hand, watch
  a named test fail, restore it. A rule no test catches is a rule the next
  refactor will quietly drop. Where a line genuinely cannot be caught — the
  scanning revision found four and the firing revision five — say so **in
  the code**, next to the line, rather than leaving a reader to assume the
  suite covers it. The nine fall into three kinds and it is worth knowing
  them: a comparison whose two spellings differ only at the boundary they
  both write (`fldclip`'s `> MAPLAST`, `stpline`'s `dy >= dx`); a sign
  extension on a register whose range cannot reach the sign bit (a square is
  0..63, a damage register 0..100); and a read hoisted or masked where the
  caller has already settled the question (`hitfld`'s unmasked cell, the
  shield asked once per row).
* Not every register write goes through `INVSet`. `INVSet` clamps to 0..100,
  so `simkill()`'s `DEAD_GONE` would come out as `DEAD_NO` if it were routed
  that way — the original writes `tr_reg[R_ISDEAD]` directly
  (`0x2C9D8`), and so does this reconstruction. Before using an accessor,
  check which one the image uses.
* Sight is not symmetric and must not be made so. `cansee()` draws its line
  from the destination end, so the answer depends on which square asks;
  "fixing" that, or replacing `stpline()` with an ordinary Bresenham walk,
  changes play. The same goes for `cansee()` never testing the square it
  starts on.

* Do not tidy away a disagreement between two readers of the same state. The
  scheduler and `tnkat()` test `R_ISDEAD` differently on purpose, and the
  gameplay — a doomed tank that stops thinking but still blocks its square —
  is in the difference.

* **`optab[i]` is jump-table entry 505 + i, so read the slot, do not assume
  it.** `optab[]` is 108 longs at A5 `-524` and every long is a jump-table
  pointer, so `../omega_symbols.txt` numbers all 108 handlers; entry 505 is
  slot 0 and entry 612 is slot 107. Before giving an opcode byte to a handler
  reconstructed from an ST module, look the address up there. It has now
  confirmed every slot this directory implements, and it is cheaper than any
  other way of being sure.

* **A range in this game is a walk, not a test.** `dofire()` does not refuse a
  distant target: it walks four squares and fires there. Adding a refusal, or
  letting the loop run to the target, changes play — a program that fires at
  something it can see but not reach still spends the cycles and still craters
  whatever is four squares along the line. The same shape appears in the two
  direction FIRE forms, which build a target four squares out and leave the
  clamping to the walk -- though note that the clamping itself is inert, since
  `fldclip()` applies the same `0..MAPLAST` clamp `setdest()` would have. What
  is not inert, and what must not be "fixed", is the absence of a refusal.

* **The A5 initialised data IS available, in a different file.** Three
  revisions have recorded "the values are the ST's, because the Macintosh A5
  data is not in `../OMEGA_flat.bin`". That is true of the flat image and
  false of the extraction beside it:
  `../files/omega_extract_all/other/DATA_0.bin` is the game's DATA resource
  and carries `terrtyp[]`, `cpuspd[]`, `shldsft[]`, `clsred[]`, `hitdmg[]`,
  `hitreg[]`, `mvcost[]`, `cpuadj[]`, `amphib[]`, `simdrow[]`, `simdcol[]` and
  `distreg[]`. It is **not** a flat A5 image — uninitialised runs such as the
  30-byte `tkclock[]` are elided — so an A5 offset does not translate to a
  file offset by one constant; confirm a table by finding its bytes and then
  checking that the *spacing* of the run it sits in matches the A5 offsets the
  code uses. A table's bytes can occur more than once -- `simdrow[]` and
  `simdcol[]` do -- so the **run of neighbouring tables in A5 order** is what
  settles which occurrence is the one the code reads. Before recording a new
  evidence limit on a table, look there.

* **`recon/omega` IS THE ATARI ST, AND THE TWO BUILDS ARE NOT ALWAYS THE SAME
  PROGRAM.** For five revisions "matched against `recon/omega`" and "verified
  on the Macintosh" were interchangeable, because every difference turned out
  to be code generation. `launscn` breaks that: `OMEGA.PRG` indexes `tank`
  where `OMEGA_flat.bin` indexes `i`, in the same frame with the same slot
  numbering, so one build carries a bug the other does not. The rule the
  guardrails already state -- cite a Macintosh address AND the `recon/omega`
  module, and where they disagree follow the Macintosh -- is what caught it,
  and it is now load-bearing rather than belt and braces. A `recon/omega`
  header's account of what "the original" does is an account of the ST; read
  the Macintosh bytes for the frame slot, the register number and the
  argument before copying a defect across.

* **A library call in this game is not necessarily the library call you
  know.** Origin shipped its own `string.c`/`mem.c` rather than the
  Developer's Kit's, and several of those functions differ from Standard C in
  ways that compile silently: `memchr(p, n, c)` takes a LENGTH second and
  answers an INDEX (or the length when the value is absent), `memset(p, n, c)`
  likewise takes the length second, `strcpy`/`strcat` return nothing, and
  `stricmp` is an equality test rather than a three-way compare —
  `recon/omega/string.h` lists all of them with their ST addresses. The one
  that mattered here ranks every tank in the game. Before reconstructing a
  call to anything with a standard name, read the module's own definition and
  confirm the argument order from the Macintosh frame offsets, as
  `omega_memchr()` does.

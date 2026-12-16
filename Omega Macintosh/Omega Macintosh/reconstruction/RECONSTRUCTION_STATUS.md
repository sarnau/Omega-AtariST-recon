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
rule was then checked by reverting it and watching a test fail. **Two more
defects of this directory's own came out of the last-two revision**, both in
the slot-64 comparison handler, and both of them readings `GHIDRA_TRUTH_AUDIT.md`
had already got right in 2026-09-15 without the code ever following; they are
fixed, pinned, and described at the last-two revision's section below.

**This revision adds the geometry the simulation depends on, and the sound
contract.** It is the FIRST work in this directory outside the simulation
proper, and it is deliberately NOT a renderer: what went in is the tactical
viewport's **arithmetic** — the window's origin, the four-sided range test,
the square-to-pixel map and the screen-point question — the option word that
gates it, `setclip`'s own clamping, and `sndfx`'s return contract. **Drawing
is explicitly out**: the scaler, the display size, the tile blitter, the
sprite walk and the sound samples are named seams and nothing here draws
anything. The opcode table is unchanged at **108 of 108** — none of these is
in `optab[]` — and the test count moves from 228 to **241**.

| routine | Macintosh | entry | ST | ST module | what it answers |
|---|---|---|---|---|---|
| `optinit` | `0x5034` | — | `0x2026A` | `optinit.c` | the display options at battle start |
| `optchk` | `0x5060` | — | `0x202AC` | `optchk.c` | are ALL of these option bits set |
| `optset` | `0x5098` | — | `0x202F4` | `optset.c` | turn option bits on or off |
| `inview` | `0x5134` | — | `0x203B4` | `inview.c` | is a square inside the 9×9 window |
| `vwleft` | `0x51E0` | 100 | `0x20490` | `vwleft.c` | `max(curcol - MAPVIEW / 2, -3)` |
| `vwtop` | `0x51F6` | 76 | `0x204B0` | `vwtop.c` | `max(currow - MAPVIEW / 2, -3)` |
| `fldxy` | `0x5250` | — | `0x20518` | `fldxy.c` | a square's screen pixel origin |
| `fldvis` | `0x542E` | — | `0x20730` | `fldvis.c` | `!optchk(OPT_NOGRAPH) && inview(y, x)` |
| `fldin` | `0x5636` | — | `0x20984` | `fldin.c` | is a screen point inside the map pane |
| `sndfx` | `0x4EA4` | 80 | `0x20080` | `sndfx.c` | 0 when sound is off, `(BYTE) -1` when it played |
| `setclip` | `0xA930` | 285 | `0x2C2BA` | `setclip.c` | the clip rectangle's clamp and its empty rule |
| `max` | `0x14DC2` | 386 | `0x30824` | `minmax.c` | Origin's `max`, read at last |

**HOW EACH ADDRESS WAS RESOLVED, and none of it from `optab[]`.** These are
ordinary routines, so every one had to come off a call site or a constant.
**`vwtop` and `vwleft` are the only two functions in `../OMEGA_flat.bin` that
push `-3` into `max`** — the pattern `3f3c fffd` occurs exactly four times in
the whole image and the other two are a dialog at `0x10098` and a screen at
`0x2785C`. They were then told APART by `fldxy`, which calls `0x51E0` for the
pixel COLUMN and `0x51F6` for the pixel ROW, and corroborated independently by
`fldrc` (`0x520C`), the exact inverse, whose ROW statement reads the same
A5 `-19306` that `0x51F6` reads. `../omega_symbols.txt` then gives entries 76
and 100, and the only cross-segment callers in the image are `jsr %a5@(642)`
at `0x1ED5A` and `jsr %a5@(834)` at `0x1ED6A`. `inview` is the only caller of
both that calls each ONCE into a `linkw %fp,#-4` frame; `fldvis` is the only
caller of `inview` that is a two-instruction option gate in front of it;
`fldxy` and `fldin` came off their constants (8013/8008 and
8013/8085/8008/8080). `sndfx` is `jsr %pc@(0x4ea4)` at `0x592C` with the
literal 8 — `SFX_BEAM` — in front of it, and `setclip` is `jsr %a5@(2314)` =
entry 285, the call `tnkfire` makes at `0x57E4` with (8013, 8008, 8085, 8080).
`optinit`, `optchk` and `optset` are the three routines around the option word
at A5 `-23412`.

**NO MACINTOSH/ST DIVERGENCE in any of the twelve.** The differences are code
generation only: a dense switch where the ST compiled a compare chain, `asl #3`
for the × 8, and `moveq #-1` where the ST has a byte `move.b #-1`. The lock
revision's `launscn` remains the only behavioural difference this project has
found.

**Seven things came out of it worth putting at the top.**

* **THE VIEWPORT IS CLAMPED AT ONE END ONLY, AND THE MISSING CLAMP IS WHAT A
  READER WOULD ADD.** `vwtop`/`vwleft` are eight instructions each and the
  whole of them is `max(centre - 4, -3)`: `moveb %a5@(-19306),%d0 / extw /
  movew #-3,%sp@- / subqw #4,%d0 / movew %d0,%sp@- / jsr %a5@(3122)`. There is
  **no second compare**. So the window is allowed to start three squares ABOVE
  and LEFT of the board — which is what the `-3` is for, the pane being wider
  than the map's corner — and it is allowed to run off the BOTTOM and the
  RIGHT without limit: a tank in row 63 puts the window's top at row 59 and
  its last four rows past the edge. `test_the_viewport_clamps_only_at_the_near_edge`
  asserts that `vwtop() + MAPVIEW` is allowed to exceed `MAPLAST`, so a far
  clamp fails on either axis separately.
* **ORIGIN'S `max` IS READ AT LAST, AND THE TWO BUILDS SPELL IT DIFFERENTLY —
  WHICH CHANGES NOTHING.** This project has carried "the FIRST argument wins a
  tie in Origin's `max`" as a standing guardrail since the firing revision
  without ever reading the routine. `0x14DC2` is `cmpw %d6,%d7 / blts` over
  d7 = argument one, so the Macintosh really is `a < b ? b : a` and really
  does return the FIRST argument on a tie. Committed `recon/omega/minmax.c`
  writes the other spelling, `a > b ? a : b`, which returns the SECOND. **The
  guardrail is therefore literally true of the Macintosh and literally false
  of the ST — and the difference is unobservable, because a tie means the two
  values are equal.** It is INERT BY CONSTRUCTION here as everywhere and is
  named rather than counted: `vwtop` ties only when `currow` is exactly 1, and
  -3 is -3 either way. What WAS established from the frame is the argument
  ORDER: the running value is pushed LAST (`0x5202`) and so is argument one,
  with `-3` pushed first.
* **`fldxy` ADDS ONE TO THE ROW AND NOTHING TO THE COLUMN, so it answers a
  square's LOWER edge vertically and its LEFT edge horizontally.** `addqw
  #1,%d1` at `0x5274` is in the row statement and there is no counterpart in
  the column statement at `0x5258`. The consequence is the pair of 4s
  `recon/omega/tnkfire.c`'s header had to explain, and the Macintosh has both
  halves of it: the shot's centre is `(y - 4, x + 4)` (`subqw #4` /
  `addqw #4` at `0x588E..0x589A`) and the blast glyph at the end puts them
  BACK THE OTHER WAY ROUND, `Tdraw(sy2 + 4, sx2 - 4, 4, 44)` at
  `0x5A7A..0x5A92`. `fldxy` also emits its COLUMN statement first, opposite to
  its own parameter order, where `fldrc` — its exact inverse, next door at
  `0x520C` — writes the row first; so that inversion is `fldxy`'s own and not
  a house convention, exactly as `recon/omega/fldrc.c` says.
* **WITH ANIMATION OFF NOTHING IS EVER VISIBLE, AND THAT IS WHAT MAKES THE
  HEADLESS STORY COHERENT.** `fldvis` (`0x542E`) tests `optchk(OPT_NOGRAPH)`
  FIRST and branches past the `inview` call (`0x543C`), so with the bit set it
  answers 0 for **every square on the board** and every one of the original's
  eight callers does nothing at all. That is the single fact behind three
  separate seams this ledger already carries: both movers' animation sits
  inside `if (fldvis(tnkrow, tnkcol))` in committed `tnkrot.c` and
  `tnkturn.c`, `explode()`'s five frames sit behind its own `fldvis`, and
  `tnkfire()` at `0x57C0` returns at its own `optchk(1)` (`0x57D0`) before it
  reaches anything. **And `fldvis` IS the routine `tnkfire` consults** —
  `jsr %pc@(0x542e)` at `0x5A70`, guarding the blast glyph, the repaint and
  the one `sndfx` answer anybody reads. The firing revision's claim that
  `tnkfire`'s sink is *correct* rather than missing rests on this routine, and
  it now has it.
* **BUT THE GAME'S OWN BATTLE START LEAVES ANIMATION ON.** `optinit`
  (`0x5034`) clears the option word with a direct `clrw`, turns `OPT_B5` and
  `OPT_B6` back on through the setter — two bits **nothing in either image
  ever reads** — and clears `curtank`. `OPT_NOGRAPH` is left CLEAR. So a
  headless host is the original **with the player's option turned on**, not
  with the option a battle starts in, and
  `test_option_init_leaves_animation_on_and_follows_tank_zero` is written
  round the bit that is NOT set. This is a sharper statement than "a headless
  reconstruction is the original with animation off": it says who has to turn
  it off.
* **`sndfx` ANSWERS "IT PLAYED" FOR A NUMBER IT DOES NOT KNOW.** The dense
  switch at `0x4ED4` has bounds 0 and 8 and a default displacement of `0x142`
  to `0x501E`, which is `Error("no sound effect %d", n)` — and that arm falls
  into the same `moveq #-1,%d0` at `0x502E` as the nine that played. So
  `sndfx(9)` plays nothing and reports that it did, and the one caller that
  reads the answer would therefore skip its stand-in delay. All nine arms were
  read out of the displacement table and resolved from each displacement's own
  address, so the effect numbers are READ and not correlated: effect 0 is
  group 12 cut to five units, 1 and 2 are the same sample on one voice and on
  two, 4 is group 11 for 100, 5 is the only two-entry one (group 12 then group
  11 from 75 for 50), 6 and 7 are groups 13 and 14, 8 is group 9 on three
  voices and 3 is group 10. The bodies come out in the source order 1, 2, 4,
  5, 8, 6, 7, 0, 3, default — which is `recon/omega/sndfx.c`'s own order,
  statement for statement. The samples are SOUND and are a seam; the gate, the
  bound and the answer are reconstructed.
* **AND THE ANSWER IS NOT OBSERVABLE IN A HEADLESS HOST — which is a question
  this revision SETTLED rather than assumed.** Six callers in either image;
  **five discard what comes back** (`addql #2,%sp` and no test): `tnkfire`'s
  beam and projectile sounds at `0x5930` and `0x59EC`, `tnkrot`'s turret notch
  at `0x5B90`, `tnkturn`'s hull notch at `0x5C58`, and `simsfx` (`0x2CBC2`),
  the simulation layer's own gate, `if (curtank == simcur && !dspmode())
  sndfx(fx)`. **Exactly one reads it** — `movew #4 / jsr / tstb %d0 / bnes /
  pea 0x20` at `0x5A9C..0x5AB2`, which is `if (!sndfx(SFX_BLAST))
  delay(32L)` — and that caller is inside `tnkfire`, inside
  `if (fldvis(row, col))`. **So it is unreachable headless twice over**:
  `tnkfire` returns at its own `optchk(OPT_NOGRAPH)` before it gets there, and
  even if it did not, `fldvis` answers 0 while that bit is set. The contract
  is reconstructed because it is the routine's whole content and a host that
  draws will need it, and it is **named as a SEAM, not claimed as a rule**: no
  rule in this directory turns on the answer. Note also that the answer is
  tested as a BYTE at the one call site even though the Macintosh returns
  `moveq #-1` — a long — which is where `recon/omega/sndfx.c`'s `(BYTE) -1`
  shows at the caller.

**AND ONE CORRECTION TO THIS REVISION'S OWN BRIEF.** It said `currow`/`curcol`
are "written by eight modules". It is **NINE** — `btlscr.c`, `ldfld.c`,
`posset.c`, `seltank.c`, `teblock.c`, `tedctl.c`, `tefile.c`, `terundo.c` and
`tnkmov.c`, eleven write sites between them, against twelve stores to the pair
in the Macintosh image. Eight of the nine are screens, the editor or the file
layer and are out of scope; the one that matters is `tnkmov` (`0x5DF0`), and
the brief was right about that.

**WHAT WAS WIRED, AND WHERE IT STOPS.** `omega_tnkmov()` now reproduces the
middle arm of `tnkmov`'s three-way repaint, which is the one line of it that
is not drawing:

```
0x5E7E  if (optchk(OPT_SATVIEW))  mapcell(orow, ocol); mapcell(row, col)
0x5EAC  else if (t == curtank)    currow = row; curcol = col      <-- in
0x5ECA                            mapset(curcol - 1, currow - 1); drwdisp()
0x5EE4  else                      fldvis()/fldrdw()/shwtank()/delay(12L)
```

so the window **follows the running tank** — `tnkmove()` reaches `tnkmov()` on
every surviving step (`jsr %a5@(786)` at `0x2CF88`, inside the battle mover and
32 bytes before its `rts`) — but only for `curtank` and only while the
satellite view is down. A tank the display is not following moves the grid and
not the view, and under the satellite view nobody moves the view at all.
`test_a_battle_pass_recentres_the_window_on_the_running_tank` drives that
through the real caller, `omega_simulation_advance_tank()`, rather than
calling `omega_tnkmov()` directly.

**`setclip` WENT IN ONLY AS FAR AS ITS OWN ARITHMETIC GOES.** The two clamps
at zero, the two at the screen edge and the degenerate rule are reconstructed;
`scalexy` (`0xE5E2`, entry 260), `scrhigh` (`0x9B50`, entry 280, answering 200
or 300) and `scrwide` (`0x9B62`, entry 288, answering 320 or 480) are the
SCALER and the DISPLAY SIZE and are named host seams. Two details are worth
recording. The near corner is clamped only from BELOW and the far corner only
from ABOVE, so a rectangle wholly off the screen survives the four clamps with
an impossible corner still in it; and the empty test is `>=`, not `>`, so a
ONE-UNIT rectangle survives and a zero-width one is emptied. The store order
in the image — `cliprgt, clipbot, cliplft, cliptop` at `0xA9B0..0xA9BC` — is
`cliptop = cliplft = clipbot = cliprgt = 0` exactly.

**Where it is tested.** Thirteen tests came with this revision, taking the
suite from 228 to **241**, and **43 distinguishable rules were revert-checked
one at a time** with `build/` removed first (`tests/revertcheck.py`, whose
mutation table is this revision's). Every one of the 43 is caught by a NAMED
test. **One mutation was first caught by the compiler** — spelling the
sndfx default arm as `else if (n != n)` trips `-Wtautological-compare`, which
is the compiler doing the catching and not a test, the same trap the
predicate-IF and last-nine revisions hit — and it was re-spelled as the
refusal a reader would ADD, `else { return 0; }`, which compiles cleanly and
fails `test_an_unknown_sound_effect_still_answers_that_it_played`. **No
fixture had to be strengthened**, because every geometry test was written
round an ASYMMETRIC window from the start: the centre is (20, 40) and the
window rows 16..24 against columns 36..44 everywhere, so (16, 44) is inside
and (44, 16) is not, and an exchange of two axes cannot pass anywhere in the
family.

**FIVE RULES ARE INERT BY CONSTRUCTION and are named rather than counted.**
Each was mutated against the whole suite and each still passes, which is what
makes the claim a measurement rather than an opinion.

* **Origin's `max` tie rule**, for the reason above: `a > b ? a : b` passes.
* **`inview` caching its two origins in the frame.** The image calls `vwtop`
  and `vwleft` ONCE each and reloads the locals for the two `+ MAPVIEW`
  halves; calling again is the same function in a single-threaded host, so
  the cache is reproduced because the frame shows it and not because anything
  can see it.
* **The two clamps `setclip` does NOT have.** Adding `if (top > scrhigh())
  top = scrhigh()` or `if (bottom < 0) bottom = 0` changes no answer, because
  any rectangle that would reach either fails the degenerate test afterwards
  and is emptied either way.
* **The SIGN of `currow`/`curcol`.** Both readers widen with `moveb / extw`,
  but every writer in the game puts a square from 0..63 there, so `int8_t` and
  `uint8_t` agree on every reachable value.
* **`optchk`'s whole-mask rule is inert FROM PLAY.** `(optword & mask) ==
  mask` differs from `& mask` only for a caller naming two bits, and no caller
  in either image names more than one. It is counted among the 43 anyway,
  because `omega_optchk()` is a routine a host can call and the test reaches
  it — but the distinction shows in the instructions, not in the game.

**Seams left, and named.** Four, and they are the whole of rendering as it
touches this slice. (1) `scalexy`, `scrhigh` and `scrwide` — the scaler and
the display size, behind `OmegaScreenSeams`. (2) The sound samples:
`play_sound_effect` is `OmegaSimulationSoundFx`, carrying the effect number
and nothing else. (3) `mapcell`, `mapset`, `drwdisp`, `fldrdw` and `shwtank`,
the three repaints `tnkmov` ends with, of which only the one line above was
lifted. (4) **`sndfx`'s ANSWER itself**, for the reason settled above: there
is no reachable reader of it in a headless host, so the contract is
reconstructed and documented but nothing here depends on it, and `Error()` is
a seam as it is everywhere in this directory.

**FOUR COMMENT ERRORS IN `recon/omega/` are reported and not edited**, all
four contradicted by a committed module in the same tree as well as by the
bytes. None affects anything built from the tree; `OMEGA.PRG` still builds
byte-identically.

* **`recon/omega/tnkmov.c` says both of `tnkmov`'s call sites are the
  monitor's.**

```
 * Two call sites, both in the debugger/monitor's "set a register" path:
 * 0xbd88 and 0x1bfba.
```

  `0x1bfba` is inside **`tnkmove`** — the BATTLE MOVER — not the monitor.
  Committed `recon/omega/tnkmove.c` owns `0x1bb32`, states its length as 1212
  bytes (so it runs to `0x1bfed`) and says in as many words that "a surviving
  move calls `tnkmov()` (`0x2124a`) with (simcur, row, col), which is the call
  site `tnkmov.c` already records" — and its body has exactly that call. The
  bytes agree from both sides: a search of `OMEGA.PRG` for `4eb9 0002 124a`
  finds `0xbd88` and `0x1bfba` and nothing else, and both ARE instruction
  boundaries (this is not the two-bytes-high slip), while on the Macintosh the
  matching pair is `jsr %a5@(786)` at `0x296A2` and at `0x2CF88`, the second
  of which sits 32 bytes before the battle mover's own `rts` at `0x2CFA6`.
  It matters because it is the sentence that decides whether the viewport
  follows a tank during a battle at all: read as written, nothing in a battle
  pass ever moves the window.
* **`recon/omega/clrdest.c` names the wrong register, the wrong relation AND
  the wrong connective in one sentence.**

```
 * the mover at 0x1bb32 reaches it when the fuel variable (24) is under
 * 100 and the flag at block offset 11 is clear
```

  Register **24 is `R_TREADDAMAGE`**, not the fuel variable — `tnkrec.h` in
  the same tree defines `R_TREADDAMAGE 24` and `R_FUELLEVEL 18` — and
  committed `tnkmove.c`, which owns `0x1bb32`, both describes and writes the
  guard as `if (curtnk->tr_reg[R_TREADDAMAGE] >= DMG_MAX ||
  !curtnk->tr_part[PART_DRIVE])`. So it is **100 or more**, not under 100, and
  **`||`**, not "and". The Macintosh settles all three instruction by
  instruction: `cmpib #100,%a0@(94)` at `0x2CC42` — offset 94 is 70 + 24 — with
  `bges` INTO the `clrdest` arm, and `tstb %a0@(11) / bnes` past it, both
  reaching `jsr %pc@(0x2cba4)`. The rest of the entry is accurate, the "flag
  at block offset 11" included: `tr_part[]` begins at tank + 9, so +11 is
  `PART_DRIVE`.
* **`recon/omega/sndfx.c` attributes effect 0 to both turn routines.**

```
 * effect 0, the turn notch tnkrot and tnkturn play, is group 12 cut to
 * five units
```

  `tnkrot` plays effect 0 and **`tnkturn` plays effect 1**, which is a
  DIFFERENT arm with a different duration. Committed `recon/omega/tnkrot.c`
  writes `sndfx(SFX_TURRET)` and committed `recon/omega/tnkturn.c` writes
  `sndfx(SFX_TURN)`, and the same file's own `sndfx.h` separates them — 0 "the
  turret turning", 1 "the hull turning". The Macintosh agrees: `clrw %sp@-`
  before the `jsr` at `0x5B90` in `tnkrot` against `movew #1,%sp@-` before the
  one at `0x5C58` in `tnkturn`, landing on `0x4FE0` (group 12, offset 0,
  duration 5, one channel) and `0x4EF0` (group 12, offset 0, duration **0**,
  one channel). Everything else the paragraph says about the arms is right,
  including that effect 5 is the only two-entry one.
* **`recon/omega/fldvis.c` glosses the wrong half of its own expression.**

```
 * bit 1 is the one that restricts the player to the scanner window
```

  `OPT_NOGRAPH` is the FIGURES bit, not a restriction to the window: committed
  `options.h` in the same tree calls `0x01` "the map as figures, not
  graphics" and committed `dspmode.h` calls the same bit `DV_FIGURES`, "text
  instead of graphics (OPT_NOGRAPH)". What restricts anything to the scanner
  window is **`inview()`**, the other half of the very expression the sentence
  is describing. This is a gloss rather than a wrong address, and it is the
  mildest of the four, but it reads as though setting the bit narrowed the
  view when what it does is turn the graphics off altogether — which is the
  one thing about this routine a reader must get right.

### The revision before it: the last two statements

**That revision closed the opcode table: 108 of 108.** It added **the last two
slots, 66 and 67 in DECIMAL** — `IF <value> <rel> <value> + <value> THEN` and
its minus form — and, on the way, puts right **two defects of this
directory's own** in the slot-64 handler the two of them share. The opcode
count moves from **106 of 108** to **108 of 108** and the test count from 222
to **228**. **Nothing in `optab[]` is outstanding any more**; what remains
unlifted is the `.SIM` file write and everything in rendering, UI and sound.
Both addresses were read out of `optab[]` — not taken from the ST — and then
disassembled and matched against `recon/omega/ifops.c` before anything was
written.

| slot | entry | Macintosh | ST | statement | ST name (module) | layer |
|---|---|---|---|---|---|---|
| 66 | 571 | `0x2BE34` | `0x1A8A2` | `IF ?b2 ?b3 ?b2 + ?b0 THEN` | `ifadd` (`ifops.c`) | VM |
| 67 | 572 | `0x2BE7E` | `0x1A8FA` | `IF ?b2 ?b3 ?b2 - ?b0 THEN` | `ifsub` (`ifops.c`) | VM |

`optab[66]` and `optab[67]` are the longs `0x11FA` and `0x1202` at
`../files/omega_extract_all/other/DATA_0.bin + 0x106A`, which under this
directory's `(d − 34) / 8` rule are jump-table entries **571** and **572**,
and `../omega_symbols.txt` resolves those to `0x2BE34` and `0x2BE7E`. The
neighbours corroborate the numbering from both sides: slot 64 is entry 569 =
`0x2BDF6`, slot 65 entry 570 = `0x2B772` and slot 68 entry 573 = `0x2B7AC`,
the last two already in this ledger from the predicate-IF revision.

One shared evaluator came with them and is in neither `optab[]` nor the jump
table: **`oprel` (`0x2A336` = `recon/omega/operand.c`, ST `0x18504`)**, which
slots 64, 66 and 67 are the only callers of in either image —
`jsr %pc@(0x2a336)` at `0x2BE20`, `0x2BE6A` and `0x2BEB6` on the Macintosh,
`jsr 0x18504` at `0x1A88A`, `0x1A8E2` and `0x1A93E` on the ST (a byte search
for `4eb9 0001 8504` finds those three and nothing else).

**NO DIVERGENCE between the two releases in either statement**, and **no
known defect of their own.** Earlier revisions of these three documents said
these two slots carried one; that came of reading the defect row's
HEXADECIMAL `66`/`67` — the ALLY TANK pair at decimal 102 and 103 — as
decimal. The claim is withdrawn and must not be restored.

**Seven things came out of it worth putting at the top.**

* **TWO DEFECTS IN THE SLOT-64 HANDLER, AND THE AUDIT HAD ALREADY SAID SO.**
  This is the one finding worth reading first, because it is a failure of
  bookkeeping rather than of evidence.
  [`GHIDRA_TRUTH_AUDIT.md`](GHIDRA_TRUTH_AUDIT.md) has recorded since the
  2026-09-15 re-audit that `oprel` is readable, that it "masks both operands
  with 255" and that "the default at `0x2A3C0` returns 0" — and
  `src/ccl_vm.c` went on doing neither, under a comment that still called the
  body "an A5-relative switch thunk in the flattened image" whose operator
  encodings "were therefore recovered by correlating original .DSN conditions
  with their compiled .TNK streams". **An audit finding that is never carried
  into the code is not a finding.** Re-read for that revision, instruction by
  instruction, it is twenty instructions and an inline table: `andiw #255,%fp@(8)` and
  `andiw #255,%fp@(12)` at `0x2A33A` and `0x2A340`, then `jsr %a5@(58)` —
  jump-table entry 3, the DENSE switch helper — with bounds `0000 0005`, a
  default displacement `006e` to the `moveq #0,%d0` at `0x2A3C0`, and six
  case displacements `000c 001a 0028 0036 0044 0052`, each relative to the
  word that follows its own, which resolve to `0x2A360`, `0x2A370`,
  `0x2A380`, `0x2A390`, `0x2A3A0` and `0x2A3B0` — `seq`, `sne`, `slt`, `sgt`,
  `sge`, `sle`. So the six encodings are **read out of the image** rather
  than correlated, in exactly the order `recon/omega/operand.c`'s header
  gives them. Two things this directory had wrong followed from not reading
  it into the code: **(1) it masked neither operand**, and **(2) it answered
  a bad-relation ERROR where the original answers FALSE**. Both are fixed and
  both are pinned —
  `test_the_sum_and_the_difference_wrap_before_the_comparison` and
  `test_an_unknown_relation_is_false_and_still_steps_the_label` — and
  `OMEGA_CCL_BAD_COMPARISON` is gone from the result enum so that the check
  cannot come back by accident.
* **AN UNKNOWN RELATION IS FALSE, NOT AN ERROR, AND IT STILL STEPS THE
  LABEL.** The default arm is `moveq #0,%d0` and the handler then calls
  `simthen` like any other IF, so a relation byte of 6, 100, 128 or 255 makes
  the statement false and advances the pc past its two label bytes. The ST
  says the same thing a different way — `c068` compiled a comparison chain
  (`cmpw #4 / beqs`, `cmpw #5 / beqs`) ending in `movew #0,%d0` at
  `0x185AC` — where the Macintosh compiler used a dense table. Same
  behaviour, different code generation.
* **BOTH SIDES ARE MASKED TO A BYTE BEFORE THE COMPARISON, which is the whole
  reason these two statements are interesting.** The arithmetic is a WORD
  `addw`/`subw` and the fold to a byte happens afterwards, inside `oprel`, so
  **5 − 10 compares as 251** and **255 + 1 compares as 0**. Both directions
  are pinned with real numbers. The mask is also what makes the host's value
  model inert here: the original's `opval()` SIGN-extends a register byte
  (`moveb / extw`, `0x2A226` and `0x2A23A`) where this directory's registers
  are `uint8_t`, and `0xFFC8 + 100` and `200 + 100` have the same low byte,
  so the two agree on every answer in this family. **Half of the mask is
  INERT BY CONSTRUCTION and is named rather than counted**: only the right
  side can arrive outside 0..255, and only from these two slots, because
  every left operand is `opval()`'s answer. Dropping the left-hand mask still
  passes the suite and that is recorded in `tests/revertcheck.py` instead of
  being counted as a checked rule.
* **THE RELATION IS A RAW BYTE, AND THERE ARE SEVEN RAW READERS IN THE TABLE,
  NOT THREE.** Both statements take the relation with the bare pointer idiom
  — `moveal %a5@(-776),%a0 / addql #1,%a5@(-776) / moveb %a0@,%d0 / extw %d0`
  at `0x2BE40` and `0x2BE8A` — never through `opval()`, and, unlike slot
  94's key, with **no `andiw #127`**. So a relation can never be a variable,
  never 16-bit, and a byte of 128 is 128 and not 0. The brief for this
  revision said these were "the third and fourth statements in the table with
  a raw read, the other two being the LAST KEY pair"; **that is wrong twice
  over and the count was settled by enumeration.** The idiom occurs at
  exactly **ten** places in `../OMEGA_flat.bin` — `0x2A1EC` is `opval` itself
  and `0x2A28E`/`0x2A2A4` are `oplab`'s two label bytes — leaving **seven
  optab handlers** that read a raw byte: slots **52, 54 and 55** read a
  destination (`0x2C124`, `0x2C14C`, `0x2C180`), slots **64, 66 and 67** read
  a relation (`0x2BE02`, `0x2BE40`, `0x2BE8A`) and slot **94** reads a key
  (`0x2C3C6`). Slot 93 reads nothing at all, so the LAST KEY pair is **one**
  raw reader and not two, which is also what the predicate-IF revision
  actually wrote ("slot 94 is the only statement in the whole table that
  reads a RAW undecoded byte" — true of the undecoded-and-masked key, not of
  raw reads as a class).
* **WHAT EACH COMPILER DID WITH `ifadd`'S TWO FETCHES, AND THE TWO RELEASES
  AGREE.** `recon/omega/ifops.c` writes the two bodies deliberately
  differently — `ifadd` as one expression `oprel(v, rel, opval() + opval())`,
  `ifsub` with a named temporary `w = opval(); ... oprel(v, rel, w -
  opval())` — because C does not order the evaluation of two arguments and a
  subtraction does not commute. **Both compilers evaluated left to right in
  both statements.** `ifadd` on the Macintosh parks the first `opval()` in a
  real frame slot (`movew %d0,%fp@(-6)` at `0x2BE3C`... `addw %fp@(-6),%d0`
  at `0x2BE5C`); on the ST it pushes it as a LONG and pops it back
  (`movel %d0,%sp@-` at `0x1A8CA`, `movel %sp@+,%d0 / addw %d1,%d0` at
  `0x1A8D4`), which is the `-@bopvh` shape `ifops.c` names. `ifsub` parks the
  first fetch in `%fp@(-6)` on **both** (`0x2BE9E`, `0x1A922`). **For `ifadd`
  the order is INERT and is named rather than claimed**: addition commutes and
  both operands are consumed either way, so no program can separate the two
  orders and no test asserts one. **For `ifsub` it is observable and is
  pinned** — the operand fetched FIRST is the MINUEND —
  `test_if_sub_subtracts_the_second_operand_from_the_first`.
* **THE C-SOURCE ASYMMETRY IS VISIBLE ONLY ON THE ST.** It costs `ifadd` two
  bytes of frame there — `linkw %fp,#-4` against `ifsub`'s `#-6`, which is
  what `ifops.c`'s header records — while the Macintosh compiler spilled the
  parked operand to a frame slot in both, so **its two frames are the same
  size** (`linkw %fp,#-6` at `0x2BE34` and `0x2BE7E`). A reader who tries to
  recover the asymmetry from the Macintosh frames alone will not find it.
  That is code generation, not behaviour, and the reconstruction writes both
  statements the one way a host must: explicit sequenced reads, with the
  minuend named.
* **NEITHER STATEMENT COSTS ANYTHING.** Forty-seven instructions between them
  (74 bytes for `ifadd`, 76 for `ifsub`, running up to `wpnok` at `0x2BECA`)
  and not one `jsr %pc@(0x2a3c6)` and not one write to tank + 68: no
  fuel, no cooldown, no item, no part. A tank can test a sum on every pass
  for ever. `test_if_add_and_if_sub_compare_against_a_sum` and
  `test_the_last_two_slots_run_from_the_opcode_stream` both assert the
  cooldown is still zero afterwards.

**Where it was tested.** Six tests came with that revision, taking the suite
from 222 to **228**, and **11 distinguishable rules were revert-checked one
at a time** with `build/` removed first (`tests/revertcheck.py`, whose
mutation table is that revision's). Every one of the 11 is caught by a NAMED
test, and none had to be re-spelled for the compiler. **A twelfth rule is
INERT BY CONSTRUCTION and is named rather than counted**: the mask on
`oprel`'s LEFT operand, for the reason above. Two mutations were checked a
second time **against the scheduler fixture alone**, because an end-to-end
walk that only watches the pc cannot tell `ifadd` from `ifsub`: with the
other 227 tests short-circuited out of `main()`, both a pairwise exchange of
the `0x42`/`0x43` cases and an exchange of `ifsub`'s two operands still fail
`test_the_last_two_slots_run_from_the_opcode_stream` on its own — its two
false arms land on a `0xFF` the scheduler refuses, which is what makes the
fixture able to distinguish them.

**Seams it left, and named.** One, and it was not new then: `oprel`'s left-hand mask
cannot be exercised because `omega_ccl_read_operand()` returns a `uint8_t`
where the original's `opval()` returns a sign-extended WORD. The mask makes
the difference unobservable in this family, as above; a host that widened
operands the original's way would need no change to any rule here.

**TWO COMMENT ERRORS IN `recon/omega/` were reported by that revision and not edited**, both in
`ifrange.c` and both contradicted by a committed module in the same tree as
well as by the bytes. `ifops.c` and `operand.c` themselves came through that
revision's checks clean — every size, every address and every flag claim in
`ifops.c`'s header was re-derived and holds.

* **`recon/omega/ifrange.c` gives `oprel`'s size as 184 bytes.** It is
  **176**.

```
 *   oprel   0x18504 -- PROVISIONAL, and it names something outside this
 *          module: 184 bytes at 0x18504 that mask both its outer operands
```

  Committed `recon/omega/operand.c` — the module that OWNS `0x18504` — says
  `176` in its own function table, and its four sizes add up to the 546 bytes
  it states for `0x18392..0x185b4` (114 + 70 + 186 + 176). The bytes settle
  it outright: `oprel`'s `unlk`/`rts` are at `0x185B0`/`0x185B2` and
  `usefuel`'s `linkw %fp,#-2` begins at `0x185B4`, so the function is
  `0x185B4 − 0x18504 = 0xB0` = 176. **184 is `ifrange.c`'s OWN module size**
  (`0x1a7ea..0x1a8a2`, and 66 + 44 + 74 = 184), which the same paragraph uses
  correctly two sentences earlier ("the only shape found that produces these
  184 bytes"); the number looks to have been copied from there onto its
  neighbour.
* **The same entry gives all three of `oprel`'s call sites two bytes too
  high.** It says "Its only three references in the whole `0x30b90` text are
  `0x1a88c`, `0x1a8e4` and `0x1a940`". The three `jsr 0x18504` instructions
  BEGIN at **`0x1a88a`, `0x1a8e2` and `0x1a93e`** — which is what committed
  `recon/omega/ifops.c` says for the same three instructions ("Its three
  callers in the whole image are 0x1a88a, 0x1a8e2 and 0x1a93e"), and what a
  byte search for `4eb9 0001 8504` finds. `0x1a88c` and the other two are the
  **second word of the `jsr`'s extension** and not instruction boundaries.
  This is the same class of slip the last-nine revision reported in
  `rotscn.c` (`0x1b1cc` for `0x1b1ca`), two bytes into a six-byte absolute
  `jsr`, and the two files describing the same three instructions cannot both
  be right. The structural half of the entry is accurate: `oprel` really
  does mask both outer operands in place, switch on the middle one, give
  `seq / sne / slt / sgt / sge / sle` for 0..5 and close each case with
  `and.w #1` on the ST (`0x18526`, `0x18538`, ...), where the Macintosh has
  `negb / extw`.

Both are documentation; the bodies are correct and the tree still builds the
ST binary byte-identically, so nothing built from it is affected.

### The revision before it: the last nine statements

It added **the last nine statements that are not a comparison form** — the
fall-off-the-end `RESUME`, the five REPAIR forms, `TRANSMIT CODE <n> TO TEAM`
and the two SWITCH COMMLINK statements — and **closed the cooldown table**,
the last row in this ledger that was still hedging. The opcode count moved
from **97 of 108** to **106 of 108** and the test count from 211 to **222**.
Every address below was read out of `optab[]` — not taken from the ST — and
then disassembled and matched against its `recon/omega` module before anything
was written.

| slot | entry | Macintosh | statement | ST name (module) | layer |
|---|---|---|---|---|---|
| 0 | 505 | `0x2C51C` | RESUME (the fall-off-the-end one) | `opresum` (`rotscn.c`) | VM |
| 61 | 566 | `0x2C638` | SWITCH \<the\> COMMLINK OFF | `comoff` (`comlink.c`) | VM |
| 81 | 586 | `0x2C4BE` | REPAIR \<the\> INTERNAL | `repintl` (`repops.c`) | VM |
| 82 | 587 | `0x2C4B2` | REPAIR \<the\> ARMOR | `reparmr` (`repops.c`) | VM |
| 83 | 588 | `0x2C4D6` | REPAIR \<the\> TREADS | `reptred` (`repops.c`) | VM |
| 84 | 589 | `0x2C4CA` | REPAIR \<the\> SCANNER | `repscan` (`repops.c`) | VM |
| 85 | 590 | `0x2C4E2` | REPAIR \<the\> WEAPON | `repweap` (`repops.c`) | VM |
| 86 | 591 | `0x2C662` | TRANSMIT CODE \<n\> TO \<the\> TEAM | `transmit` (`comlink.c`) | scheduler |
| 87 | 592 | `0x2C64C` | SWITCH \<the\> COMMLINK ON | `comon` (`comlink.c`) | VM |

One private helper came with them and is in neither `optab[]` nor the jump
table: `repair` (`0x2C41C` = `recon/omega/repair.c`, ST `0x1b06a`), which all
five REPAIR forms are a single call to. Its only callers in either image are
those five — `jsr %pc@(0x2c41c)` at `0x2C4B6`, `0x2C4C2`, `0x2C4CE`, `0x2C4DA`
and `0x2C4E6` on the Macintosh, `jsr 0x1b06a` at `0x1b120`, `0x1b134`,
`0x1b148`, `0x1b15c` and `0x1b170` on the ST.

**NO DIVERGENCE between the two releases anywhere in the nine.** Every routine
matches its ST counterpart statement for statement, and the differences are
code generation only: `tstb` where the ST branches on the flags a `moveb` left,
`extl` + `asll #2` where the ST has `aslw #2`, and a `transmit` frame two bytes
larger for one spill slot. The lock revision's `launscn` remains the only
behavioural difference this project has found.

**Eight things came out of it worth putting at the top.**

* **A REPAIR SPENDS A KIT EVEN WHEN THE PART IS UNDAMAGED, AND THEN CHARGES
  NOTHING.** `repair()`'s store of the decremented kit count is at `0x2C434`,
  twenty-two bytes ahead of the load of the damage register at `0x2C44A`, and
  the `beqs 0x2C4AE` that follows that load skips the register write, the
  cooldown and both `usefuel()` calls. The ST has the same two stores in the
  same order (`0x1b096` ahead of `0x1b0a8`). So REPAIR on an intact part costs
  one of the tank's four kits, **no fuel and no cycles**, and reports nothing —
  which also means it can turn `IF REPAIR KIT IS AVAILABLE` into
  `IS UNAVAILABLE` without repairing anything. A reader would move the
  decrement inside the damage test;
  `test_a_repair_on_an_intact_part_still_burns_a_kit` is what fails then.
  Nothing in the five statements consults `tr_spcl[SI_REPAIR]` either: the item
  is only what `batlset()` gates the starting four kits on.
* **WHAT A KIT IS WORTH, AND WHICH WAY ROUND `max` IS CALLED.** `movew #16`
  twice at `0x2C460` and `0x2C474` into `rand()` (jump-table entry 186,
  `0x2EAAC`), then `subqw #5` at `0x2C488`: with `rand(n)` answering 0..n−1 a
  kit takes **5..35** off the damage, averaging 20, so a tank's four kits
  cannot be relied on to clear a part that is fully wrecked. The floor is
  `max()` (entry 386, `0x14DC2`) with the running value pushed FIRST and
  `clrw` pushed LAST, so **zero is `max`'s first argument** — the one that wins
  a tie in Origin's `max`. That tie rule is **INERT here** and is named rather
  than claimed: the two arguments can be equal only when both are zero. So is
  the missing clamp on the store at `0x2C494`, which is a direct `moveb` and
  not an `INVSet`: the result is never larger than what went in. What IS
  observable, and tested, is the floor itself — three points of damage less a
  minimum roll of five is **0**, not 253.
* **THERE ARE TWO RESUME SLOTS, THEY ARE TWO ROUTINES, AND THE DIFFERENCE IS
  THE DEPTH-ZERO ARM.** Slot 51 (`opret`, `0x2C4EE`, 46 bytes, already in as
  `omega_ccl_return()`) tests `tr_depth` at tank + 69 and at zero falls
  straight to its `rts` having done nothing at all. Slot 0 (`opresum`,
  `0x2C51C`, 30 bytes) tests the same byte, **calls** `0x2C4EE` when it is set
  (`jsr %pc@(0x2c4ee)` at `0x2C526`) and otherwise does `lea %a0@(168),%a0 /
  movel %a0,%a5@(-776)` — `simpc = tr_mem`, the program's first byte, which is
  also the address `batlset()` puts in `tr_pc` at battle start, and therefore
  `pc = 0` here. Both statements render from the single `cmdtab` byte 82, so
  the editor emits slot 51 for a RESUME written inside a `DO` body and slot 0
  for the one that ends the main program. **This is what the opcode byte 0
  appearing MID-PROGRAM in ten of the `moretanks` tanks does**: it is neither
  padding nor an end marker, it sends the tank back to the top and the program
  runs again. `opresum` tests the depth twice — once itself and again inside
  the `opret` it calls — and that is reproduced as the call it is.
* **THE FOUR COMM-LINK STATEMENTS AND BOTH SWITCHES ARE FREE.** `comoff` is
  eighteen bytes and `comon` twenty; `tstb %a0@(15)` is
  `tr_spcl[SI_COMMLINK]` (items at tank + 14, Comm-Link is item 1) and the
  write is to tank + 134, register 64. There is **no** `jsr %pc@(0x2a3c6)` and
  **no** write to tank + 68 in either, on either platform, and the same is true
  of `transmit`'s 340 bytes and of CLEAR and COPY COMMLINK DATA. Without the
  item the register is left exactly as it stood — neither statement clears it.
* **TRANSMIT FETCHES ITS OPERAND BEFORE EVERY GUARD.** `jsr %pc@(0x2a1e8)` at
  `0x2C666` is the first instruction after the `linkw`, ahead of the item test
  (`0x2C66E`), the switch test (`0x2C67A`) and the roster-byte test
  (`0x2C686`). A tank with no Comm-Link, or with it switched off, or on no
  team, therefore still consumes its operand byte — which is the only thing a
  refused TRANSMIT does, and the only thing that keeps the program in step.
  Note what the guards are and are not: the SENDER's item and switch are
  tested and so are the RECIPIENT's, three separate tests in the loop
  (`INVGet(i, 64)`, `INVGet(i, 61)` and `tnkptr[i]->tr_spcl[SI_COMMLINK]`),
  while the recipient's team byte is only compared, never required to be
  non-zero on its own.
* **`tkteams[simcur]` IS TESTED TWICE AND THE TWO ARE MUTUALLY REDUNDANT —
  which is a more exact statement than "the inner one is dead code".** The
  outer guard is at `0x2C686` and the second copy at `0x2C6A8`, inside the
  roster loop where it is loop-invariant and already implied by `TEAMOF(i) ==
  TEAMOF(simcur)`. Take **either** away and nothing changes, because the one
  left refuses the same tanks; only taking **both** away lets a teamless sender
  reach a teamless team-mate. So the rule is the pair, and that is how the
  revert-check spells it; a single removal is unobservable and is named here
  rather than counted. Both are kept because both are in the image.
* **THE ENEMY HEADQUARTERS IS THE ONLY CONDITIONAL FIELD, AND IT AGREES WITH
  THE PREDICATE REVISION'S FINDING.** `tstb %a0@(112) / beqs` at `0x2C82C`
  guards registers 42 and 43; every other field goes out unconditionally,
  including an ENEMY pair of (0, 0) that was never scanned and a code of zero.
  Offset 112 is register 42, the HQ's **column** — the very register slots 65
  and 68 test as `IF ENEMY HQ WAS FOUND`, because the ENEMYHQ triple has no
  found latch. The same register answers both questions, so a sender whose IF
  says NOT FOUND is exactly a sender that transmits no headquarters, and the
  recipient's own standing report survives. `PLACEOF` is also taken off a
  **sign-extended** byte (`moveb / extw / asrw #4` at `0x2C884`), the same
  arithmetic shift the ally predicates use, so a roster byte of 0x80 or more
  sends a negative ally number that `INVSet` then clamps to 0.
* **THE ALLY'S RANGES ARE MEASURED FROM THE RECIPIENT, NOT THE SENDER.**
  `movew %fp@(-4),%sp@-` — the loop variable — is what goes into `tnkdist()` at
  `0x2C89A`, and the ST pushes the same frame slot into `jsr 0x1bfee` at its
  own `0x1b692`. `tnkdist()` reads `INVGet(t, R_TANKX)` and `INVGet(t,
  R_TANKY)` as its origin, so registers 31 and 35 come out as how far the
  RECEIVING tank is from the squares it has just been handed, which is what
  makes the message usable at all. Two recipients at different distances get
  different answers out of one call, and
  `test_transmit_measures_the_distance_from_the_recipient` is built on exactly
  that.

**THE COOLDOWN ROW CLOSED WITH IT.** It was the last row in the subsystem table still
reading "partly implemented". `CY_REPAIR` 60 (`moveq #60 / moveb
%d0,%a0@(68)` at `0x2C4A0`) was the last of `recon/omega/tnkrec.h`'s fourteen
`CY_*` without a reconstructed charger, and the set is now closed by
enumeration rather than by counting statements: `../OMEGA_flat.bin` holds
**twenty-six** references to tank offset 68, three of them inline switch-table
data or other structures in CODE 2 and CODE 4 (`0x2A358`, `0x9278`,
`0x12E60`), three of them a pointer already stepped by a register number and
not `tr_wait` at all (`0x2AB62` and `0x2B008` in `doscan`, `0x2CB18` in
`scnlock`), and the remaining twenty the whole of the game's cooldown traffic —
every one of which is reconstructed. The subsystem row tabulates all twenty.

**Where it was tested.** Eleven tests came with that revision, taking the
suite from 211 to **222**, and **42 distinguishable rules were revert-checked
one at a time** with `build/` removed first (`tests/revertcheck.py` carried
its mutation table at the time). Every one of the 42 is caught by a NAMED test.
Three mutations were first caught by the **compiler** instead and each was
re-spelled: orphaning `execute_resume()` and dropping `transmit`'s `code`
both trip `-Werror`, so the first became a test of the depth arm itself and
the second a pairwise exchange of the code and the place, which is exactly the
mistake the last two `INVSet`s can make and compiles cleanly. **Three
fixtures had to be STRENGTHENED before they caught their mutation rather than
accepting it**, and all three are worth recording because each is a trap this
kind of statement sets: (1) the operand-order fixture put only the SENDER on
the roster, so there was nobody to talk to and removing any of the three
sender guards changed nothing — it now stands a perfectly fit team-mate beside
the sender in every trial and asserts that only the fully qualified sender is
heard; (2) the mailbox fixture put the enemy where both possible `calcdir`
origins agreed, so measuring the enemy heading from the SENDER instead of the
recipient passed — the enemy now sits where the two answers differ, and the
ally heading differs from both; (3) the nine-slot opcode walk is checked after
EVERY pass rather than at the end, because the five REPAIR forwarders differ
only in which register they name and an end-state check cannot separate a
pairwise exchange of two of them.

**Seams left by it, and named.** Two, and both are small. (1) The `.TNK` program
image is the host's `vm->program` and `tr_mem` is its first byte, so slot 0's
restart is `pc = 0`; a host that loaded the code and data area at some other
offset would have to say so, and this directory's `batlset()` already writes
the same zero. (2) A REPAIR whose host has installed no random source answers
`OMEGA_CCL_NO_RANDOM_SOURCE` **after** the kit has been spent, because the
check sits where the original's first `rand()` call is;
`omega_simulation_add_tank()` always installs one, so the path is reachable
only from a hand-built `OmegaCclVm`.

**THREE COMMENT ERRORS IN `recon/omega/` were reported by that revision and
not edited**, all three contradicted by a committed module in the same tree as well as by the
bytes. Two are in `repops.c` and sit in the same sentence.

* **`recon/omega/repops.c` puts the hit-damage table at `0x42f7e`** —

```
 * at 0x42f7e, which are in the order armor, internal, treads, scanner,
```

  — where the same tree defines it at **`0x32f7e`** in three places:
  `operand.c`'s `BYTE hitdmg[][8]`, `operand.h`'s `EXTERN` and `usefuel.c`'s
  header. And `0x42f7e` is past the end of the image: `OMEGA.PRG` is 0x390b3
  bytes including its 28-byte header, so it cannot be an address in it at all.
  A one-nibble slip, 3 for 4.
* **The same sentence gives the table's five rows in the wrong order.** It
  says they "are in the order armor, internal, treads, scanner, weapon". The
  committed `hitreg[]` (`operand.c`, `0x32ef0`) — the table that says which
  register each row IS — is `R_INTDAMAGE, R_ARMORDAMAGE, R_TREADDAMAGE,
  R_WEAPDAMAGE, R_SCANDAMAGE`, and `usefuel.c`'s header says the same thing in
  numbers ("registers 17 25 24 28 4"). The Macintosh settles it outright:
  `hitreg[]` is at `../files/omega_extract_all/other/DATA_0.bin + 0x1064` and
  its five bytes are **17, 25, 24, 28, 4** — internal, armor, treads, weapon,
  scanner. So the first two and the last two are transposed. The sentence's
  ARGUMENT survives, and it is what the sentence is cited for: these are the
  same five systems as the five REPAIR statements, no more and no fewer. Only
  the order it states is not the table's.
* **`recon/omega/rotscn.c` puts `opret`'s only call site at `0x1b1cc`.**
  `repops.c` says `0x1b1ca` for the same instruction, and `0x1b1ca` is right:
  disassembling `OMEGA.PRG` at `0x1b1ba` gives `moveal 0x36eea,%a0 / moveb
  %a0@(69),%d0 / beqs / jsr 0x1b17c`, and that `jsr` begins at `0x1b1ca`.
  `0x1b1cc` is the second word of its extension and not an instruction
  boundary. The two files are describing the same four instructions and only
  one of them can be right.

All three are documentation; the bodies are correct and the tree still builds
the ST binary byte-identically, so nothing built from it is affected.

### The revision before it: the forty predicate IF statements

This added **the forty predicate IF statements**, the largest
single step this opcode table has taken: the count moved from **57 of 108**
to **97 of 108**, and the test count from 190 to **211**. Every one of the forty
is a one-liner over `simthen()` (`0x2B572`) and `branch()` (`0x2B53E`), both
of which were already in, so the work was the forty *predicates* and not
forty control-flow mechanisms. Thirty-two are the running tank's own register
file and live in `omega_ccl_execute_opcode()`; eight need the roster, the
start squares or the keyboard and are reached through the scheduler in
`src/simulation.c`. Every address below was read out of `optab[]` -- not
taken from the ST -- and then disassembled and matched against its
`recon/omega` module before anything was written.

| slot | Macintosh | statement | ST name (module) | layer |
|---|---|---|---|---|
| 14 | `0x2BDDC` | IF TANK TREADS ARE FUNCTIONAL | `trdfunc` (`ifrange.c`) | VM |
| 15 | `0x2B9E4` | IF TANK TREADS ARE NOT FUNCTIONAL | `ntrdfnc` (`ifnot.c`) | VM |
| 16 | `0x2B84A` | IF FUEL IS REMAINING | `fuelrem` (`simthen.c`) | VM |
| 17 | `0x2B8E8` | IF FUEL IS EMPTY | `fuelmt` (`simthen.c`) | VM |
| 18 | `0x2BD68` | IF SHIELD IS UP | `shldup` (`shlddwn.c`) | VM |
| 19 | `0x2BD50` | IF SHIELD IS DOWN | `shlddwn` (`shlddwn.c`) | VM |
| 31 | `0x2BECA` | IF WEAPON IS FUNCTIONAL | `wpnok` (`ifops.c`) | VM |
| 32 | `0x2B9FE` | IF WEAPON IS NOT FUNCTIONAL | `nwpnok` (`ifnot.c`) | VM |
| 39 | `0x2BC38` | IF MOVEMENT IS OBSTRUCTED | `obstrct` (`ifobstr.c`) | VM |
| 40 | `0x2B90A` | IF MOVEMENT IS NOT OBSTRUCTED | `notobst` (`simthen.c`) | VM |
| 41 | `0x2B622` | IF TANK IS ALIGNED WITH SCANNER | `alignsc` (`simthen.c`) | VM |
| 42 | `0x2B868` | IF TANK IS NOT ALIGNED WITH SCANNER | `nalign` (`simthen.c`) | VM |
| 43 | `0x2B80A` | IF TANK IS FACING ENEMY TANK | `facenm` (`simthen.c`) | VM |
| 44 | `0x2B8A8` | IF TANK IS NOT FACING ENEMY TANK | `nfacenm` (`simthen.c`) | VM |
| 47 | `0x2B7EA` | IF TANK IS FACING ENEMY HQ | `facehq` (`simthen.c`) | VM |
| 48 | `0x2B888` | IF TANK IS NOT FACING ENEMY HQ | `nfacehq` (`simthen.c`) | VM |
| 59 | `0x2BD7C` | IF ENEMY TANK WAS FOUND | `enmfnd` (`shlddwn.c`) | VM |
| 60 | `0x2B9CC` | IF ENEMY TANK WAS NOT FOUND | `nenmfnd` (`ifnot.c`) | VM |
| 63 | `0x2BA80` | IF CLOSEST OBJECT WAS FOUND | `objfnd` (`ifobj.c`) | VM |
| 65 | `0x2B772` | IF ENEMY HQ WAS FOUND | `ehqfnd` (`simthen.c`) | VM |
| 68 | `0x2B7AC` | IF ENEMY HQ WAS NOT FOUND | `nehqfnd` (`simthen.c`) | VM |
| 69 | `0x2B82A` | IF TANK FACING \<row\> \<col\> | `facexy` (`simthen.c`) | VM |
| 70 | `0x2BB24` | IF CLOSEST OBJECT WAS NOT FOUND | `nobjfnd` (`ifobj.c`) | VM |
| 71 | `0x2BD90` | IF ENEMY TANK IS WITHIN WEAPON RANGE | `enmnear` (`shlddwn.c`) | VM |
| 72 | `0x2BDB6` | IF ENEMY TANK IS BEYOND WEAPON RANGE | `enmbeyd` (`ifrange.c`) | VM |
| 73 | `0x2BAFE` | IF CLOSEST OBJECT IS WITHIN WEAPON RANGE | `objnear` (`ifobj.c`) | VM |
| 74 | `0x2BB3C` | IF CLOSEST OBJECT IS BEYOND WEAPON RANGE | `objbeyd` (`ifobj.c`) | VM |
| 75 | `0x2B854` | IF REPAIR KIT IS AVAILABLE | `haskit` (`simthen.c`) | VM |
| 76 | `0x2B8F2` | IF REPAIR KIT IS UNAVAILABLE | `nokit` (`simthen.c`) | VM |
| 79 | `0x2B8C8` | IF TANK NOT FACING \<row\> \<col\> | `nfacexy` (`simthen.c`) | VM |
| 93 | `0x2C3B2` | IF LAST KEY PRESSED | `keypres` (`ifkey.c`) | scheduler |
| 94 | `0x2C3C2` | IF LAST KEY PRESSED = \<n\> | `keyeq` (`ifkey.c`) | scheduler |
| 95 | `0x2BA14` | IF CLOSEST OBJECT IS ENEMY HQ | `objehq` (`ifobj.c`) | scheduler |
| 96 | `0x2BA94` | IF CLOSEST OBJECT IS ALLY HQ | `objally` (`ifobj.c`) | scheduler |
| 97 | `0x2BB62` | IF OBSTRUCTION IS ENEMY HQ | `obsenhq` (`ifobj.c`) | scheduler |
| 98 | `0x2BBCE` | IF OBSTRUCTION IS ALLY HQ | `obsally` (`ifobj.c`) | scheduler |
| 100 | `0x2B786` | IF ENEMY HQ IS WITHIN WEAPON RANGE | `ehqnear` (`simthen.c`) | VM |
| 101 | `0x2B7C4` | IF ENEMY HQ IS BEYOND WEAPON RANGE | `ehqbeyd` (`simthen.c`) | VM |
| 102 | `0x2B642` | IF ALLY TANK \<n\> IS ACTIVE | `alyact` (`simthen.c`) | scheduler |
| 103 | `0x2B6DA` | IF ALLY TANK \<n\> IS INACTIVE | `alyinac` (`simthen.c`) | scheduler |

Two private helpers came with them and are in neither `optab[]` nor the jump
table: `facing` (`0x2B58A`) and `nfacing` (`0x2B5D6`), which the heading
revision had already located and used to corroborate `turnxy`'s argument
order. Both are `dirto(reg 23, reg 22, row, col) & 7` -- the ROW first, from
`R_TANKY` 23 and `R_TANKX` 22 -- compared against
register **19** (`R_TANKDIR`), the hull heading -- NOT register 1, the
scanner's, and NOT register 62, the drawn one.

**Seven things came out of it worth putting at the top.**

* **FOUR OF THE FORTY NEVER ANSWER, AND THEY ARE TWO WHOLE PAIRS.** Slots 16
  and 17 (`IF FUEL IS REMAINING` / `IS EMPTY`) and 31 and 32 (`IF WEAPON IS
  FUNCTIONAL` / `IS NOT FUNCTIONAL`) are each a bare `rts` on the Macintosh
  and a bare `rts` in the ST -- no `simthen`, no label step, no register
  read. A program that writes one of these four statements falls straight
  through into the label bytes of its own THEN clause and executes them as
  opcodes. They were already carried here as no-ops (`10 11 1F 20`); what is
  new is that each now has its own named case and
  `test_the_four_defective_slots_never_step_the_label` fails if anyone wires
  one of them to a predicate. They are counted in the 97 because the handler
  is now the original's handler, and the original's handler does nothing.
* **THE FORTY CONTAIN SEVENTEEN POSITIVE/NEGATIVE PAIRS AND ONE OF THEM IS
  NOT A PAIR.** Checked independently and not derived, as the lock
  revision's `scanned`/`notscan` finding demanded: fourteen pairs really are
  complements -- 14/15, 18/19, 39/40, 41/42, 43/44, 47/48, 59/60, 63/70,
  65/68, 75/76 and, per tank, 102/103, plus the three range pairs 71/72,
  73/74 and 100/101. Two pairs are the four dead slots above, which answer
  nothing either way. And **93/94 are not two forms of one question at all**:
  see below.
* **THE THREE RANGE PAIRS ARE COMPLEMENTARY THE NON-OBVIOUS WAY.** A
  distance register is ZERO when nothing is sensed (`tnkdist()` stores zero
  whenever the X member is zero), so WITHIN has to exclude zero explicitly
  and BEYOND has to admit it: `x != 0 && x <= 4` against `x == 0 || x > 4`.
  **Nothing sighted therefore counts as BEYOND WEAPON RANGE.** The constant
  is 4 in all six, the same `OMEGA_CCL_FIRE_RANGE` the firing revision found
  as `dofire()`'s walk cap, and the registers compared are 11, 7 and 44 --
  the ENEMY, OBJ and ENEMYHQ triples' third members -- never the weapon's
  own class or reach. These six statements are precisely what a program is
  supposed to test with instead of relying on a FIRE at a distant square,
  which `dofire()` does not range-check and which lands four along the line.
* **`IF ENEMY HQ WAS FOUND` READS A COORDINATE, NOT A FOUND LATCH.** The OBJ
  triple 5/6/7 has its latch at 8 and the ENEMY triple 9/10/11 has one at 12,
  but the ENEMYHQ triple 42/43/44 has none -- 45 is RANDOMNUM. So slots 65
  and 68 test register **42**, the enemy HQ's COLUMN, against zero. Read off
  the Macintosh as offset 112 = 70 + 42 and matched to `simthen.c`'s own note.
  A headquarters genuinely standing in column 0 would answer NOT FOUND; no
  start square is ever placed there, so the case cannot arise in play, but
  the rule is the register and not the fact.
* **`IF TANK FACING <row>,<col>` FETCHES THE COLUMN FIRST.** Decoded from the
  Macintosh frame and not assumed. Slots 69 and 79 both open `linkw
  %fp,#-2`: the first `opval()` is parked in `%fp@(-2)` and pushed SECOND,
  the second `opval()` is pushed LAST and so is parameter one. `facing`'s
  parameter one is the ROW -- it pushes `%fp@(10)`, then `%fp@(8)`, then
  register 22 and register 23 into `dirto`, giving `dirto(tanky, tankx, row,
  col)`. So operand one is the COLUMN, which is the same order `firexy`,
  `getdist`, `trntoxy` and `rottoxy` use. `simthen.c`'s header says the same
  thing in words ("facexy parks its first operand in a local because the
  p-code stream order is x then y and facing wants the row first") and the
  two agree. `test_if_facing_xy_fetches_the_column_first` pins it with an
  asymmetric target, so a double swap cannot pass.
* **THE TWO KEY STATEMENTS ARE NOT A PAIR AND ONLY ONE OF THEM CONSUMES.**
  Slot 93 hands the bare byte of `simstat.simkey` (A5 `-832`) to `simthen`
  and LEAVES IT SET, so it keeps answering TRUE every pass until something
  else clears it; `batlset()` clearing it at battle start (`clrb
  %a5@(-832)`, `0x2D30E`) is now the only clear this directory has, which is
  why these two are testable end to end for the first time. Slot 94 is the
  **only statement in the whole table that reads a RAW undecoded byte**:
  `*simpc++ & 127`, not `opval()` -- so an operand here is never a variable
  and never a 16-bit value. It folds both sides through `toupper` (entry 383,
  `0x1586C`, which is `islower(c) ? c - 32 : c` over a SIGNED low-byte test
  of 97..122) and **clears `simkey` only on a match**. Key codes are left as
  numbers throughout, per this project's naming rule.
* **`IF ALLY TANK <n> IS ACTIVE` SHIPS THREE DEFECTS AT ONCE, AND ALL THREE
  ARE REPRODUCED.** (1) Its guard, `if (n || n < 8 || team)`, is **vacuous**
  -- the author plainly meant `&&`, and as written every operand passes,
  including 0 and including 200. (2) The `branch()` is **inside the roster
  loop with no break**, so two matching allies branch TWICE: the second call
  reads a label at the FIRST branch's target and jumps wherever those two
  bytes point. (3) `simpc += 2` after the loop is **unconditional**, so a
  taken branch overshoots its target by two. Two more, smaller: there is no
  `i != simcur`, so **the asking tank matches itself**, and the roster byte
  is sign-extended before `asrw #4`, so a place of 8..15 can never equal any
  operand. Named tests fail if any of the five is "corrected".

**Where it was tested.** Twenty-one tests came with that revision, taking the
suite from 190 to **211**, and **83 distinguishable rules were revert-checked
one at a time** (`tests/revertcheck.py`, whose mutation table is this
revision's). Every one of the 83 is caught by a NAMED test. Six mutations
were first caught by the compiler instead -- a self-comparison, four unused
functions and an unused parameter -- and each was re-spelled until a test
caught it, five of them as pairwise exchanges of two `optab` cases, which is
exactly the mistake a slot number can make and compiles cleanly. The
forty-slot opcode walk that proves every byte is wired to SOMETHING cannot
tell a handler from its twin, because its labels all point at the next byte;
`test_the_eight_simulation_slots_answer_by_opcode_byte` was added for that
and is what catches the four scheduler-layer exchanges.

**Two rules are INERT and are named as such rather than claimed as
behaviour.** `simkey` is sign-extended by both readers (`moveb` / `extw`),
and `toupper`'s `islower` test is a SIGNED low-byte compare -- but the
operand slot 94 compares against has been masked to 0..127, and a byte of
0x80 or more is outside 97..122 and outside 0..127 however it is widened. So
no key's answer turns on either sign. What IS observable, and is tested, is
the consequence: **a key byte of 0x80 or more answers TRUE to slot 93 for
ever and can never equal any slot 94.** Both signs are kept because they are
what the image does.

**Seams left, and named.** Four. (1) `omega_simulation_set_key()` is the only
way a key reaches `simkey` here; the original's own writer is `setkey`
(`0x2D502`), which belongs to the input layer and is deliberately not
reconstructed, so slot 93 and 94's INPUT is a host entry point while their
SEMANTICS are the original's. (2) The four headquarters forms index
`start_y[]`/`start_x[]` with `2 - TEAMOF` or `TEAMOF - 1`, and the original
reads off the end of those two-element arrays for a roster byte whose team
nibble is neither 1 nor 2; this reconstruction clamps such an index to 0 and
says so at the call, because reading off the end of a host array is not a
reproducible bug. (3) The ally pair's second `branch()` reads two bytes at
the first branch's target, which on a short host program runs off the end;
the overrun is reported rather than read, and the test uses a program long
enough to exercise the real path. (4) The ally guard's "has no team" half
reads the RAW `tkteams[]` byte, the same limit `launscn` and `doscan`
already record.

**ONE COMMENT ERROR IN `recon/omega/` is reported and not edited.**
**`recon/omega/ifrange.c`'s header describes slot 71 with the wrong
relation** --

```
 * The complement of this function sits immediately above it at 0x1a7aa
 * (slot 71, IS WITHIN WEAPON RANGE) and is the same two reads of register
 * 11 against the same 4, assembled as `!(x == 0 || x <= 4)' -- sle where
 * this one has sgt and a closing sne.
```

-- but `!(x == 0 || x <= 4)` is `x != 0 && x > 4`, which is **IS BEYOND**,
the opposite of the statement the same sentence names. Three independent
proofs. The committed `recon/omega/shlddwn.c`, which OWNS `0x1a7aa`, writes
the function as `curtnk->tr_reg[R_ENEMYDIST] && curtnk->tr_reg[R_ENEMYDIST]
<= 4`; the generated assembly from the original compiler is `move.b 11(R8) /
beq L10000 / ... / cmp #4 / sle / tst.b / L10000: sne / and #1` for `enmnear`
against `... / seq / tst.b / bne L10000 / ... / cmp #4 / sgt / tst.b /
L10000: and #1` for `enmbeyd`, so the closing `sne` the sentence points at
comes from `-@notcc` re-materialising an `&&` in value context and not from a
`!`; and the Macintosh at `0x2BD90` branches to TRUE on `bles` after `tstb`
on the same register, which is WITHIN. The correct De Morgan of the committed
body is `!(x == 0 || x > 4)`. One character, and it inverts the statement.
The body is right and only the header line is wrong, so nothing built from
this tree is affected, and the structural half of the sentence (`sle` against
`sgt`, and the closing `sne`) is accurate.

**And one documentation gap, also left alone.** `recon/omega/ifkey.c` is the
only module among the ten that hold these statements -- `simthen.c`,
`branch.c`, `ifnot.c`, `ifobj.c`, `ifobstr.c`, `ifrange.c`, `ifscan.c`,
`ifops.c`, `shlddwn.c`, `ifkey.c` -- with **no header comment block at all**:
six `#include`s and two functions. It is not an error, and the file builds
byte-identically, but it is the file `shlddwn.c` cites as the source of
`simthen`'s and `curtnk`'s spellings, so the two statements with the most
surprising semantics in this batch are the two with no commentary behind
them. Slots 93 and 94 are documented here instead.

### Two revisions back: what sets a battle up

It added **what sets a battle up and what happens between
battles**: `batlset()`, the random placer `fldrnd()`, `savesim()`'s in-memory
half, `simval()`, `rstbatl()`'s simulation half, and the series that runs
`batlcur` up to `batltot`. It added **no opcode** — the count stayed at **57 of
108** — and took the test count from 171 to **190**. Every address below was
disassembled from `../OMEGA_flat.bin` and matched against its `recon/omega`
module before anything was written.

| routine | Macintosh | ST module | how the address was resolved |
|---|---|---|---|
| `batlset` | **`0x2D0BA`**..`0x2D33A` | `batlset.c` | the only `jsr %pc@(0x2d0ba)` in the image is at `0x27A02`, inside `rstbatl`; 640 bytes, one `linkw %fp,#-4` frame |
| `fldrnd` | **`0x6074`**..`0x6188` | `fldrnd.c` | `jsr %a5@(882)` from `batlset` at `0x2D19E` → entry 106 → `FUN_seg2_106` in `../omega_symbols.txt`; CODE 2 |
| `savesim` | **`0x80C8`** | `savesim.c` | byte search for `3f3c 0069` (push `#105`) beside `486d f827` (`pea tkranks`); entry 129, CODE 2 |
| `wrtsim` | **`0x80A4`** | `wrtsim.c` | the `pea %a5@(1042)` `savesim` hands `fileact` is jump-table entry 126; CODE 2 |
| `rstbatl` | **`0x27902`**..`0x27A38` | `rstbatl.c` | the function holding both `jsr %pc@(0x2d0ba)` and `jsr %pc@(0x2d67a)`; `linkw %fp,#-202` for the file-name buffer |
| `simval` | `0x2D67A` | `simval.c` | already committed; follows `endbatl`'s `rts` at `0x2D678` |
| `memset` | **`0x14C8E`** | `mem.c` | `jsr %a5@(3146)` → entry 389, from `batlset` at `0x2D120` and `savesim` at `0x813A` |
| `posclr` | `0x2D094` | `clrdest.c`'s module | `batlset`'s companion; writes `127` into the 15 bytes at A5 `-830` |

**A CORRECTION TO THIS LEDGER'S OWN ADDRESS.** `batlset` was carried here as
`0x2D1B2`. That is an **interior** address — the `moveb %a0@(13),%d0` behind
`moveal %a5@(-780),%a0` that loads the SCANNER part, which is where the
scanning revision read the angle and range from. The function head is
`0x2D0BA`, 248 bytes earlier. (`tr_part[]` begins at tank + 9 on the
Macintosh, so `+13` is `PART_SCANNER`, `+10` the fuel cells the load at
`0x2D20E` reads and `+11` the drive the clock fill at `0x2D232` reads: three
different parts, three different offsets, settled by disassembly.)

**Six things came out of it worth putting at the top.**

* **`R_WINS` SURVIVES THE REGISTER WIPE, AND THAT IS THE WHOLE REASON A SERIES
  HAS A SCORE.** `batlset` reads register 40 into `%fp@(-2)`
  (`movew #40,%sp@- / jsr %a5@(1082)` at `0x2D110`), calls
  `memset(tr_reg, 98, 0)` over the WHOLE register file (`0x2D120`), and writes
  it straight back (`0x2D132`). Everything else a tank learned in the last
  battle — every user variable, every system register, the scanner, the fuel,
  the destination — is gone. `make run` now plays a three-battle run and tank
  0 comes out with `wins=3` across three wipes.
* **WHO READS `R_WINS`: TWO SCREENS, NOT ONE — this ledger said one.** Scanning
  the image for `movew #40,%sp@-` gives 35 hits; classifying each leaves five
  that touch the register file. The readers are `promo.c`'s promotion board
  (`INVGet(0, 40)`, about `0x22CFE`) **and `statdrw()`'s battle panel**
  (`INVGet(curtank, 40)` at `0x2757C`, inside `statdrw` `0x273D4`, compared
  against `lastval[]` at A5 `-1846` so the panel only repaints a changed
  figure). Both are rendering and both stay seams — but the scoring exists for
  them, which is why they are named here. There are **three writers**:
  `ldtnk.c`'s `tr_reg[R_WINS] = 0` when a tank is loaded, `setbatl`'s
  roster-wide `INVSet(i, 40, 0)` loop at `0x27110` (right after its own
  `jsr %pc@(0x27902)`), and `endbatl`'s award (`0x2D5C6` / `0x2D5D8`).
  `batlset` is not among them: it PRESERVES.
* **ORIGIN'S `memset` IS `(pointer, length, value)`, now read off the routine
  itself and off two call sites.** `0x14C8E` takes `moveal %fp@(8),%a0` as the
  pointer, `movew %fp@(12),%d1` as the LENGTH and `moveb %fp@(15),%d0` as the
  VALUE — argument 2 is the count and argument 3 the fill, the reverse of C.
  `batlset` pushes `#0 / #98 / pea tr_reg` (98 is `NREG`) and `savesim` pushes
  `#0 / #105 / pea tkranks` (105 is 15 x 7). This was a standing guardrail
  with no reconstructed caller; it now has two.
* **A FAILED PLACEMENT ABORTS SETUP MID-ROSTER, and that is reproduced rather
  than tidied.** `batlset` answers FALSE the moment `fldrnd` fails
  (`tstb %d0 / bne` at `0x2D1A4` falling to the function's `moveq #0` exit),
  so the tanks already placed stay placed, on the field, with their registers
  wiped, and every tank after the failure keeps whatever the last battle left
  in it. `test_a_failed_placement_aborts_setup_mid_roster` fails if someone
  makes it all-or-nothing.
* **`fldrnd` SETS THE OCCUPANCY BIT BY HAND, AND ITS NEGATIVE ARGUMENT IS A
  DIFFERENT FUNCTION.** `*(col + fldmap[row]) |= 0x80` (`0x6160`) and not
  through `fldocc()` — `fldocc` (`0x6BDE`, entry 101) is reached from
  `batlset`'s *saved-square* arm (`0x2D192`) and nowhere else, which is the
  division `recon/omega/fldocc.c` records. With `n < 0` (`0x6118`) the routine
  writes a TEAM'S START SQUARE instead, at `strty[-1 - n]`/`strtx[-1 - n]`, so
  `fldrnd(-1)` is team one's and `fldrnd(-2)` team two's — and that arm sets
  **no occupancy bit**, because a headquarters is not a tank. Both loops hand
  `fldok()` a literal `-1` as the tank to ignore, which is what enables the
  `nostart[]` list; the fixture refuses its candidates with `nostart[]`
  terrain rather than `noenter[]` so that asking with `n` instead would pass.
* **THE SCANNER'S ANGLE AND RANGE ARE DERIVED, AND THE TWO READINGS AGREE.**
  Part 10 gives angle 4 (`cmpiw #10 / bne` at `0x2D1B8`), otherwise
  `(n - 1) % 3 + 1`; range is 20 below part 4, 35 below part 7, else 50
  (`0x2D1E4`). The scanning revision derived exactly this from the same
  routine from the other end, so the two readings corroborate rather than
  conflict.

Of the **81 distinguishable new rules**, **80 were revert-checked one at a
time with `build/` removed first** and each was caught by a NAMED TEST rather
than by the compiler; `tests/revertcheck.py` carries the table. Two fixtures
had to be STRENGTHENED before they caught their mutation rather than accepted:
`fldrnd`'s forced candidates were all on the diagonal, so exchanging its two
axes passed — `alternating_roll` now answers a different number for the row
and the column — and the dart limit was never exercised, so `rand(63)` passed
— the fixture now takes three hundred candidates off the real generator and
checks both axes stay in 1..62. **One rule is INERT BY CONSTRUCTION and is
named rather than counted**: `rstbatl`'s `simval(3)` (`0x27A22`) clears
`delrow` and `delcol`, and `batlset`'s own tail has cleared the very same two
words three instructions earlier (`0x2D32A`, `0x2D32E`), so no reachable state
separates the two spellings. `simidle`'s `simval(3)` (`0x26D72`) is a
different call on an arm that never reaches `rstbatl`, and that one IS pinned.
**One thing that looks like a rule is not one**: `savesim`'s second `if` is
not an `else`, and the Macintosh has the same non-`else` shape (`0x80FE`
re-loads `tkteams[i]` with its own `lea`/`addaw`/`cmpib #2` after the branch
that may just have written the place nibble) — but with `TM_PLACE` 4 a place
can never make the byte read as `TEAM_2`, so `if` and `else if` are
observationally identical and no test can separate them. It is recorded
because a different `TM_PLACE` would make it a bug.

**TWO NAMED SEAMS ARE CLOSED by the raw roster byte.** `doscan`'s
`!simcpu.tkteams[simcur]` (`0x2ADB4`) and `launscn`'s `tkteams[i] == 0`
(`0x2BFA2`) both test the RAW byte, whose high nibble is a place; earlier
revisions wrote them against the team nibble and said so as a limit of
evidence, because nothing reconstructed could write a place. `savesim()`
writes one, so `OmegaSimulation::tkteams[]` now carries the byte and
`test_a_place_without_a_team_is_still_a_team_to_the_raw_byte` drives a byte
whose two nibbles disagree through all three readers.

**What was decided about the `.SIM` FILE, and why.** The 272-byte record is
DOCUMENTED field by field in `include/omega_simulation.h`, read out of
`wrtsim` (`0x80A4`) — one `Fwrite` of the whole `struct simcpu`, the same
object `loadsim` reads back. `savesim`'s IN-MEMORY half is implemented in
full: the two independent place counters, the `memset(tkranks, 105, 0)` and
`numbatl = 0`. The WRITE itself is a sink, for a stated reason rather than for
convenience: two of the record's ten fields, `tanknam[15][9]` and
`fldname[9]`, are file-name and roster-screen state this directory
deliberately does not hold, so emitting 272 bytes would mean inventing them.
A host that holds those fields can write the record from the documentation
without changing a rule.

**THAT REVISION'S COMMENT ERROR IN `recon/omega/` is reported and not
edited**, and it is the same mistake this ledger already records on its own
side.
**`recon/omega/batlset.c`'s header calls register 3 "drive type"** --

```
 *	 3	drive type, 4 for part 10 and (n - 1) % 3 + 1 otherwise
 *	 2	20/35/50 by the same part, in three bands
```

-- but the part both lines derive from is `tr_part[PART_SCANNER]`, which the
module's own body spells out (`n = curtnk->tr_part[PART_SCANNER]`, with
`PART_SCANNER` 4 and `PART_DRIVE` 2 in `tnkrec.h`), and the register it writes
is `R_SCANANGLE`. The drive is a *different* part read two lines later, for a
different purpose: `tkclock[i] = cpuspd[curtnk->tr_part[PART_DRIVE]]`. The
Macintosh settles it instruction by instruction: `tr_part[]` begins at tank
+ 9, and `batlset` loads `%a0@(13)` for the angle and range (`0x2D1B2`),
`%a0@(10)` for the fuel (`0x2D20E`) and `%a1@(11)` for the clock (`0x2D232`)
-- scanner, fuel cells and drive, three offsets apart. The body is right and
only the header line is wrong, so nothing built from this tree is affected;
the second line's "by the same part" is also right, which is what makes the
first line's name the error rather than a disagreement.

### Three revisions back: the heading statements

It finished **the heading statements — all THIRTEEN of them —
closed the `R_DRAWDIR` gap, installed the turn sink that was stopping every one
of them inside a battle, and settled `tnkfire`**. Five statements were new;
the other eight were in and could not run. **The
opcode count moved from 52 of 108 to 57**, and the test count from 164 to
171.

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
decide whether to print "Bad Shot". ~~**Also left as seams, unchanged:** the
map's two placement fillers and everything between battles.~~ Those are **this
revision's**, and are described at the top of this file.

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
  the same reason, and as of the series revision it HAS two callers here:
  `batlset`'s register wipe (`0x2D120`) and `savesim`'s `tkranks[]` wipe
  (`0x813A`), both reading `memset` `0x14C8E` entry 389, whose frame was
  disassembled to settle the order.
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
  names, which read backwards.** `batlset` (the function head is `0x2D0BA`;
  this derivation is at `0x2D1B2`) derives both from the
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
| Control flow | verified, implemented, tested | `0x2B572`, `0x2B53E`, `0x2B530`, `0x2C4EE` = `simthen`, `branch`, `opdo`, `opret`. `0x2C51C` is the second `RESUME` (opcode `0x00`, optab slot 0, jump-table entry 505), which pops the stack when there is a frame on it and otherwise points the pc at `tr_mem` and so restarts the program; **in as of the last-nine revision**, as `execute_resume()`, and it is a DIFFERENT routine from slot 51's — it calls `0x2C4EE` rather than duplicating it. |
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
| Cooldowns | **verified, implemented, tested — COMPLETE** | **All FOURTEEN of `recon/omega/tnkrec.h`'s `CY_*` now have a reconstructed charger, and the row no longer hedges.** `CY_REPAIR` 60 was the last one out and came in with this revision (`moveq #60 / moveb %d0,%a0@(68)` at `0x2C4A0`, inside `repair()` `0x2C41C`). The audit now proves the set is closed rather than counted: `../OMEGA_flat.bin` holds **twenty-six** references to tank offset 68, of which three are inline switch-table data or belong to other structures in CODE 2 and CODE 4 (`0x2A358`, `0x9278`, `0x12E60`) and three more are a pointer already stepped by a register number and are not `tr_wait` at all (`0x2AB62` and `0x2B008` in `doscan`, `0x2CB18` in `scnlock`). The remaining twenty are the whole of the game's cooldown traffic and every one is in: `0x2AA64`/`0x2AAB8` `CY_ROTATE` 16, `0x2AB22` `CY_DETECT` 4, `0x2AB36` `CY_SCAN` 8, `0x2B0B8`/`0x2B0C8`/`0x2B0DA` `CY_SHELL` 50 / `CY_BEAM` 30 / `CY_GAUSS` 40, `0x2BF40` `CY_JAM` 8, `0x2C0A6` `CY_REMOTE` 15, `0x2C27E` and `0x2C9AA` `CY_LOCK` 5, `0x2C2A2` `CY_LOWER` 5, `0x2C2B2` `CY_MOVE` 40, `0x2C3AC` `CY_RAISE` 10, `0x2C4A2` `CY_REPAIR` 60, `0x2CCBE` the mover's per-step recharge `CY_MOVE + mvcost[tr_part[0]] + cpuadj[tr_part[2]]` over `setdest`'s flat 40 (tables at A5 `-92` and A5 `-81`), `0x2D0F8` `batlset`'s clear, and the scheduler's own three — `cmpib #10` at `0x2D38A` (the `CY_FASTPASS` 10 threshold, a comparison and not a charge), `tstb` at `0x2D398` and `subqb #1` at `0x2D3A2`. Two things worth keeping in the row because they are the surprises: a REPAIR on an **undamaged** part charges NOTHING (the cooldown is inside the damage test and the kit decrement is outside it), and the four cheapest statements that do anything at all — both SWITCH COMMLINK forms, CLEAR and COPY COMMLINK DATA, and TRANSMIT — charge nothing and spend no fuel either. The full statement-by-statement table is in `../OMEGA_Bytecode_Reference.md`. |
| Scheduler | implemented, fixed | `0x2D33E` = `simexec.c`. Two earlier divergences, both corrected: the alternate-pass test needs *both* special item 8 and a cooldown of ten or less (`cmpib #10` at `0x2D38A`), and the pass flag flips at the end of every pass, not only a productive one (`0x2D4E8`). The opcodes charge the cooldown the scheduler counts down, a raised shield spends a charge on every pass the tank acts (`0x2D466`) and the movement/scanning block is inside `if (FUELLEVEL)` (`0x2D474`). The stall counter is bumped at the top of every pass (`0x2D34A`) and the death sweep runs at the end of a productive one (`0x2D4E4`). The scanning half (`0x2D480`..`0x2D4CA`) came in with the scanning revision, and with slots 66 and 67 in, **every one of the 108 opcodes a pass can dispatch is reconstructed**: the only thing a pass still lacks against `simexec.c` is the `trace`/`shwcode` argument and the `Error()` report. |
| Deaths | **verified, implemented, tested** | `0x2C9B0` = `simkill.c` `simkill`, disassembled line by line (the audit tabulates it). Walk the roster; a tank whose `R_ISDEAD` is **positive** — the signed `tstb/bles` at `0x2C9CE`, so `DEAD_HIT` only — gets `DEAD_GONE` written **straight into the register** (`0x2C9D8`; `INVSet`'s 0..100 clamp would make it 0), is blown up through `explode()` with the crater flag, and is booked out through the same three lines `usefuel()` uses — but only `if (R_FUELLEVEL)` (`0x2C9F0`), so a tank that had already run dry is not booked out twice. |
| What a wreck leaves | **verified, implemented, tested** | `0x5F34` = `explode.c` `explode`, **CODE 2**, jump-table entry 82 (`jsr %a5@(690)` at `0x2C9DE`). The square comes out of registers 23 and 22 through `INVGet`; with the crater flag it becomes `TR_BLAST` 81 unless its terrain **class** is `TT_WATER` (`0x5F88`), and either way the write goes through `fldset()` (`0x5FC0`). That is what frees the square: `fldset()` rewrites the whole cell byte and then asks `tnkat()` whether to put `FM_TANK` back, and `simkill()` has already written `DEAD_GONE`. The five-frame animation from `0x5FC6` on — `fldvis`, `fldxy`, `Tdraw`, `delay`, `shwtank` — is rendering and is a seam. |
| `R_ISDEAD` | **verified, implemented, tested** | One register, two readers that disagree on purpose, and both are now in as they are. The scheduler (`0x2D36C`, `tstb/bne`) skips any **non-zero** value, so a `DEAD_HIT` tank stops running immediately; `tnkat()` (`0x545C`) and `tnkhere()` (`0x2A976`) skip only a **negative** one, so the same tank still blocks its square and still takes hits until the sweep. `OmegaSimTank::dead` is **gone**: there is no host death flag any more. `DEAD_HIT` is written by `tnkhurt()` and by the SELF DESTRUCT opcode (`recon/omega/scnfor.c` `selfdst`, optab slot 4, Macintosh `0x2C622`, **in as of the lock revision**); `DEAD_GONE` only by `simkill()`. All three writers are now reconstructed, and the register is closed. |
| Stall counter | **verified, implemented, tested** | `simstat.stalltm`, A5 `-846`, which is simstat + 0 and so located the whole 48-byte record (`tmlive[0]` `-844`, `numlive` `-838`, `simkey` `-832`, `simflip` `-831`). `batlset` clears it at `0x2D326`, `simexec` bumps it once a pass at `0x2D34A` — at the top of the `while` body, so it counts passes and not tanks — and `tnkmove` clears it at `0x2CC88`, which is *after* the two `usefuel()` calls and *before* the cell is read, so a step a wall turns back still counts as something happening. `dofire` clears it too, at `0x2B08A`, and that is in as of the firing revision -- but only on a shot that is not refused, because the clear sits *after* the four refusals. |
| End of battle | **verified, implemented, tested** | `0x2D540` = `simctl.c` `simover`, a leaf with no frame reading five words of simstat: `numlive <= 1`, `stalltm >= 5120`, and with `tmlive[TEAM_NONE]` empty either team wiped out, the three words read separately at `0x2D550`/`0x2D556`/`0x2D55C`. The **battle driver** that calls it is in as of this revision — see the two rows below; `setkey` (`0x2D502`) and `picktnk` (`0x2D510`), `simctl.c`'s other two, are UI. |
| Scoring a battle | **verified, implemented, tested** | `0x2D56A`..`0x2D678` = `endbatl.c` `endbatl`, 272 bytes and one `linkw %fp,#-4` frame, disassembled line by line (the audit tabulates it). Two passes and a counter. **The win**: unless the battle was a stalemate — `cmpiw #5120,%a5@(-846) / bgew` at `0x2D56E`, the same word and the same literal `simover()` tests at `0x2D548` — every tank that is still standing (`R_ISDEAD` clear, the **non-zero** test at `0x2D58E`, so `DEAD_HIT` counts as dead here), still has fuel (`0x2D5A0`) and whose side still has a tank alive (`simstat.tmlive[TEAMOF(i)]`, `0x2D5C2`) collects one `R_WINS`, register **40**, read and written **through** `INVGet`/`INVSet` — so the 0..100 clamp applies to a victory count. **The place**: `memchr(killist, numtank - numlive, i)` (`0x2D608`) says where the tank is in the roll of the dead; not in it means it survived and finished **first**, place 0 (`0x2D62C`), otherwise the tank that died j-th finished `min(6, numtank - j - 1)` (`0x2D640`), so the **first to die comes last** and everybody past seventh shares the seventh column. `simcpu.tkranks[i][n]++` (`0x2D660`, stride 7 from `mulsw #7`), then `simcpu.numbatl++` (`0x2D672`). It **resets nothing** — `stalltm`, `numlive`, `tmlive[]` and `killist[]` are left as the battle left them, because `rstbatl()` is what clears them and `rstbatl()` is a seam. Out of scope and named as seams: `savesim()` and the `.SIM` file, the between-battle screens, all rendering. |
| The battle driver | **verified, implemented, tested** | `0x26D36`..`0x26E14` = `simchar.c` `simidle`, ending where committed `rdscan` (`0x26E16`) begins. Only the scoring half is reconstructed and it is four instructions' worth: `simexec()` (`0x26D4C`), `simover()` (`0x26D52`), and only on yes `endbatl()` (`0x26D5C`) and `batlcur = batlcur < 99 ? batlcur + 1 : 0` (`0x26D60`, A5 `-1824`). **It is `endbatl()`'s only caller in either image** — the single `jsr %pc@(0x2d56a)` in `OMEGA_flat.bin`. The order is what makes it work: a tank killed during the pass is booked out by `simkill()` at the END of that pass, which is why `simover()` answers yes on the very call that killed it. Seams: `simval(3)` (`0x2D67A`), `statdrw()` (`0x273D4`), the `.SIM` write through `wrtsim`, `rstbatl()`/`drwdisp()` for the next battle, the `SCR_PROMO` / "Simulation Completed" ending at `batltot` (A5 `-1826`), `mapblnk()`, and the `simrun` gate (A5 `-1818`) around all of it, which is the host's loop here. |
| Origin's `memchr` | **verified, implemented, tested** | `0x15036`, jump-table entry 369 (`jsr %a5@(2986)` at `0x2D612`). **NOT the C standard's.** `(pointer, LENGTH, value)` — `moveal %fp@(8),%a4`, `movew %fp@(12),%d6`, `moveb %fp@(15),%d7` — and the answer is an **index**, `movew %d5,%d0`, or the length itself when the value is absent. `n <= 0` answers 0 without reading the pointer (the signed `cmpw %d6,%d5 / bges` at `0x15050` is made before the first load), which is what a battle nobody died in hands it. One rule of it is inert here and said so in the code: the value is truncated to a byte, and the only caller passes a tank number. `memset` in the same module is `(p, n, c)`; it had no caller here until the series revision, which added `batlset`'s register wipe (`0x2D120`) and `savesim`'s `tkranks[]` wipe (`0x813A`). |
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
| The Comm-Link, all four statements | **verified, implemented, tested**, one original bug reproduced | `recon/omega/fireops.c` `comclr` (`0x2B236`, slot 88) and `comcpy` (`0x2B266`, slot 62), joined by `comlink.c`'s `comoff` (`0x2C638`, slot 61) and `comon` (`0x2C64C`, slot 87) in the last-nine revision, which writes register 64 and is what the mailbox's delivery is gated on. Both refuse outright without the Comm-Link item (`tstb %a0@(15)`, `tr_spcl[1]`) and neither charges a cycle. COPY moves registers 29..36 into 48..55 (`moveb %a1@(99),%a0@(118)` with both pointers stepped by `i`, `cmpiw #8` at `0x2B294`), then 39 into 56 and 47 into 46. **CLEAR runs over ten consecutive registers from 29** (`cmpiw #10` at `0x2B25A`), so it also wipes `KITSLEFT` (37) and `REMOTESLEFT` (38) and never reaches the code or the number — the shipped game's bug, reproduced and pinned. |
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
| Host entry point | implemented, tested | `src/main.c` loads a real `.TNK`, a real `.FL` and the real `SCANTBL.DAT`, calls **`omega_batlset()`** to set the battle up, and drives **the battle driver** through a whole RUN: `omega_simidle_series()` until the run is over, printing the scoreboard — `batlcur` of `batltot`, `numbatl`, tank 0's `R_WINS` and its seven `tkranks[]` columns. With one tank on the roster `simover()` is true on each battle's first pass (`numlive <= 1`), so `make run` plays three one-tank battles and tank 0 ends with `wins=3` across three register wipes, which is what the original would do with the same roster. **It no longer places its own tanks**: the block that wrote the four position registers and called `omega_fldocc()` itself is gone, because `batlset()` is in. An integration harness, not the Toolbox entry point. |
| Scoring fixtures | implemented, tested | 7 tests came with this revision, which took the suite from 127 to **134**. `memchr`'s five differences from the standard function, including that it answers the LENGTH when the value is absent and that `n <= 0` reads nothing; the three win guards isolated one from another, with a `DEAD_GONE` tank, a tank that merely ran dry and a tank whose whole side is gone; the stalemate boundary on both sides of `STALL_MAX`, with the ranking pass shown to run inside a draw; a four-tank roster whose kill roll is `2, 0, 3`, so that the survivor finishes first, the first to die finishes last, and every tank's whole row is checked to be exactly one cell; a ten-tank roster that died in order, where the first FOUR to die all land in the seventh column; `R_WINS` read and written by **raw index 40** and `INVSet`'s clamp holding a tank at 100 victories; `numbatl` counted and then wrapped as the original's BYTE does; and the driver itself — two tanks alive scoring nothing, a tank killed during the pass making `simover()` true on that same call, and `batlcur` stepping and wrapping at 99. |
| `fireops.c` statement fixtures | implemented, tested | 12 tests came with this revision, which took the suite from 134 to **146**: `getdist`'s operand order checked from two tank positions so that the double swap cannot pass, and its unclamped byte store shown with a distance of 120; GET RANDOM driven 500 times through the real generator to show the ceiling of 99 is reached and never passed, and GET RANDOM TO 0 and TO 1 shown to answer 1 with no generator consulted at all; both GET RANDOM forms run inside a battle pass, which they could not do before; each ALIGN form shown to move the *other* mover's register and to be gated by that mover's own part and damage register; the `oprot` asymmetry checked in all four directions (wrecked scanner and no scanner part do not stop a turret turn, a wrecked weapon and no weapon part do, and the hull mover is the mirror image); `comcpy`'s eight-plus-two shown against register 57, which a ten-long loop would reach; `comclr`'s ten-register run shown to wipe the repair kits and the remote scanners and to leave the ally code and number standing; BEEP heard only by the followed tank and silent for the others, with the follow moved to prove it both ways; BREAK inert for an unwatched tank and on both the simulation and evaluation screens, and on the test screen setting both flags and ticking the right menu line; and both statements run through the scheduler so the two optab slots themselves are exercised. |
| Heading statement fixtures | implemented, tested | 7 tests came with this revision, which took the suite from 164 to **171**. `dirto()`'s nine answers each checked by RAW NUMBER, including the 8 for due north and the -1 for the same square that no heading can be, plus two probes one square off the axis to show that only signs are compared, and `calcdir()` asked the same two questions to show the two really do differ; the fold checked on both movers, so that north comes out right and a tank ordered to its own square comes out NORTH-WEST; the operand order of slots 8 and 56 run from TWO tank squares against one asymmetric target, the first catching an operand swap, the second a register swap and both the double swap that has hidden this bug class here before, with the program counter checked so that exactly two operands are consumed; the three stored-pair forms driven against MIRRORED squares written by raw register index, so that reading the other triple or reading a pair backwards lands somewhere else in every case, with slot 57 shown to be gated on the WEAPON where slots 11 and 12 are gated on the TREADS -- which is what proves it is `oprot`'s and not `opturn`'s; `R_DRAWDIR` shown to be written by both movers and by both ALIGN forms, NOT written when the guard refuses the turn, and written anyway when the host sink vetoes -- on both movers, which the first draft of the fixture did not do; all thirteen slots driven as opcode bytes through `omega_simulation_step()`, which is what fails if either turn sink is taken out of `omega_simulation_add_tank()` again; and a FIRE sent due SOUTH while the drawn heading is EAST, pinning `tnkfire`'s seam as correct rather than outstanding. |
| Lock statement fixtures | implemented, tested | 18 tests came with this revision, which took the suite from 146 to **164**. LOCK's fuel charge shown to come before every one of its three gates and UNLOCK's shown not to exist, with both charging the same five cycles; the WEAPON gate checked in all four directions, including the tank with no scanner part that locks and then denies it; the mode switch driven over both named cases and seven others, with both type registers full, so neither case can be the other and the default is shown to cost the fuel and nothing else; the requalification checked in both arms for a tank and for terrain, the `FT_WHO` mask checked at 15, and an empty slot shown to leave a standing lock alone in both arms; the four scanner-state IF forms over four states, including the wrecked scanner that reads as UNLOCKED while register 59 still holds the lock and the 99-against-100 boundary; the two remote IF forms shown to read register 38 and nothing else, the Launcher item included; SELF DESTRUCT shown to write 1, to cost nothing and to refuse twice, and then driven through a real pass so that the statement runs, the pc advances, the sweep at the END of that pass craters the square and books the tank out, and the next pass passes it over; the Listener gate shown to make both answers FALSE and then to let the two disagree properly; the search shown to accept every lock mode that names us, a tank locked on itself included, and to ignore the subject's own scanner; JAM's fuel shown to go ahead of the Jammer test and its clear shown over a five-tank roster with two modes, a lock on somebody else and a terrain lock; LAUNCH's fuel and remote shown to go before anything and only with both items; its measurement pinned with four enemies east, south, north and west so that the ST's incumbent bug, either missing `abs()`, `min()` for `max()` and either half of the accept test all change the answer; its three refusals with the launcher placed LAST so that `i != simcur` can bite; the winner at range 0 reported as type 0; `SK_ENEMY` set whether or not anybody was found, with a LOCK run straight afterwards to show the join; delrow/delcol written row-first and only for the followed tank; and all thirteen slots driven as opcode bytes, nine through `omega_ccl_execute_opcode()` and four through the scheduler. |
| Battle setup | **verified, implemented, tested** | `0x2D0BA`..`0x2D33A` = `batlset.c` `batlset`, 640 bytes and one `linkw %fp,#-4` frame, disassembled line by line. Zeroes `tmlive[0..2]` (`0x2D0C6`), then per tank: `tr_pc = tr_mem` (`0x2D0DE`), `tr_wait = 0` (`0x2D0F0`), `tr_depth = 0` (`0x2D0FA`), **`R_WINS` into a local (`0x2D110`), `memset(tr_reg, 98, 0)` (`0x2D120`), `R_WINS` back (`0x2D132`)**, then the square — `posrow[i] < MAPSIZE` (`0x2D144`) takes the saved one through `INVSet`/`INVSet`/`fldocc()` (`0x2D192`), otherwise `fldrnd(i)` (`0x2D19E`) and **FALSE on the spot if it fails** — the scanner's derived angle and range (`0x2D1B8`, `0x2D1E4`), `R_FUELLEVEL = tr_part[PART_FUEL] * 10` written with a plain `moveb` (`0x2D21C`), `tkclock[i] = cpuspd[tr_part[PART_DRIVE]]`, `clrdest()` (`0x2D244`), `R_TANKNUM = PLACEOF(tkteams[i])`, `R_TANKWEAPON`, four kits and four remotes behind their special items, and the team bookkeeping: a tank on a team gets its own HQ from `strty`/`strtx[(tkteams[i] & 15) - 1]`, `R_COMMLINK = 1` and `++tmlive[team]`, a tank with none counts into `tmlive[TEAM_NONE]` and gets no ally HQ. The tail is `simkey = 0`, `seltank(0, 0)` → `curtank = 0`, `numlive = numtank`, `stalltm = 0`, `delrow = delcol = 0` and `simflip = 0` (`0x2D30E`..`0x2D336`). |
| The random placer | **verified, implemented, tested** | `0x6074`..`0x6188` = `fldrnd.c` `fldrnd`, CODE 2, jump-table entry 106. `rand(62) + 1` in BOTH axes (`0x6088`, `0x609C`, `rand` = `0x2EAAC` entry 186) — so 1..62, never the wall border — and `fldok(row, col, -1)` (`0x60AE`); **500 darts** (`cmpiw #500` at `0x60C2`), then a sweep of the whole interior, rows and columns 1..`MAPLAST` - 1, asking `fldok()` with the same literal `-1`. On success and a NON-NEGATIVE argument it writes `R_TANKY`/`R_TANKX` through `INVSet` and sets the occupancy bit **by hand**, `*(col + fldmap[row]) \|= 0x80` (`0x6160`), not through `fldocc()`. On a NEGATIVE argument it writes `strty[-1 - n]`/`strtx[-1 - n]` instead (`0x6118`) — `fldrnd(-1)` is team one's start square and `fldrnd(-2)` team two's — and sets **no** occupancy bit. |
| Saving the simulation | **verified, implemented, tested, write is a seam** | `0x80C8` = `savesim.c` `savesim`, CODE 2, entry 129. Two INDEPENDENT place counters both starting at 1: team one's tanks get `tkteams[i] \|= b++ << TM_PLACE` and team two's `\|= c++ << TM_PLACE`, and **the second `if` is not an `else`** (`0x80FE` re-loads the byte and compares it against 2 again) — safe only because `TM_PLACE` 4 means a place can never make the byte read as `TEAM_2`. Then `memset(tkranks, 105, 0)` (`0x813A`, 15 x 7) and `numbatl = 0` (`0x8140`): **the only reset of either in the whole game**, confirmed by scanning every reference to A5 `-2009` and `-2174`. The `.SIM` write itself, `fileact(..., wrtsim, ...)` → `wrtsim` (`0x80A4`, entry 126, one 272-byte `Fwrite` of `struct simcpu`), is a sink; the record is documented field by field in `include/omega_simulation.h`. |
| Between battles | **verified, implemented, tested** | `0x27902`..`0x27A38` = `rstbatl.c` `rstbatl`, `linkw %fp,#-202` for the file-name buffer. Its SIMULATION half is in: reload the field and do nothing at all if that fails, stamp each team's start square with `TR_HQ` through `fldset` with graphics suppressed — each behind its own `if (strty[i])` guard — `batlset()` (`0x27A02`), `simrun = -1` (`0x27A12`), `simstep` from `mnuqry(MNU_STEP)`, and `simval(3)`. Its HOST half stays a seam and is named: the `.FL`/`.FLD` file name, `ldfld`, `txtwipe`, `mnuqry` itself. `simval()` (`0x2D67A`) answers `numlive`, `delrow`, `delcol` for 0, 1, 2 and RESETS `delrow`/`delcol` for 3, its sparse-switch table at `0x2D686` decoded case by case. `simidle`'s series branch (`0x26DAA`) is in too: `batlcur < batltot` runs another battle through `rstbatl()`, otherwise the evaluation screen goes to `SCR_PROMO` and anything else gets the message box that clears `simrun` and `simstep`. |
| Predicate-IF fixtures | implemented, tested | **21 tests came with this revision, which took the suite from 190 to 211, and all 83 of its distinguishable rules were revert-checked one at a time** (`tests/revertcheck.py`). The treads pair shown to be one register and no part; the shield pair shown to ignore the shield ITEM; the obstruction pair pinned to `== 1` and not `!= 0`; the align pair shown to compare registers 19 and 1 and not the drawn heading; the four stored-pair facing forms shown to read the row first; `dirto`'s eight-for-north and minus-one-for-here inherited by the whole facing family over eight cases; `IF TANK FACING` shown to fetch the COLUMN first, with an asymmetric target so a double swap cannot pass; the three found pairs with `IF ENEMY HQ WAS FOUND` pinned to register 42, the COLUMN; nothing sighted shown to count as BEYOND weapon range across all three range families; the repair-kit pair shown to read only the count; the four defective slots shown never to step their label; the four headquarters forms shown to pair the row register with `strty[]`; a tank with a place and no team shown still to be asked; the ally guard shown to let EVERY operand through; two matching allies shown to branch twice and overshoot; the ally pair shown to count the asking tank itself; a key shown to be read by 93 and consumed only by a matching 94; the 94 operand shown to be a raw masked byte; `batlset` shown to clear the key; all forty slots driven as opcode BYTES through the scheduler; and the eight scheduler-layer slots each told apart from the slot it could be confused with. Two rules -- the `extw` on `simkey` and the signed low-byte test inside `toupper` -- are INERT and are named as such in the code rather than counted. | 
| Battle-setup fixtures | implemented, tested | 19 tests came with the revision before, which took the suite from 171 to **190**, and 80 of its 81 distinguishable rules were revert-checked one at a time (`tests/revertcheck.py`). `R_WINS` kept across a wipe that takes every user variable and every other register with it; the scanner's angle and range over ALL TEN scanner parts against a table written out by hand; a saved square placed and marked with `fldocc()` while a tank with none goes to the placer; a failed placement leaving tank 0 placed and tank 2 untouched; four kits and four remotes appearing only with their items; the tail's five counters and `curtank`; the battle-start fuel shown to TRUNCATE and not clamp; `fldrnd`'s hand-set bit, its `rand(62) + 1` pinned at both ends and over three hundred REAL rolls, its negative arm writing a start square with no occupancy bit, its five hundred darts, its sweep, and the literal `-1` it hands `fldok()` in both loops — pinned with `nostart[]` terrain, which only the placer's question refuses; `savesim`'s two counters shown to be independent, its 105-byte wipe and its `numbatl` clear; the place nibble reaching register 26; a raw roster byte whose nibbles disagree driven through `batlset`, `doscan` and `launscn`; `simval`'s three reads, its default and its case-3 reset; `rstbatl`'s two stamps, its guard on each, its flags, and its doing nothing when the field cannot be read; the series run to `batltot`; `R_WINS` accumulating across three battles; and the `.SIM` rewrite's two gates. |
| Opcode handlers | **108 of 108 — COMPLETE** | **This revision adds the LAST TWO** — slots 66 and 67 (`42 43`), `IF <value> <rel> <value> + <value> THEN` (`ifadd` `0x2BE34`) and its minus form (`ifsub` `0x2BE7E`), both in `omega_ccl_execute_opcode()` because each is the running tank's own register file from end to end, and both one-liners over the shared `oprel` (`0x2A336`) the slot-64 handler already used. Implemented: **every byte the dispatcher accepts, `00`..`6B` with no gap.** With them `optab[]` is closed; the two defects this revision found and fixed were in the slot-64 handler's copy of `oprel`, not in these two. The revision before added NINE — slots 0, 61, 81, 82, 83, 84, 85, 86 and 87 (`00 3D 51 52 53 54 55 56 57`): the fall-off-the-end `RESUME` (`opresum` `0x2C51C`), the five REPAIR forms (`repintl` `0x2C4BE`, `reparmr` `0x2C4B2`, `reptred` `0x2C4D6`, `repscan` `0x2C4CA`, `repweap` `0x2C4E2`, all one-liners over the private helper `repair` `0x2C41C`), `TRANSMIT CODE <n> TO TEAM` (`transmit` `0x2C662`) and the two Comm-Link switches (`comoff` `0x2C638`, `comon` `0x2C64C`). Eight live in `omega_ccl_execute_opcode()`; `TRANSMIT` alone is reached through the scheduler, because it writes into every team-mate's register file through `INVSet` and then calls `tnkdist()` on the recipient. ~~What is left is TWO slots, 66 and 67~~ — those two are **this revision's** and are described at the head of this row. Implemented as of that revision: `00 01 02 03 04 05 06 07 08 09 0A 0B 0C 0D 0E 0F 10 11 12 13 14 15 16 17 18 19 1A 1B 1C 1D 1E 1F 20 21 22 23 24 25 26 27 28 29 2A 2B 2C 2D 2E 2F 30 31 32 33 34 35 36 37 38 39 3A 3B 3C 3D 3E 3F 40 41 44 45 46 47 48 49 4A 4B 4C 4D 4E 4F 50 51 52 53 54 55 56 57 58 59 5A 5B 5C 5D 5E 5F 60 61 62 63 64 65 66 67 68 69 6A 6B` — every byte the dispatcher accepts except `42` and `43`. The revision before that added **forty**: every predicate IF statement -- slots 14, 15, 16, 17, 18, 19, 31, 32, 39, 40, 41, 42, 43, 44, 47, 48, 59, 60, 63, 65, 68, 69, 70, 71, 72, 73, 74, 75, 76, 79, 93, 94, 95, 96, 97, 98, 100, 101, 102 and 103 (`0E 0F 10 11 12 13 1F 20 27 28 29 2A 2B 2C 2F 30 3B 3C 3F 41 44 45 46 47 48 49 4A 4B 4C 4F 5D 5E 5F 60 61 62 64 65 66 67`). Thirty-two live in `omega_ccl_execute_opcode()`, because a predicate over the running tank's own registers, parts and special items needs nothing else; the eight that need the ROSTER, the START SQUARES or the KEYBOARD -- 93, 94, 95, 96, 97, 98, 102 and 103 -- are reached through the scheduler in `src/simulation.c` like the FIRE and scan statements. Four of the forty (`10 11 1F 20`, the fuel and weapon pairs) were already here as shared no-ops and now have four named handlers that do exactly what the original's four do, which is nothing: they are counted because the handler is the original's. Implemented: `01 02 03 04 05 06 07 08 09 0A 0B 0C 0D 0E 0F 10 11 12 13 14 15 16 17 18 19 1A 1B 1C 1D 1E 1F 20 21 22 23 24 25 26 27 28 29 2A 2B 2C 2D 2E 2F 30 31 32 33 34 35 36 37 38 39 3A 3B 3C 3E 3F 40 41 44 45 46 47 48 49 4A 4B 4C 4D 4E 4F 50 58 59 5A 5B 5C 5D 5E 5F 60 61 62 63 64 65 66 67 68 69 6A 6B`. ~~What is left is ELEVEN slots~~ — nine of those eleven are **this revision's** and are described at the head of this row. The revision before that added **five**: slots 8, 11, 12, 56 and 57 (`08 0B 0C 38 39`), the five heading statements that needed `dirto()` or an operand pair, and with them all THIRTEEN heading statements now run -- the other eight were already written and were stopped by the missing turn sink, not by the table. The revision before added thirteen: slots 4, 9, 24, 25, 26, 27, 28, 29, 33, 34, 35, 45 and 46 (`04 09 18 19 1A 1B 1C 1D 21 22 23 2D 2E`), the whole lock group plus SELF DESTRUCT. The one before that added six: slots 38, 62, 80, 88, 106 and 107 (`26 3E 50 58 6A 6B`), the last of `fireops.c`'s nineteen statements. Implemented: `01 02 03 04 05 06 07 08 09 0A 0B 0C 0D 14 15 16 17 18 19 1A 1B 1C 1D 1E 21 22 23 24 25 26 2D 2E 31 32 33 34 35 36 37 38 39 3A 3E 40 4D 4E 50 58 59 5A 5B 5C 63 68 69 6A 6B`, plus `10 11 1F 20` as no-ops. All five of those slots live in `omega_ccl_execute_opcode()`, because a heading statement is the running tank's OWN register file from end to end. Nine of the lock revision's thirteen live in `omega_ccl_execute_opcode()` because the whole of each is the running tank's own register file, parts and special items; the four that need the ROSTER -- slots 9, 33, 34 and 35, which walk every tank through `INVGet()` -- are reached through the scheduler in `src/simulation.c` like the FIRE and scan statements. In the original all 108 are one `optab[]` and that split is the host's. The full 108-entry table, with statement text and cooldowns, is in `../OMEGA_Bytecode_Reference.md`. |
| Known original defects | preserved where applicable | `10`, `11`, `1F`, `20` leave their labels unconsumed — confirmed on both platforms (`recon/omega/simthen.c` for the fuel pair, `ifops.c` and `ifnot.c` for the weapon pair). `66`, `67` -- **hexadecimal, so slots 102 and 103, the ALLY TANK pair** -- branch inside a loop and then advance the PC by 2 anyway (`simthen.c`); both are implemented and all five of their defects are pinned, as the predicate-IF paragraph below records.  **They are NOT slots 66 and 67 in DECIMAL**, the two `IF <value> <rel> <value> +/- <value>` forms: those are a different pair entirely, they carry **no** known defect of their own, and reading this row's hexadecimal as decimal is what once put a phantom defect against them in all three of this directory's documents. `58` clears ten registers where `COPY` copies eight, destroying `KITSLEFT` and `REMOTESLEFT` (`fireops.c`) — in since the FIRE-statement revision and pinned by `test_comclr_clears_ten_registers_and_that_is_the_bug`. **From the map revision:** `tnkmove`'s `t == TR_HQ` test can never match, because `t` holds the terrain *class* by then and not the code — the Macintosh compares 83 against the frame slot at `-8` at `0x2CEBA`, the same slot the switch dispatched on at `0x2CD82`. A crushed headquarters therefore becomes crater 79 like any other building and `simstat.tmlive[]` is left alone. Reproduced deliberately and pinned by `test_crushed_hq_becomes_a_plain_crater`. **From the scanning revision:** `cansee()` (`0x2A8F4`) is not symmetric — `stpline()` (`0x2A79E`) walks in from the destination and rounds the minor axis towards it, so one tree can leave A able to see B while B cannot see A. Reproduced and pinned by `test_cansee_is_not_symmetric`; `scnlock()` asks it watcher-to-target, which `test_scnlock_asks_whether_the_watcher_can_see_the_target` pins. And `simexec`'s `chg` is read before it is written (`0x2D4A2`) — reproduced, unobservable, and named by `test_chg_is_read_before_it_is_written_on_purpose`. **From the firing revision:** nothing new, and that is the finding — `hitfld()` (`0x2A64A`) turns out to be the *correct* twin of the crushed-HQ line, so a headquarters that is shelled really does fall and wipe its side out while one driven over does not; both are now in and `test_hitfld_shells_the_headquarters_down` sits beside `test_crushed_hq_becomes_a_plain_crater`. Two further original behaviours are reproduced without being defects: a tank can shoot **itself** by firing at its own square (`test_firing_at_your_own_square_hits_yourself`), and `hittnk()` on an empty square reports the miss, asks the same question again, and then runs all five rows with a tank number of -1, spending five rolls of `rand()` on nothing (`test_hittnk_on_an_empty_square_still_runs_its_five_rows`). **From the FIRE-statement revision:** no new defect either, and a third behaviour of the same kind — a FIRE form whose register pair was never written aims the round at the board's top-left corner, because the handler is three instructions and a call with no test in it and `dofire()`'s four refusals are about the weapon and the tank, never about the square (`test_a_fire_form_with_nothing_scanned_aims_at_the_corner`). **From the lock revision:** the first Macintosh/ST BEHAVIOURAL divergence this project has found, and it is a defect that exists on the ST and NOT on the Macintosh -- `launscn`'s candidate loop measures its distance with `INVGet(tank, ...)` in `OMEGA.PRG` (`movew %fp@(-16)` at `0x1aad8` and `0x1ab08`) and with `INVGet(i, ...)` in the Macintosh image (`movew %fp@(-8)` at `0x2BFEA` and `0x2C010`), so the ST locks onto the first live enemy in roster order and reports somebody else's range while the Macintosh finds the nearest. The Macintosh is followed, and `test_launscn_measures_the_candidate_and_not_the_incumbent` fails if either axis is put back to the ST's spelling. Three behaviours are reproduced without being defects: LOCK SCANNER is gated on the WEAPON's damage register, so a wrecked gun stops a lock and a missing scanner does not (`test_lock_is_gated_on_the_weapon_and_not_on_the_scanner_part`); a LAUNCH winner standing on the launching tank's own square is reported as type 0, i.e. as nothing found, with its square written anyway (`test_a_launch_winner_at_distance_zero_reports_type_zero`); and a tank with no Listener answers FALSE to IF TANK IS BEING SCANNED *and* to IF TANK IS NOT BEING SCANNED (`test_the_listener_gates_both_scanned_answers`). **From the heading revision:** two behaviours that are `dirto()`'s and that look like defects in this directory until the bytes are read. `dirto` (`0x2EA20`, entry 180) answers `DIR_COUNT` 8 for **due north** (`moveq #8` at `0x2EA4E`) and **-1 for the same square** (`moveq #-1` at `0x2EA9A`), and `opturn`/`oprot` fold with `andiw #7` (`0x2AADC`, `0x2AA88`): so TURN TANK TO <x> <y> aimed straight up comes out right only BY ACCIDENT, and aimed at the tank's own square faces it NORTH-WEST. Both are reproduced; `test_dirto_answers_eight_for_north_and_minus_one_for_here` pins the raw answers and `test_turning_to_your_own_square_faces_north_west` pins the fold, on both movers. A third behaviour is reproduced without being a defect, and it is the FIRE forms' shape again: none of the three stored-pair heading statements checks that anything was ever scanned, so a triple still at (0, 0) turns the tank towards the board's top-left corner -- and from that corner lands on the -1 and faces north-west. **From the predicate-IF revision:** the four slots at the head of this row stop being a footnote and become four named handlers -- `10`, `11`, `1F` and `20` are a bare `rts` on BOTH platforms, so `IF FUEL IS REMAINING`, `IF FUEL IS EMPTY`, `IF WEAPON IS FUNCTIONAL` and `IF WEAPON IS NOT FUNCTIONAL` fall through into their own THEN clause's label bytes and execute them as opcodes (`test_the_four_defective_slots_never_step_the_label`). `IF ALLY TANK <n> IS ACTIVE` and `IS INACTIVE` (slots 102, 103) carry FIVE defects between them and all five are reproduced: a vacuous guard `if (n || n < 8 || team)` where the author meant `&&`, so every operand passes; `branch()` INSIDE the roster loop with no break, so two matching allies branch twice and the second reads a label at the first's target; an unconditional `simpc += 2` after the loop, so a taken branch overshoots by two; no `i != simcur`, so the asking tank matches itself; and `asrw #4` on a sign-extended roster byte, so a place of 8..15 can never equal any operand. `IF ENEMY HQ WAS FOUND` and `WAS NOT FOUND` (65, 68) test register 42, the HQ's COLUMN, because the ENEMYHQ triple has no found latch -- so a headquarters in column 0 would read as NOT FOUND. And two behaviours are reproduced without being defects: nothing sighted counts as BEYOND WEAPON RANGE in all three range families, because a distance register is zero when nothing is sensed and only WITHIN excludes zero; and `IF LAST KEY PRESSED` does not consume the key while `IF LAST KEY PRESSED = <n>` consumes it only on a match, so a key of 0x80 or more answers the first TRUE for ever and can never equal any operand of the second. **From the last-nine revision:** one new defect and two behaviours that are not defects. The defect is **REPAIR spending a kit on an undamaged part** -- `repair()` decrements `tr_reg[R_KITSLEFT]` at `0x2C434`, twenty-two bytes before it loads the damage register at `0x2C44A`, so an intact part costs a kit and charges no cooldown and no fuel; the ST has the same two stores in the same order (`0x1b096` ahead of `0x1b0a8`), and `test_a_repair_on_an_intact_part_still_burns_a_kit` fails if the decrement is moved inside. The two that are NOT defects: **`TRANSMIT` tests `simcpu.tkteams[simcur]` twice** (`0x2C686` and `0x2C6A8`), which is redundant rather than wrong, and redundant in a precise way -- removing either copy alone is unobservable because the survivor refuses the same tanks, so the rule is the pair and the revert-check spells it that way; and **`TRANSMIT` fetches its operand before all three of its guards** (`0x2C666`), which looks like an oversight and is the only thing that keeps a refused TRANSMIT from desynchronising its program. Two further shapes are reproduced without being defects: `TRANSMIT` takes `PLACEOF` off a SIGN-EXTENDED roster byte (`moveb / extw / asrw #4` at `0x2C884`), the same limit the ally predicates already record, and `opresum` tests `tr_depth` twice -- once itself and again inside the `opret` it calls. **From the last-two revision:** no new ORIGINAL defect -- slots 66 and 67 match their ST counterparts statement for statement -- but **two defects of this directory's own**, both in the slot-64 handler the three comparison forms share and both of them things `GHIDRA_TRUTH_AUDIT.md` had already recorded correctly and the code had never been brought into line with: it masked neither operand to a byte, and it stopped the pass with a bad-relation error where the original's switch defaults to `moveq #0,%d0` at `0x2A3C0` and answers FALSE. Both are fixed, `OMEGA_CCL_BAD_COMPARISON` is gone from the result enum, and `test_an_unknown_relation_is_false_and_still_steps_the_label` and `test_the_sum_and_the_difference_wrap_before_the_comparison` fail if either comes back. Three behaviours are reproduced without being defects: a sum or difference that leaves 0..255 **wraps** before the comparison (5 - 10 compares as 251, 255 + 1 as 0); the relation is a RAW byte with no `andiw #127`, so a relation of 128 is 128 and not `=`; and neither statement charges a cycle or a drop of fuel. |
| Tank and file formats | draft, **corrected** | `../files/omega_src/file_formats.c` had the drive-system and fuel-cell bytes swapped in both the `.TNK` and `.DSN` headers and took the program length from the size on disk; all three are fixed, along with a `.DSN` name field that was six bytes with two invented "security flags" where it is nine with an uncleared tail, and a nine-byte special-item run read as fourteen. The `.TNK` header is now: two checksum bytes at `0x00` left out of the sum they zero, the five parts at `0x02..0x06` in the order class, fuel, drive, weapon, scanner, nine special bytes, the **whole file's** length little-endian at `0x10`, and the format byte at `0x13` that must be 1. Checked by loading real files: `ALPHA.TNK` decodes to the same five indices `Scripts/Tank_reader.py` reports, and `CONTROLL.TNK` to the bytes `CONTROLL.DSN` carries. Nothing compiles the file, so it remains a description in the shape of C and says so. The corrected layouts, with evidence from Macintosh files, are in `../OMEGA_Bytecode_Reference.md`. `Scripts/Tank_reader.py` is a working reader and decodes all 22 Macintosh tank files. |
| Tactical viewport geometry | **verified, implemented, tested** | The 9x9 window's arithmetic, in CODE 2 beside the rest of the battlefield engine, matched routine for routine against `recon/omega`: `vwtop` `0x51F6` (entry 76) and `vwleft` `0x51E0` (entry 100) are `max(currow/curcol - MAPVIEW / 2, -3)` with **no far clamp at all**, so the window runs off the map's bottom and right; `inview` `0x5134` is the four-sided `row >= trow && row < trow + 9 && col >= lcol && col < lcol + 9` over both origins cached in a `linkw %fp,#-4` frame, ROW first; `fldvis` `0x542E` is `!optchk(OPT_NOGRAPH) && inview(y, x)`, so **with animation off nothing is ever visible**; `fldxy` `0x5250` is `*px = AT(8) + (x - vwleft()) * 8` and `*py = AT(13) + (y - vwtop() + 1) * 8` -- the **+1 is on the row only**, so the answer is a square's lower edge and its left edge; `fldin` `0x5636` is the pane's four pixel bounds 8013, 8085, 8008, 8080 with both uppers EXCLUSIVE. The option word at A5 `-23412` came with them: `optchk` `0x5060`, `optset` `0x5098` and `optinit` `0x5034`, which clears the word, sets the two bits nothing reads and leaves **OPT_NOGRAPH clear**. `tnkmov`'s own recentring (`0x5EB8`, `currow = row; curcol = col` under `t == curtank` and the satellite view down) is wired, so the window follows the running tank through `tnkmove`. Drawing is NOT here: see the row below. |
| Simulation | **reconstructed, bar the `.SIM` file write** | The scheduler, the whole mover, the fuel model, the battlefield, `tnkhurt()`, deaths, the stall counter, the pass's own scanning, the whole of what a round does, the whole of what a sweep does, the end of a battle and its scoring, the whole lock group -- LOCK and UNLOCK SCANNER, the Jammer, the Listener's two IF forms, the remote scanners and their two IF forms, the four scanner-state IF forms and SELF DESTRUCT -- all THIRTEEN heading statements, with `R_DRAWDIR` reachable from every one of them and the turn sink installed so that they run inside a battle at all, the between-battle machinery, and the five repair statements and `TRANSMIT`, which also closed the cooldown table. ~~What `recon/omega` still holds byte-identically for the ST and this directory has not lifted is the repair statements, the Comm-Link transmit half and the between-battle machinery.~~ **THE ROW NO LONGER HEDGES, because everything it used to list as outstanding is in.** `optab[]` is closed at **108 of 108** as of the last-two revision, so there is no opcode left to lift, and measured against `recon/omega/simexec.c` a battle pass is complete bar the `trace`/`shwcode` argument and the `Error()` report, both of them display. **Exactly one thing in the simulation layer is still a sink and it is named**: the `.SIM` FILE WRITE (`wrtsim`, `0x80A4`) -- one 272-byte `Fwrite` whose record is documented field by field in `include/omega_simulation.h`, and two of whose ten fields are roster-screen and file-name state this directory deliberately does not hold. Everything else outstanding is in the row below. The count of heading statements was **twelve** in this table and is thirteen; see the heading revision's section for the exhaustive caller scan that settles it. |
| Rendering, UI, sound | **the geometry the simulation depends on is in; DRAWING is not started** | **This is a two-part row as of the viewport revision, and the two parts must not be confused.** IN: the tactical viewport's ARITHMETIC and `sndfx`'s return contract -- `vwtop` (`0x51F6`, entry 76), `vwleft` (`0x51E0`, entry 100), `inview` (`0x5134`), `fldvis` (`0x542E`), `fldxy` (`0x5250`), `fldin` (`0x5636`), the option word behind them (`optinit` `0x5034`, `optchk` `0x5060`, `optset` `0x5098`), `setclip`'s own clamping and empty rule (`0xA930`, entry 285), Origin's `max` (`0x14DC2`, entry 386) and `sndfx` (`0x4EA4`, entry 80), each matched against `recon/omega`'s module of the same name. That is the half the SIMULATION needs: it is why a square is or is not visible, where a square sits on the pane, and what `if (!sndfx(SFX_BLAST)) delay(32L)` is answered with. NOT STARTED, and unchanged: **all the drawing**. `scalexy` (`0xE5E2`), `scrhigh` (`0x9B50`) and `scrwide` (`0x9B62`) -- the screen scaler and the display size -- are named host seams and the scaler is deliberately not reconstructed; so are `mapcell`, `mapset`, `drwdisp`, `fldrdw`, `shwtank`, `drwtank`, `drwshot`, `drwline`, `Tdraw`, `statdrw()` (`0x273D4`), `promo.c`'s promotion board, the tile blitter, the sprite walk, the menus and the sound samples behind `play_sound_effect`. Nothing in this directory draws anything, and QuickDraw is untouched. The art still needs resource-by-resource analysis: the Macintosh art (`.TLB`) is genuinely new; the `.CTL` set is near-identical to the ST tile libraries. |

## What a battle pass does not do — nothing, as of the last-two revision

Measured against `recon/omega/simexec.c`, the one file the scheduler is a
reconstruction of. The fuel model closed one of these, the map revision two
more, the death revision two, the scanning revision the first, the firing
revision the third, the lock revision the second and the series revision the
fourth; **every numbered item below is now closed**, and **nothing is left of
a pass at all**: with slots 66 and 67 in, every opcode `simexec()` can
dispatch has a handler here. The predicate-IF revision took the number of
missing opcodes from 51 to 11, the last-nine revision from 11 to 2, and this
one from 2 to **none**. What the scheduler still lacks against `simexec.c`
is not an opcode: it is the `trace`/`shwcode` argument and the `Error()`
report, both of them display. Note that
firing never was part of a pass -- `simexec.c` does not call `dofire()`; the
seven FIRE statements do, and the sweep engine is the same shape: `simexec.c`
does not call `doscan()` either, its six statements do, and the scanning
revision put those six in. Every numbered group below is now closed too.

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
   not reconstructed. **The viewport revision supplied the two routines that
   argument rests on and checked both**: `optchk` (`0x5060`) is
   `(optword & mask) == mask`, and `fldvis` (`0x542E`) -- which `tnkfire`
   consults at `0x5A70` before its blast glyph -- is
   `!optchk(OPT_NOGRAPH) && inview()`, so with the bit set it answers 0 for
   every square and the routine has nothing to do even past its own guard. It
   also settled what `tnkfire`'s one reader of `sndfx` is worth in a headless
   host: `if (!sndfx(SFX_BLAST)) delay(32L)` (`0x5A9C..0x5AB2`) is the ONLY
   place in either image that reads a sound answer, and it is unreachable
   twice over when animation is off. Note that `optinit` (`0x5034`) leaves
   `OPT_NOGRAPH` CLEAR at battle start, so the equivalence is with the
   original as the PLAYER sets it, not as a battle starts.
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
   sinks that revision added. What is left of the two movers is the animation
   -- `drwtank()`, `dirstep()` and `delay()` -- which is rendering and is the
   sink. **`sndfx()` is no longer among them as of the viewport revision**:
   `0x4EA4` is in, gate, bound and answer, and both movers' calls to it
   discard what comes back, so what is left of them there is the sample. The
   `fldvis()` both movers wrap their whole animation in is in too, which is
   what makes "skips its animation" a reconstructed statement rather than an
   assumed one.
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
   `tr_wait` recharge are all in, and `try_move` is gone. ~~What is left of the
   map is: the repaints (`fldrdw`, `mapcell`, `drwdisp`, `fldvis`,
   `shwtank`).~~ **`fldvis` came out of that list with the viewport revision**
   -- `0x542E` is in, and with it `inview`, `vwtop`, `vwleft`, `fldxy`,
   `fldin` and the option word, so the question "is this square visible" is
   now answered here rather than deferred. `tnkmov`'s own recentring of the
   window (`0x5EB8`) went in with them. What is left of the map is the
   DRAWING: `fldrdw`, `mapcell`, `mapset`, `drwdisp` and `shwtank`.
   ~~The two things that *fill* the map~~ are **done as
   of the series revision**: `batlset()` (`0x2D0BA`), where `fldocc()`'s single
   original caller is, and the random placer `fldrnd()` (`0x6074`, entry 106),
   which is `fldok()`'s. A host no longer puts its own tanks on squares or
   names the start squares: `src/main.c` loads the grid with `omega_rdfld()`
   and then calls `omega_batlset()`, and the block that used to write the four
   position registers and set the occupancy bit itself is gone. That deletion
   is the demonstration of the stage.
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
9. ~~**Between battles.**~~ **Done.** `savesim()`'s in-memory half
   (`0x80C8`) — the two place counters and the two wipes, still the only reset
   of `tkranks[]` or `numbatl` in the game — `simval()` (`0x2D67A`),
   `rstbatl()`'s simulation half (`0x27902`) with `batlset()` under it, and
   `simidle`'s branch at `0x26DAA` are all in, and `make run` plays a
   three-battle run. What is left is **the `.SIM` FILE** (`wrtsim`, `0x80A4` —
   one 272-byte `Fwrite`, whose record is documented field by field in
   `include/omega_simulation.h`; two of its ten fields are roster-screen and
   file-name state this directory does not hold, which is why the write is a
   sink and not an omission), **`statdrw()`** (`0x273D4`), the message box and
   `nxtscr = SCR_PROMO`, and `prnsim.c`'s rankings table over `tkranks[]`.
   The two screens that READ `R_WINS` — `promo.c`'s promotion board and
   `statdrw()`'s battle panel, which are the only two readers in the game —
   stay rendering, and they are what the scoring exists for.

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

* **GEOMETRY IS NOT DRAWING, and the line between them is where a seam
  belongs.** The viewport revision put in `vwtop`, `vwleft`, `inview`,
  `fldvis`, `fldxy`, `fldin`, `setclip`'s clamping and `sndfx`'s answer, and
  stopped at `scalexy`, `scrhigh`, `scrwide`, `mapcell`, `mapset`, `drwdisp`,
  `fldrdw`, `shwtank` and the sound samples. The test is whether the
  SIMULATION can see the difference: `fldvis` decides whether a mover animates
  and therefore whether `tnkfire` does anything, so it is a rule; the tile the
  animation then paints is not. Reconstructing a scaler or a blitter to "make
  the geometry usable" would put a thousand lines of unverifiable code behind
  twelve lines of verified arithmetic.

* **A VIEWPORT CLAMP THE ORIGINAL DOES NOT HAVE IS NOT A BUG TO FIX.**
  `vwtop`/`vwleft` clamp at -3 on the near side and NOT AT ALL on the far
  side, so the window runs off the map's bottom and right edges. Eight
  instructions each, no second compare, on both platforms. Adding the far
  clamp is the single most likely "correction" anyone will make to this
  slice; `test_the_viewport_clamps_only_at_the_near_edge` asserts that
  `vwtop() + MAPVIEW` is ALLOWED to exceed `MAPLAST`.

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

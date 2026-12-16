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
disassembled. The correspondence with the ST C is exact in every case; where
the two binaries differ it is code generation and never behaviour. That
re-audit also found five defects in the code this ledger describes; all are
now fixed, each pinned by a test, and
[`GHIDRA_TRUTH_AUDIT.md`](GHIDRA_TRUTH_AUDIT.md) records what they were. The
fuel model was added afterwards on the same footing — `usefuel` (`0x2A3C6`),
the two shield opcodes and the scheduler's two fuel points were disassembled
and matched against `recon/omega` before any of it was written — and every new
rule was then checked by reverting it and watching a test fail.

**This revision** finishes **`fireops.c`: the nine statements the FIRE and
DETECT work left behind**. With it every one of the module's nineteen
statements is in. Each was disassembled before it was written and matched
against `recon/omega/fireops.c`, and so were the two rotation routines the
ALIGN forms reach (`recon/omega/oprot.c`) and Origin's `abs`, `max` and
`rand`. **The opcode count moves from 33 of 108 to 39**, and the test count
from 134 to **146**.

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
and none of them does. **Three comment errors in `recon/omega/` are reported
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
| Scheduler | implemented, fixed | `0x2D33E` = `simexec.c`. Two earlier divergences, both corrected: the alternate-pass test needs *both* special item 8 and a cooldown of ten or less (`cmpib #10` at `0x2D38A`), and the pass flag flips at the end of every pass, not only a productive one (`0x2D4E8`). The opcodes charge the cooldown the scheduler counts down, a raised shield spends a charge on every pass the tank acts (`0x2D466`) and the movement/scanning block is inside `if (FUELLEVEL)` (`0x2D474`). The stall counter is bumped at the top of every pass (`0x2D34A`) and the death sweep runs at the end of a productive one (`0x2D4E4`). **New this revision:** the scanning half (`0x2D480`..`0x2D4CA`) is in, so the only thing a pass still lacks against `simexec.c` is the 81 opcodes that are still unimplemented (88 before the FIRE statements), the `trace`/`shwcode` argument and the `Error()` report. |
| Deaths | **verified, implemented, tested** | `0x2C9B0` = `simkill.c` `simkill`, disassembled line by line (the audit tabulates it). Walk the roster; a tank whose `R_ISDEAD` is **positive** — the signed `tstb/bles` at `0x2C9CE`, so `DEAD_HIT` only — gets `DEAD_GONE` written **straight into the register** (`0x2C9D8`; `INVSet`'s 0..100 clamp would make it 0), is blown up through `explode()` with the crater flag, and is booked out through the same three lines `usefuel()` uses — but only `if (R_FUELLEVEL)` (`0x2C9F0`), so a tank that had already run dry is not booked out twice. |
| What a wreck leaves | **verified, implemented, tested** | `0x5F34` = `explode.c` `explode`, **CODE 2**, jump-table entry 82 (`jsr %a5@(690)` at `0x2C9DE`). The square comes out of registers 23 and 22 through `INVGet`; with the crater flag it becomes `TR_BLAST` 81 unless its terrain **class** is `TT_WATER` (`0x5F88`), and either way the write goes through `fldset()` (`0x5FC0`). That is what frees the square: `fldset()` rewrites the whole cell byte and then asks `tnkat()` whether to put `FM_TANK` back, and `simkill()` has already written `DEAD_GONE`. The five-frame animation from `0x5FC6` on — `fldvis`, `fldxy`, `Tdraw`, `delay`, `shwtank` — is rendering and is a seam. |
| `R_ISDEAD` | **verified, implemented, tested** | One register, two readers that disagree on purpose, and both are now in as they are. The scheduler (`0x2D36C`, `tstb/bne`) skips any **non-zero** value, so a `DEAD_HIT` tank stops running immediately; `tnkat()` (`0x545C`) and `tnkhere()` (`0x2A976`) skip only a **negative** one, so the same tank still blocks its square and still takes hits until the sweep. `OmegaSimTank::dead` is **gone**: there is no host death flag any more. `DEAD_HIT` is written by `tnkhurt()` and by the SELF DESTRUCT opcode (`recon/omega/scnfor.c` `selfdst`, opcode 4, **not implemented**); `DEAD_GONE` only by `simkill()`. |
| Stall counter | **verified, implemented, tested** | `simstat.stalltm`, A5 `-846`, which is simstat + 0 and so located the whole 48-byte record (`tmlive[0]` `-844`, `numlive` `-838`, `simkey` `-832`, `simflip` `-831`). `batlset` clears it at `0x2D326`, `simexec` bumps it once a pass at `0x2D34A` — at the top of the `while` body, so it counts passes and not tanks — and `tnkmove` clears it at `0x2CC88`, which is *after* the two `usefuel()` calls and *before* the cell is read, so a step a wall turns back still counts as something happening. `dofire` clears it too, at `0x2B08A`, and that is in as of the firing revision -- but only on a shot that is not refused, because the clear sits *after* the four refusals. |
| End of battle | **verified, implemented, tested** | `0x2D540` = `simctl.c` `simover`, a leaf with no frame reading five words of simstat: `numlive <= 1`, `stalltm >= 5120`, and with `tmlive[TEAM_NONE]` empty either team wiped out, the three words read separately at `0x2D550`/`0x2D556`/`0x2D55C`. The **battle driver** that calls it is in as of this revision — see the two rows below; `setkey` (`0x2D502`) and `picktnk` (`0x2D510`), `simctl.c`'s other two, are UI. |
| Scoring a battle | **verified, implemented, tested** | `0x2D56A`..`0x2D678` = `endbatl.c` `endbatl`, 272 bytes and one `linkw %fp,#-4` frame, disassembled line by line (the audit tabulates it). Two passes and a counter. **The win**: unless the battle was a stalemate — `cmpiw #5120,%a5@(-846) / bgew` at `0x2D56E`, the same word and the same literal `simover()` tests at `0x2D548` — every tank that is still standing (`R_ISDEAD` clear, the **non-zero** test at `0x2D58E`, so `DEAD_HIT` counts as dead here), still has fuel (`0x2D5A0`) and whose side still has a tank alive (`simstat.tmlive[TEAMOF(i)]`, `0x2D5C2`) collects one `R_WINS`, register **40**, read and written **through** `INVGet`/`INVSet` — so the 0..100 clamp applies to a victory count. **The place**: `memchr(killist, numtank - numlive, i)` (`0x2D608`) says where the tank is in the roll of the dead; not in it means it survived and finished **first**, place 0 (`0x2D62C`), otherwise the tank that died j-th finished `min(6, numtank - j - 1)` (`0x2D640`), so the **first to die comes last** and everybody past seventh shares the seventh column. `simcpu.tkranks[i][n]++` (`0x2D660`, stride 7 from `mulsw #7`), then `simcpu.numbatl++` (`0x2D672`). It **resets nothing** — `stalltm`, `numlive`, `tmlive[]` and `killist[]` are left as the battle left them, because `rstbatl()` is what clears them and `rstbatl()` is a seam. Out of scope and named as seams: `savesim()` and the `.SIM` file, the between-battle screens, all rendering. |
| The battle driver | **verified, implemented, tested** | `0x26D36`..`0x26E14` = `simchar.c` `simidle`, ending where committed `rdscan` (`0x26E16`) begins. Only the scoring half is reconstructed and it is four instructions' worth: `simexec()` (`0x26D4C`), `simover()` (`0x26D52`), and only on yes `endbatl()` (`0x26D5C`) and `batlcur = batlcur < 99 ? batlcur + 1 : 0` (`0x26D60`, A5 `-1824`). **It is `endbatl()`'s only caller in either image** — the single `jsr %pc@(0x2d56a)` in `OMEGA_flat.bin`. The order is what makes it work: a tank killed during the pass is booked out by `simkill()` at the END of that pass, which is why `simover()` answers yes on the very call that killed it. Seams: `simval(3)` (`0x2D67A`), `statdrw()` (`0x273D4`), the `.SIM` write through `wrtsim`, `rstbatl()`/`drwdisp()` for the next battle, the `SCR_PROMO` / "Simulation Completed" ending at `batltot` (A5 `-1826`), `mapblnk()`, and the `simrun` gate (A5 `-1818`) around all of it, which is the host's loop here. |
| Origin's `memchr` | **verified, implemented, tested** | `0x15036`, jump-table entry 369 (`jsr %a5@(2986)` at `0x2D612`). **NOT the C standard's.** `(pointer, LENGTH, value)` — `moveal %fp@(8),%a4`, `movew %fp@(12),%d6`, `moveb %fp@(15),%d7` — and the answer is an **index**, `movew %d5,%d0`, or the length itself when the value is absent. `n <= 0` answers 0 without reading the pointer (the signed `cmpw %d6,%d5 / bges` at `0x15050` is made before the first load), which is what a battle nobody died in hands it. One rule of it is inert here and said so in the code: the value is truncated to a byte, and the only caller passes a tank number. `memset` in the same module is `(p, n, c)` and has no caller here; `savesim()` is what uses it, on `tkranks[]`. |
| `simcpu`'s own record | **verified** | `commons.h`'s 272-byte `struct simcpu`, confirmed outright by the four A5 offsets `endbatl` touches: `numtank` at `-2176` (+0, a BYTE), `numbatl` at `-2174` (+2, a BYTE), `tkteams[]` at `-2037` (+139) and `tkranks[15][7]` at `-2009` (+167). Before this revision only the first byte was needed. `killist[]` at `-798` is simstat + 48, immediately past the status record, which is a Macintosh layout accident — on the ST the two are `0x36eee` and `0x392aa` — and corroborates the record's 48-byte size rather than being a rule. |
| Per-tick movement geometry | **verified, implemented, tested** | `0x2CBE8` (`tnkmove.c`) over `0x2A742` (`cansee.c` `stepto`), disassembled in full for this revision and matched statement by statement. All of it is now in: the two refusals (treads at `DMG_MAX`, no drive part) which spend nothing, `stepto`, the two `usefuel()` calls *before* the square is examined, the `tr_wait` recharge, the tank-on-tank collision with `tnkhere()` (`0x2A976`), the five terrain classes and their damage, and `tnkmov()` (`0x5DF0`) to carry the occupancy bit over. The `try_move` sink is **gone**, `simstat.stalltm = 0` (`0x2CC88`) is in, and as of this revision so is the routine's own answer: `0` at `0x2CF78` and the rest, `(BYTE) -1` at `0x2CFA2` after `tnkmov()` and the two register writes. That answer is what `chg` is or-ed with. The one seam left is `simsfx()`. |
| The battlefield | **verified, implemented, tested** | `fldmap[64][64]` at A5 `-23402`, and in CODE 2: `onmap` `0x510A`, `fldclr` `0x5182`, `clrtnks` `0x505A`, `tnkat` `0x545C`, `fldset` `0x558E`, `tnkmov` `0x5DF0`, `explode` `0x5F34`, `fldok` `0x63BE`, `fldocc` `0x6BDE`; `tnkhere` `0x2A976` in CODE 7. Each matched against `onmap.c`, `fldclr.c`, `clrtnks.c`, `tnkat.c`, `fldset.c`, `tnkmov.c`, `explode.c`, `fldok.c`, `fldocc.c`. `terrtyp[96]` (A5 `-740`) is in by raw code. Seams: every repaint the originals end with — `fldrdw()` from `fldset`, `mapcell()`/`drwdisp()`/`fldvis()`/`shwtank()`/`delay()` from `tnkmov`. |
| Scanner lock tracking | **verified, implemented, tested** | `0x2CA42` = `scnlock.c` `scnlock`, disassembled line by line (the audit tabulates it). Register 59 carries the scan mode in its high nibble and the locked tank in `FT_WHO`; a clear register answers 0 and costs nothing. The switch at `0x2CA76` (jump-table entry 3, inline table bounds **2..2**) has one case, `LK_ENEMY`, so a `SCAN FOR OBJECT` lock and every other mode fall to the default and use the OBJ record. Four refusals — `FT_TANK` set, an empty type register, a dead tank, a blocked line — all go through `unlscn()` (`0x2C992`), which clears register 59 and charges `CY_LOCK` **only if** `tr_spcl[SI_LOCK]` is set. Otherwise the square goes into `slot - 3` and `slot - 2` as **direct** stores (`0x2CB0A`, `0x2CB18`) and `calcdir()` points the head (`0x2CB8C`). |
| The scan distances | **verified, implemented, tested** | `0x2CFA8` = `tnkdist.c` `tnkdist`. Eight `(X, Y, DIST)` triples through `distreg[]` (A5 `-59`), the Chebyshev distance from registers 22 and 23, zero wherever the X register is zero, all of it through `INVGet`/`INVSet` — `abs()` is jump-table entry 365 (`0x14DE4`) and `max()` entry 386 (`0x14DC2`), with the **column** difference pushed first. **Evidence limit:** the Macintosh pins the shape — a `BYTE` array walked to its zero, each entry's X at `- 2` and Y at `- 1` — but the eight values could not be read out of `../OMEGA_flat.bin`, because the A5 initialised data is a separate DATA resource. **Retired by the firing revision:** that resource is extracted beside the image, as `../files/omega_extract_all/other/DATA_0.bin`, and `distreg[]`'s nine bytes `07 0b 0f 1f 23 32 36 2c 00` occur in it exactly once, at `0x123B`. The values are the ST's and the Macintosh now says so too. |
| Sight geometry | **verified, implemented, tested** | `cansee.c` is six routines and the Macintosh keeps them in the ST's order: `fldclip` `0x2A6EE`, `stepto` `0x2A742`, `stpline` `0x2A79E`, `cansee` `0x2A8F4`, `tnkhere` `0x2A976`, `calcdir` `0x2A9D6`. **All six are now in**: `fldclip` came with firing, which is its other caller, and is twelve instructions that clamp each axis to 0..`MAPLAST` on its own. Note what it is *not* — it asks nothing about the grid, so a FIRE off the board is not refused, it is aimed at the edge square. `cansee`'s loop steps **before** it judges, so the square it starts on is never tested — a tank in a wood sees out of it — and `stpline` walks in from the destination, rounding the minor axis towards it, which makes `cansee` **asymmetric**: A can see B while B cannot see A. Both are deliberate and pinned. |
| The `chg` flag | **verified, implemented, tested** | `0x2D496`..`0x2D4CA`. `chg` is one byte of `simexec`'s own frame (`fp@(-2)`), live across every tank of every pass of one call. It is written **only inside** the scanner gate and OR-ed into unconditionally (`orb %d0,%fp@(-2)` at `0x2D4A2`), so **the original reads it before it is written** — reproduced, and deliberately not initialised here either. It cannot be observed: the gate on `tnkdist()` repeats the same two scanner tests that gate the write, and nothing between them can turn a failing test into a passing one. `test_chg_is_read_before_it_is_written_on_purpose` names it; `test_nothing_changed_means_no_distance_refresh` shows that a working scanner that finds nothing writes its own 0 rather than reading stale. |
| Firing | **verified, implemented, tested** | `0x2B04C` = `dofire.c` `dofire`, disassembled line by line. Two `usefuel()` charges **before** anything is tested; then four refusals that spend nothing more and leave the stall counter alone — weapon at `DMG_MAX` (`0x2B05C`, signed `cmpib`/`bge`, so 99 still fires), no weapon part (`0x2B06A`), a dry tank (`0x2B076`) and **its own shield up** (`0x2B082`). Then `simstat.stalltm = 0` (`0x2B08A`), the `tr_wait` charge from the switch at `0x2B09C`, `fldclip()` on dofire's **own** two parameters (`0x2B112`, two `pea`s), the four-step walk, `tnkfire()` (`0x2B19A`, jump-table entry 88 = `0x57C0` in CODE 2, a seam) and then `hittnk()` or `hitfld()` on the same `FM_TANK` bit the walk broke on. Its seven callers are in as of this revision; see the FIRE-statement row below. |
| Weapon range | **verified, implemented, tested** | **The four squares are a cap, not a test.** `clrw %fp@(-10)` at `0x2B120` and `cmpiw #4,%fp@(-10) / blts` at `0x2B182`: the walk runs at most four `stpline()` steps and then fires at wherever it got to. A FIRE ten squares away lands four squares along the line, at full cost and with no refusal — the `WITHIN` / `BEYOND WEAPON RANGE` opcodes test the same 4 from the other side, and neither is reconstructed. A target inside four is reached and the spare iterations write nothing, because `stpline()` returns untouched once the walk has arrived — which is also why **firing at your own square shoots yourself**. |
| Weapon classes | **verified, implemented, tested** | The switch at `0x2B09C` is the dense form, bounds 1 and 8: weapons **1, 2, 3 and 8** cost `CY_SHELL` 50 and fire shot kind 0, **4 and 5** cost `CY_BEAM` 30 and fire kind 3, **6 and 7** cost `CY_GAUSS` 40 and fire kind `wpn - (WP_GAUSS - SH_GAUSS)`, which is 1 and 2. The nuke sharing an arm with the three shells is the entry no reading of the weapon list would predict. The default displacement jumps past both arms, so a weapon part outside 1..8 — only reachable from a corrupt `.TNK` — leaves `tr_wait` and the shot kind as the frame found them; that arm is reproduced and is **untestable**, and is said so in the code. |
| What a hit does | **verified, implemented, tested** | `0x2A56A` = `usefuel.c` `hittnk`. `tnkhere()` names the target; the five rows of `hitdmg[]` for the **firing** tank's weapon go into registers 17, 25, 24, 28 and 4 in that order, each through `tnkhurt()`, and each shifted right by `shldsft[wpn]` when the **target's** shield is up — once per row, as the image asks it. A square with no live tank is reported through `Error()` and **looked up again** (`0x2A5BC`), which answers the same -1; all five rows then run anyway with a tank of -1, damaging nothing but still spending five rolls of `rand()`. Reproduced, because the generator is shared. |
| What a round does to terrain | **verified, implemented, tested** | `0x2A64A` = `usefuel.c` `hitfld`. Classes `TT_WALL` and `TT_WATER` are left alone — tested for **equality** at `0x2A670` and `0x2A680`, so a wall is the one thing a round neither passes nor marks. The switch at `0x2A688` is the **sparse** helper (`jsr %a5@(42)`, entry 1): a count of three, a default displacement and three (displacement, value) pairs, each relative to its own word, which resolves 83 to `0x2A6A0`, 90 and 91 both to `0x2A6CA` and the default to `0x2A6D2`. Code 83 becomes 84 and wipes a side's `tmlive[]` word; 90 and 91 become 52, which `terrtyp[]` makes water; everything else becomes `TR_CRATER`. **This is `tnkmove`'s broken HQ line written correctly** — see the defect list. |
| The hit tables | **verified, implemented, tested** | `hitdmg[5][8]` A5 `-574` (the row scaled by `asll #3` at `0x2A5E4`, which is what fixes the stride at eight), `hitreg[5]` A5 `-534`, `shldsft[8]` A5 `-592`, all read by raw index. **The evidence limit the scanning revision recorded is lifted.** The values are not in `../OMEGA_flat.bin`, but they are in `../files/omega_extract_all/other/DATA_0.bin`, the game's DATA resource: `shldsft`, `clsred`, `hitdmg` and `hitreg` sit there as one contiguous 63-byte run at `0x102A`, whose internal spacing (8, 10, 40) matches the four A5 offsets (-592, -584, -574, -534) exactly, and each matches the ST byte for byte and occurs exactly once in the resource. `distreg[]`'s nine bytes are there too, at `0x123B`, which retires that limit as well. The resource is **not** a flat A5 image — the 30-byte `tkclock[]` gap between `cpuspd[]` and `shldsft[]` is only two bytes in the file — so file offsets do not map to A5 offsets by one constant; the corroboration is the contiguous runs and their internal spacing. |
| The seven FIRE statements | **verified, implemented, tested** | `recon/omega/fireops.c`'s seven FIRE forms, all seven now in: `firobj` `0x2B30C` (optab 3), `firetnk` `0x2B3A0` (30), `firexy` `0x2B414` (53), `firetdr` `0x2B3C0` (90), `firscn` `0x2B34C` (91), `firobs` `0x2B32C` (92), `firehq` `0x2B2EC` (99). None tests anything, charges anything or writes a register: every refusal and every cost is `dofire()`'s. Four hand over a stored square (registers 6/5, 10/9, 14/13, 43/42, read DIRECTLY and sign-extended, and the X register pushed first so it is the SECOND parameter) and **nothing checks that anything was ever scanned** — a pair still at `(0, 0)` aims the round at the board's corner. The two direction forms build a square four along a heading (register 1 the scanner head, 19 the hull) out of `simdrow[]`/`simdcol[]`; the `* 4` is `fireops.c`'s own literal and not `dofire`'s walk cap, though the two agree. `firexy` fetches the **column** first — see the row below. Each handler's optab slot is read out of the Macintosh `optab[]` itself, not assumed. |
| `optab[]` itself | **verified** | 108 longs at A5 `-524`, indexed `asll #2` at `0x2D450`, every long a jump-table pointer — so `../omega_symbols.txt` numbers them and **`optab[i]` is jump-table entry 505 + i**. Entry 505 `0x2C51C` is `RESUME` (slot 0), entry 612 `0x2B204` is `opbreak` (slot 107) and entry 613 is outside the table: 108 entries exactly. All nineteen `fireops.c` statements land on their declared slot, as do `0x2C36A`/`0x2C34A` (1, 2), `0x2C8BA`/`8D4`/`8EE` (5..7), `0x2C53A`/`554`/`56E` (21..23), `0x2C992` (25, `unlscn`), `0x2C384`/`0x2C286` (77, 78) and `0x2B490`/`4A6` (104, 105). A slot number in this directory no longer rests on the ST source alone. |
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
| Opcode handlers | **39 of 108** | This revision adds **six**: slots 38, 62, 80, 88, 106 and 107 (`26 3E 50 58 6A 6B`), the last of `fireops.c`'s nineteen statements. Slots 89, 104 and 105 were already implemented and were re-derived and corrected rather than added. Implemented: `01 02 03 05 06 07 0A 0D 14 15 16 17 1E 24 25 26 31 32 33 34 35 36 37 3A 3E 40 4D 4E 50 58 59 5A 5B 5C 63 68 69 6A 6B`, plus `10 11 1F 20` as no-ops. Four of the six live in `omega_ccl_execute_opcode()` because they only touch registers and the special-item array; BEEP and BREAK are reached through the scheduler in `src/simulation.c` like the FIRE and scan statements, because they are gated on `simcur == curtank` and so need the roster and the display. In the original all 108 are one `optab[]` and that split is the host's. The full 108-entry table, with statement text and cooldowns, is in `../OMEGA_Bytecode_Reference.md`. |
| Known original defects | preserved where applicable | `10`, `11`, `1F`, `20` leave their labels unconsumed — confirmed on both platforms (`recon/omega/simthen.c` for the fuel pair, `ifops.c` and `ifnot.c` for the weapon pair). `66`, `67` branch inside a loop and then advance the PC by 2 anyway (`simthen.c`), still untested here. `58` clears ten registers where `COPY` copies eight, destroying `KITSLEFT` and `REMOTESLEFT` (`fireops.c`) — not implemented here at all. **From the map revision:** `tnkmove`'s `t == TR_HQ` test can never match, because `t` holds the terrain *class* by then and not the code — the Macintosh compares 83 against the frame slot at `-8` at `0x2CEBA`, the same slot the switch dispatched on at `0x2CD82`. A crushed headquarters therefore becomes crater 79 like any other building and `simstat.tmlive[]` is left alone. Reproduced deliberately and pinned by `test_crushed_hq_becomes_a_plain_crater`. **From the scanning revision:** `cansee()` (`0x2A8F4`) is not symmetric — `stpline()` (`0x2A79E`) walks in from the destination and rounds the minor axis towards it, so one tree can leave A able to see B while B cannot see A. Reproduced and pinned by `test_cansee_is_not_symmetric`; `scnlock()` asks it watcher-to-target, which `test_scnlock_asks_whether_the_watcher_can_see_the_target` pins. And `simexec`'s `chg` is read before it is written (`0x2D4A2`) — reproduced, unobservable, and named by `test_chg_is_read_before_it_is_written_on_purpose`. **From the firing revision:** nothing new, and that is the finding — `hitfld()` (`0x2A64A`) turns out to be the *correct* twin of the crushed-HQ line, so a headquarters that is shelled really does fall and wipe its side out while one driven over does not; both are now in and `test_hitfld_shells_the_headquarters_down` sits beside `test_crushed_hq_becomes_a_plain_crater`. Two further original behaviours are reproduced without being defects: a tank can shoot **itself** by firing at its own square (`test_firing_at_your_own_square_hits_yourself`), and `hittnk()` on an empty square reports the miss, asks the same question again, and then runs all five rows with a tank number of -1, spending five rolls of `rand()` on nothing (`test_hittnk_on_an_empty_square_still_runs_its_five_rows`). **From the FIRE-statement revision:** no new defect either, and a third behaviour of the same kind — a FIRE form whose register pair was never written aims the round at the board's top-left corner, because the handler is three instructions and a call with no test in it and `dofire()`'s four refusals are about the weapon and the tank, never about the square (`test_a_fire_form_with_nothing_scanned_aims_at_the_corner`). |
| Tank and file formats | draft, **known wrong** | `../files/omega_src/file_formats.c` has the drive-system and fuel-cell bytes swapped in both the `.TNK` and `.DSN` headers and misreads the file-length word. The corrected layouts, with evidence from Macintosh files, are in `../OMEGA_Bytecode_Reference.md`. `Scripts/Tank_reader.py` is a working reader and decodes all 22 Macintosh tank files. |
| Simulation | partly reconstructed | The scheduler, the whole mover, the fuel model, the battlefield, `tnkhurt()`, deaths, the stall counter, the pass's own scanning, the whole of what a round does, the whole of what a sweep does and now **the end of a battle and its scoring**. `recon/omega` has the lock statements, the Jammer, the Listener and the remote scanners byte-identically for the ST; each can be lifted and then confirmed at its Macintosh address, as these slices were. |
| Rendering, UI, sound | not started | Needs resource-by-resource analysis. The Macintosh art (`.TLB`) is genuinely new; the `.CTL` set is near-identical to the ST tile libraries. |

## What a battle pass still does not do

Measured against `recon/omega/simexec.c`, the one file the scheduler is a
reconstruction of. The fuel model closed one of these, the map revision two
more, the death revision two, the scanning revision the first and the firing
revision the third; what is left of a pass is **the 69 opcodes that are not
implemented**, and the reconstruction does not claim otherwise. Note that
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
2. **Locks.** `LOCK` / `UNLOCK SCANNER` as opcodes (optab slots 24 and 25),
   the Listener and the Jammer (`lokscan.c`, `jamscan.c`), and remote
   scanners. `R_SCANLOCK` itself is now in, and so is `unlscn()`
   (`0x2C992`) — it is slot 25's body as well as `scnlock()`'s helper, but
   the opcode table here does not reach it.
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
   now order a round. `tnkfire()` (`0x57C0`, CODE 2, entry 88) is the one seam
   left in firing and is a sink here, not a stub.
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
   **The one gap this left is not in `fireops.c`:** `oprot` and `opturn` both
   reach `tnkrot` (`0x5B42`, CODE 2, entry 102) -- `opturn` by way of
   `tnkturn` (`0x5BF4`, entry 92), which calls it whenever its third argument
   is non-zero, and `opturn` always passes `(BYTE) -1` -- and `tnkrot`'s
   closing `INVSet(tank, 62, dir)` at `0x5BDE` is **outside** its drawing
   guard, exactly as `doscan`'s call site shows. So the ten TURN/ROTATE
   statements and the two ALIGN forms should every one of them write
   `R_DRAWDIR`, and none of them does: `turn_tank`/`turn_scanner` live in the
   VM layer, which has no `INVSet`. Closing it means moving the two movers
   into `src/simulation.c`, which would touch the already-landed TURN and
   ROTATE statements, so it is reported rather than done.
4. ~~**Damage.**~~ **Done.** `tnkhurt()` (`0x2A4B8`) and `clsred[]` are in,
   wired to the mover's collision and terrain outcomes exactly as
   `tnkmove.c` wires them. `TREADDAMAGE`, `WEAPDAMAGE` and `SCANDAMAGE` are
   now reachable from play: a wall is the one terrain that touches the last
   two, and enough wall hits immobilise a tank, which is what
   `test_wall_damage_eventually_immobilises_the_tank` walks through. `hitdmg[]`,
   `hitreg[]` and `shldsft[]` came in with firing, so nothing is missing here
   any more.
5. ~~**Deaths.**~~ **Done.** `simkill()` (`0x2C9B0`) runs at the end of every
   productive pass (`0x2D4E4`), turns a `DEAD_HIT` tank into `DEAD_GONE`,
   wrecks its square through `explode()` (`0x5F34`, CODE 2) and books it out
   of `tmlive[]`/`killist[]`/`numlive` if it was still operational. The two
   readers of `R_ISDEAD` still differ on purpose and both are in as they are:
   `tnkat()`/`tnkhere()` skip a tank only when the register is **negative**,
   so a `DEAD_HIT` tank still blocks its square until the sweep, while the
   scheduler skips any non-zero one, so it stops running at once.
   `OmegaSimTank::dead` is **gone** — death is the register. Running out of
   fuel is still not death: it books a tank out and leaves it running.
   What is left of deaths is the **SELF DESTRUCT opcode** (`recon/omega`'s
   `scnfor.c` `selfdst`, opcode 4), the register's third writer, which is not
   implemented, and `explode()`'s animation, which is rendering.
6. ~~**The map.**~~ **Done.** `fldmap[]`, `terrtyp[]`, `fldset()`, `onmap()`,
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
7. ~~**The stall counter.**~~ **Done.** `simstat.stalltm` (A5 `-846`) is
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
8. **Between battles.** What is left past the end of a battle, and all of it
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

# Ghidra truth audit — reconstruction core

**What this covers.** Every claim `reconstruction/src` makes about the
Macintosh original: which behaviours were recovered from the binary, which are
host adaptations, and which were guessed.

**What it is based on.** The original audit (2026-09-15) was written from the
Ghidra decompilation of `OMEGA_flat.bin` alone. This revision re-checks it
against two further sources: direct 68000 disassembly of `OMEGA_flat.bin`
(`m68k-elf-objdump -D -b binary -m m68k:68000 --start-address=...`), and
`recon/omega/`, the byte-identical C reconstruction of the Atari ST
`OMEGA.PRG`. See `../OMEGA_Extraction_Report.md` for why the ST C is admissible
evidence about the Macintosh: the two binaries are the same C program.

**How much is verified.** Every address in the tables below has been
disassembled and matched against its ST counterpart. That turned three of the
audit's "inferred" items into facts and turned up **five defects in the
reconstruction** that the decompilation had hidden. A later pass added the
fuel model the same way — `usefuel` at `0x2A3C6`, the two shield opcodes and
the scheduler's two fuel points, each disassembled and matched line for line
before it was written; that pass is in its own section below. Those are in their own
section; they are code bugs, not documentation nits. The battlefield, the
mover's full decision and `tnkhurt()` were added after that, on the same
footing and in their own two sections; they found no further defect in `src/`,
but they did establish that the battlefield engine is in CODE 2 and they
reproduce one more original bug. Deaths and the stall counter came next, in
their own section: `simkill` (`0x2C9B0`), `explode` (`0x5F34`, in
CODE 2), the sweep's call site (`0x2D4E4`), `simstat.stalltm` and `simover`
(`0x2D540`), each disassembled and matched before it was written. The
scanning half of a pass came after that: `scnlock`
(`0x2CA42`), `tnkdist` (`0x2CFA8`), `cansee` (`0x2A8F4`), `stpline`
(`0x2A79E`), `unlscn` (`0x2C992`) and the pass wiring at `0x2D480`. It found
no defect in `src/` either, reproduces two more of the original's own, and
recorded the first **limit of evidence** this audit had to state: one
table's contents are not in the image at all. Deaths removed the last piece of host
machinery standing in for original state — `OmegaSimTank::dead`.

**Firing came next**: `dofire` (`0x2B04C`),
`hittnk` (`0x2A56A`), `hitfld` (`0x2A64A`), `fldclip` (`0x2A6EE`) and the
three tables a hit is computed from. It found no defect in `src/` either. It
**retires** the limit of evidence above — the A5 initialised data is not in
`OMEGA_flat.bin`, but it *is* in the DATA resource extracted beside it, and
every table this directory carries can be checked there. And it settles the
other half of a pair the map revision opened: `hitfld` is the crushed-HQ line
written *correctly*, so both behaviours are now in, with a test each.

**The seven FIRE statements came after that**: `firobj`
(`0x2B30C`), `firetnk` (`0x2B3A0`), `firexy` (`0x2B414`), `firetdr`
(`0x2B3C0`), `firscn` (`0x2B34C`), `firobs` (`0x2B32C`) and `firehq`
(`0x2B2EC`) -- the first opcodes this directory has added in three revisions,
taking it from 20 of 108 to 27. It found no defect in `src/` either. Its two
general results are worth reading even if the statements are not: **`optab[]`
can be read out of the image**, because `optab[i]` is jump-table entry
505 + i, so no slot number here rests on the ST source any more; and
**`simdrow[]`/`simdcol[]` are confirmed from the DATA resource**, which also
shows how to disambiguate a table whose bytes occur twice.

**The rest of `fireops.c` came last and has the final section**: the nine
statements the FIRE and DETECT work left behind -- `algntnk` (`0x2B1CA`),
`comcpy` (`0x2B266`), `algnscn` (`0x2B1DE`), `comclr` (`0x2B236`), `getdist`
(`0x2B434`), `getrand` (`0x2B490`), `getrndt` (`0x2B4A6`), `opbeep`
(`0x2B1F2`) and `opbreak` (`0x2B204`) -- plus the two rotation routines the
ALIGN forms reach and Origin's `abs`, `max` and `rand`. With them every one of
the module's nineteen statements is in, and the directory goes from 33 of 108
opcodes to **39** while the suite goes from 134 to **146**. It **found one
defect in `src/`** and one gap beside it, both in code earlier revisions
landed: GET RANDOM could roll **100** where the original tops out at 99,
because the handler passed `rand()`'s own argument to a seam whose contract is
0..limit inclusive; and the VM's random seam was never wired to the
simulation's `rand()`, so neither GET RANDOM form could run inside a battle at
all. Four more results are worth reading even if the statements are not:
**`getdist`'s operand order is settled from the instruction stream**, the
first operand being the column, pinned against the double swap that cancels
out; **the `oprot` asymmetry holds on the Macintosh**, read off the two
routines side by side -- turning the scanner needs the WEAPON and turning the
hull needs the TREADS, and neither routine looks at the scanner's own damage
register; **`comclr` wipes the repair kits and the remote scanners**, the
shipped game's bug, reproduced and pinned; and **`simrun` and `simstep` are no
longer provisional spellings** -- `0x27A1E` reads `simstep` back out of the
very menu item BREAK ticks. It also found **one gap it is reporting rather
than closing** -- `tnkrot`'s `R_DRAWDIR` write is missed by all twelve
heading statements -- and **three comment errors in `recon/omega/`**, reported
and not edited. (The `R_DRAWDIR` gap was closed by the heading revision; the
count of heading statements is **thirteen**, not twelve, and all three comment
errors have since been corrected. See `RECONSTRUCTION_STATUS.md`.)

**Scoring a battle came before that**: `endbatl`
(`0x2D56A`), the driver `simidle` (`0x26D36`) that is its one caller, and
Origin's own `memchr` (`0x15036`) underneath it. It found no defect in `src/`
either, and it adds **no opcode** -- `endbatl` is not a handler and has no
`optab[]` slot -- so the directory stayed at 33 of 108 while the suite went
from 127 to 134. Three results are worth reading even if the scoring is not:
**the `memchr` this game links is not the one in `<string.h>`** -- it takes a
length second and answers an index, and a reconstruction written against the
standard function ranks every tank wrongly; **the four A5 offsets `endbatl`
touches confirm `commons.h`'s whole `simcpu` record**, which until now this
directory had only needed the first byte of; and **a stalemate pays nobody
against the same `STALL_MAX` that declared it a stalemate**, so one number
does both jobs. It also found **two comment errors in
`recon/omega/endbatl.c`**, reported and not edited.

**The sweep engine came before that again**: `doscan` (`0x2AB06`)
and the six statements over it -- `detobs` (`0x2B2BC`), `scnehq` (`0x2C5F2`),
`scnobj` (`0x2C602`), `dettnk` (`0x2B2DC`), `detscn` (`0x2B2CC`) and `scnenm`
(`0x2C612`) -- plus `rdscan` (`0x26E16`) and the `SCANTBL.DAT` ray book, taking
the directory from 27 of 108 opcodes to 33. It found no defect in `src/`
either. Four results are worth reading even if the engine is not:
**`SCANTBL.DAT` is byte-identical on every platform the game shipped on**, so
the one data file this slice needed did not have to be re-derived at all;
**registers 2 and 3 were settled from `batlset` rather than from the ST
module's local names**, which read backwards; **a DETECT is not a scanner
statement** -- every refusal in the engine is inside the scan arm, so it
answers on a wrecked scanner and a dry tank; and **`R_DRAWDIR` is written on
every sweep**, by `tnkrot`'s own closing `INVSet`. It also found **two comment
errors in `recon/omega/tnkrot.c`**, reported and not edited.

**The last two slots closed the table**: `ifadd`
(`0x2BE34`, slot 66) and `ifsub` (`0x2BE7E`, slot 67), with the evaluator all
three comparison forms share, `oprel` (`0x2A336`), decoded switch table and
all. They take the directory from 106 of 108 opcodes to **108 of 108** and
the suite from 222 to **228**, and they are the first statements since the
`fireops.c` revision to find a defect in `src/` — **two of them, and both in
the slot-64 handler rather than in the new pair.** Both are things *this
document already had right*: the "Items the previous audit listed as
inferred" section has said since 2026-09-15 that `0x2A336` "masks both
operands with 255" and that "the default at `0x2A3C0` returns 0", and the
code was never brought into line with either. The handler compared both
operands unmasked, so a sum that runs past a byte did not wrap, and it
stopped the pass with a bad-relation error where the original answers FALSE
and steps the label. **An audit finding that is not carried into the code is
not a finding**, which is the general result of this revision and the reason
it is stated here at the top. Three more are worth reading even if the two
statements are not: **the two releases agree on the evaluation order** of
both right-hand operands, left to right, so `ifsub`'s minuend is the operand
fetched first on both and the ST's two-byte smaller `ifadd` frame is the only
trace of the C-source asymmetry; **`ifadd`'s order is inert** and is named
rather than claimed; and **seven optab handlers read a raw byte, not one**,
counted by enumerating the idiom in the image — which corrects a claim this
document made about slot 94. It also found **two comment errors in
`recon/omega/ifrange.c`**, reported and not edited.

**The tactical viewport came last of all, and it is the first work here
outside the simulation proper**: `vwtop` (`0x51F6`), `vwleft` (`0x51E0`),
`inview` (`0x5134`), `fldvis` (`0x542E`), `fldxy` (`0x5250`), `fldin`
(`0x5636`), the option word behind them (`optinit` `0x5034`, `optchk`
`0x5060`, `optset` `0x5098`), `setclip`'s own clamping (`0xA930`), `sndfx`
(`0x4EA4`) and Origin's `max` (`0x14DC2`). It adds **no opcode** -- none of
the twelve is in `optab[]`, so the directory stays at **108 of 108** -- and
takes the suite from 228 to **241**. It found **no defect in `src/`**. It is
deliberately **NOT a renderer**: what went in is the arithmetic the simulation
turns on, and the scaler, the display size, the repaints and the sound samples
are named seams. Five results are worth reading even if the geometry is not:
**the window is clamped at the near edge only**, so it runs off the map's
bottom and right and the far clamp is the one "correction" a reader will make;
**`fldvis` answers 0 for every square on the board while `OPT_NOGRAPH` is
set**, which is the single routine the whole "a headless reconstruction is the
original with animation off" argument rests on, and `tnkfire` consults it
directly at `0x5A70`; **`optinit` leaves that bit CLEAR**, so the equivalence
is with the original as the PLAYER sets it and not as a battle starts;
**`sndfx`'s answer has exactly one reader in either image and it is
unreachable headless twice over**, which is named as a seam rather than
claimed as a rule; and **Origin's `max` was finally read** -- the Macintosh
returns the FIRST argument on a tie and committed `recon/omega/minmax.c`
spells it the other way, a difference that is unobservable because a tie means
equal values, so the long-standing guardrail is true of the Macintosh and is
named inert rather than tested. It also found **four comment errors in
`recon/omega/`** -- in `tnkmov.c`, `clrdest.c`, `sndfx.c` and `fldvis.c` --
reported and not edited.

**Addresses** are offsets into `OMEGA_flat.bin`. The ones in the first table
are in CODE 7 (flat base 0x26000). The battlefield slice added later is
**not**: the Macintosh build put the battlefield engine in CODE 2 (flat base
0x1000), and CODE 7 calls into it through the A5 jump table. Those addresses
are in their own table below, with a note on how they were resolved.

---

## Directly verified against the Macintosh code and the ST source

Each row was disassembled for this revision and compared statement by
statement with the named ST module.

| Behaviour | Macintosh | Atari ST counterpart | Result |
|---|---|---|---|
| Operand decoding | `0x2A1E8` | `operand.c` `opval` | identical, including reading user variables 32..47 out of bounds without a check |
| Assignment store | `0x2A24C` | `operand.c` `opset` | identical: clamp 0..100, destination masked to 5 bits, written to register 66 + n |
| Big-endian label read | `0x2A28A` | `operand.c` `oplab` | identical |
| Comparison | `0x2A336` | `operand.c` `oprel` | identical, **and readable** — see below; the last-two revision decoded the switch table itself and found that `src/` had followed neither the byte mask nor the false-by-default arm |
| Fuel spend | `0x2A3C6` | `usefuel.c` `usefuel` | identical, statement by statement — see below |
| `LOWER SHIELD` | `0x2C286` | `movshld.c` `lowshld` | identical: the charge first, then the Shield item at tank + 21, register 60 cleared and 5 cycles. It does **not** test fuel |
| `RAISE SHIELD` | `0x2C384` | `movshld.c` `raishld` | identical: the charge first, then the Shield item *and* fuel (tank + 88), register 60 set and 10 cycles |
| One-square step | `0x2A742` | `cansee.c` `stepto` | identical: each axis moved one square toward the destination independently, by address |
| Direction decision tree | `0x2A9D6` | `cansee.c` `calcdir` | identical, including North for the same square |
| Scanner turn body | `0x2AA5A` | `oprot.c` `oprot` | identical: cooldown 16, then guards on weapon damage < 100, weapon part present and fuel remaining — the original's odd choice of the *weapon* to gate a scanner rotation is present on the Mac too |
| Tank turn body | `0x2AAAE` | `oprot.c` `opturn` | identical: cooldown 16, guards on tread damage, drive part, fuel |
| `DO` push and overflow shift | `0x2B4BE` | `branch.c` `opcall` | identical, including moving 32 bytes where 28 would do; the oldest frame is discarded and the depth stays at 8 |
| `DO <label>` | `0x2B530` | `branch.c` `opdo` | identical |
| Branch / gosub on bit 15 | `0x2B53E` | `branch.c` `branch` | identical |
| `THEN` PC handling | `0x2B572` | `simthen.c` `simthen` | identical |
| `IF TANK IS FACING` helper | `0x2B58A` | `simthen.c` `facing` | identical, `dirto(TANKY, TANKX, row, col)` |
| Distance, random | `0x2B434`, `0x2B490`, `0x2B4A6` | `fireops.c` `getdist`, `getrand`, `getrndt` | Chebyshev distance into register 41; `rand(99)+1` and `rand(n)+1` into register 45 |
| General conditional | `0x2BDF6` | `ifrange.c` `ifrel` | identical operand / operator-byte / operand order |
| Assign, add, subtract | `0x2C120`, `0x2C148`, `0x2C17C` | `asgops.c` `opasgn`, `opadd`, `opsub` | identical |
| Move destination | `0x2C2A8` | `movshld.c` `setdest` | identical — and it settles the X/Y question, see below |
| `MOVE BACKWARD` / `FORWARD` | `0x2C34A`, `0x2C36A` | `movshld.c` `movback`, `movfwd` | identical, including `(dir + 4) & 7` for backward |
| `RESUME` (return) | `0x2C4EE` | `repops.c` `opret` | identical |
| `RESUME` (end of program) | `0x2C51C` | `rotscn.c` `opresum` | identical; **this handler was not in the previous audit** |
| Scanner rotate operand forms | `0x2C53A`, `0x2C554`, `0x2C56E` | `rotscn.c` `rotlft`, `rotrgt`, `rotdir` | identical |
| Tank turn operand forms | `0x2C8BA`, `0x2C8D4`, `0x2C8EE` | `turntnk.c` `turnlft`, `turnrgt`, `turndir` | identical |
| Death sweep | `0x2C9B0` | `simkill.c` `simkill` | identical, statement by statement — see its own section below |
| What a wreck leaves | `0x5F34` | `explode.c` `explode` | identical in its map half; CODE 2, jump-table entry 82 |
| End-of-battle test | `0x2D540` | `simctl.c` `simover` | identical, five words of simstat in the same order |
| Battle scoring | `0x2D56A` | `endbatl.c` `endbatl` | identical, statement by statement — see its own section below. Reconstructed as of this revision |
| The battle driver | `0x26D36` | `simchar.c` `simidle` | identical in its scoring half -- `simexec()`, `simover()`, `endbatl()`, `batlcur` -- which is all that is reconstructed; the rest is screen and file work |
| Origin's `memchr` | `0x15036` | `mem.c` `memchr` | identical, and **not** the C standard's: `(p, n, c)`, answering an index. Jump-table entry 369 |
| Keyboard hand-off | `0x2D502` | `simctl.c` `setkey` | identical; `simstat.simkey` is A5 `-832`. UI, not reconstructed |
| Bounded tank pick | `0x2D510` | `simctl.c` `picktnk` | same shape; UI, not reconstructed |
| Scanner lock tracking | `0x2CA42` | `scnlock.c` `scnlock` | same call site and guard |
| One-tile mover | `0x2CBE8` | `tnkmove.c` `tnkmove` | identical, all 1212 bytes' worth of structure — see its own section below |
| Damage | `0x2A4B8` | `usefuel.c` `tnkhurt` | identical, statement by statement — see below |
| Live-tank scan | `0x2A976` | `tnkmove.c`'s coined `tnkhere` | identical: the same three `INVGet` tests as `tnkat`, but the number itself and -1 for none |
| Round on a tank | `0x2A56A` | `usefuel.c` `hittnk` | same shape, **not** reconstructed: `tnkhere()` then the `tank < 0` arm |
| Round on terrain | `0x2A64A` | `usefuel.c` `hitfld` | same shape, **not** reconstructed: classes 6 and 2 refused, then a switch on the terrain code in `fp@(-2)` |
| Register read / write | `0x83AC`, `0x8410` | `invget.c` `INVGet`, `INVSet` | identical, including the sign-extending `moveb %a1@(70),%d0 / extw` |
| Random | `0x2EAAC` | `rand.c` `rand` | identical: the `n <= 1` shortcut, `lim = (0x3fffffff + n) / n`, the 27941 step (`0x6D25`) and the masked quotient |
| Scanner distance refresh | `0x2CFA8` | `tnkdist.c` `tnkdist` | same guard |
| Scheduler | `0x2D33E` | `simexec.c` `simexec` | identical, including the uninitialised read of `chg` |

The interpreter's function table is 108 entries, reached through A5 at
`-524`; the bound `cmpib #108` is at `0x2D410`. That matches
`recon/omega/opcodes.h`'s `NOPCODE`.

## Items the previous audit listed as inferred — now settled

* **The direction-vector tables.** The previous audit said the X/Y tables used
  by `0x2C2A8` "are zero in the flattened image" and had to be inferred. They
  are absent, not zero: `OMEGA_flat.bin` contains the CODE resources only, so
  the whole A5 world — `DATA` (4718 bytes), `ZERO` (1392) and `STRS` (13250) —
  is missing from the file. The two tables are at A5 `-772` (row step) and A5
  `-756` (column step), sixteen bytes apart, and they are
  `recon/omega/operand.c`'s `simdrow[] = {-1,-1,0,1,1,1,0,-1}` and
  `simdcol[] = {0,1,1,1,0,-1,-1,-1}`. The reconstruction's inferred values were
  right; how it uses them was not.
* **The comparison switch.** The previous audit said `ccl_compare`'s
  "A5-relative switch targets are unavailable in the flattened image" and that
  the operator codes had to be correlated from `.DSN` source against `.TNK`
  output. They are readable. `0x2A336` masks both operands with 255, calls the
  switch helper through A5, and is followed by an inline jump table at
  `0x2A34E` with bounds `0x0000`/`0x0005`; the six case bodies at `0x2A360`,
  `0x2A370`, `0x2A380`, `0x2A390`, `0x2A3A0` and `0x2A3B0` use `seq`, `sne`,
  `slt`, `sgt`, `sge`, `sle`, and the default at `0x2A3C0` returns 0. So the
  codes really are `=`, `<>`, `<`, `>`, `>=`, `<=` — the correlation reached
  the right answer, and it no longer rests on correlation. **The last-two
  revision decoded the inline table displacement by displacement** (bounds
  `0000 0005`, default `006e`, cases `000c 001a 0028 0036 0044 0052`, each
  relative to the word that follows its own) **and found that `src/` had
  acted on neither half of this bullet**: it masked nothing and it returned an
  error where the default returns 0. Both are now fixed and pinned; see that
  revision's own section. The lesson is recorded there and is worth repeating
  here — a reading that stops at this document and never reaches the code is
  not a finding.
* **`alternate_pass` / `alternate_round_enabled`.** The previous audit called
  these "structural interpretations of `0x2D33E`" whose "gameplay identity and
  initial state require an emulator trace". No trace is needed. The scheduler
  runs every tank once per pass and flips a flag at the end of each pass; on a
  flagged pass a tank is skipped **unless** it carries special item 8 (the
  Accelerator) *and* owes no more than ten cycles. That is what makes an
  Accelerator run a program about twice as fast.

## Defects in the reconstruction found by this re-audit — all fixed

**These are fixed in `src/` and `include/`, and each one now fails a test if
it comes back** (checked by reintroducing all five in turn). They are kept
here because they show what a plausible decompilation got wrong, and how it
was caught. What each entry describes is the code as it was.

They were wrong in `src/`, not merely undocumented. They are listed here
because this file is what claims the code is faithful.

1. **X and Y were swapped in `include/omega_ccl_vm.h`.** *(fixed; pinned by `test_position_register_numbers`, which checks the four register numbers by raw index and drives a MOVE east.)* The header declares
   `OMEGA_CCL_SYS_DESTINATION_Y = 0x14`, `DESTINATION_X = 0x15`,
   `TANK_Y = 0x16`, `TANK_X = 0x17`. The real register numbers are
   `TANKDESTX = 20 (0x14)`, `TANKDESTY = 21 (0x15)`, `TANKX = 22 (0x16)`,
   `TANKY = 23 (0x17)`.
   Verified two independent ways. In the Macintosh binary, `0x2C2A8` computes
   the row from `tank+93` (register 23) with the table at A5 `-772` and stores
   to `tank+91` (register 21), then the column from `tank+92` (register 22)
   with the table at A5 `-756` into `tank+90` (register 20). And in Macintosh
   *data*, `Resource/TEAMTANK.TNK` contains `40 C6 01 81 ...` followed by
   `40 C7 00 82 ...` where its own source `Resource/TEAMDEFE.CAP` reads
   `IF TANKX <> HomeX` then `IF TANKY = HomeY`; `0xC6` is register 22 and
   `0xC7` is register 23.
   **Consequence:** `set_move_destination` in `src/ccl_vm.c` adds the *column*
   step to the row and the *row* step to the column, so every `MOVE` goes to
   the wrong square. `execute_get_distance_to_xy` happens to survive, because
   it swaps the operands as well and the two errors cancel.
2. **`vm->last_action_code` was not an action code.** *(fixed: the field is `vm->cooldown`, the byte at tank + 68 that the scheduler counts down; `OmegaSimTank::cooldown` is gone, so there is one counter, as in the original. Pinned by `test_move_charges_cooldown`.)* `0x2C2A8` opens with
   `moveq #40 / moveb %d0,%a0@(68)` and `0x2AA5A` / `0x2AAAE` with
   `moveq #16 / moveb %d0,%a0@(68)`. Offset 68 is the per-opcode cooldown
   counter that the scheduler decrements; 40 and 16 are `CY_MOVE` and
   `CY_ROTATE`. The reconstruction records them in a field it never uses and
   leaves `OmegaSimTank::cooldown` at zero, so no opcode in it has a cost.
3. **The alternate pass was modelled with half its condition.** *(fixed; pinned by `test_alternate_pass_rules`.)*
   `OmegaSimTank::alternate_round_enabled` is a bare flag. The original also
   requires the tank's cooldown to be ten or less
   (`cmpib #10,%a0@(68) / bgt skip` at `0x2D38A`).
4. **The pass flag was flipped in the wrong place.** *(fixed; pinned by `test_pass_flag_flips_when_idle`, which counts the passes a cooldown takes.)* `omega_simulation_step`
   flips `alternate_pass` only when a tank ran. The original flips it at the
   end of *every* pass, whether or not anything ran (`0x2D4E8`:
   `tstb / seq / negb / extw / moveb`, outside the `if (flag)` that guards the
   death sweep). A run of passes in which every tank is on cooldown therefore
   changes the parity in the original and does not in the reconstruction.

Two smaller ones, worth knowing when reading the header:

* *(now said in the header itself.)* `OMEGA_CCL_USER_VARIABLES = 48` and `OMEGA_CCL_SYSTEM_VARIABLES = 80` are the
  sizes of the *operand encoding space*, not counts of variables. The tank has
  32 user variables (an assignment masks its destination to five bits) and 59
  nameable system registers inside a 98-byte register file. The original does
  not bounds-check the read, so operand bytes `0xA0`-`0xAF` read past the
  register file into the program image; the reconstruction's 48-entry array
  makes that safe on the host, which is a legitimate adaptation but should not
  be read as "the game has 48 user variables".
* *(now said in the header itself.)* `omega_ccl_direction_from_yx` is the original `calcdir`, not the original
  `dirto`. Both exist in the game and they differ: `calcdir` returns 0..7 with
  North for the same square, while `dirto` returns 1..8 with 8 for due North
  and -1 for the same square, folded by `& 7` at its call sites. The
  reconstruction implements `calcdir` correctly; the `IF TANK IS FACING` and
  `TURN TANK TO <x> <y>` statements go through `dirto` instead (`0x2B58A`
  calls it through A5 `1474`) and are not reconstructed.

## The fuel model, read out of the Macintosh binary

This was the largest single gap the previous revision listed, and it is now
implemented. Every line of `usefuel` (`0x2A3C6`) was disassembled for this
revision and matched against `recon/omega/usefuel.c`; the offsets below are
the ones the Macintosh code itself uses, which are `struct tnkrec`'s.

| Macintosh | What it does | ST source |
|---|---|---|
| `0x2A3D8` `subqw #3,%a0@` | three off `tkclock[simcur]`, the parallel clock array at A5 `-622` | `tkclock[simcur] -= CLK_STEP` |
| `0x2A3E8` `tstw / bgtw 0x2A4B4` | nothing else happens until the clock reaches zero or less | `if (tkclock[simcur] <= 0)` |
| `0x2A400` tank + 11, table at A5 `-644` | refill from `cpuspd[]` by the **drive** part | `cpuspd[tr_part[PART_DRIVE]]` |
| `0x2A416` tank + 14, `addw %d0,%d0` | the Energy Miser (`tr_spcl[0]`) **doubles the refill** | `tkclock[simcur] << 1` |
| `0x2A442` tank + 88 | one unit off register 18, `FUELLEVEL` | `tr_reg[R_FUELLEVEL] - 1` |
| `0x2A44E`..`0x2A45C` | the two-part test: the result is zero or less **and** the register was not already zero | `fuel <= 0 && tr_reg[R_FUELLEVEL]` |
| `0x2A462` `clrb` tank + 130 | the shield (register 60) comes down | `tr_reg[R_SHIELDUP] = 0` |
| `0x2A466`..`0x2A49A` | `tmlive[tkteams[simcur] & 15]--`, `killist[numtank - numlive] = simcur`, `numlive--` | the three lines `simkill()` also uses |
| `0x2A4A2` `jsr %a5@(1058)` | `INVSet(simcur, 18, fuel)`, which clamps 0..100 | `INVSet` (`invget.c`) |

**Running dry is not death.** `R_ISDEAD` (tank + 131) is never touched here.
The tank keeps its square, still blocks and can still be shot, and the
scheduler keeps fetching its opcodes — `0x2D36C` skips only a tank whose
tank + 131 is set. What it loses is the movement and scanning block, which is
inside `if (FUELLEVEL)` at `0x2D478`, and with it its program, because
`0x2D3B0` fetches an opcode only when the tank stands on its destination. This
is the point the Atari ST audits had wrong for a long time; the reconstruction
now models it, and `test_running_dry_books_out_without_killing` fails if
`dead` is set instead.

**An already-empty tank** computes `fuel = -1`, fails the second half of the
test, and stores 0 through `INVSet`'s clamp. So it keeps ticking, burns
nothing further, and is never booked out twice.

**The per-pass work** in the scheduler, both confirmed at their addresses:

* `0x2D466`: `tstb` tank + 130, and a raised shield spends one `usefuel()`
  call — on every pass the tank acts, including one where it was still moving
  and fetched no opcode. `RAISE SHIELD` therefore costs two calls in its own
  turn and `LOWER SHIELD` one.
* `0x2D474`: `tstb` tank + 88, gating `scnlock` (`0x2CA42`), `tnkmove`
  (`0x2CBE8`) and `tnkdist` (`0x2CFA8`).

**Calls per opcode.** `Omega_Python/FUEL_AUDIT.md` tabulates all of them; the
ones this reconstruction implements were each re-read in the C and, where they
exist as Macintosh routines, disassembled:

| Opcode | Calls | Order | Macintosh |
|---|---:|---|---|
| `MOVE FORWARD` / `BACKWARD` (`01`, `02`) | 0 | `setdest` only aims the destination and charges 40 cycles | `0x2C36A`, `0x2C34A` |
| `TURN TANK` (`05`, `06`, `07`) | 1 | **after** the guard: treads < 100, a drive part, fuel | `0x2AAAE` |
| `ROTATE SCANNER` (`15`, `16`, `17`) | 1 | **after** the guard: *weapon* damage < 100, a weapon part, fuel | `0x2AA5A` |
| `RAISE SHIELD` (`4D`) | 1 + the drain | **before** its own tests | `0x2C384` |
| `LOWER SHIELD` (`4E`) | 1 | **before** its own test | `0x2C286` |
| the mover's step (not an opcode) | 2 | **before** the square is examined, so a refused square costs the same | `0x2CC80`, `0x2CC84` |

Everything else the reconstruction implements — the branches, `DO`/`RESUME`,
the assignments, the conditional, distance and random — makes no call at all,
which `grep usefuel recon/omega/*.c` confirms for the whole game.

## The battlefield, read out of CODE 2

This was the largest gap left after the fuel model, and the first thing the
work on it turned up is that the map routines are not in CODE 7 at all.
`tnkmove` (`0x2CBE8`) reaches `fldset` as `jsr %a5@(666)`, an inter-segment
call through the classic Macintosh jump table, not a pc-relative one. A loaded
jump-table entry is eight bytes with the `JMP` at offset +2, and the table
starts at A5 + 32, so `jsr %a5@(d)` is entry `(d - 34) / 8`; `../omega_symbols.txt`
carries one label per entry with the index in its name. 666 is entry 79,
`0x558E`, and from there the rest fell out by disassembly and pc-relative
cross-reference.

| Behaviour | Macintosh | JT entry | Atari ST counterpart | Result |
|---|---|---|---|---|
| Map bounds test | `0x510A` | — | `onmap.c` `onmap` | identical: `row >= 0 && row < 64 && col >= 0 && col < 64`, 0 or 1 |
| Clear all tank bits | `0x5182` | 104 | `fldclr.c` `fldclr` | identical: a flat `BYTE *` and a trip counter over 4096 cells, `&= 127` |
| Named forwarder | `0x505A` | 75 | `clrtnks.c` `clrtnks` | `jsr fldclr / rts` and nothing else — the Macintosh compiler dropped even the empty frame the ST has |
| Which tank is here | `0x545C` | — | `tnkat.c` `tnkat` | identical, including the number **plus one** and the signed `R_ISDEAD` test coming last |
| Set one square | `0x558E` | 79 | `fldset.c` `fldset` | identical: `code < 0`, `code >= 96`, `!onmap`, the whole-byte write, the `code != 83` restore through `tnkat`, then `fldrdw(y, x, 2)` |
| Move a tank | `0x5DF0` | 94 | `tnkmov.c` `tnkmov` | identical in its occupancy half: `INVGet` 23/22, the early return, `INVSet` 23/22, then `ori` of bit 7 at `0x5E64` and `andi #127` at `0x5E7A` |
| May a tank stand here | `0x63BE` | 95 | `fldok.c` `fldok` | identical: the occupant-is-me test, the two start squares, `noenter[20]` (A5 `-19222`), and `nostart[]`'s eleven only when `t < 0` |
| Mark a square occupied | `0x6BDE` | 101 | `fldocc.c` `fldocc` | identical in effect, 30 bytes: bit 7 set in `fldmap[row][col]` |

`fldmap` is at A5 `-23402` and `simcpu` at A5 `-2176` — `numtank` at `-2176`,
`strty[0]` at `-2013` and `strtx[0]` at `-2011`, which are exactly
`struct simcpu`'s +0, +163 and +165. `terrtyp[]` is at A5 `-740`, `mvcost[]`
at `-92`, `cpuadj[]` at `-81`, `amphib[]` at `-70`, `clsred[]` at `-584`,
`tnkptr[]` at `-1814`, `rseed` at `-17508`, `curtank` at `-19304`, `curtnk` at
`-780`, `simcur` at `-782`, `simstat.stalltm` at `-846` and `tmlive[1]`/`[2]`
at `-842`/`-840`.

**Where the Macintosh differs from the ST, and where it does not.** Nothing
behavioural turned up. The differences are all back-end:

* `onmap` is 58 bytes of `sge/slt/tst.b` ladder on the ST and a
  branch-to-0-or-1 on the Macintosh. Same two values, same order of tests.
* `fldok`'s `sizeof` loop bounds compare `bge` (signed) on the Macintosh where
  the ST's `bcc` shows `c068 -S` typing `sizeof` unsigned. The bounds are the
  same 20 and 11.
* `fldocc` compiles `*(col + fldmap[row])` the "unusual way round" on the ST,
  with the column in the accumulator; the Macintosh compiles the plain
  `fldmap[row][col]`. Same single `bset`.
* `clrtnks` has no stack frame on the Macintosh.
* The A5 data layout is its own: on the ST `mvcost`, `cpuadj`, `clsred` and
  `amphib` sit in one run at `0x32CF2`..`0x32D14`, while the Macintosh puts
  `clsred` far from the other three. The table *contents* are identical, which
  is what matters, and the three that are still adjacent are 11 bytes apart on
  the Macintosh against the ST's 12 — the ST's pad byte.

**The data is identical too.** `AUSTIN.FL`, `HOUSTON.FL` and `SMALL.FL` on the
Macintosh disk are byte-for-byte the Atari ST files (md5 checked for all
three), 4096 bytes each, so `recon/omega/rdfld.c` describes the format
exactly: one `Fread` of the whole grid, true only on a full-length read. In
all three the outer ring is a single code, `TR_EDGE` 82, whose class is
`TT_WALL`, and no cell carries `FM_TANK` — occupancy belongs to the running
battle, not the file.

## `tnkmove` and `tnkhurt`, read out of CODE 7

`tnkhurt` (`0x2A4B8`) is `usefuel.c`'s second function and matches it
statement for statement:

| Macintosh | What it does | ST source |
|---|---|---|
| `0x2A4C4` | `tnkptr[]` at A5 `-1814`, `tank * 4`, then `tr_part[0]` at +9 | `tnkptr[tank]->tr_part[PART_CLASS]` |
| `0x2A4D2` | `clsred[]` at A5 `-584`, loaded as `moveb %a0@(-1),%d1` | the `- 1` on the subscript |
| `0x2A4E0` | `asrw %d1,%d0` | `amt >>= clsred[...]` |
| `0x2A4EA` | `jsr %a5@(1522)` then `addqw #1,%d0` | `rand(amt) + 1` |
| `0x2A4FE` | `INVGet(tank, reg)`, added in | `amt + INVGet(tank, reg)` |
| `0x2A50E` | `jsr %a5@(2930)` with 100 pushed **second** | `min(DMG_MAX, ...)` |
| `0x2A524` | `INVSet(tank, reg, amt)` | the store |
| `0x2A52A`..`0x2A540` | `amt >= 100`, and `reg` is 17 or 25 | the two registers that kill |
| `0x2A542` | `INVGet(tank, 61)`, `bne` out | `&& !INVGet(tank, R_ISDEAD)` |
| `0x2A560` | `INVSet(tank, 61, 1)` | `DEAD_HIT` |

The `min` is the one line in it with no test of its own: `INVSet` clamps to
0..100 as well, and the `amt >= DMG_MAX` test is true either way, so the two
clamps are redundant — in the original as much as here. The code says so.

`tnkmove` (`0x2CBE8`) is the whole of `recon/omega/tnkmove.c`. The switch is
worth spelling out because it is where the defect lives: `0x2CD82` calls the
switch helper through A5 + 58 (jump-table entry 3) and is followed by an
inline table of `0x0002`, `0x0006`, the default displacement and then one
self-relative word per case, so the bounds are classes 2..6 and classes 0 and
1 — road and ground — fall straight through to the default, which is free
going. The case bodies are water `0x2CDA4`, debris `0x2CD96`, trees `0x2CDF4`,
house `0x2CE62` and wall `0x2CF10`, and the default and every `break` land on
`0x2CF7C`, which calls `tnkmov` and writes registers 23 and 22.

**The original's own bug, confirmed on the Macintosh.** At `0x2CEBA` the house
arm is `cmpiw #83,%fp@(-8)`. `fp@(-8)` is the slot the source calls `t`, which
held the destination column, then the map cell, and then — written at
`0x2CD7A`, immediately before the switch — the terrain *class*, which is never
more than 6. So the test never matches: a crushed headquarters becomes crater
79 like any other building, and the `strty`/`strtx` comparison and the
`simstat.tmlive[]` wipe behind it are unreachable. `recon/omega/tnkmove.c`
calls this out for the ST from the same `cmpi.w #83,-8(a6)`; it is in both
binaries. The reconstruction keeps it, keeps the dead arm, and
`test_crushed_hq_becomes_a_plain_crater` fails if anyone repairs it.

Two smaller things the disassembly settles, both of which the ST comments get
slightly wrong or leave implicit:

* **The crush is one chance in four, not three.** `tnkmove.c`'s own header
  says "a one-in-four chance of being stopped", but the code is
  `if (rand(4)) { clrdest(); return 0; }` and `rand(n)` is 0..n-1, so the
  tank is stopped three times in four and the building goes down on the roll
  of zero. The Macintosh is the same code (`0x2CE34`, `0x2CEA2`). The damage
  is taken either way, because the roll comes after it. This is a comment
  error in `recon/omega`, not a code error in either reconstruction.
* **The recharge is paid before the square is read.** `0x2CC8C`..`0x2CCBE`
  writes `tr_wait` before `0x2CCC2` fetches the cell, so a move that is turned
  back by a wall, a building or another tank still costs the full
  `CY_MOVE + mvcost + cpuadj` — and the two `usefuel()` calls at `0x2CC80`
  and `0x2CC84` are earlier still. Only the two refusals above `stepto`
  (destroyed treads, no drive) cost nothing at all.

## Deaths and the stall counter

`simkill` (`0x2C9B0`) is 146 bytes with no stack frame at all -- the loop
counter is the simulator's own `simcur` global (A5 `-782`) and the tank's
record pointer the `curtnk` cache beside it (A5 `-780`), exactly as
`recon/omega/simkill.c` describes for the ST:

| Macintosh | What it does | ST source |
|---|---|---|
| `0x2C9B0` `clrw %a5@(-782)` | `simcur = 0` | the `for` |
| `0x2C9B8` `lea %a5@(-1814),%a0` + `simcur * 4` | `curtnk = tnkptr[simcur]` | the reload each time round |
| `0x2C9CE` `tstb %a0@(131) / bles` | `tr_reg[R_ISDEAD] > DEAD_NO`, and it is **signed**, so `DEAD_HIT` passes and `DEAD_GONE` does not | `if (... > DEAD_NO)` |
| `0x2C9D8` `moveq #-1 / moveb %d0,%a0@(131)` | `tr_reg[R_ISDEAD] = DEAD_GONE`, a **direct** store | the assignment |
| `0x2C9DE` `jsr %a5@(690)` with `-1` pushed first | `explode(simcur, (BYTE) -1)` -- entry `(690 - 34) / 8 = 82`, `0x5F34` | `explode()` |
| `0x2C9F0` `tstb %a0@(88)` | `tr_reg[R_FUELLEVEL]` -- the guard on the booking only | `if (...)` |
| `0x2C9F6`..`0x2CA14` | `tmlive[tkteams[simcur] & 15]--` (A5 `-2037`, A5 `-844`) | the first booking line |
| `0x2CA16`..`0x2CA26` | `killist[numtank - numlive] = simcur`, a BYTE store of the low half of the `simcur` word (A5 `-2176`, `-838`, `-798`) | the second |
| `0x2CA2A` `subqw #1,%a5@(-838)` | `numlive--` | the third |

Offset 131 is `tr_reg[61]` (the register file starts at 70) and offset 88 is
`tr_reg[18]`. The three booking lines are byte for byte the ones inside
`usefuel` at `0x2A466`..`0x2A49A`, which is why the reconstruction has them
once and calls them from both.

**The direct store is the point.** `INVSet` clamps to 0..100 (`0x8410`), so
routing `DEAD_GONE` through it would write 0 and un-kill the tank. The
original does not: `moveq #-1 / moveb` straight into the record. That is also
why `INVGet`'s sign extension matters -- it is what lets every reader see -1.

`explode` (`0x5F34`, CODE 2, jump-table entry 82) matches `explode.c`'s map
half statement for statement: `INVGet(tank, 23)` and `INVGet(tank, 22)` at
`0x5F38` and `0x5F4A`, the `crater` byte at `fp@(11)` tested at `0x5F5C`,
`terrtyp[fldmap[y][x] & 127]` against class 2 at `0x5F88`, `i = 81` at
`0x5F8E` or the square's own code at `0x5F96`, and `fldset(y, x, i)` at
`0x5FC0`. Everything from `0x5FC6` -- `fldvis`, `fldxy`, five rounds of
`Tdraw`/`delay`/`shwtank`, and the closing repaint at `0x603C` -- is
rendering and is a seam.

Nothing in `explode` touches the occupancy bit directly. `fldset` writes the
whole cell byte, which clears `FM_TANK`, and only puts it back if `tnkat`
still finds a tank; because `simkill` wrote `DEAD_GONE` **before** calling
`explode`, `tnkat`'s signed test skips the wreck and the square comes free --
unless a second, live tank is standing on it, in which case the bit goes
straight back on. That ordering is load-bearing and is tested.

**`R_ISDEAD`'s two readers, kept apart on purpose.** The scheduler at
`0x2D36C` is `tstb %a0@(131) / bnew`: any non-zero value and the tank does
not run. `tnkat` (`0x545C`) and `tnkhere` (`0x2A976`) use
`INVGet(i, R_ISDEAD) < DEAD_NO`: only a negative value takes a tank off its
square. So between `tnkhurt`'s mark and the sweep a tank is frozen and still
solid. `OmegaSimTank::dead`, the host flag an earlier revision kept beside
the register, is **removed**: it was never the register, it could not express
this, and the ledger had deferred unifying the two to this slice.

**The stall counter.** `simstat` is the 48-byte record at A5 `-846`, and
every reference to the first word is accounted for:

| Macintosh | What it does | ST source |
|---|---|---|
| `0x2D326` `clrw %a5@(-846)` | `simstat.stalltm = 0` at battle start, in `batlset`'s tail (`0x2D30E`..`0x2D336`, which also clears `simkey`, `delrow`, `delcol` and `simflip`) | `batlset.c` |
| `0x2D34A` `addqw #1,%a5@(-846)` | `simstat.stalltm++`, at the top of the `while` body and **outside** the roster loop, so it counts passes | `simexec.c` |
| `0x2CC88` `clrw %a5@(-846)` | `simstat.stalltm = 0` after the two `usefuel()` calls and **before** the cell is read, so a refused step still counts | `tnkmove.c` |
| `0x2B08A` `clrw %a5@(-846)` | the same clear from a shot -- `dofire`, in as of the firing revision | `dofire.c` |
| `0x2D548` `cmpiw #5120,%a5@(-846)` | `simstat.stalltm >= STALL_MAX` in `simover` | `simctl.c` |
| `0x2D56E` `cmpiw #5120,%a5@(-846)` | `simstat.stalltm < STALL_MAX`, the guard on awarding a victory in `endbatl`; in as of this revision, and the SAME literal as `0x2D548` -- one number both ends a battle and refuses to pay for it | `endbatl.c` |
| `0x2354C`, `0x2D6BC` `pea %a5@(-846)` | the whole record passed by address: `rdstat`/`wrtstat`, file I/O | `rdstat.c` |

`simover` (`0x2D540`) is a leaf with no frame and reads five words in the
source's order: `numlive <= 1` (`-838`), `stalltm >= 5120` (`-846`),
`tmlive[TEAM_NONE] > 0` (`-844`) as the short-circuit, then
`tmlive[TEAM_1] <= 0` (`-842`) and `tmlive[TEAM_2] <= 0` (`-840`). Its three
`<= 0` are `== 0` in the reconstruction, because these counts are unsigned
here and stop at zero where the original's `WORD`s could in principle go
negative; the answer is the same.

**Out of scope when this section was written, and in as of the scoring
revision.** The battle driver that acts on `simover()` -- `simidle()`
(`0x26D36`), `endbatl()` (`0x2D56A`) and the `R_WINS`/`simcpu.tkranks[]`
scoring behind it -- now has its own section at the end. Still out of scope is
the SELF DESTRUCT opcode (`recon/omega/scnfor.c` `selfdst`,
opcode 4), which is the third writer of `R_ISDEAD` and the reason `simkill`
exists as a separate stage at all.

**Where the Macintosh differs from the ST.** Nothing behavioural, again. The
only differences in this slice are back-end: `simkill` has no stack frame on
either platform, but the Macintosh adds `tmlive`'s scaled subscript up in a
data register with `swap/clr/swap` where the ST's `-U` note describes the
same arithmetic reached a different way, and `explode` computes
`fldmap[y][x]` as a plain two-dimensional index (`asl #6`, `addal`, `addaw`)
where `explode.c` carries `-@idxadd` for the ST's added-up form. Same
addresses, same single byte read.

## The scanning half of a pass

Five routines and one flag, all in CODE 7, all disassembled before anything
was written.

`scnlock` (`0x2CA42`) is 354 bytes with a `link a6,#-10` frame and matches
`recon/omega/scnlock.c` statement for statement:

| Macintosh | What it does | ST source |
|---|---|---|
| `0x2CA46` `moveal %a5@(-780),%a0` + `moveb %a0@(129),%d0 / extw` | `lock = curtnk->tr_reg[R_SCANLOCK]` -- offset 129 is `tr_reg[59]`, read signed | the assignment |
| `0x2CA54` `tstw %fp@(-4) / beqw` | `if (lock)`, and nothing locked costs nothing | the `if` |
| `0x2CA5C` `btst #7,%fp@(-3)` | `!(lock & FT_TANK)` -- bit 7 means what was locked was not a tank | the second `if` |
| `0x2CA66` `moveq #15,%d0 / andw` | `tank = lock & FT_WHO`, four bits, so any of fifteen tanks | the assignment |
| `0x2CA74` `asrw #4` + `jsr %a5@(58)` | `switch (lock >> LK_SHIFT)` -- jump-table entry 3, the switch helper, with an inline table at `0x2CA7A` of `2, 2, <default>, <case>`: bounds **2..2** | the `switch` |
| `0x2CA82` / `0x2CA8A` | `slot = R_ENEMYTYPE` for case 2, `slot = R_OBJTYPE` for the default | the two arms |
| `0x2CA98` `tstb %a0@(70 + slot)` | `curtnk->tr_reg[slot]` -- the type register still holds something | the `&&`'s left half |
| `0x2CAA8` `jsr %a5@(1082)` | `INVGet(tank, R_ISDEAD)` -- entry 131, `0x83AC` | its right half |
| `0x2CAB4`, `0x2CAC6` | `x = INVGet(tank, 22)`, `y = INVGet(tank, 23)` | the two reads |
| `0x2CAF8` `jsr %pc@(0x2A8F4)` | `cansee(tr_reg[23], tr_reg[22], y, x)` -- the watcher's square pushed last, the target's first | the `if` |
| `0x2CB0A`, `0x2CB18` | `tr_reg[slot - 3] = x`, `tr_reg[slot - 2] = y` -- offsets 67 and 68, **direct** stores | the two assignments |
| `0x2CB1E` `moveb %a5@(-19304),%d0 / extw / cmpw %a5@(-782)` | `simcur == curtank` | the inner `if` |
| `0x2CB3A`, `0x2CB4E` | `simstat.delrow = y - tr_reg[23]` (A5 `-836`), `delcol = x - tr_reg[22]` (A5 `-834`) | the two assignments |
| `0x2CB54`, `0x2CB5C`, `0x2CB64` | three `jsr %pc@(0x2C992) / moveq #0` -- `unlscn(); return (0);`, once per refusal | the three `else` arms |
| `0x2CB8C` `jsr %pc@(0x2A9D6)` | `tr_reg[R_SCANDIR] = calcdir(tr_reg[23], tr_reg[22], y, x)`, stored at offset 71 | the assignment |
| `0x2CB9A` `moveq #-1` | `return ((BYTE) -1)` | the answer `chg` is OR-ed with |

`unlscn` (`0x2C992`) is nine instructions and is `recon/omega/trnface.c`'s:
`tstb %a0@(17)` is `tr_spcl[SI_LOCK]`, `clrb %a0@(129)` is
`tr_reg[R_SCANLOCK] = 0` and `moveb #5,%a0@(68)` is `tr_wait = CY_LOCK`.
Without the item neither happens. It is also optab slot 25, the UNLOCK
SCANNER opcode; the opcode table here does not reach it, so the opcode count
stays at 20.

`tnkdist` (`0x2CFA8`) matches `recon/omega/tnkdist.c`: `distreg[]` at A5
`-59`, the loop test at the bottom (`braw 0x2D082` first), `INVGet(t,
distreg[i] - 2)` read twice -- once for the zero test and once for the
subtraction -- `abs()` through jump-table entry 365 (`0x14DE4`), `max()`
through entry 386 (`0x14DC2`) with the **column** difference pushed first, and
`INVSet(t, distreg[i], d)` through entry 128 (`0x8410`). `posclr`, the
module's second function, is at `0x2D094` and fills the first `NTANK` -- 15,
not 16 (`cmpiw #15 / blts` at `0x2D0AE`) -- bytes of `simstat.posrow[]`
(A5 `-830`, which is simstat + 16) with `POS_NONE`, 127. It belongs to the
placement screen, but the series revision carries its loop as
`omega_simulation_clear_positions()` and `omega_simulation_init()` calls it,
because `batlset` reads `posrow[]` and 0 is a real square on the wall border:
a `memset`-cleared roster would place every tank at (0, 0) instead of asking
the random placer. `positions_start_at_row_zero` in the revert table is the
mutation that proves the difference.

**A LIMIT OF EVIDENCE, stated rather than papered over -- and RETIRED by the
firing revision.** `distreg[]`'s eight values were taken from the **ST**
table. The Macintosh code pins the table's shape exactly -- a `BYTE` array
walked until it reads a zero, each entry's X addressed as `- 2` and its Y as
`- 1` -- but the contents live in A5 initialised data, which is a separate
DATA resource and is **not** in `OMEGA_flat.bin`; a byte search of the whole
0x33000 image for the ST sequence finds nothing, as it must.

That conclusion was right about the flat image and wrong about the evidence
available: the DATA resource is extracted beside it, as
`../files/omega_extract_all/other/DATA_0.bin`, and `distreg[]`'s nine bytes
`07 0b 0f 1f 23 32 36 2c 00` occur in it exactly once, at file offset
`0x123B`. The values are confirmed from the Macintosh. See the firing section
for what else that file settles, and for why its offsets cannot be converted
to A5 offsets by a single constant.

`cansee.c`'s six functions are all in CODE 7, in the ST source's order:
`fldclip` `0x2A6EE` (84 bytes, `cmpiw #63` at `0x2A708` and `0x2A72E`),
`stepto` `0x2A742`, `stpline` `0x2A79E`, `cansee` `0x2A8F4`, `tnkhere`
`0x2A976`, `calcdir` `0x2A9D6`. `stpline` and `cansee` were added this
revision; `fldclip` was identified and deliberately left out, because nothing
in the pass calls it -- its callers are the scan opcodes and `dofire()`. It
came in with the firing revision, which is `dofire()`'s, so the module is now
complete.

`stpline` matches statement for statement, including the two source forms
`cansee.c` says are pinned by a byte: `asrw #1` at `0x2A82A` and `0x2A8BA`
is `dy >> 1` and not `dy / 2`, and the zero-distance exits at `0x2A7EE` and
`0x2A87E` are the braced form. The divide is `extl` + `divsw` (`0x2A830`).

`cansee` is the `while ((BYTE) -1)` loop: `stpline` at the top (`0x2A904`),
the arrival test **before** the cell is read (`0x2A924`), `fldmap[r][c]`
(`0x2A93C`, `asl #6` on the row against A5 `-23402`), `btst #7` for FM_TANK
(`0x2A956`) and `terrtyp[t]` against 4 (`0x2A962`, A5 `-740`). Two
consequences, both the original's and both reproduced:

* **The square it starts on is never tested**, because the loop steps first.
  A tank standing in a wood can see out of it.
* **cansee is not symmetric.** `stpline` computes each square from the
  destination end and rounds the minor axis with an integer divide, so the
  line from A to B and the line from B to A are not always the same squares.
  With one tree at (20, 21), (20, 20) cannot see (21, 22) while (21, 22) can
  see (20, 20). `scnlock` asks it watcher-to-target, so that is the direction
  that keeps a lock.

The cell byte is read sign-extended and indexes `terrtyp[]` **unmasked**; the
FM_TANK test is what keeps the index inside 0..127 and `fldset()` is what
keeps a code inside 0..95.

**The pass wiring**, `0x2D474`..`0x2D4CA`, and the frame slots `op` at
`fp@(-1)`, `chg` at `fp@(-2)`, `flag` at `fp@(-3)`:

| Macintosh | What it does |
|---|---|
| `0x2D478` `tstb %a0@(88) / beqw 0x2D4CC` | `if (curtnk->tr_reg[R_FUELLEVEL])` -- the whole block |
| `0x2D484` `cmpib #100,%a0@(74) / bges` | `tr_reg[R_SCANDAMAGE] < DMG_MAX`, signed |
| `0x2D490` `tstb %a0@(73) / beqs` | `tr_reg[R_SCANANGLE]` |
| `0x2D496` `jsr scnlock / moveb %d0,%fp@(-2)` | `chg = scnlock()` -- **inside** the gate |
| `0x2D49E` `jsr tnkmove / orb %d0,%fp@(-2)` | `chg \|= tnkmove()` -- outside it, unconditionally |
| `0x2D4A6` `tstb %fp@(-2) / beqs` | `if (chg && ...)` |
| `0x2D4B0`, `0x2D4BC` | the same two scanner tests again, **re-read from the registers** |
| `0x2D4C2` `movew %a5@(-782),%sp@- / jsr tnkdist` | `tnkdist(simcur)` |

**The original's own bug, confirmed on the Macintosh.** `chg` is written only
at `0x2D496` and OR-ed into at `0x2D49E`, so a tank whose scanner is destroyed
or has no arc makes the `orb` read whatever the slot last held -- the previous
tank's answer, or, on the first tank of the first call, the stack as the
caller left it. The frame belongs to `simexec`, so the slot is live across
every tank of every pass that call makes. `recon/omega/simexec.c` calls this
out for the ST from the same object shape; it is in both binaries, and the
reconstruction does not initialise it either.

It **cannot be observed**, and that is worth stating because it is what makes
reproducing it safe: the gate on `tnkdist()` repeats the same two scanner
tests that gate the write, and nothing between them can turn a failing test
into a passing one -- `tnkmove()` can only *raise* `R_SCANDAMAGE` and never
touches `R_SCANANGLE`. A scanner that works but finds nothing does **not**
read the slot stale: the gate passed, so `scnlock()` wrote its own 0.

**The second copy of the gate is not redundant.** Because it is re-read after
`tnkmove()`, and a wall is the one thing in the mover that damages the
scanner, a tank whose scanner is at 97 can track its lock, drive into a wall,
lose the scanner on impact and **not** get its distances refreshed, with
`chg` set the whole time. `test_a_wall_can_cancel_the_distance_refresh`
walks exactly that.

**Four lines in this slice no test can catch**, each said so in the code:

* `stpline`'s `dy >= dx`. `>` and `>=` differ only when `dy == dx`, and on a
  pure diagonal both arms draw the same squares (`m` comes out `n` either
  way).
* `scnlock`'s two direct register stores. `INVSet`'s clamp is 0..100 and a
  square is 0..63, so routing them through it changes nothing -- unlike
  `simkill`'s `DEAD_GONE`, where the same distinction is load-bearing.
* The sign extension on the lock word. `lock` is only tested for zero, for
  bit 7, and -- once bit 7 is known clear -- shifted.
* `chg` being uninitialised, for the reason above.

The other 52 rules of this revision were each reverted by hand, rebuilt from
scratch and watched to fail a named test.

**Where the Macintosh differs from the ST.** Nothing behavioural. `scnlock`'s
switch reaches its default through the Macintosh's A5 switch helper and an
inline bounds table where the ST uses `c068 -j`'s `jmp`; `tnkdist` and
`stpline` call the library `abs`/`max` through the jump table where the ST
links them pc-relative; and `cansee` computes `fldmap[r][c]` as a plain
two-dimensional index where `cansee.c` carries `-@idx2d` for the ST's
scheduling of the same expression. Same addresses read, same answers.

## Firing

Four routines and three tables, all in CODE 7, all disassembled before
anything was written, and all matched against `recon/omega/dofire.c` and
`recon/omega/usefuel.c`.

| Routine | Macintosh | ST module | Bytes/shape |
|---|---|---|---|
| `dofire` | `0x2B04C` | `dofire.c` `dofire` | one `linkw %fp,#-14` frame, `0x2B04C`..`0x2B1C8` |
| `hittnk` | `0x2A56A` | `usefuel.c` `hittnk` | `linkw %fp,#-8`, `0x2A56A`..`0x2A648` |
| `hitfld` | `0x2A64A` | `usefuel.c` `hitfld` | `linkw %fp,#-4`, `0x2A64A`..`0x2A6EC` |
| `fldclip` | `0x2A6EE` | `cansee.c` `fldclip` | `linkw %fp,#-2`, `0x2A6EE`..`0x2A740` |

`usefuel.c` and `cansee.c` are both complete in this directory now -- all four
and all six functions.

### `dofire` (`0x2B04C`), statement for statement

The frame's seven words are `r` at `-2`, `c` at `-4`, `sr` at `-6`, `sc` at
`-8`, `i` at `-10`, `kind` at `-12` and `t` at `-14`; the parameters are `row`
at `8` and `col` at `10`, in that order, which the callee's own `fldmap` index
fixes rather than any call site.

| Address | Instruction | C |
|---|---|---|
| `0x2B050` | `jsr %pc@(0x2A3C6)` twice | `usefuel(); usefuel();` -- before anything is tested |
| `0x2B05C` | `cmpib #100,%a0@(98) / bgew` | `tr_reg[R_WEAPDAMAGE] >= DMG_MAX`, signed |
| `0x2B06A` | `tstb %a0@(12) / beqw` | `!tr_part[PART_WEAPON]` (tank + 9 + 3) |
| `0x2B076` | `tstb %a0@(88) / beqw` | `!tr_reg[R_FUELLEVEL]` |
| `0x2B082` | `tstb %a0@(130) / bnew` | `tr_reg[R_SHIELDUP]` -- the tank's OWN shield |
| `0x2B08A` | `clrw %a5@(-846)` | `simstat.stalltm = 0` |
| `0x2B098` | `jsr %a5@(58)` | the switch on `tr_part[PART_WEAPON]`, dense helper (entry 3) |
| `0x2B0EE` | `moveb %a0@(93),%d0 / extw` | `sr = r = tr_reg[R_TANKY]`, direct |
| `0x2B100` | `moveb %a0@(92),%d0 / extw` | `sc = c = tr_reg[R_TANKX]`, direct |
| `0x2B112` | `pea %fp@(10) / pea %fp@(8)` | `fldclip(&row, &col)` -- on dofire's OWN parameters |
| `0x2B126` | `jsr %pc@(0x2A79E)` | `stpline(sr, sc, &r, &c, row, col)` |
| `0x2B146` | `asll #6` on `-2`, A5 `-23402` | `t = fldmap[r][c]` |
| `0x2B160` | `btst #7,%fp@(-13) / bnes` | `t & FM_TANK` ends the walk |
| `0x2B168` | A5 `-740`, `cmpiw #3 / bges` | `(BYTE)(t = terrtyp[t]) >= TT_DEBRIS` ends it |
| `0x2B182` | `cmpiw #4,%fp@(-10) / blts` | `for (i = 0; i < 4; i++)` |
| `0x2B19A` | `jsr %a5@(738)` | `tnkfire(simcur, r, c, kind)`, entry 88 = `0x57C0`, CODE 2 |
| `0x2B1A0` | `btst #7,%fp@(-13) / beqs` | `hittnk(r, c)` (`0x2A56A`) or `hitfld(r, c)` (`0x2A64A`) |

**The switch table at `0x2B09C`** is the dense form: a low bound, a high
bound, a default displacement and one displacement per case, each relative to
its own word. Here it reads `0001 0008 004e | 0010 000e 000c 001a 0018 0028
0026 0002`, which resolves to

* `0x2B0A2 + 0x10`, `0x2B0A4 + 0x0E`, `0x2B0A6 + 0x0C` and `0x2B0B0 + 0x02`
  all = **`0x2B0B2`**: weapons 1, 2, 3 and **8** -- `moveq #50` into tank + 68
  and `clrw` the kind;
* `0x2B0A8 + 0x1A` and `0x2B0AA + 0x18` = **`0x2B0C2`**: weapons 4 and 5 --
  `moveq #30` and `moveq #3`;
* `0x2B0AC + 0x28` and `0x2B0AE + 0x26` = **`0x2B0D4`**: weapons 6 and 7 --
  `moveq #40` and then `tr_part[PART_WEAPON] - 5` (`subqw #5` at `0x2B0E8`);
* `0x2B0A0 + 0x4E` = **`0x2B0EE`**, the default, which is the instruction
  *after* both arms: a weapon part outside 1..8 charges nothing and leaves
  `kind` as the frame found it.

The same displacement convention was checked against two tables whose arms
were already known -- `tnkmove`'s at `0x2CD84` (five classes, all five
resolving to the addresses the map revision recorded) and `scnlock`'s at
`0x2CA7A` -- so the reading is not circular.

**THE RANGE IS THE WALK.** The loop at `0x2B120`..`0x2B188` runs at most four
`stpline` steps and then falls through to the shot. There is no comparison of
the distance anywhere in the function, and no refusal: a FIRE at a square ten
away lands four squares along the line, at full cost. The number 4 that
`WITHIN WEAPON RANGE` and `BEYOND WEAPON RANGE` test is the same number, and
those two opcodes are not reconstructed. `test_dofire_lands_four_squares_along_the_line`
pins it from both sides -- a target beyond four and a target inside it.

**A consequence of the same loop, reproduced.** `stpline` returns without
writing when the walk has already arrived, and it has arrived before its first
call when the target *is* the source. So a tank firing at its own square
leaves `(r, c)` on itself, reads its own cell, finds `FM_TANK`, and hands the
whole five-row table to `hittnk`, whose `tnkhere` answers with the firing tank.
`test_firing_at_your_own_square_hits_yourself` names it.

### `hittnk` (`0x2A56A`)

`tnkhere(row, col)` at `0x2A576`; `tstw / bges` past the error arm at
`0x2A584`; `Error("Tank not found at %d %d %x", row, col, fldmap[row][col])`
at `0x2A5A6` (`pea 0x3320`, then `jsr %a5@(1498)` = entry 183 = `0x2ECA0`);
**`tnkhere` again** at `0x2A5BC`, into the same frame slot. Then
`wpn = curtnk->tr_part[PART_WEAPON] - 1` out of A5 `-780` at `0x2A5CA`, and a
five-iteration loop whose test is at the bottom (`cmpiw #5` at `0x2A63E`):
`hitdmg[i][wpn]` (A5 `-574`, row scaled by `asll #3`), `INVGet(tank, 60)`
(`jsr %a5@(1082)` = entry 131 = `0x83AC`), `dmg >>= shldsft[wpn]` (A5 `-592`,
`asrw %d1,%d0`), `tnkhurt(tank, hitreg[i], dmg)` (A5 `-534`, then
`jsr %pc@(0x2A4B8)`).

Three things worth stating:

* **`curtnk` is the tank that FIRED.** The weapon comes out of the current-tank
  global and the target out of `tnkhere`; they are two different tanks.
* **The shield is the TARGET's**, and it is asked once per row, inside the
  loop. Hoisting it would be unobservable -- `tnkhurt` writes only the five
  registers `hitreg[]` names and 60 is not one of them -- and the code says so.
* **The second lookup is real and is reproduced.** It answers the same `-1`,
  because nothing between the two calls changes the roster, and the loop then
  runs with `tank == -1`: `INVGet` answers 0 and `INVSet` drops the write, so
  nothing is damaged, but five rolls of `rand()` are still spent. That is
  observable, because the generator is shared with the rest of the battle,
  and `test_hittnk_on_an_empty_square_still_runs_its_five_rows` counts them.

### `hitfld` (`0x2A64A`) -- the crushed-HQ line written correctly

`t = fldmap[row][col]` at `0x2A64E`, read `moveb / extw` and **unmasked**;
`terrtyp[t]` compared for **equality** with 6 at `0x2A670` and with 2 at
`0x2A680`, each branching to the `rts`; then the switch at `0x2A688` through
`jsr %a5@(42)` -- entry **1**, the *sparse* helper, a different one from the
dense table `dofire` and `tnkmove` use. Its table at `0x2A690` is a count, a
default displacement and three (displacement, value) pairs, each displacement
relative to its own word: `0x2A692 + 0x0E = 0x2A6A0` for value 83,
`0x2A696 + 0x34 = 0x2A6CA` for 90, `0x2A69A + 0x30 = 0x2A6CA` for 91 and
`0x2A69E + 0x34 = 0x2A6D2` for the default. So 90 and 91 genuinely share an
arm, exactly as the ST source has them.

The case-83 arm reads `simcpu.strty[0]` (A5 `-2013`) against `row` and
`strtx[0]` (A5 `-2011`) against `col`, clears `simstat.tmlive[TEAM_1]`
(A5 `-842`) or `tmlive[TEAM_2]` (A5 `-840`), and sets the square to 84. The
write is `fldset(row, col, sq)` through `jsr %a5@(666)` -- entry 79, `0x558E`
in CODE 2, the same one the mover uses.

**This is the pair the map revision opened.** `tnkmove`'s `t == TR_HQ`
(`0x2CEBA`) compares 83 against a frame slot that by then holds the terrain
*class*, so it never matches; `hitfld` dispatches on `fp@(-2)` at `0x2A688`
and its case-83 arm reads `fp@(-2)` at `0x2A6A0` -- the same slot, which still
holds the **code**, because `hitfld` keeps the class in registers and never
writes it back. One line is broken and its twin is not, in the same source
file's neighbour. Both behaviours are reproduced and both have a test:
`test_crushed_hq_becomes_a_plain_crater` and
`test_hitfld_shells_the_headquarters_down`.

Two further details are the original's and are kept: which side loses is
decided by start square **0 alone**, so a code-83 square that is not it takes
`TEAM_2` out whatever it is; and `numlive` is not touched -- only the two team
words are, and `simover()` is what turns that into the end of a battle.

### The three tables, and the end of a limit of evidence

`hitdmg[5][8]` A5 `-574`, `hitreg[5]` A5 `-534`, `shldsft[8]` A5 `-592`. The
row stride of eight is fixed by the `asll #3` at `0x2A5E4`, which is what rules
out reading the table as eight rows of five.

The scanning revision recorded that A5 initialised data is a separate DATA
resource and is **not** in `OMEGA_flat.bin`. That is true, and it is not the
end of the matter: the resource is extracted beside the image, as
`../files/omega_extract_all/other/DATA_0.bin` (4718 bytes). In it,

| Table | File offset | A5 offset |
|---|---|---|
| `terrtyp[96]` | `0x0FB2` | `-740` |
| `cpuspd[11]` words | `0x1012` | `-644` |
| `shldsft[8]` | `0x102A` | `-592` |
| `clsred[10]` | `0x1032` | `-584` |
| `hitdmg[5][8]` | `0x103C` | `-574` |
| `hitreg[5]` | `0x1064` | `-534` |
| `distreg[9]` | `0x123B` | `-59` |

Each sequence matches the ST byte for byte and occurs in the resource
**exactly once**. The last four sit as one contiguous 63-byte run whose
internal spacing -- 8, 10 and 40 bytes -- is exactly the spacing of the four
A5 offsets the code loads, which is what makes the identification more than a
byte search.

**The resource is NOT a flat image of the A5 world**, and the next agent needs
to know that before using it: between `cpuspd[]` and `shldsft[]` the A5 world
has 30 bytes of `tkclock[]` (A5 `-622`, the per-tank interpreter clock
`usefuel` spends) and the file has two. Uninitialised runs are elided, so a
single constant does not convert file offsets to A5 offsets -- `terrtyp[]` and
`shldsft[]` imply bases 28 bytes apart. Confirm a table by finding its bytes
*and* checking the spacing of the contiguous run it belongs to.

As a by-product this also confirms `mvcost[]`, `cpuadj[]`, `amphib[]`,
`simdrow[]` and `simdcol[]`, all of which were carried over from the ST, and
`tkclock[]`'s A5 address, which until now rested on `usefuel`'s loads alone.

### Rules, revert checks and what is inert

Fifty-two distinguishable rules went in with this revision. **45 were
reverted one at a time**, with `rm -rf build` before each rebuild, and each
watched to fail a **named** test; the mapping is in the fixtures row of
`RECONSTRUCTION_STATUS.md`. Two of the first-pass checks failed to *compile*
rather than failing a test and were re-run with corrected patches; two more
"passed" because the patch happened to substitute an equal value, and were
re-run with patches that changed it -- one of those two split into a separate
check for the row and the column, which is why 45 checks cover what started as
44 lines. The first pass also exposed two gaps in the tests themselves, both
now closed: `fldclip`'s boundary assertion was claiming to pin a spelling it
cannot (reworded), and the blocker test used only trees, class 4, so it could
not tell `>= TT_DEBRIS` from `>= TT_TREES` -- a wreck was added.

**Six rules are inert by construction and are named as such in the code**,
beside the line:

1. `fldclip`'s `> MAPLAST` (and `< 0`): `>=` would write `MAPLAST` over
   `MAPLAST`, so no test can separate the two spellings.
2. `dofire`'s `(int8_t)` on registers 23 and 22 -- a square is 0..63.
3. `dofire`'s `(int8_t)` on the cell byte in the walk -- `t & FM_TANK` and the
   masked `terrtyp[]` index answer the same either way.
4. `dofire`'s `(int8_t)` on the weapon-damage refusal -- the register cannot
   leave 0..100.
5. `hitfld`'s unmasked, sign-extended cell read -- its only caller has already
   established that `FM_TANK` is clear.
6. `hittnk` asking the target's shield **inside** the loop, once per row.
   Hoisting it out is indistinguishable: `tnkhurt` writes only the five
   registers `hitreg[]` names, and register 60 is not one of them, so nothing
   in the body can change the answer.

One further line is **untestable rather than inert**: the switch's missing
default arm, which leaves `tr_wait` and `kind` as the frame found them. A tank
built in the designer cannot reach it -- part 0 is refused four lines above and
the table has eight entries -- so it is only reachable from a corrupt `.TNK`.
It is reproduced, with the address taken so that C does not make the read
undefined where the 68000 merely makes it stale, which is the device
`simexec`'s `chg` already uses.

**Where the Macintosh differs from the ST.** Nothing behavioural. `dofire`
reaches its switch through the A5 dense helper and `hitfld` through the sparse
one, where the ST uses `c068 -j`'s `jmp` and `c168 -c`'s long `bra`; `dofire`
calls `tnkfire` through the jump table because `drwshot` is in CODE 2, where
the ST links it pc-relative; and `hittnk` reaches `INVGet` through the table
for the same reason. Same addresses read, same answers.

**Nothing new in `recon/omega` turned out to be wrong.** `dofire.c`'s header
calls `hittnk` and `hitfld` "PROVISIONAL" names for `0x187ac` and `0x188b0`;
the Macintosh confirms both routines are exactly what `usefuel.c` later
settled them as, so that caveat can be read as discharged. The one ST comment
worth flagging is `dofire.c`'s "refuses if ... the tank is dry (register 18) or
the shield is up (register 60)" -- correct, but the surrounding `fireops.c`
header says "the tank dead" where the test is on fuel, not on `R_ISDEAD`. The
Macintosh reads tank + 88, which is register 18. `fireops.c`'s body is not
reconstructed here, so nothing in this directory depends on it.

## The seven FIRE statements

Seven handlers in CODE 7, all disassembled before anything was written and all
matched against `recon/omega/fireops.c`. They are the first opcodes added here
since the scanning revision, and they take the table from 20 of 108 to **27**.

| Function | Macintosh | optab slot | Bytes/shape |
|---|---|---|---|
| `firehq` | `0x2B2EC` | 99 | no frame, `0x2B2EC`..`0x2B30A` |
| `firobj` | `0x2B30C` | 3 | no frame, `0x2B30C`..`0x2B32A` |
| `firobs` | `0x2B32C` | 92 | no frame, `0x2B32C`..`0x2B34A` |
| `firscn` | `0x2B34C` | 91 | no frame, `0x2B34C`..`0x2B39E` |
| `firetnk` | `0x2B3A0` | 30 | no frame, `0x2B3A0`..`0x2B3BE` |
| `firetdr` | `0x2B3C0` | 90 | no frame, `0x2B3C0`..`0x2B412` |
| `firexy` | `0x2B414` | 53 | `linkw %fp,#-2`, `0x2B414`..`0x2B432` |

The Macintosh `fireops.c` is `0x2B1CA`..`0x2B4BC` — nineteen functions in the
ST source's own order, between `dofire`'s `rts` at `0x2B1C8` and `opcall`
(`branch.c`) at `0x2B4BE`. Only four of the nineteen take a stack frame here;
the ST's Alcyon gives all nineteen a `link a6,#0`, which is code generation
and not behaviour.

### `optab[]`, and why no slot number is a guess any more

Every previous revision took its slot numbers from `recon/omega`. They can be
read out of the Macintosh instead.

`optab[]` is **108 longs at A5 `-524`**. The dispatcher sign-extends the
opcode byte, scales it with `asll #2` and indexes from `lea %a5@(-524),%a0`
(`0x2D448`..`0x2D456`), then `moveal %a0@,%a0` and `jsr %a0@` (`0x2D458`, `0x2D45A`). So each entry is a
long, and in the A5 world a function pointer in initialised data is a pointer
to that function's **jump-table entry** — which is what makes `jsr %a0@` on it
work. `../omega_symbols.txt` is the jump table, numbered, so the mapping is
recoverable by position:

> **`optab[i]` is jump-table entry 505 + i.**

Three things make that more than a hypothesis:

* **The ends line up.** Entry 505 is `0x2C51C`, which this ledger already
  identified as the second `RESUME` (slot 0); entry 612 is `0x2B204`, which
  is `opbreak` (slot 107, the last); entry 613 is `0x2D6D8`, outside CODE 7's
  opcode run. 108 entries, no more and no fewer.
* **Twenty-odd interior slots were already known from the other direction**
  and all of them agree: `0x2C36A` at 506 and `0x2C34A` at 507 (slots 1 and
  2, the two MOVE forms), `0x2C8BA`/`0x2C8D4`/`0x2C8EE` at 510..512 (the
  three TURN forms, slots 5..7), `0x2C53A`/`0x2C554`/`0x2C56E` at 526..528
  (the three ROTATE SCANNER forms, 21..23), `0x2C992` at 530 (`unlscn`, slot
  25), `0x2B53E`/`0x2B530`/`0x2C4EE` at 554..556 (BRANCH, DO, RETURN, 49..51),
  `0x2C120`/`0x2C148`/`0x2C17C` at 557/559/560 (the assignments, 52/54/55),
  `0x2C384` at 582 and `0x2C286` at 583 (RAISE/LOWER SHIELD, 77 and 78),
  `0x2B434` at 594 (`getdist`, 89) and `0x2B490`/`0x2B4A6` at 609/610 (the two
  GET RANDOM forms, 104 and 105).
* **All nineteen of `fireops.c`'s statements land on their declared slot**,
  including the four that are nowhere near the FIRE block: `algntnk` 543 → 38,
  `algnscn` 585 → 80, `comcpy` 567 → 62, `comclr` 593 → 88, `detobs` 515 → 10,
  `dettnk` 541 → 36, `detscn` 542 → 37, `opbeep` 611 → 106, `opbreak`
  612 → 107.

So the seven slots below are read off the image, and `test_the_seven_fire_slots_run_from_the_opcode_stream`
drives all seven as opcode bytes through the scheduler.

### The four stored-square forms

`firobj`, `firetnk`, `firobs` and `firehq` are one shape, three instructions
and a call:

| Address (`firobj`) | Instruction | C |
|---|---|---|
| `0x2B30C` | `moveal %a5@(-780),%a0` | `curtnk` |
| `0x2B310` | `moveb %a0@(75),%d0 / extw / movew %d0,%sp@-` | `tr_reg[R_OBJX]`, pushed FIRST |
| `0x2B318` | `moveal %a5@(-780),%a0` | `curtnk` again |
| `0x2B31C` | `moveb %a0@(76),%d0 / extw / movew %d0,%sp@-` | `tr_reg[R_OBJY]`, pushed LAST |
| `0x2B324` | `jsr %pc@(0x2B04C) / addql #4,%sp` | `dofire(y, x)` |

`tr_reg[]` starts at tank + 70, so the four pairs are 75/76 = registers 5/6
(OBJ), 79/80 = 9/10 (ENEMY), 83/84 = 13/14 (OBSTACLE) and 112/113 = 42/43
(ENEMYHQ) — exactly the four `recon/omega/fireops.c` names. The X register is
pushed first in all four, so it arrives as the **second** parameter; the last
push is parameter one, which `dofire`'s own body fixes as the row (`asll #6`
on `fp@(8)` at `0x2B146`). The reads are DIRECT, not `INVGet`s — the
accessor's jump-table entry is never loaded — and sign-extended, which is
inert because a scanned square is 0..63.

**Nothing checks that anything was ever scanned.** There is no test in any of
the four, and `dofire`'s own four refusals are about the weapon and the tank.
A pair still at `(0, 0)` therefore aims the round at the board's top-left
corner and the walk craters four squares up the diagonal. Reproduced, and
named by `test_a_fire_form_with_nothing_scanned_aims_at_the_corner`.

### The two direction forms

`firetdr` (`0x2B3C0`) in full; `firscn` (`0x2B34C`) is instruction for
instruction the same with offset 71 (register 1, the scanner head) in place of
offset 89 (register 19, the hull). That one byte is the whole difference
between the two statements.

| Address | Instruction | C |
|---|---|---|
| `0x2B3C4` | `moveb %a0@(89),%d0 / extw / extl / addl %d0,%d0` | `dir`, doubled for a WORD index |
| `0x2B3CE` | `lea %a5@(-772),%a0 / addal %d0,%a0 / movew %a0@,%d0` | `simdrow[dir]` |
| `0x2B3D6` | `lslw #2,%d0` | `* 4` |
| `0x2B3DC` | `moveb %a0@(93),%d1 / extw / addw %d0,%d1` | `+ tr_reg[R_TANKY]`, 16-bit |
| `0x2B3E4` | the same from `lea %a5@(-756),%a0` against `%a0@(92)` | `simdcol[dir] * 4 + tr_reg[R_TANKX]` |
| `0x2B408` | `movew %d2,%sp@- / movew %d1,%sp@-` | the column pushed first, so the ROW is parameter one |
| `0x2B40C` | `jsr %pc@(0x2B04C) / addql #4,%sp` | `dofire(row, col)` |

Three notes.

* **A5 `-772` is the row table and `-756` the column table**, because `-772`'s
  word is added to register 23 and `-756`'s to register 22. `setdest`
  (`0x2C2A8`) reads the same two offsets. They are sixteen apart, which is
  eight words, so the two tables are adjacent and 8-entry — and that is what
  lets them be found in the DATA resource (below).
* **The `* 4` is `fireops.c`'s own literal**, not `dofire`'s walk cap. The two
  numbers agree, and the agreement is the design: the statement aims at the
  far edge of weapon range and the walk takes exactly four steps to reach it.
  On the ST this is the line that needed `-@mulglob` widened, because Alcyon
  rewrites a multiply by four into a shift before that flag's guard is
  reached; the Macintosh compiler emitted `lslw #2` too.
* **Nothing clamps the square, and that is INERT.** A tank on row 2 firing
  North builds row `-2` and `dofire`'s `fldclip()` pulls it to 0 — but
  `fldclip` clamps each axis to `0..MAPLAST`, which is precisely what
  `setdest` does to a MOVE destination, so a clamp in the handler would
  produce the identical square and no test can separate the two spellings.
  Said so in the code. What **is** observable is the absence of a refusal: the
  shot happens, at the edge square, at full cost.
  `test_fire_along_a_heading_from_the_edge_is_not_refused` pins it twice —
  into an open square, where the edge craters, and into the `TR_EDGE` border a
  shipped battlefield actually has, where the walk stops on a `TT_WALL` and
  `hitfld()` leaves it alone, so the round is thrown away in full.

### `firexy` (`0x2B414`), and the operand order

The brief for this slice asked for this to be settled from the image rather
than from the ST, because an earlier revision of this directory was bitten by
two compensating errors of exactly this kind. Seven instructions:

| Address | Instruction | C |
|---|---|---|
| `0x2B414` | `linkw %fp,#-2` | one word of frame: the ST's `x` |
| `0x2B418` | `jsr %pc@(0x2A1E8)` | `opval()` — the **first** operand |
| `0x2B41C` | `movew %d0,%fp@(-2)` | parked in the temp |
| `0x2B420` | `jsr %pc@(0x2A1E8)` | `opval()` — the **second**, left in `d0` |
| `0x2B424` | `movew %fp@(-2),%sp@-` | the temp pushed FIRST |
| `0x2B428` | `movew %d0,%sp@-` | `d0` pushed LAST |
| `0x2B42A` | `jsr %pc@(0x2B04C) / addql #4,%sp` | `dofire(...)` |

The last push is the lowest stack address and so is parameter one, and
parameter one is the row. **Therefore the first operand fetched is the column
and the second is the row**: the statement reads `AT <x> <y>` and `dofire`
takes `(row, column)`.

Two independent corroborations:

* **`getdist` (`0x2B434`)**, the statement next door and already
  reconstructed here, parks its first operand in `fp@(-2)` too, subtracts the
  **second** from register 23 (the row) at `0x2B448` and the **first** from
  register 22 (the column) at `0x2B45C`. Same convention, different function,
  different instruction stream. Note that the Macintosh compiler evaluates
  `max`'s two arguments left to right here and Alcyon evaluates them right to
  left (ST `0x19A2E` reads register 22 first) — and the convention survives
  that, which is the point.
* **The ST `firexy` (`0x199FA`)** pushes the temp at `0x19A08`, *before* it
  calls `opval` the second time, where the Macintosh pushes it after. Two
  different code generations, the same argument order.

That is also what the temporary in the ST source is *for*. `dofire(opval(),
opval())` would compile to either order, because C does not sequence two
arguments' evaluation; `x = opval(); dofire(opval(), x);` sequences them by
hand. `test_firexy_fetches_the_column_first` fires at `(x = 22, y = 18)` from
`(20, 20)` and asserts the crater is at row 18 column 22 while row 22 column
18 is untouched, so a swap fails it; it also checks that exactly two operand
bytes are consumed, and repeats the shot with variable operands (`0xB5`,
`0xB6`) to show that the order is the fetch order and not the literal order.

### `simdrow[]` and `simdcol[]`, read out of the DATA resource

The scanning revision recorded an evidence limit on `distreg[]` and the firing
revision retired it; this one retires the same limit for the two compass-step
tables, which until now carried the ST's values on trust.

The Macintosh code pins the shape: two adjacent 8-entry WORD tables at A5
`-772` (row) and `-756` (column), read by `setdest` and by both direction
FIRE forms. In `../files/omega_extract_all/other/DATA_0.bin` the thirty-two
bytes

```
ffff ffff 0000 0001 0001 0001 0000 ffff      simdrow, file 0x0F92
0000 0001 0001 0001 0000 ffff ffff ffff      simdcol, file 0x0FA2
```

occur at `0x0F92`, sixteen apart exactly as the two A5 offsets are. **The
spacing alone is not enough here, and this is the methodological point**: the
same 32 bytes also occur at `0x00B6`, so a bytes-plus-spacing match has two
candidates. What settles it is the *run of neighbouring tables in A5 order*:
at `0x0FB2`, immediately after `simdcol`, come `terrtyp[]`'s ninety-six bytes
(A5 `-740`, and `-756 + 16 = -740`), and at `0x1012`, immediately after those,
`cpuspd[]`'s eleven words `0000 009f 0074 005f ...` (A5 `-644`, and
`-740 + 96 = -644`). Four tables, four A5 offsets, one contiguous run. Nothing
resembling `terrtyp[]` follows the occurrence at `0x00B6`.

Both tables match the ST byte for byte. `src/ccl_vm.c` now holds **one** copy
of each, behind `omega_ccl_simdrow()` / `omega_ccl_simdcol()`, read by
`set_move_destination()` and by the two direction FIRE forms — which is what
`recon/omega/fireops.c` establishes about the originals ("they are genuinely
global and no reader owns them as statics"), and answers the question
`recon/omega/movshld.c` left open. Breaking one entry now fails a movement
fixture *and* a firing fixture.

### What was revert-checked

All **25** distinguishable new rules, one at a time, each with `build/`
removed first, each caught by a named test: the four register pairs and the
row/column order of each (`test_the_four_stored_square_fire_forms`); `firscn`
reading register 1 and `firetdr` register 19, both multipliers, the two delta
tables and their order (`test_the_two_direction_fire_forms_reach_four_squares_out`);
`firscn`'s own square, caught from an asymmetric position by
`test_fire_along_a_heading_from_the_edge_is_not_refused`; `firexy`'s operand
order and its two operand fetches (`test_firexy_fetches_the_column_first`);
all seven optab slot numbers
(`test_the_seven_fire_slots_run_from_the_opcode_stream`); and the table values
and bounds, which are caught by the older movement fixtures before the new
table test even runs — `test_move_all_eight_headings` and
`test_position_register_numbers` — which is itself the proof that the mover
and the gunner now read one table.

**One rule in the slice is inert and is named as such in the code**: the
handlers' absence of a clamp, for the reason given above. Nothing else here
resisted a test.

## The sweep engine: `doscan` and the six scan statements

`doscan` is `0x2AB06`..`0x2B04C` in CODE 7 -- 1350 bytes, one
`linkw %fp,#-38` frame, ending exactly where committed `dofire` (`0x2B04C`)
begins. It is `recon/omega/doscan.c`, whose ST twin is `0x18e22`..`0x19484`,
1634 bytes and `link a6,#-32`. The six-byte difference in the frame is the
whole story of the two compilers here: the ST's Alcyon kept its temporaries in
registers and the Macintosh compiler spilled three words, so `-38` is the ST's
thirty-two declared bytes plus six. That is what fixes the local set --
fourteen locals, twelve `WORD` and two pointers, in the order the ST declares
them:

| slot | local | first written at |
|---|---|---|
| `-2` / `-4` | `sr` / `sc` | `0x2AC92`, `0x2ACA8` |
| `-6` / `-8` | `r` / `c` | `0x2AD46`, `0x2AD4C` |
| `-10` / `-12` | `r1` / `c1` | `0x2AC8A`, `0x2ACA0` |
| `-14` / `-16` | `r2` / `c2` | `0x2AC8E`, `0x2ACA4` |
| `-18` | `range` (the ANGLE row) | `0x2AC12` |
| `-20` | `dir` | `0x2AB9C` |
| `-22` | `n` (the RAY COUNT) | `0x2AC20` |
| `-24` | `t` | `0x2ACBC` |
| `-28` / `-32` | `base` / `p` | `0x2AC7C`, `0x2AC78` |
| `-36` / `-38` | compiler temporaries | `0x2AFCE`, `0x2AFE2` |

The register file is at tank + 70 and `tr_wait` at tank + 68 throughout, which
is how every offset below becomes a register number. `curtnk` is A5 `-780`,
`simcur` A5 `-782` (a WORD), `curtank` A5 `-19304` (a BYTE), `fldmap` A5
`-23402`, `terrtyp[]` A5 `-740`, `simcpu.tkteams[]` A5 `-2037`,
`simcpu.strty[]` A5 `-2013`, `simcpu.strtx[]` A5 `-2011`, `simstat.delrow` A5
`-836` and `delcol` A5 `-834` -- every one of them an offset an earlier slice
of this audit had already established.

### `doscan` (`0x2AB06`), statement for statement

```
0x2AB0A  curtnk->tr_reg[R_SCANMODE] = what
         moveal %a5@(-780),%a0 / moveb %fp@(9),%a0@(133)
         -- 133 - 70 = register 63.  A direct byte store, not an INVSet.
0x2AB14  cmpiw #4,%fp@(8) / blts         THE test: detect or scan
0x2AB20    moveq #4  / moveb %d0,%a0@(68)   CY_DETECT, and no lock clear
0x2AB2C    clrb %a0@(129)                   R_SCANLOCK (129 - 70 = 59)
0x2AB34    moveq #8  / moveb %d0,%a0@(68)   CY_SCAN
0x2AB3A  cmpiw #3,%fp@(8) / beqs 0x2AB4E
         -- an HQ scan SKIPS the next clear and nothing else
0x2AB42  moveaw %fp@(10),%a0 / addal %a5@(-780),%a0 / clrb %a0@(70)
         -- tr_reg[lastreg] = 0; then 69, 68, 67 at 0x2AB56/62/6E, which
            are lastreg - 1, - 2 and - 3
0x2AB72  moveb %a5@(-19304),%d0 / extw / cmpw %a5@(-782),%d0 / bnes
0x2AB7E  cmpiw #4,%fp@(8) / bges
0x2AB86  clrw %a5@(-834) / clrw %a5@(-836)
         -- delcol then delrow, which is `delrow = delcol = 0' compiled
            right to left
0x2AB8E  jsr %pc@(0x2A3C6)                usefuel(), ONCE, before everything
0x2AB96  dir = tr_reg[R_SCANDIR]          moveb %a0@(71) / extw (71 - 70 = 1)
0x2ABA0  cmpiw #4,%fp@(8) / blts 0x2ABE2  the scan arm
0x2ABB0    jsr %pc@(0x2A1E8) / andiw #7   opval() & DIR_MASK, for what == 4
0x2ABCA    moveb %a0@(89) / extw          R_TANKDIR (89 - 70 = 19), what == 5
0x2ABD4    clrw %fp@(-18) / moveq #3      angle row 0, three rays
0x2ABE6  cmpib #100,%a0@(74) / bgew 0x2B048   R_SCANDAMAGE (74 - 70 = 4)
0x2ABF4  tstb %a0@(13)      / beqw 0x2B048    tr_part[PART_SCANNER] (9 + 4)
0x2AC00  tstb %a0@(88)      / beqw 0x2B048    R_FUELLEVEL (88 - 70 = 18)
0x2AC0C  moveb %a0@(73) / extw / movew %d0,%fp@(-18)   register 3 -> the row
0x2AC1A  moveb %a0@(72) / extw / movew %d0,%fp@(-22)   register 2 -> the count
0x2AC28  tstb %a0@(130) / beqs / asrw %fp@(-22)   R_SHIELDUP (130 - 70 = 60)
0x2AC32  btst #0,%fp@(-19) / beqs / lslw %fp@(-22)   DIR_DIAG, then doubled
0x2AC46  jsr %a5@(850)                    tnkrot(simcur, dir), entry 102
0x2AC50  jsr %a5@(658)                    drwstep(simcur), entry 78
0x2AC56  movew %fp@(-18),%d0 / extl / asll #4 / addl %a5@(-528),%d0
0x2AC62  movew %fp@(-20),%d1 / extl / addl %d1,%d1 / addl %d1,%d0
0x2AC6E  moveaw %a0@,%a0 / addal %a5@(-528),%a0 / lea %a0@(80),%a0
         -- base = p = scantbl + 80 + *(WORD *)(scantbl + (row<<4) + (dir<<1))
0x2AC84  sr = r1 = r2 = tr_reg[R_TANKY]   moveb %a0@(93) (93 - 70 = 23)
0x2AC9A  sc = c1 = c2 = tr_reg[R_TANKX]   moveb %a0@(92) (92 - 70 = 22)
0x2AFAC  subqw #1,%fp@(-22) / tstw / bgew 0x2ACB0      while (--n >= 0)
0x2ACB8  t = *p++                          moveb %a0@,%d0 / extw -- SIGNED
0x2ACC0  movew #240,%d0 / andw / cmpiw #128 / bnes     the restart marker
0x2ACCE  moveq #15 / andw / swap / clrw / swap / addl %fp@(-28),%d0
         -- p = base + (t & 15), zero-extended to a long
0x2ACF6  r1 += t; then c1, r2, c2 at 0x2AD06/16/26, each a signed byte
0x2AD2A  pea %fp@(-12) / pea %fp@(-10) / jsr 0x2A6EE   fldclip(&r1, &c1)
0x2AD38  pea %fp@(-16) / pea %fp@(-14) / jsr 0x2A6EE   fldclip(&r2, &c2)
0x2AD46  r = r1; c = c1
0x2AD52  t = fldmap[r][c]                 asll #6 on the row, A5 -23402
0x2AD6C  btst #7,%d0 / beqw 0x2AE34       FM_TANK
0x2AD74    cmpiw #3,%fp@(8) / beqw 0x2AF1C    an HQ scan skips the square
0x2AD7E    jsr %pc@(0x2A976)                  tnkhere(r, c) -- row pushed last
0x2AD90    tstw / bltw 0x2AF1C                t < 0
0x2AD9C    cmpw %a5@(-782),%d0 / beqw         t == simcur
0x2ADA4    cmpiw #4,%fp@(8) / bges 0x2ADDE    a detect ignores teams
0x2ADAC    lea %a5@(-2037),%a0 / addaw %a5@(-782),%a0 / tstb %a0@ / beqs
           -- `!simcpu.tkteams[simcur]', the RAW byte
0x2ADB8    tkteams[t] & 15 against tkteams[simcur] & 15, beqw   TEAMOF()
0x2ADDE    cmpiw #2,%fp@(8) / bnes 0x2AE02    only SK_ENEMY asks cansee
0x2ADE6    cansee(sr, sc, r, c) / tstb %d0 / beqw     jsr 0x2A8F4
0x2AE0A    cmpiw #4,%fp@(8) / bges / moveq #7 : addiw #128,%d0
           -- OB_TANK for a detect, t + FT_TANK for a scan
0x2AE2C    moveb %d0,%a0@(70) / braw 0x2AFBC          tr_reg[lastreg], found
0x2AE34  cmpiw #2,%fp@(8) / beqw 0x2AF1C    SK_ENEMY reads no terrain
0x2AE42  jsr %a5@(58)                       the switch helper, entry 3 (0x158)
0x2AE46  0001 0006 00d2 000c 00ce 0034 00a0 009e 009c
         -- bounds 1..6, a default and six displacements, each relative to
            its OWN word: default 0x2AF1C, case 1 0x2AE58, case 2 0x2AF1C
            (unreachable), case 3 0x2AE84, cases 4/5/6 all 0x2AEF2
0x2AE58  case 1: terrtyp[t] (A5 -740), cmpiw #3 / bltw    TT_DEBRIS and up
0x2AE84  case 3: cmpiw #83,%fp@(-24) / bnew               the RAW code TR_HQ
0x2AE8E          TEAMOF(simcur); if non-zero, strty[2 - t] == r (A5 -2013)
                 and strtx[2 - t] == c (A5 -2011)
0x2AED4          cansee(sr, sc, r, c); found with NOTHING stored
0x2AEF2  cases 4/5/6: terrtyp[t], cmpiw #2 / blts         TT_WATER and up
0x2AF1C  the step: row toward r2, and only with the row arrived does an
         arrived column break; then the column, every pass
0x2AF6C  (!r1 && !r2) || (!c1 && !c2) || both rows >= 63 || both cols >= 63
0x2AFBC  found: max(abs(sr - r), abs(sc - c)) -- jsr %a5@(2954) twice for
         abs (entry 365, 0x14DE4) and jsr %a5@(3122) for max (entry 386,
         0x14DC2), with abs(sr - r) pushed as max's FIRST argument
0x2AFFC  tr_reg[lastreg - 1] = that; then 68 and 67 at 0x2B008/16, the ROW
         above the column
0x2B01C  curtank == simcur && what < 4: delrow = r - sr, delcol = c - sc
```

Every line matches `recon/omega/doscan.c` statement for statement. No
divergence beyond code generation.

### Which register is the range and which the angle

This is the one question the ST header leaves reading oddly, and it is settled
from two independent Macintosh sites rather than from the ST's local names.

`batlset` derives both from the SCANNER part, `tr_part[PART_SCANNER]` at
tank + 13, read at `0x2D1B2`:

```
0x2D1BC  cmpiw #10,%fp@(-4) / bnes
0x2D1C8    moveq #4 / moveb %d0,%a0@(73)        register 3 = 4 for part 10
0x2D1D0    (n - 1) divsw #3, swap, +1 / moveb %d0,%a0@(73)   else 1..3
0x2D1E8  cmpiw #4 / blts ; cmpiw #7 / blts
0x2D1F8    moveq #50 : moveq #35 : moveq #20
0x2D206    moveb %d0,%a0@(72)                   register 2 = 20, 35 or 50
```

So **register 3 (tank + 73) is an ANGLE CODE, 1..4**, and **register 2
(tank + 72) is a RANGE, 20/35/50**. `doscan` then reads tank + 73 into the
variable it scales by `asll #4` to index the forty-word header (`0x2AC0C`,
`0x2AC5C`) and tank + 72 into the loop counter (`0x2AC1A`, `0x2AFAC`). The
angle picks one of five fan shapes; the range is the number of rays walked
along it. The ST's `doscan.c` names the first local `range` and the second
`n`, which is what reads backwards; `recon/omega/tnkrec.h`'s register names
are right, and `recon/omega/batlset.c` says the same thing from the other end.

A useful consequence: the header index is at most `4 * 16 + 7 * 2 = 78`, and
the header is 80 bytes, so in play the table read cannot leave it. The bound
`src/simulation.c` puts on both reads is a host adaptation, named as such.

### `SCANTBL.DAT` and `rdscan` (`0x26E16`)

```
0x26E1A  movel %a5@(-18744),%a5@(-528)    scantbl = mempool
0x26E20  movew #1024,%sp@- / movel %a5@(-528),%sp@- / movew %fp@(8),%sp@-
0x26E2C  jsr %a5@(3114) / cmpiw #1024,%d0 / beqs / moveq #0 : moveq #-1
```

Three lines, exactly `recon/omega/rdscan.c`'s `rdscan()`. The read happens
before the length is checked, so a short file leaves the table part-written;
that is reproduced, which is why `omega_rdscan` cannot be written as a read
into a temporary.

**The file is byte-identical on every platform the game shipped on.** All five
copies in this repository -- `Omega Macintosh/.../OMEGA_DATA/SCANTBL.DAT`, the
Atari ST's `OMEGA/OMEGA.DSK/SCANTBL.DAT`, the ST disk image's, the Amiga disk
image's and `Omega_Python/disk/`'s -- are the same 1024 bytes, md5
`7aba2b1aeda0618ced5febe1c4b3724f`. The suite reads the Macintosh copy and the
ST copy and compares them, so the claim is checked and not asserted.

The format, as `doscan` reads it and as `Scripts/SCANTBL_DAT_reader.py`
independently reads it:

* bytes 0..79: forty big-endian WORDs, five scanner-angle rows of eight
  headings, each an offset from byte 80. The shipped values run 0..611.
* byte 80 on: four-byte records of SIGNED deltas -- two for the NEAR end of
  the ray and two for the FAR end, applied cumulatively to the tank's own
  square.
* a record whose first byte is `0x8n` is a restart: the cursor goes to
  `base + n` and the record is read from there. The shipped file uses exactly
  two of the sixteen -- `0x80` where the whole stream repeats and `0x84`
  (skip the opening record) for every heading of the 45-degree and 60-degree
  fans and for the four diagonals of the narrow one. That second value is why
  `base + (t & 15)` is not `base`:
  `test_the_ray_stream_restarts_four_bytes_in` fails if it is.

Row 0 is the DETECT fan: eight five-byte streams -- one record plus a `0x80`
-- each the single square one step along its heading, which is exactly
`simdrow[]`/`simdcol[]` and is asserted against them. Angle row 1 going east
is the fan the new tests are built on, because its ray `i` covers exactly
column `TANKX + i`, so a found column names the ray.

### The six statements, and the slot numbers

Each is two pushes and a `jsr %pc@(0x2AB06)` with no stack frame at all --
the Macintosh compiler left out the `link a6,#0` the ST's gave the three SCAN
wrappers:

| slot | optab entry | address | pushes | statement |
|---|---|---|---|---|
| 10 | 515 | `0x2B2BC` | `#16`, `#4` | `DETECT OBSTRUCTION AT <n>` |
| 13 | 518 | `0x2C5F2` | `#45`, `#3` | `SCAN FOR ENEMY HQ` |
| 20 | 525 | `0x2C602` | `#8`, `#1` | `SCAN FOR THE CLOSEST OBJECT` |
| 36 | 541 | `0x2B2DC` | `#16`, `#5` | `DETECT OBSTRUCTION AT TANK DIRECTION` |
| 37 | 542 | `0x2B2CC` | `#16`, `#6` | `DETECT OBSTRUCTION AT SCANNER DIRECTION` |
| 58 | 563 | `0x2C612` | `#12`, `#2` | `SCAN FOR THE ENEMY TANK` |

The pushes are listed in the order the handler makes them, so the SECOND one
is argument one -- 68000 C pushes right to left, which makes the kind the
first parameter and the answer block the second, exactly as
`recon/omega/scnfor.c` writes `doscan(SK_HQ, R_RANDOMNUM)`.

The slots are read out of `optab[]` and not assumed. The table is 108 longs at
A5 `-524`, dispatched at `0x2D44E`..`0x2D45A` with
`asll #2 / lea %a5@(-524),%a0 / addal %d0,%a0 / moveal %a0@,%a0 / jsr %a0@`,
and the 108 longs are in the DATA resource at file offset `0x106C`:
`0x00000FEA`, `0x00000FF2`, ... `0x00001342`, in steps of eight. Those are A5
jump-table displacements, and `(d - 34) / 8` turns them into entry numbers
505..612 -- 108 exactly. `optab[i]` is therefore the ADDRESS of jump-table
entry 505 + i, which `jsr %a0@` jumps to and the entry's own `jmp` completes;
`../omega_symbols.txt` numbers the entries, and that is where the six
addresses above come from. The arithmetic run is perfectly regular, so unlike
`simdrow[]` it identifies itself without needing a neighbouring table.

Two confirmations worth recording. First, the three DETECT forms were left as
named seams at `0x2B2BC`, `0x2B2DC` and `0x2B2CC` by the FIRE revision; all
three are confirmed, and **which is which** is fixed by the immediates in the
handlers themselves rather than by the slot numbering -- `0x2B2CC` pushes 6,
the scanner heading, and `0x2B2DC` pushes 5, the hull. Second, a scan of the
whole image for references to `0x2AB06` finds **six pc-relative `jsr`s and
nothing else** -- no jump-table entry and no long constant -- so `doscan` is
private to its file, exactly as `recon/omega/scnfor.c` says of the ST.

### What the engine decides, and what it refuses

* **A DETECT is not a scanner statement.** All three refusals are inside the
  `what < 4` arm, so `DETECT OBSTRUCTION` answers with `R_SCANDAMAGE` at 100,
  with `tr_part[PART_SCANNER]` zero and with `R_FUELLEVEL` zero. It charges 4
  cycles against a scan's 8, leaves `R_SCANLOCK` alone, sweeps three rays of
  angle row 0 whatever the scanner is, reports a tank as the flat `OB_TANK`
  rather than `FT_TANK | n`, and never touches `simstat.delrow`/`delcol` --
  not even to clear them. This settles against the game's manual a point this
  project has met before: the DETECT forms are a one-square feel ahead, not a
  use of the scanner.
* **The HQ scan is the only kind that leaves `lastreg` alone**, and it is not
  a defect. The HQ answer is three registers wide -- 44, 43, 42, with the
  DISTANCE as its found flag, which `recon/omega/simthen.c`'s IF ENEMY HQ WAS
  FOUND tests as `tr_reg[44] && <= 4` -- and 45 above them is `R_RANDOMNUM`,
  which `recon/omega/fireops.c`'s two GET RANDOM forms own. Skipping the
  clear, and storing nothing on the found path, is what keeps a `SCAN FOR
  ENEMY HQ` from wiping another statement's answer.
* **`R_DRAWDIR` is written on every sweep.** `tnkrot` (entry 102, `0x5B42`)
  ends `INVSet(tank, 62, dir)` at `0x5BE2`, OUTSIDE the `is it on screen and
  is it not already facing that way` guard, so a `DETECT OBSTRUCTION AT <n>`
  swings the drawn turret to the operand heading while leaving `R_SCANDIR`
  exactly where it was. `drwstep` (entry 78, `0x5CE4`) writes no register at
  all. The drawing in both is a seam; the `INVSet` is reproduced, and
  `src/simulation.c` deliberately does NOT route it through the
  `turn_scanner` sink, whose contract is a host veto on a write of
  `R_SCANDIR`.
* **A square carrying `FM_TANK` is only ever a tank.** The terrain under it is
  never read, and an HQ scan skips such a square outright, so a headquarters
  with a cybertank standing on it cannot be found. A stale occupancy bit --
  a `DEAD_GONE` tank whose `explode()`/`fldset()` has not run -- therefore
  hides its square from every kind.
* **Three different terrain thresholds**, and the ordering of `terrtyp[]`'s
  classes is what makes them differ: `SCAN FOR CLOSEST OBJECT` takes
  `TT_DEBRIS` and up, so it walks straight through water; every `DETECT
  OBSTRUCTION` takes `TT_WATER` and up, so water obstructs a tank that
  neither sight nor a shell cares about; `SCAN FOR ENEMY TANK` reads no
  terrain at any class. `SCAN FOR ENEMY HQ` reads the RAW code and compares it
  with 83, which is why neither the ruin 84 (class `TT_DEBRIS`) nor another
  building of code 65..75 (class `TT_HOUSE`, the same class as 83) is an
  answer.
* **Sight is asked for two kinds only**, `SCAN FOR ENEMY TANK` and `SCAN FOR
  ENEMY HQ`, and terrain never stops the ray for an enemy scan -- the walk
  goes through the trees and reaches the tank, and `cansee()` alone refuses.
* **The nearest answer ends the whole sweep**, not just the ray it is on: the
  image reaches `0x2AFBC` with a `braw` from six places inside two nested
  loops, which is why `src/simulation.c` uses the ST's `goto found`.
* **The sweep gives up when both ends of a ray leave the same edge.** Either
  end still on the board keeps it going, which is what lets a wide fan carry
  on past a corner; both ends off, and the remaining range is abandoned.

### Rules, revert checks and what is inert

Of the **76** distinguishable new rules, **72 were revert-checked one at a
time, each with `build/` removed first, and each was caught by a named test**.
The full log is reproducible from the patch list; the mapping from rule to
test is the one the code comments give.

**Two rules are inert by construction and are named as such in the code:**

* **Which axis the inner walk steps first.** Both axes are stepped on every
  pass and the loop leaves only when both have arrived, so writing the column
  pair before the row pair gives the same squares in the same order.
  Reversing it leaves the suite passing. The order of the two TESTS inside
  each pair is NOT inert: `else if (c == c2) break` against a plain
  `else break` is what lets a horizontal ray finish its column, and
  `test_the_sweep_stops_when_both_ends_leave_the_map` pins it on ray 4 of the
  narrow fan going north, which is a horizontal segment.
* **The `what != SK_ENEMY` guard in front of the terrain switch** (`0x2AE34`).
  The switch's own table sends case 2 to the default arm, so `what == 2`
  reaches the step either way. The ST writes both; so does this.

**Two more cannot be revert-checked on a host at all, and are named as such
too:** the two `fldclip()` calls. They are not inert in the original -- they
are what keeps the `fldmap[]` index in range -- but on the board they change
nothing, because a ray with one end off an edge still passes through that
edge's square on its way to the other end, so the set of ON-BOARD squares
walked is the same. The only states that separate clipped from unclipped are
out-of-bounds reads of `fldmap[]`, which the 68000 performs harmlessly and a C
host may not perform at all. Dropping either call leaves the suite passing and
makes the cell read undefined.

**No new defect in `src/`**, and no Macintosh/ST divergence beyond code
generation.

### Two comment errors in `recon/omega/tnkrot.c`, reported and not edited

The ST tree gates on a byte-identical build and is not edited from here. Both
are in the header comment only; the code is right.

1. **The header is titled `TNKTURN.C`.** `recon/omega/tnkrot.c` opens
   `TNKTURN.C - swing a cybertank round to a new facing, at 0x20f16`, but
   `TNKTURN.C` is a different module -- `recon/omega/tnkturn.c`, `0x20ff0`,
   the chassis half, correctly titled -- and this file defines `tnkrot` at
   `0x20f16`, the scanner half. `tnkrot.h` has it right.
2. **It places `drwstep`'s call site in the wrong routine.** The header says
   the line before `0x21110`'s own call site `(0x18ff4, inside the
   simulated-CPU move opcode)` is `0x20f16(tank, dir)`. `0x18ff4` is inside
   the SWEEP ENGINE, `0x18e22`..`0x19484`, not a move opcode. This is exactly
   the mistake `recon/omega/scnfor.c` flagged in `drwstep.c` -- "Worth a
   one-line correction there, not made here" -- and `drwstep.c` has since been
   corrected while `tnkrot.c` has not. This revision's disassembly of the
   Macintosh twin confirms it from the other platform: the only caller of
   `drwstep` (entry 78) in the region is `0x2AC50`, which is inside `doscan`
   (`0x2AB06`..`0x2B04C`).

### Limits of evidence

* ~~**`!simcpu.tkteams[simcur]`** (`0x2ADB4`) tests the RAW roster byte~~ --
  **CLOSED by the series revision.** The byte's high nibble is the tank's
  place in its team (`commons.h` `PLACEOF`), and the thing that writes a place
  is `savesim()` (`0x80C8`), which this revision reconstructs. So
  `OmegaSimulation::tkteams[]` now carries the raw byte, `doscan`'s test
  (`0x2ADB4`) and `launscn`'s (`0x2BFA2`) read it rather than the team nibble,
  and `test_a_place_without_a_team_is_still_a_team_to_the_raw_byte` drives a
  byte whose two nibbles disagree through `batlset`, `doscan` and `launscn` --
  which no state this directory could reach before could produce. The team
  COMPARISONS are still the masked form the image has (`andiw #15` at
  `0x2ADC4` and `0x2ADD4`).
* **The register NUMBERS** 2, 3, 59, 60, 62 and 63 are fixed by the offsets
  the image uses -- tank + 72, 73, 129, 130, 132 and 133 against a register
  file at tank + 70 -- and by
  `batlset`'s derivations; which player-visible NAME belongs to each still
  comes from `recon/omega/tnkrec.h`, which is the ST source's own naming and
  not an image fact. Nothing in this slice depends on the names.
* **The `SCANTBL.DAT` bounds** in `src/simulation.c` are host adaptations and
  are named as such: the original holds a pointer and indexes it with
  whatever the register file and the file's own bytes say. Neither bound can
  be reached with the shipped file and a tank built in the designer.

## Scoring a battle: `endbatl` and the driver

### How `0x2D56A` was re-derived

The ledger carried `0x2D56A` as `endbatl`'s address from the ST side. It was
not taken on trust:

* `simover` (`0x2D540`, committed) ends at the `rts` at `0x2D568`, and the
  next `linkw` is at `0x2D56A`.
* The body runs to the `rts` at `0x2D678` and the next `linkw %fp,#0` is at
  `0x2D67A`, which takes one WORD argument, dispatches on it with
  `jsr %a5@(58)` (the sparse-switch helper) and reads
  `simstat.numlive`/`delrow`/`delcol` -- `simval`, `recon/omega/simval.c`
  (`0x1c8e6`). So the Macintosh keeps the same file order the ST does:
  `simctl.c`, `endbatl.c`, `simval.c`.
* 272 bytes against the ST's 322, one `linkw %fp,#-4` frame against the ST's
  `link a6,#-4`, and the first two instructions are the same statement:
  Macintosh `cmpiw #5120,%a5@(-846) / bgew`, ST
  `cmpiw #5120,0x392aa / bgew` at `0x1c7a8`.
* **One caller, and not through the jump table.** A scan of the whole image
  for `jsr %pc@`, `bsr` and `jsr abs.l` reaching `0x2D56A` finds exactly one
  site, `0x26D5C`, and `omega_symbols.txt` lists no jump-table entry at that
  address. `0x26D5C` is inside `0x26D36`..`0x26E14`, which ends where
  committed `rdscan` (`0x26E16`) begins -- `recon/omega/simchar.c`'s
  `simidle` (`0x05936`).

### `endbatl` (`0x2D56A`) = `recon/omega/endbatl.c`

Frame: `linkw %fp,#-4`, `i` at `fp@(-2)` and `n` at `fp@(-4)`, which is the
ST's two `WORD` locals exactly.

| Macintosh | Instruction | ST statement |
|---|---|---|
| `0x2D56E` | `cmpiw #5120,%a5@(-846) / bgew 0x2D5F6` | `if (simstat.stalltm < STALL_MAX)` -- the SAME word and literal `simover` tests at `0x2D548` |
| `0x2D578` / `0x2D5EA` | `clrw %fp@(-2)`; `moveb %a5@(-2176),%d0 / extw / cmpw %fp@(-2),%d0 / bgts` | `for (i = 0; i < simcpu.numtank; i++)`, `numtank` a BYTE sign-extended |
| `0x2D580` | `movew #61,%sp@- / movew i,%sp@- / jsr %a5@(1082) / tstw %d0 / bnes` | `!INVGet(i, R_ISDEAD)` -- entry `(1082 - 34) / 8 = 131` = `0x83AC`. A **non-zero** test, so `DEAD_HIT` counts as dead here too |
| `0x2D592` | the same with `#18`, `tstw / beqs` | `&& INVGet(i, R_FUELLEVEL)` |
| `0x2D5A4` | `lea %a5@(-2037),%a0 / addaw %fp@(-2),%a0 / moveb %a0@,%d0 / extw / andiw #15,%d0` | `TEAMOF(i)` = `simcpu.tkteams[i] & TM_TEAM` |
| `0x2D5B4` | `swap / clrw / swap / addl %d0,%d0 / lea %a5@(-844),%a0 / addal %d0,%a0 / tstw %a0@ / beqs` | `&& simstat.tmlive[TEAMOF(i)]`, a WORD array |
| `0x2D5C6` | `INVGet(i, 40) / addqw #1 / INVSet(i, 40, ...)` -- `jsr %a5@(1058)`, entry `128` = `0x8410` | `INVSet(i, R_WINS, INVGet(i, R_WINS) + 1)`. **Through `INVSet`**, so the 0..100 clamp applies to a victory count |
| `0x2D5F6` / `0x2D666` | the second loop, same bound | `for (i = 0; i < simcpu.numtank; i++)` |
| `0x2D5FE` | `moveb %a5@(-2176),%d0 / extw / subw %a5@(-838),%d0` | `simcpu.numtank - simstat.numlive`, the length of the kill roll |
| `0x2D608` | `movew i,%sp@- / movew %d0,%sp@- / pea %a5@(-798) / jsr %a5@(2986) / addql #8,%sp` | `memchr(killist, numtank - numlive, i)` -- entry `(2986 - 34) / 8 = 369` = `0x15036`. The `pea` is pushed LAST and so is parameter one |
| `0x2D61C` | the length recomputed, `cmpw %fp@(-4),%d0 / bgts 0x2D632` | `if (n >= simcpu.numtank - simstat.numlive)` |
| `0x2D62C` | `clrw %fp@(-4) / bras` | `n = 0` -- not in the roll, so it survived and finished FIRST |
| `0x2D632` | `numtank - n - 1`, then `movew %d0,%sp@- / movew #6,%sp@- / jsr %a5@(2930)` | `n = min(6, simcpu.numtank - n - 1)` -- entry `(2930 - 34) / 8 = 362` = `0x14DA0`; `#6` is pushed last and so is the left argument |
| `0x2D64E` | `movew i,%d0 / mulsw #7,%d0 / lea %a5@(-2009),%a0 / addal %d0,%a0 / addaw %fp@(-4),%a0 / addqb #1,%a0@` | `simcpu.tkranks[i][n]++`, a BYTE with a stride of seven |
| `0x2D672` | `addqb #1,%a5@(-2174)` | `simcpu.numbatl++`, also a BYTE |

The only Macintosh/ST difference in the whole function is code generation: at
`0x2D58E` and `0x2D5A0` the Macintosh emits `tstw %d0` after the `jsr`, where
the ST (`0x1c7ca`, `0x1c7dc`) branches straight off the condition codes
`INVGet`'s own last instruction left behind.

`min()` at `0x14DA0` was read as well as called: `cmpw %d6,%d7 / bgts` takes
the smaller, and `max()` next door at `0x14DC2` -- jump-table entry 386, which
`tnkdist` already uses -- is the same shape with `blts`. So the cap really is
a minimum and not a maximum.

### `simcpu`, confirmed outright

`commons.h` declares a 272-byte `struct simcpu`; `endbatl` touches four of its
fields and all four A5 offsets agree with it, which is more of the record than
any earlier slice needed:

| field | `commons.h` | A5 | seen at |
|---|---|---|---|
| `numtank` | +0, BYTE | `-2176` | `0x2D5EA`, `0x2D5FE`, `0x2D632` |
| `numbatl` | +2, BYTE | `-2174` | `0x2D672` |
| `tkteams[15]` | +139 | `-2037` | `0x2D5A4` |
| `tkranks[15][7]` | +167 | `-2009` | `0x2D656` |

The ST agrees from its own stream: `simcpu` is `0x38f90` and `endbatl` loads
`tkteams` at `0x3901b`, which is +139 exactly.

`killist[]` is A5 `-798`, which is `simstat` (`-846`) + 48 -- immediately past
the 48-byte status record. That is a Macintosh layout accident and **not** a
rule: on the ST the two are `0x36eee` and `0x392aa`, nowhere near each other.
It is worth recording only as corroboration of the record's size.

### Origin's `memchr` (`0x15036`), jump-table entry 369

**This is the trap in `endbatl`, and it is settled from the instruction stream
rather than from `recon/omega/string.h`.**

| Macintosh | Instruction | Meaning |
|---|---|---|
| `0x1503E` | `moveal %fp@(8),%a4` | parameter one is the POINTER, a LONG |
| `0x15042` | `movew %fp@(12),%d6` | parameter two is the LENGTH, a WORD |
| `0x15046` | `moveb %fp@(15),%d7` | parameter three is the VALUE, the low byte of a WORD |
| `0x1504A` | `moveq #0,%d5` | `i = 0` |
| `0x15050` | `cmpw %d6,%d5 / bges 0x1505C` | `while (i < n)`, SIGNED and made before the first load |
| `0x15054` | `lea %a4@,%a0 / addql #1,%a4 / cmpb %a0@,%d7 / bnes` | `&& c != *s++`, then `addqw #1,%d5` |
| `0x1505C` | `movew %d5,%d0` | **return the INDEX**, or `n` when nothing matched |

So the standard signature `(p, c, n)` and the standard pointer answer are both
wrong for this game. The five consequences are each asserted separately in
`test_memchr_answers_an_index_and_not_a_pointer`, and `endbatl`'s one call
depends on the last of them: "not found" has to come back as the length, or
nothing can tell a survivor from the tank that died first.

`memset` in the same module is `(p, n, c)` for the same reason, and as of the
series revision it HAS callers here: `batlset`'s register wipe
(`jsr %a5@(3146)` at `0x2D120`) and `savesim`'s `tkranks[]` wipe (the same
displacement at `0x813A`), the two the ST reconstruction names. Both were read
out of the frame rather than assumed, and the routine itself was disassembled
to settle it: `memset` is entry **389**, `0x14C8E`, where
`movew %fp@(12),%d1` is the LENGTH, `moveb %fp@(15),%d0` the VALUE and
`moveal %fp@(8),%a0` the pointer -- argument 2 is the count and argument 3 the
fill, the reverse of C. `batlset` pushes `#0 / #98 / pea tr_reg`, 98 being
`NREG`, and `savesim` pushes `#0 / #105 / pea tkranks`, 105 being 15 x 7.

`memchr` itself has **twelve** call sites in the Macintosh image --
`jsr %a5@(2986)` at `0x02000`, `0x023D0`, `0x03740`, `0x17BB2`, `0x1D142`,
`0x1D808`, `0x26B80`, `0x281B2`, `0x2D612`, `0x2E1D8`, `0x2E7E6` and
`0x2E830`. Only `0x2D612`, `endbatl`'s, is reconstructed; the other eleven are
in parts of the game this directory has not reached, and every one of them
will be using the same reversed signature.

### `simidle` (`0x26D36`) = `recon/omega/simchar.c`, the scoring half

| Macintosh | Instruction | ST statement |
|---|---|---|
| `0x26D36` | `tstb %a5@(-1818) / beqw` | `if (simrun)` -- the host's loop here |
| `0x26D3E` | `cmpiw #3,%a5@(-1750) / seq / negb / extw / movew %d0,%sp@-` | `simexec(simmode == SM_TEST)` -- the trace argument, a seam |
| `0x26D4C` | `jsr %pc@(0x2d33e)` | `simexec()` |
| `0x26D52` | `jsr %pc@(0x2d540) / tstb %d0 / beqw` | `if (simover())`, its `BOOLEAN` read as a byte |
| `0x26D5C` | `jsr %pc@(0x2d56a)` | `endbatl()` -- the only call to it in the image |
| `0x26D60` | `cmpiw #99,%a5@(-1824) / bges / addqw #1 : clrw` | `if (batlcur < 99) batlcur++; else batlcur = 0;` |
| `0x26D72` | `jsr %pc@(0x2d67a)` with `#3` | `simval(3)` -- reconstructed as of the series revision, and NOT inert here |
| `0x26D80` | `cmpiw #4,%a5@(-18750) / bnes ... cmpiw #3,%a5@(-1750) / beqs` | `if (prtkind == PK_SIM && simmode != SM_TEST)` -- the `.SIM` rewrite's two gates, both reconstructed; `fileact(..., wrtsim, ...)` itself is the seam |
| `0x26DAA` | `movew %a5@(-1824),%d0 / cmpw %a5@(-1826),%d0 / blts` | `if (batlcur < batltot)` -- another battle, or the end of the run |
| `0x26DB8` | `jsr %pc@(0x27902)` | `rstbatl()` -- reconstructed as of the series revision |
| `0x26DC4` on | `simmode == SM_EVAL` into `nxtscr = SCR_PROMO`, else `msgwait` and `simrun = simstep = 0`; `statdrw()`, `drwdisp()`, `mapblnk()` | the branch is reconstructed, the screens are seams |

The ORDER is the behaviour: `simkill()` runs at the end of the pass
`simexec()` just made, so a tank killed during that pass is already booked out
of `numlive` by the time `simover()` is asked -- which is why the battle ends
on the very call that killed it, and not a call later.
`test_the_driver_scores_the_battle_simover_calls_over` fails if the two are
swapped.

### What is reproduced that a reader might take for a bug

* **`endbatl` resets nothing.** `stalltm`, `numlive`, `tmlive[]` and
  `killist[]` all survive it untouched, so calling it twice scores the same
  battle twice. That is the original: `rstbatl()` is what sets the next battle
  up, and it is a seam. The driver test calls it repeatedly on purpose.
* **A victory count is clamped at 100**, because the write goes through
  `INVSet` like a damage register. Nothing lifts the clamp.
* **`numbatl` and every `tkranks[]` cell are BYTEs** bumped with `addqb`, so
  they wrap at 256. `prnsim.c` prints both masked, which is the original
  acknowledging it.
* **A tank with no team at all still collects wins**, because `TEAMOF(i)` is 0
  and `tmlive[TEAM_NONE]` counts the free-for-all pool.

### Two comment errors in `recon/omega/endbatl.c` — reported, not edited

Both are in its header, not its code; the C itself matches the Macintosh
statement for statement.

1. **"register 61 is 0; `tnkat.c` records that -1 is the only value ever
   written there."** It is not. `recon/omega/tnkrec.h` defines `DEAD_HIT` as
   **1**, `simkill.c` says in as many words that the SELF DESTRUCT opcode
   "puts 1 into register 61", and `tnkhurt()` writes the same 1 when the
   armour or the internals reach `DMG_MAX`. The claim is `tnkat.c`'s own
   ("the sole value ever written is -1"), written before `simkill.c` was, and
   `endbatl.c` repeats it. It matters exactly here: because 1 is a value the
   register takes, this test has to be a **non-zero** test and not a negative
   one, and it is -- Macintosh `tstw %d0 / bnes` at `0x2D58E`, ST `bnes` off
   `INVGet`'s own flags at `0x1c7ca`. Had `-1` really been the only value,
   `INVGet(i, 61) < 0` would have done, and a `DEAD_HIT` tank would have been
   paid a victory for a battle it did not survive.
2. **The account of `stalltm` names three of the counter's four sites and
   omits the fourth.** It gives "cleared at battle start (`0x1c46a`), bumped
   once per pass over the tanks (`0x1c4a2`) and cleared again at `0x194de`",
   and then concludes "so it counts passes since the last real move". The
   conclusion is right and the clear that makes it right is missing:
   scanning the ST text for `clr.w 0x392aa` and `addq.w #1,0x392aa` finds
   **exactly four** sites and no others --

   | ST | what it is |
   |---|---|
   | `0x194de` | `dofire`'s clear, after its four refusals |
   | `0x1bc08` | **`tnkmove`'s clear** -- the move, and the one omitted |
   | `0x1c46a` | `batlset`, battle start |
   | `0x1c4a2` | `simexec`, the per-pass bump |

   -- and `0x1bc08` is inside `tnkmove` (`0x1bb32`..`0x1bfee`), which
   `tnkmove.c` itself carries as `simstat.stalltm = 0`. The site the header
   does name, `0x194de`, it describes as "inside a tank opcode with seven call
   sites ... whenever a live tank acts": that is `dofire` (`0x19484`, whose
   "seven references in the whole text are the seven FIRE statements", per
   `dofire.c`), which is **not** an opcode but the shared body of those seven,
   and the clear is not "whenever a live tank acts" -- it sits *after* all
   four refusals, so a refused shot leaves the counter standing. The
   Macintosh twins of all four are `0x2B08A`, `0x2CC88`, `0x2D326` and
   `0x2D34A`, and this directory already carries every one of them.

### The inert rules

Two, both named beside the lines they describe:

* `memchr`'s truncation of its value argument to a byte. Its only caller here
  passes a tank number in 0..14 into an array of tank numbers, so writing
  `c != (int16_t)*s++` passes the whole suite.
* **`rstbatl`'s `simval(3)`** (`0x27A22`), added by the series revision.
  `batlset`'s own tail clears `delrow` and `delcol` three instructions earlier
  (`0x2D32A`, `0x2D32E`) and `simval(3)` clears the same two words
  (`0x2D6A6`, `0x2D6AA`), so no reachable state separates a `rstbatl` that
  makes the call from one that does not. It is written because the original
  writes it. `simidle`'s own `simval(3)` (`0x26D72`) is a DIFFERENT call on an
  arm that never reaches `rstbatl`, and that one is pinned by
  `test_the_series_runs_to_batltot_and_then_ends`.
* **`savesim`'s non-`else` second `if`** (`0x80FE`), which the series revision
  checked rather than inherited: the Macintosh re-loads `tkteams[i]` with its
  own `lea`/`addaw`/`cmpib #2` after the branch that may just have written
  `tkteams[i] |= b << TM_PLACE`, exactly as the ST source does. With
  `TM_PLACE` 4 a place can never make the byte read as `TEAM_2`, so `if` and
  `else if` are observationally identical and no test can separate them. It is
  safe only because of that constant, which is why it is recorded.

### Limits of evidence

* ~~**`batltot`** (A5 `-1826`) is read but not reconstructed~~ -- **carried as
  of the series revision**, because `rstbatl()` now exists and the comparison
  at `0x26DAA` is what ends a run. `omega_simulation_set_battle_count()` is
  the host's way in.
* ~~**`simrun`** (A5 `-1818`) and `simmode` (A5 `-1750`) are the driver's own
  gates and are the host's loop here~~ -- also **carried as of the series
  revision**: `simrun` is what `rstbatl` sets to -1 (`0x27A12`) and what the
  message-box arm clears, and `simmode` gates both the `.SIM` rewrite and the
  choice between the promotion board and that message box. The trace argument
  `simexec` takes from `simmode == SM_TEST` still has no counterpart, because
  `shwcode()` is rendering.
* **Whether `tkranks[]` can be indexed out of range** is not decidable from
  the image, because the original checks nothing. It cannot happen with any
  state this reconstruction can reach -- `min()` caps the place at 6 and
  `memchr`'s answer being below the roll's length puts the other end at
  `numlive` or above -- but that is an argument, not a disassembly.

## The rest of `fireops.c`: the nine remaining statements

`recon/omega/fireops.c` holds nineteen statements. The sweep engine took its
three DETECT forms and the revision before that its seven FIRE forms; this one
takes the other nine. Every address was re-derived from `optab[]` -- entry
505 + slot, resolved through `../omega_symbols.txt` -- and every body was
disassembled before it was written.

### What was read

| Macintosh | slot | statement | ST | what the bytes say |
|---|---|---|---|---|
| `0x2B1CA` | 38 | ALIGN TANK WITH SCANNER | `algntnk` | `moveal %a5@(-780),%a0 / moveb %a0@(71),%d0 / extw / movew %d0,%sp@- / jsr %pc@(0x2AAAE)`. Register **1**, the scanner head, into **`opturn`**, the chassis mover. Six instructions, no frame. |
| `0x2B1DE` | 80 | ALIGN SCANNER WITH TANK | `algnscn` | The same with offset **89** -- register 19, the hull -- into `jsr %pc@(0x2AA5A)`, **`oprot`**. That is the whole difference between the two. |
| `0x2B1F2` | 106 | BEEP | `opbeep` | `moveb %a5@(-19304),%d0 / extw / cmpw %a5@(-782),%d0 / bnes / jsr %a5@(1122)`. `curtank` as a BYTE against `simcur` as a WORD, then `beep()` (entry 136, `0x8546`). |
| `0x2B204` | 107 | BREAK | `opbreak` | The same guard, then `cmpiw #3,%a5@(-1750)`, `moveq #-1 / moveb %d0,%a5@(-1817)`, `clrb %a5@(-1818)`, `movew #18 / #6 / #2 / jsr %a5@(2834)` (entry 350, `0x1350C`). |
| `0x2B236` | 88 | CLEAR COMMLINK DATA | `comclr` | `tstb %a0@(15)` (the Comm-Link item) gates it; `moveaw %fp@(-2),%a0 / addal %a5@(-780),%a0 / clrb %a0@(99)` and `cmpiw #10,%fp@(-2)` -- **ten** registers from 29. |
| `0x2B266` | 62 | COPY COMMLINK DATA | `comcpy` | The same gate; `moveb %a1@(99),%a0@(118)` with both pointers stepped by `i` and `cmpiw #8` -- eight -- then `moveb %a0@(109),%a1@(126)` (39 into 56) and `moveb %a0@(117),%a1@(116)` (47 into 46). |
| `0x2B434` | 89 | GET DISTANCE TO \<x\> \<y\> | `getdist` | `linkw %fp,#-4`; the FIRST `opval()` parked in `%fp@(-2)`, the second left in `%d0`; `%d0` subtracted from register **23** (`0x2B44E`) and `%fp@(-2)` from register **22** (`0x2B462`); two `abs()` calls (entry 365), `max()` (entry 386) with the ROW pushed last, and `moveb %fp@(-1),%a0@(111)`. |
| `0x2B490` | 104 | GET RANDOM | `getrand` | `movew #99,%sp@- / jsr %a5@(1522) / addqw #1,%d0 / moveb %d0,%a0@(115)`. |
| `0x2B4A6` | 105 | GET RANDOM TO \<value\> | `getrndt` | `jsr %pc@(0x2A1E8)` in place of the literal, and otherwise identical. |

And the three library routines underneath them, read before they were relied
on, because this project has been caught by a standard name before:

| Macintosh | entry | what it really is |
|---|---|---|
| `0x14DE4` | 365 | **`abs(WORD)`** -- one WORD at `%fp@(8)`, `tstw / bge`, `negw %d0`. A 16-bit absolute value, not `<stdlib.h>`'s `int` one. |
| `0x14DC2` | 386 | **`max(WORD, WORD)`** -- `%fp@(8)` and `%fp@(10)`, `cmpw %d6,%d7 / blt`, so the **first** argument wins a tie. Signed WORDs throughout. |
| `0x2EAAC` | 186 | **`rand(WORD n)` answers 0..n-1** -- `cmpiw #1,%fp@(8) / bgt` and `moveq #0,%d0`, then `lim = (0x3FFFFFFF + n) / n`, `seed = seed * 27941 + 1` (`0x6D25` at `0x2EADC`, seed at A5 `-17508`) and `(seed & 0x3FFFFFFF) / lim`. Not `0..n`. |

### `getdist`'s operand order, and why it needed a test of its own

The whole function is sixteen instructions and the evidence is which of the
two `opval()` results goes into the frame:

```
0x2B434  linkw %fp,#-4        two words: `d' and max()'s first argument
0x2B438  jsr %pc@(0x2A1E8)    opval() -- the FIRST operand
0x2B43C  movew %d0,%fp@(-2)   PARKED
0x2B440  jsr %pc@(0x2A1E8)    opval() -- the SECOND, left in %d0
0x2B444  moveal %a5@(-780),%a0
0x2B448  moveb %a0@(93),%d1   register 23, TANKY -- the ROW
0x2B44E  subw %d0,%d1         TANKY - the SECOND operand
0x2B452  jsr %a5@(2954)       abs()
0x2B458  moveal %a5@(-780),%a0
0x2B45C  moveb %a0@(92),%d1   register 22, TANKX -- the COLUMN
0x2B462  subw %fp@(-2),%d1    TANKX - the FIRST operand
0x2B468  movew %d0,%fp@(-4)   the row difference saved
0x2B46C  jsr %a5@(2954)       abs() again
0x2B472  movew %d0,%sp@-      the column difference
0x2B474  movew %fp@(-4),%sp@- the ROW pushed LAST -- max's first argument
0x2B478  jsr %a5@(3122)       max()
0x2B486  moveb %fp@(-1),%a0@(111)   register 41, XYDIST
```

So the **first operand fetched is the column** and the second the row: the
statement reads `AT <x> <y>`. That matches what `firexy` (`0x2B414`) was
settled on next door off its own stream, and the frame temp is the tell in
both -- C does not order the evaluation of two arguments, so the fetches have
to be sequenced by hand, which is exactly what the ST source's `x` and `d`
locals are for.

`getdist` was already right here. It is pinned anyway, by
`test_getdist_fetches_the_column_first`, because **the mistake cancels out**:
exchanging the two operands *and* exchanging `TANKX`/`TANKY` gives the same
answer, and that is the bug class that once hid in this directory behind
swapped position registers. The test therefore asks the same square from two
tank positions that differ only in which axis is far, so each swap is
observable on its own. The store is also shown to be **unclamped** -- a
distance of 120 survives, because `0x2B486` is a bare `moveb` and not an
`INVSet`.

### The defect this revision fixed: GET RANDOM could roll 100

`rand()` is Origin's and answers **0..n-1**, so `rand(99) + 1` is **1..99**.
`execute_get_random()` was passing its limit straight to
`OmegaCclRandomBounded`, whose documented contract is 0..limit **inclusive**,
so GET RANDOM could answer 100 and GET RANDOM TO \<v\> could answer v + 1. The
handler now subtracts one on the way into the seam and applies `rand()`'s own
`n <= 1` shortcut in front of it -- which is why GET RANDOM TO 0 and TO 1 both
store 1, and store it without consulting the generator at all.

A second gap went with it. `omega_simulation_add_tank()` installed the ran-dry
sink but **not** the random one, so either GET RANDOM statement inside a
battle stopped the pass with `OMEGA_CCL_NO_RANDOM_SOURCE`. The original has
one `rand()` over one seed; both statements now go through it, by way of a
`tank_random()` sink in the same style as `ran_dry_books_out()`, and the
simulation's test override stays in front of both.

### The `oprot` asymmetry, read off the two routines side by side

`recon/omega/oprot.c` records it and calls it "a real reading of the bytes and
worth recording". It is true of the Macintosh too, and this revision read it
rather than inheriting it. The two routines are 84 and 88 bytes and differ in
exactly these places:

| | `oprot` `0x2AA5A` | `opturn` `0x2AAAE` |
|---|---|---|
| the charge | `moveq #16 / moveb %d0,%a0@(68)` at `0x2AA62` | the same at `0x2AAB6` -- **both before the guard** |
| damage | `cmpib #100,%a0@(98)` -- register **28**, the WEAPON | `cmpib #100,%a0@(94)` -- register **24**, the TREADS |
| the part | `tstb %a0@(12)` -- `tr_part[3]`, the weapon | `tstb %a0@(11)` -- `tr_part[2]`, the drive |
| fuel | `tstb %a0@(88)` -- register 18 | the same |
| the mask | `andiw #7,%fp@(8)`, in place, **before** `usefuel()` | the same |
| the charge spent | `jsr %pc@(0x2A3C6)` **inside** the guard | the same |
| the mover | `tnkrot(simcur, dir)`, entry 102 | `tnkturn(simcur, dir, -1)`, entry 92 |
| the write | `moveb %fp@(9),%a0@(71)` -- register 1 | `moveb %fp@(9),%a0@(89)` -- register 19 |

Neither routine reads the scanner's own damage register or the scanner part at
all. So **a tank whose weapon is wrecked cannot turn its scanner, and a tank
whose scanner is wrecked can** -- which is right, because what `0x2AA5A`
swings is the turret that carries the gun, and the FIRE statements aim along
register 1, the register it writes. Both damage tests are `cmpib #100 / bge`,
a signed byte compare, so the guard is `< DMG_MAX`; the part and fuel tests
are bare `tstb` with no `extw`, so they are byte truth values. It is pinned by
`test_the_scanner_mover_is_gated_on_the_weapon`, which checks all four
directions, because the asymmetry is surprising enough that a reader would
"fix" it.

### `comclr`'s bug, reproduced and named

The Comm-Link mailbox is **ten** registers: eight coordinates (29..36), the
ally code (39) and the ally number (47). COPY moves exactly those ten, into
48..55, 56 and 46. CLEAR runs over **ten consecutive** registers from 29
(`cmpiw #10` at `0x2B25A` against COPY's `cmpiw #8` at `0x2B294` -- the same
pair `recon/omega/fireops.c` reads off the ST at `0x19760` and `0x197B6`), so
it reaches 37 and 38, which are `KITSLEFT` and `REMOTESLEFT`. CLEAR COMMLINK
DATA therefore throws away the tank's repair kits and its remote scanners --
`repair.c` spends the first and `launscn.c` the second -- and leaves the ally
code and number, the two it was meant to clear, standing.
`test_comclr_clears_ten_registers_and_that_is_the_bug` asserts all four halves
of that. Neither statement charges a cycle: there is no write to tank + 68
anywhere in either body.

### BEEP, BREAK, and what the Macintosh settles about the ST

Both are gated on `simcur == curtank`, so they are the only two statements in
this directory whose effect depends on which tank the player happens to be
watching -- fifteen tanks running the same program make **one** noise between
them. The BYTE-against-WORD comparison is not a slip: `commons.h` declares
`BYTE curtank` and `operand.c` `WORD simcur`, and the Macintosh reads each at
its own width.

`recon/omega/fireops.c` could only call `simrun` and `simstep` "provisional
spellings" for the ST. The Macintosh settles both, and the scan for every
reference is short enough to be conclusive:

* **A5 `-1817` is `simstep`**, and it IS the state of the Single Step menu
  item. `0x27A1E` is `moveb %d0,%a5@(-1817)` straight out of
  `mnuqry(2, 6, 18)` (entry 346) -- the ST's `0x6790`, which the header names.
* **A5 `-1818` is `simrun`.** `0x26D36` is `tstb %a5@(-1818) / beq` at the top
  of `simidle`, so the driver runs only while it is set.
* **The pair that separates them** is at `0x26CF0`..`0x26D2E`: in `SM_TEST`,
  `if (simstep) simrun = -1`; in `SM_SIM`, `if (simrun) { simrun = 0;
  simstep = -1; } else if (simstep) { simrun = -1; simstep = 0; }`. That is
  the Macintosh's version of the ST's `0xaf12`.
* **`simmode` is A5 `-1750` and a WORD**, compared against **1, 2 and 3 and
  nothing else** at twenty-three sites in the whole image. `0x26D3E`, inside
  `simidle`, is the `simexec(simmode == SM_TEST)` that fixes 3 as the test
  run, which is `commons.h`'s `SM_TEST`.

The tone and the menu tick are sinks, in the same style as
`OmegaSimulationDrawShot`: both routines are identified (entry 136 reads the
tick counter, plays note 1781 at volume 127 on voice 0 and silences it again;
entry 350 bounds-checks a menu line and sets one attribute) and both are pure
UI. The **guards** are what is reconstructed, and they are what the tests
check.

### The one inert rule

Whether `comcpy`'s loop runs **eight** times or **nine**. A ninth step would
store register 37 into register 56 and the code's own line immediately
overwrites 56 with register 39, so no reachable state separates the two
spellings; only the **tenth** step touches anything observable -- register 57,
`R_ALLYHQX`, which is not part of the copy block -- and that is what
`test_comcpy_moves_eight_plus_two` checks. The literal in the image is 8. It
is named as inert beside the line.

Three casts are inert in the same way and are named where they appear: the
`extw` on each ALIGN register read (every writer of a heading masks it with
`DIR_MASK` first, and the movers mask again), the `extw` on `curtank` (a tank
number is 0..14), and the sign extension on `getdist`'s two register reads (a
tank's own square is 0..63). So is `max()`'s tie rule, which answers the same
number either way, and `abs()`'s 16-bit negate.

### The gap this revision is reporting rather than closing

> **Closed by the heading revision.** All thirteen heading statements now
> write `R_DRAWDIR`, and the remedy below is not the one that was used: the
> movers stayed in `src/ccl_vm.c`, because register 62 belongs to the RUNNING
> tank and the VM layer has its own register file -- no roster was needed.
> The count in the paragraph below is also wrong: it is **seven** chassis
> statements (slots 5, 6, 7, 8, 11, 12, 38) and **six** turret ones (21, 22,
> 23, 56, 57, 80), thirteen in all, proved by an exhaustive scan of the image
> for every reference to `0x2AAAE`, `0x2AA5A`, `0x2C8FC` and `0x2C57C`.
> `omega_simulation_add_tank()` also installed no turn sink at all, so none
> of the thirteen could run inside a battle; that is fixed too.

`tnkrot` (`0x5B42`, CODE 2, entry 102) ends `INVSet(tank, 62, dir)` at
`0x5BDE`, **outside** its drawing guard -- which is exactly what the sweep
engine's section established, and why `doscan` writes `R_DRAWDIR` on every
sweep. But `oprot` calls `tnkrot` too (`0x2AA9A`), and `opturn` calls
`tnkturn` (`0x5BF4`, entry 92), which calls `tnkrot` at `0x5C24` whenever its
third argument is non-zero -- and `opturn` always passes `(BYTE) -1`. So **all
twelve heading statements** -- the five TURN forms, the five ROTATE forms and
the two ALIGN forms -- should write `R_DRAWDIR`, and none of them does:
`turn_tank()` and `turn_scanner()` live in `src/ccl_vm.c`, which has no
`INVSet` and no roster. Closing it means moving the two movers into
`src/simulation.c`, which would touch statements three revisions old, so it is
reported here rather than done.

### Comment errors in `recon/omega/`, reported and not edited

1. **`fireops.c`'s `BYTE-IDENTICAL:` paragraph carries the pre-expansion
   figures.** It says "950 bytes" and "three of the thirteen". The module is
   **1120** bytes -- `0x19ae2 - 0x19682`, which the header's own opening
   paragraph gives -- and has **nineteen** statements, which its own table
   lists. 950 is `0x19ae2 - 0x1972c`, the run from `comclr` on, and thirteen
   is nineteen less the six that were prepended; the paragraph was never
   updated when ALIGN, BEEP and BREAK were added. The second paragraph's
   alphabet, "CLEAR, COPY, DETECT, FIRE, GET", is the same stale list, which
   the first paragraph's own list of statements contradicts.
2. **`fireops.c`'s `THE MAILBOX.` paragraph over-counts.** It calls the
   mailbox "`tr_reg[29..39]` plus `[47]`" and "eleven for eleven". The range
   29..39 includes 37 and 38, which the **same header** says four paragraphs
   earlier are `KITSLEFT` and `REMOTESLEFT` and nothing to do with the
   Comm-Link; and the paragraph's own list of what `transmit` writes -- 29,
   30, 32, 33, 34, 36, 39 and 47, plus the 31 and 35 `tnkdist` recomputes --
   is **ten**, which is also how many registers COPY writes. The mailbox is
   ten registers, 29..36, 39 and 47; it is not a contiguous range.
3. **`tnkrec.h`'s comment on `R_COPYX`** reads "COPY DATA's copy of 29..39,
   48..58". COPY writes 48..55, 56 and 46. Registers **57 and 58 are
   `R_ALLYHQX` and `R_ALLYHQY`**, named two lines below in the same file, and
   COPY never writes them. Confirmed from the Macintosh: `comcpy`'s loop bound
   is 8 (`0x2B294`) and its only other two stores are 56 and 46.

### Limits of evidence

* **`simrun` and `simmode` are no longer a limit of evidence** for which byte
  is which -- see above -- but they remain the driver's own gates, and the
  driver is still the host's loop here. BREAK sets them; nothing in this
  directory reads them, because `simidle()`'s own `simrun` gate is the host's
  `while`.
* **`beep()`'s exact tone and `mnuitem()`'s effect** are not reconstructed.
  Both routines were disassembled far enough to identify them beyond doubt and
  no further: what they do is sound and UI.
* **Whether BREAK's two flag writes can be observed in the other order** is not
  decidable: nothing reads either between them. The order in `src/` is the
  image's.
* **`rand()` with a negative argument** cannot be reached from a `.TNK`
  stream, so the signed `n <= 1` test is reproduced as the image has it
  without a test that reaches the negative half. A literal operand is 0..127
  and a variable read is a byte, so only 0 and 1 reach the shortcut.

## Host adaptations, not original-source claims

The original uses in-process pointers and fatal UI/error helpers; the
reconstruction uses checked program-relative offsets and explicit errors.
Turning, UI, rendering and the ran-dry bookkeeping are host-side integration
points, not recovered original functions. `main.c` is a host `.TNK` runner,
not the classic Macintosh Toolbox entry point.

Collision, terrain, damage, the map, deaths, the stall counter and now the
whole of what a round does are **no longer** on that list: they are the
reconstruction's own code, against the addresses above. `tnkfire()`
(`0x57C0`, CODE 2, jump-table entry 88) IS on it, as a sink --
`OmegaSimulationDrawShot` -- in the same style as the turning and ran-dry
sinks: the routine is identified beyond doubt (`optchk(1)`, the
`(8013, 8008)`-`(8085, 8080)` viewport clip and the two `INVGet`s of registers
23 and 22 are its first instructions) and it is pure rendering. `OmegaSimTank::dead`, which was on it, is gone -- death
is register 61. Three
host adaptations were added with the map and should be read as adaptations:

* **`rdfld()` takes a path**, where the original takes a GEMDOS file handle
  from `fileact()`. The read itself -- one call for the whole grid, true only
  at full length -- is the original's.
* **`omega_simulation_set_random_source()`** overrides `rand()` for the
  simulation layer, which is a test seam; unset, the simulation runs the real
  generator over its own `rseed`. The original has one `rand()` and one seed,
  and `OmegaCclVm::random_bounded` is a second handle to it, so a host that
  wants a single stream must drive both from `omega_rand()`. `rndinit()`'s
  seeding from XBIOS `Random()` is a host step.
* **Out-of-range `INVGet` / `INVSet`** answer 0 and drop the write. The
  original reports the range error through `Error()` and then reads or writes
  anyway, which is not reproducible on a host. Nothing in the game reaches it.
* **`clsred[chassis - 1]` with no chassis at all** reads the byte in front of
  the table in the original; here it answers 0. This is the same adaptation the
  operand arrays make, and it is unreachable in a real battle, where
  `batlset.c` will not place a tank without a chassis.

And two came with scanning:

* **`curtank` is a host-visible field.** `scnlock()` compares it with
  `simcur` before it writes `simstat.delrow`/`delcol`; the routine that
  moves it, `picktnk()` (`0x2D510`), is UI and is not reconstructed, so the
  reconstruction exposes the field and leaves it at zero, which is where
  `batlset` leaves it.
* **`delrow` and `delcol` have no reader here.** They are reconstructed
  because they are what makes the `curtank` comparison observable; the view
  that would scroll by them is DRAWING, which this directory has not started.
  (The view's own GEOMETRY is in as of the viewport revision -- `vwtop`,
  `vwleft`, `inview`, `fldvis`, `fldxy`, `fldin` -- so `currow`/`curcol` and
  the window over them now have readers. `delrow`/`delcol` still do not: they
  feed a scroll, not the predicate.)

And two more came with deaths:

* **The live counts stop at zero.** `tmlive[]` and `numlive` are unsigned
  here and are not decremented below zero; the original's `WORD`s could go
  negative. `simover()`'s three `<= 0` tests, written `== 0` here, give the
  same answer either way, and both writers (`usefuel`'s ran-dry path and
  `simkill`'s booking) reach them through one function.
* **The scheduler's pass cap is a host number.** `omega_simulation_step()`
  gives up after 256 unproductive passes and answers
  `OMEGA_CCL_NO_EXECUTABLE_TANK`. The original's loop is a bare
  `while (!flag)` with no bound: a roster on which nothing can ever run spins
  forever with `simstat.stalltm` climbing, which the real game never reaches
  because the driver asks `simover()` between calls. This adaptation predates
  the death slice and was simply undocumented; it is left as it is.
* **`omega_explode()` does not bound the square it reads.** Neither does the
  original: it indexes `fldmap[]` with whatever registers 23 and 22 hold,
  which `INVSet` keeps in 0..100 and not in 0..63. This is the same shape as
  `fldocc()` and `tnkmov()`, which the map revision recorded the same way:
  the caller owes it an on-map square.

And three came with the sweep engine:

* **`scantbl` is an array in `OmegaSimulation`, not a pointer.** The original
  points the global at the memory pool (`rdscan`, `0x26E16`) and indexes a
  pointer from there; the reconstruction holds the 1024 bytes in the record,
  which is the same adaptation `OmegaField` is. `omega_rdscan()` takes a path
  where the original takes a file handle, as `omega_rdfld()` does. A fresh
  simulation starts with the table all zero -- which is NOT a legal table --
  so a host must call `omega_rdscan()` before a scan means anything.
* **Both reads of `scantbl[]` are bounded**, and `p` and `base` are byte
  offsets where the original has pointers, purely so there is something to
  bound. Out of range answers 0, as the operand tables do. Neither bound can
  be reached in play: the header index is at most 78 against an 80-byte
  header, and the shipped file's longest stream ends well inside the first
  700 bytes with every stream closed by an `0x8n` restart rather than running
  on.
* **`tnkrot()`'s animation and `drwstep()` are not sinks, they are absent.**
  The `turn_scanner` sink was deliberately not reused: its contract is a host
  veto on a write of `R_SCANDIR` (see `turn_scanner()` in `src/ccl_vm.c`), and
  what `doscan` needs from `tnkrot` is an unconditional write of `R_DRAWDIR`,
  which is not vetoable. The write is reproduced; the drawing is simply not
  there, like every other repaint in this directory.

And four came with the tactical viewport:

* **`omega_setclip()` with no scaler does nothing at all.** The original's
  `setclip` opens by calling `scalexy()` twice, and `scalexy`, `scrhigh` and
  `scrwide` are the screen scaler and the display size -- deliberately not
  reconstructed. With `OmegaScreenSeams` empty the routine returns with the
  rectangle untouched rather than inventing a scale. A host that draws
  supplies the three and gets the original's clamping over its own metrics.
* **`omega_sndfx()` with no menu seam answers 0**, which is the original's
  "sound is off" answer. There is no default-on: a host that has a sound menu
  installs `menu_query`, and one that does not gets silence and the answer
  that goes with it. The nine arms' samples are behind
  `OmegaSimulationSoundFx`, which carries the effect number and nothing else,
  and the default arm's `Error()` is a seam like every other `Error()` here.
* **`cur_row`/`cur_col` start at ZERO, not at 1.** The original's `ldfld`
  (the battlefield FILE layer) sets `currow = curcol = 1` when it loads a map,
  and the file layer is not reconstructed here, so a fresh simulation begins
  with the window at the board's top-left corner rather than one square in.
  Nothing in a battle pass depends on the initial value -- `tnkmov` overwrites
  it on the followed tank's first step -- but a host that wants the game's own
  opening view sets it.
* **`omega_fldin()` takes no simulation.** The original reads nothing but its
  two arguments and four constants, so the reconstruction is a free function
  where its five neighbours are methods on the record. That is a signature
  difference and not a behavioural one.

## The forty predicate IF statements

Read out of `optab[]` and then disassembled, one function at a time, and
matched against `recon/omega/simthen.c`, `ifnot.c`, `ifobj.c`, `ifobstr.c`,
`ifrange.c`, `ifkey.c`, `shlddwn.c` and `branch.c`. The slot-to-address
mapping is the same rule the heading revision proved for all 108 entries --
`optab[i]` is jump-table entry `505 + i`, from the 108 longs at
`../files/omega_extract_all/other/DATA_0.bin + 0x106A`, each a jump-table
displacement `d` with `(d - 34) / 8 == 505 + i`. No slot number here rests on
an ST header; each was re-derived and two were found to be as the header
claimed only after checking.

| slot | Macintosh | ST | what it reads |
|---|---|---|---|
| 14 / 15 | `0x2BDDC` / `0x2B9E4` | `0x1a82c` / `0x1a20e` | register 24 against 100, no part test |
| 16 / 17 | `0x2B84A` / `0x2B8E8` | `0x19f98` / `0x1a098` | **nothing: a bare `rts` on both platforms** |
| 18 / 19 | `0x2BD68` / `0x2BD50` | `0x1a766` / `0x1a740` | register 60, the shield state, not the shield item |
| 31 / 32 | `0x2BECA` / `0x2B9FE` | `0x1a956` / `0x1a23a` | **nothing: a bare `rts` on both platforms** |
| 39 / 40 | `0x2BC38` / `0x2B90A` | `0x1a592` / `0x1a0da` | register 15 against **1**, not against zero |
| 41 / 42 | `0x2B622` / `0x2B868` | `0x19cac` / `0x19fd6` | register 19 against register 1 |
| 43 / 44 | `0x2B80A` / `0x2B8A8` | `0x19f3e` / `0x1a03e` | `facing(reg 10, reg 9)` |
| 47 / 48 | `0x2B7EA` / `0x2B888` | `0x19f0a` / `0x1a00a` | `facing(reg 43, reg 42)` |
| 59 / 60 | `0x2BD7C` / `0x2B9CC` | `0x1a788` / `0x1a1e8` | register 12, the enemy-found latch |
| 63 / 70 | `0x2BA80` / `0x2BB24` | `0x1a302` / `0x1a3fa` | register 8, the object-found latch |
| 65 / 68 | `0x2B772` / `0x2B7AC` | `0x19e40` / `0x19ea2` | **register 42, the HQ's COLUMN -- there is no latch** |
| 69 / 79 | `0x2B82A` / `0x2B8C8` | `0x19f72` / `0x1a072` | two operands, **column first** |
| 71 / 72 | `0x2BD90` / `0x2BDB6` | `0x1a7aa` / `0x1a7ea` | register 11 against 4, zero excluded / admitted |
| 73 / 74 | `0x2BAFE` / `0x2BB3C` | `0x1a3ba` / `0x1a420` | register 7 against 4, likewise |
| 75 / 76 | `0x2B854` / `0x2B8F2` | `0x19fb4` / `0x1a0b4` | register 37, the kit count, no item test |
| 93 / 94 | `0x2C3B2` / `0x2C3C2` | `0x1afe2` / `0x1affc` | `simstat.simkey` (A5 `-832`); 94 also a RAW `*simpc++ & 127` |
| 95 / 96 | `0x2BA14` / `0x2BA94` | `0x1a268` / `0x1a324` | registers 6/5 against `strty[]`/`strtx[]` |
| 97 / 98 | `0x2BB62` / `0x2BBCE` | `0x1a462` / `0x1a4fc` | registers 14/13 against the same two |
| 100 / 101 | `0x2B786` / `0x2B7C4` | `0x19e62` / `0x19ec8` | register 44 against 4, zero excluded / admitted |
| 102 / 103 | `0x2B642` / `0x2B6DA` | `0x19ce0` / `0x19d90` | the roster, through `INVGet(i, 61)` |

Two private helpers, in neither `optab[]` nor the jump table: `facing`
(`0x2B58A`) and `nfacing` (`0x2B5D6`), both `dirto(reg 23, reg 22, row, col)
& 7` compared against register **19** (`R_TANKDIR`) -- the hull heading, not
register 1, the scanner's, and not register 62, the drawn one. The heading revision had already located both and used them to
corroborate `turnxy`'s argument order, so the two readings are independent and
agree.

**What the disassembly settled that an ST header could not.**

* **The operand order of slots 69 and 79.** Both open `linkw %fp,#-2`; the
  first `opval()` is parked in `%fp@(-2)` and pushed SECOND, the second is
  pushed LAST and is therefore parameter one. `facing` takes the ROW as
  parameter one (it pushes `%fp@(10)`, `%fp@(8)`, register 22 and register 23
  into `dirto`). So **the first operand in the byte stream is the COLUMN**,
  the same order `firexy`, `getdist`, `trntoxy` and `rottoxy` use.
* **Slot 94 reads a raw byte, `*simpc++ & 127`**, so its operand can never be
  a variable and never a 16-bit value.  This section once called it "the only
  statement in the table that does not use `opval()`"; **the last-two revision
  counted them and it is one of SEVEN.**  The idiom -- `moveal %a5@(-776),%a0
  / addql #1,%a5@(-776) / moveb %a0@,%d0` -- occurs at exactly ten places in
  `../OMEGA_flat.bin`: `0x2A1EC` is `opval` itself and `0x2A28E`/`0x2A2A4` are
  `oplab`'s two label bytes, leaving seven optab handlers -- slots 52, 54 and
  55 reading a DESTINATION (`0x2C124`, `0x2C14C`, `0x2C180`), slots 64, 66 and
  67 reading a RELATION (`0x2BE02`, `0x2BE40`, `0x2BE8A`) and slot 94 reading
  a KEY (`0x2C3C6`).  What is true of slot 94 alone is the `andiw #127`: it is
  the only one of the seven that masks what it read.  Slot 93 reads nothing at
  all, so the LAST KEY pair is one raw reader, not two. It folds both sides through `toupper`
  (entry 383, `0x1586C`), whose `islower` (`0x15828`) is a SIGNED low-byte
  compare against 97..122, and clears `simkey` **only on a match**. Slot 93
  does not clear it at all.
* **`IF ENEMY HQ WAS FOUND` tests a coordinate.** Offset 112 on the Macintosh
  is `tr_reg[42]` (registers begin at tank + 70), the enemy HQ's column. The
  OBJ triple 5/6/7 has a latch at 8 and the ENEMY triple 9/10/11 has one at
  12, but the ENEMYHQ triple 42/43/44 has none -- 45 is RANDOMNUM.
* **Four slots are a bare `rts`.** `0x2B84A`, `0x2B8E8`, `0x2BECA` and
  `0x2B9FE` are each a `linkw`/`unlk`/`rts` with nothing between, matching the
  ST exactly, so the fuel pair and the weapon pair answer nothing and leave
  their THEN labels to be executed as opcodes. This is the shipped game's
  defect and is reproduced.
* **The ally pair's five defects**, all read off the Macintosh and all
  reproduced: the vacuous guard at `0x2B64E`..`0x2B666`, the `branch()` inside
  the roster loop with no break, the unconditional `simpc += 2` after it, the
  missing `i != simcur`, and `asrw #4` on a sign-extended roster byte.

**One disagreement between the two sources, and it is documentation only.**
`recon/omega/ifrange.c`'s header describes slot 71 (`0x1a7aa`,
`IS WITHIN WEAPON RANGE`) as "assembled as `!(x == 0 || x <= 4)'", which is
`x != 0 && x > 4` -- IS BEYOND, the opposite statement. The committed
`recon/omega/shlddwn.c`, which owns that address, writes the function as
`tr_reg[R_ENEMYDIST] && tr_reg[R_ENEMYDIST] <= 4`; the original compiler's own
output for it is `beq / cmp #4 / sle / tst.b / sne / and #1` against
`enmbeyd`'s `seq / tst.b / bne / cmp #4 / sgt / tst.b / and #1`, so the
closing `sne` the header points at comes from `-@notcc` re-materialising an
`&&` in value context and not from a `!`; and the Macintosh at `0x2BD90`
branches to TRUE on `bles`, which is WITHIN. The correct De Morgan is
`!(x == 0 || x > 4)`. The body is right, so nothing built from `recon/omega`
is affected, and the error is reported there rather than edited.

## The last nine: RESUME, the five REPAIRs, TRANSMIT and the Comm-Link switches

Read out of `optab[]` and then disassembled, and matched against
`recon/omega/rotscn.c`, `repops.c`, `repair.c` and `comlink.c`. The
slot-to-address rule is the one the heading revision proved for all 108
entries -- `optab[i]` is jump-table entry `505 + i`, from the 108 longs at
`../files/omega_extract_all/other/DATA_0.bin + 0x106A` -- and all 108 were
re-read and re-checked this revision, with no mismatch.

| slot | entry | Macintosh | ST | module |
|---|---|---|---|---|
| 0 | 505 | `0x2C51C` | `0x1b1ba` | `rotscn.c` `opresum` |
| 61 | 566 | `0x2C638` | `0x1b366` | `comlink.c` `comoff` |
| 81 | 586 | `0x2C4BE` | `0x1b12c` | `repops.c` `repintl` |
| 82 | 587 | `0x2C4B2` | `0x1b118` | `repops.c` `reparmr` |
| 83 | 588 | `0x2C4D6` | `0x1b154` | `repops.c` `reptred` |
| 84 | 589 | `0x2C4CA` | `0x1b140` | `repops.c` `repscan` |
| 85 | 590 | `0x2C4E2` | `0x1b168` | `repops.c` `repweap` |
| 86 | 591 | `0x2C662` | `0x1b3b4` | `comlink.c` `transmit` |
| 87 | 592 | `0x2C64C` | `0x1b38c` | `comlink.c` `comon` |

One private helper came with them, in neither `optab[]` nor the jump table:
`repair` (`0x2C41C`, ST `0x1b06a`), whose only callers in either image are the
five forwarders above -- `jsr %pc@(0x2c41c)` at `0x2C4B6`, `0x2C4C2`,
`0x2C4CE`, `0x2C4DA` and `0x2C4E6`, against `jsr 0x1b06a` at ST `0x1b120`,
`0x1b134`, `0x1b148`, `0x1b15c` and `0x1b170`.

**No divergence between the two releases anywhere in the nine.** Every routine
matches its ST counterpart statement for statement; the only differences are
code generation (`tstb` where the ST leaves the flags of a `moveb`, `extl` +
`asll #2` where the ST has `aslw #2`, and the Macintosh frame being two bytes
larger in `transmit` for one spill slot). The lock revision's `launscn`
remains the only behavioural difference this project has found.

**What the disassembly settled.**

* **A REPAIR SPENDS A KIT EVEN ON AN INTACT PART.** `repair`'s store of the
  decremented count is at `0x2C434`, twenty-two bytes ahead of the load of the
  damage register at `0x2C44A`, so the kit is gone before the part is asked
  about, and the `beqs 0x2C4AE` that follows skips the cooldown, both
  `usefuel()` calls and the register write. The ST has the same two stores in
  the same order (`0x1b096` ahead of `0x1b0a8`). So REPAIR on an undamaged
  part costs one of the tank's four kits, **no fuel and no cycles**, and
  reports nothing. Reproduced; `test_a_repair_on_an_intact_part_still_burns_a_kit`
  fails if the decrement is moved inside the damage test.
* **What a kit is worth, and in which direction `max` is called.** `movew #16`
  twice at `0x2C460` and `0x2C474` into `rand()` (entry 186, `0x2EAAC`), then
  `subqw #5` at `0x2C488`: 5..35 off the damage. The floor is `max()` (entry
  386, `0x14DC2`) with the running value pushed FIRST and `clrw` pushed LAST,
  so **zero is `max`'s first argument** -- which is what wins a tie in Origin's
  `max`, though here the two can be equal only when both are zero, so the tie
  rule is inert and is named rather than claimed. The store at `0x2C494` is a
  DIRECT `moveb`, not an `INVSet`, so no 0..100 clamp applies; it cannot
  matter, because the result is never larger than what went in.
* **`CY_REPAIR` is 60 and it is the LAST of `tnkrec.h`'s fourteen `CY_*` to
  get a reconstructed charger.** `moveq #60 / moveb %d0,%a0@(68)` at
  `0x2C4A0`. Scanning `../OMEGA_flat.bin` for every write to tank + 68 gives
  twenty-six references to that offset, of which three are inline switch-table
  data (`0x2A358`) or belong to other structures in CODE 2 and CODE 4
  (`0x9278`, `0x12E60`) and three more are a pointer already stepped by a
  register number rather than `tr_wait` at all (`0x2AB62`, `0x2B008` inside
  `doscan`, `0x2CB18` inside `scnlock`). The rest is the complete list of
  cooldown traffic in the game, and every entry is now reconstructed:
  `0x2AA64` / `0x2AAB8` `CY_ROTATE` 16, `0x2AB22` `CY_DETECT` 4, `0x2AB36`
  `CY_SCAN` 8, `0x2B0B8` / `0x2B0C8` / `0x2B0DA` `CY_SHELL` 50 / `CY_BEAM` 30
  / `CY_GAUSS` 40, `0x2BF40` `CY_JAM` 8, `0x2C0A6` `CY_REMOTE` 15, `0x2C27E`
  `CY_LOCK` 5, `0x2C2A2` `CY_LOWER` 5, `0x2C2B2` `CY_MOVE` 40, `0x2C3AC`
  `CY_RAISE` 10, `0x2C4A2` `CY_REPAIR` 60, `0x2C9AA` `CY_LOCK` 5 again,
  `0x2CCBE` the mover's `CY_MOVE + mvcost[] + cpuadj[]` recharge, `0x2D0F8`
  `batlset`'s clear, and the scheduler's own three -- `cmpib #10` at `0x2D38A`
  (the `CY_FASTPASS` threshold, which is a comparison and not a charge),
  `tstb` at `0x2D398` and `subqb #1` at `0x2D3A2`.
  **The cooldown row of the status ledger closes here.**
* **THE TWO RESUME SLOTS ARE TWO ROUTINES AND THE DIFFERENCE IS THE
  DEPTH-ZERO ARM.** Slot 51 (`opret`, `0x2C4EE`, 46 bytes) tests `tr_depth` at
  tank + 69, and at zero falls straight to its `rts` having done nothing; slot
  0 (`opresum`, `0x2C51C`, 30 bytes) tests the same byte, CALLS `0x2C4EE` when
  it is set (`jsr %pc@(0x2c4ee)` at `0x2C526`) and otherwise does
  `lea %a0@(168),%a0 / movel %a0,%a5@(-776)` -- `simpc = tr_mem`, the program's
  first byte, which is also what `batlset` puts in `tr_pc`. Both statements
  render from the single `cmdtab` byte 82, so the editor emits slot 51 for a
  RESUME inside a `DO` body and slot 0 for the one that ends the main program.
  This is what the opcode byte 0 appearing MID-PROGRAM in ten of the
  `moretanks` tanks does: it is neither padding nor an end marker, it sends
  the tank back to the top.
* **`opresum` tests the depth twice**, once itself and again inside the
  `opret` it calls. Reproduced as the call it is, on both platforms.
* **The two Comm-Link switches spend nothing.** Eighteen and twenty bytes;
  `tstb %a0@(15)` is `tr_spcl[SI_COMMLINK]` (items at tank + 14, Comm-Link is
  item 1) and the write is to tank + 134, register 64. There is **no**
  `jsr %pc@(0x2a3c6)` and **no** write to tank + 68 in either, on either
  platform. Without the item the register is left exactly as it stood.
* **`transmit` fetches its operand before every guard.** `jsr %pc@(0x2a1e8)`
  at `0x2C666` is the first instruction after the `linkw`, ahead of the item
  test (`0x2C66E`), the switch test (`0x2C67A`) and the roster-byte test
  (`0x2C686`). So a refused TRANSMIT still consumes its operand -- which is
  the only thing it does, and the only thing that keeps the program in step.
* **`tkteams[simcur]` is tested twice, and the two are MUTUALLY redundant.**
  `0x2C686` in the guard and `0x2C6A8` inside the loop, where it is
  loop-invariant and already implied by `TEAMOF(i) == TEAMOF(simcur)`. The
  precise statement is not "the inner one is dead code": remove EITHER and
  nothing changes, because the survivor refuses the same tanks, and only
  removing BOTH lets a teamless sender reach a teamless team-mate. The rule is
  therefore the pair, and that is how the revert-check spells it; a single
  removal is unobservable and is named rather than counted.
* **The enemy headquarters is the only conditional field.** `tstb %a0@(112) /
  beqs` at `0x2C82C` guards registers 42 and 43; every other field, including
  an ENEMY pair of (0, 0) and a code of zero, goes out unconditionally. Offset
  112 is register 42, the HQ's COLUMN -- the same register slots 65 and 68 test
  as `IF ENEMY HQ WAS FOUND`, because the ENEMYHQ triple has no found latch.
  The two therefore agree exactly: a sender whose IF answers NOT FOUND is a
  sender that transmits no headquarters.
* **The ally's ranges are measured from the RECIPIENT.** `movew %fp@(-4)` --
  the loop variable, not `simcur` -- is pushed into `tnkdist()` at `0x2C89A`
  on the Macintosh and at the matching `jsr 0x1bfee` on the ST, and
  `tnkdist()` reads `INVGet(t, R_TANKX)` / `INVGet(t, R_TANKY)` as its origin.
  So registers 31 and 35 come out as how far the receiving tank is from the
  squares it has just been handed.
* **`PLACEOF` is taken off a sign-extended byte.** `moveb / extw / asrw #4` at
  `0x2C884`, the same arithmetic shift on a sign-extended roster byte that the
  ally predicates use, so a `tkteams[]` byte of 0x80 or more sends a NEGATIVE
  ally number, which `INVSet` then clamps to 0. Kept as the image has it.
* **The five damage registers, by raw number.** `movew #17`, `#25`, `#24`,
  `#4` and `#28` at `0x2C4BE`, `0x2C4B2`, `0x2C4D6`, `0x2C4CA` and `0x2C4E2`.
  The Macintosh keeps the five forwarders in the SAME text order as the ST --
  ARMOR, INTERNAL, SCANNER, TREADS, WEAPON, alphabetical by the word after
  REPAIR and not by opcode number -- which is an independent check on the
  pairing.

**Two comment errors in `recon/omega/repops.c` and one in `rotscn.c`**, all
three reported and not edited, and all three contradicted by a committed
module in the same tree as well as by the bytes.

* **`repops.c` puts the hit-damage table at `0x42f7e`.** The same tree defines
  it at `0x32f7e` in three places -- `operand.c`'s `BYTE hitdmg[][8]`,
  `operand.h`'s `EXTERN` and `usefuel.c`'s header -- and `0x42f7e` is past the
  end of `OMEGA.PRG`, which is 0x390b3 bytes including its 28-byte header, so
  it cannot be an address in the image at all. A one-nibble slip.
* **`repops.c` gives the table's five rows in the wrong order.** Its sentence
  reads "the five rows of the hit-damage table at 0x42f7e, which are in the
  order armor, internal, treads, scanner, weapon". The committed `hitreg[]`
  (`operand.c`, `0x32ef0`) -- the table that says which register each row is --
  is `R_INTDAMAGE, R_ARMORDAMAGE, R_TREADDAMAGE, R_WEAPDAMAGE, R_SCANDAMAGE`,
  and `usefuel.c`'s header says the same ("registers 17 25 24 28 4"). The
  Macintosh settles it outright: `hitreg[]` is at
  `../files/omega_extract_all/other/DATA_0.bin + 0x1064` and its five bytes
  are **17, 25, 24, 28, 4** -- internal, armor, treads, weapon, scanner. So
  the first two and the last two are transposed. The sentence's ARGUMENT
  survives -- these are the same five systems, no more and no fewer, which is
  what it is cited for -- but the order it states is not the table's.
* **`rotscn.c` puts `opret`'s only call site at `0x1b1cc`.** `repops.c` says
  `0x1b1ca` for the same instruction, and `0x1b1ca` is right: disassembling
  `OMEGA.PRG` at `0x1b1ba` gives `moveal 0x36eea,%a0 / moveb %a0@(69),%d0 /
  beqs / jsr 0x1b17c`, and that `jsr` begins at `0x1b1ca`. `0x1b1cc` is the
  second word of its extension, not an instruction boundary.

## The last two: slots 66 and 67, the comparison forms with an operand pair

Both addresses were read out of `optab[]` and then disassembled against
`recon/omega/ifops.c`. The slot-to-address rule is the one the heading
revision proved for all 108 entries -- `optab[i]` is jump-table entry
`505 + i`, from the 108 longs at
`../files/omega_extract_all/other/DATA_0.bin + 0x106A`.

| slot | entry | optab long | Macintosh | ST | module |
|---|---|---|---|---|---|
| 64 | 569 | `0x11EA` | `0x2BDF6` | `0x1a858` | `ifrange.c` `ifrel` |
| 66 | 571 | `0x11FA` | `0x2BE34` | `0x1a8a2` | `ifops.c` `ifadd` |
| 67 | 572 | `0x1202` | `0x2BE7E` | `0x1a8fa` | `ifops.c` `ifsub` |

Slot 64 is in the table because it is the pair's base form and the shared
evaluator's third caller; it was already reconstructed, and this revision is
what found two defects in it.

One shared evaluator, in neither `optab[]` nor the jump table: **`oprel`
(`0x2A336`, ST `0x18504`) = `recon/omega/operand.c`.** Its only callers in
either image are those three slots -- `jsr %pc@(0x2a336)` at `0x2BE20`,
`0x2BE6A` and `0x2BEB6`, against `jsr 0x18504` at ST `0x1a88a`, `0x1a8e2` and
`0x1a93e`, which a byte search for `4eb9 0001 8504` confirms is the whole
list.

### `oprel`, decoded

```
0x2A336  linkw %fp,#0
0x2A33A  andiw #255,%fp@(8)      the LEFT operand, masked in place
0x2A340  andiw #255,%fp@(12)     the RIGHT operand, masked in place
0x2A346  movew %fp@(10),%d0      the relation, NOT masked
0x2A34A  jsr %a5@(58)            jump-table entry 3, the dense switch helper
         0000 0005               bounds 0..5
         006e                    default displacement -> 0x2A3C0
         000c 001a 0028 0036 0044 0052    cases 0..5
0x2A360  seq   0x2A370  sne   0x2A380  slt
0x2A390  sgt   0x2A3A0  sge   0x2A3B0  sle
0x2A3C0  moveq #0,%d0            any other relation: FALSE, not an error
0x2A3C2  unlk / rts
```

Each case displacement is relative to the word that FOLLOWS its own, which is
the same convention the sparse helper's `(displacement, value)` pairs use;
that is what makes the six resolve to the six `Scc` bodies above. Each body is
`movew %fp@(8),%d0 / cmpw %fp@(12),%d0 / Scc %d0 / negb %d0 / extw %d0`, so
the answer is 0 or 1. The comparisons are SIGNED word compares and that is
**inert**: both sides have just been masked to 0..255.

The ST reaches the same six answers by a different route -- `c068` compiled a
comparison chain (`cmpw #4 / beqs 0x18564`, `cmpw #5 / beqs 0x18576`) ending
in `movew #0,%d0` at `0x185ac`, and each case closes with `andw #1,%d0`
(`0x18526`, `0x18538`, ...) where the Macintosh has `negb / extw`. Same
function, different code generation.

### The two statements

| | Macintosh | ST |
|---|---|---|
| frame | `ifadd` `linkw %fp,#-6`, `ifsub` `linkw %fp,#-6` | `ifadd` `linkw %fp,#-4`, `ifsub` `linkw %fp,#-6` |
| `v` | `jsr %pc@(0x2a1e8) / movew %d0,%fp@(-2)` | `jsr 0x18392 / movew %d0,%fp@(-2)` |
| `rel` | `moveal %a5@(-776),%a0 / addql #1,%a5@(-776) / moveb %a0@,%d0 / extw %d0 / movew %d0,%fp@(-4)` | the same against `0x36efe` |
| `ifadd`'s two fetches | first parked in `%fp@(-6)` (`0x2BE3C`), second added to it (`addw %fp@(-6),%d0`, `0x2BE5C`) | first pushed as a LONG (`movel %d0,%sp@-`, `0x1a8ca`), second into `%d1`, `movel %sp@+,%d0 / addw %d1,%d0` |
| `ifsub`'s two fetches | first parked in `%fp@(-6)` (`0x2BE9E`), `movew %fp@(-6),%d1 / subw %d0,%d1` | first parked in `%fp@(-6)` (`0x1a922`), `movew %fp@(-6),%d0 / subw %d1,%d0` |
| tail | `jsr %pc@(0x2a336) / extw %d0 / jsr %pc@(0x2b572)` | `jsr 0x18504 / extw %d0 / jsr 0x19bcc` |

**NO DIVERGENCE.** Both compilers evaluate the two right-hand operands LEFT TO
RIGHT, so the operand fetched FIRST is `ifsub`'s minuend in both releases.
`recon/omega/ifops.c` writes the two bodies deliberately differently --
`ifadd` as one expression, `ifsub` with a named temporary, because C does not
order the evaluation of two arguments and a subtraction does not commute --
and the only trace of that asymmetry in the binaries is the ST's two-byte
smaller `ifadd` frame. The Macintosh compiler spilled the parked operand to a
frame slot in both, so its two frames are the same size and the asymmetry
cannot be recovered from them. For `ifadd` the order is **inert** anyway
(addition commutes and both operands are consumed either way); for `ifsub` it
is observable and pinned.

Neither routine contains a `jsr %pc@(0x2a3c6)` or a write to tank + 68, so
neither charges fuel or a cooldown.

### Two defects in `src/ccl_vm.c`, found here and fixed

Both are in the slot-64 handler the three forms share, and both are things
**this document already had right** -- the "Items the previous audit listed as
inferred" section above has said since 2026-09-15 that `0x2A336` "masks both
operands with 255" and that "the default at `0x2A3C0` returns 0". The code
was never brought into line with that reading, and its own comment still
carried the superseded "A5-relative switch thunk" account. An audit finding
that is not carried into the code is not a finding.

| what it did | what the image does | now pinned by |
|---|---|---|
| compared both operands unmasked | `andiw #255` on both before comparing, so a WORD sum or difference wraps to a byte first | `test_the_sum_and_the_difference_wrap_before_the_comparison` |
| returned `OMEGA_CCL_BAD_COMPARISON` for a relation above 5, stopping the pass | `moveq #0,%d0` -- FALSE, and `simthen` still steps the pc past the label | `test_an_unknown_relation_is_false_and_still_steps_the_label` |

`OMEGA_CCL_BAD_COMPARISON` has been removed from `OmegaCclResult` so the
second cannot come back by accident. **Half of the first fix is inert by
construction and is named rather than counted**: only the right-hand side can
arrive outside 0..255, and only from slots 66 and 67, because every left-hand
operand is `omega_ccl_read_operand()`'s answer and that is a `uint8_t`. The
mask is also what makes the host's zero-extension inert where the original's
`opval()` sign-extends (`moveb / extw` at `0x2A226` and `0x2A23A`): `0xFFC8 +
100` and `200 + 100` have the same low byte.

### Two comment errors in `recon/omega/`, reported and not edited

* **`ifrange.c` gives `oprel`'s size as 184 bytes**; it is **176**.
  Committed `operand.c`, which owns `0x18504`, says 176 in its own function
  table, and its four sizes add to the 546 bytes it states for
  `0x18392..0x185b4` (114 + 70 + 186 + 176). The bytes settle it: `unlk`/`rts`
  at `0x185b0`/`0x185b2` and `usefuel`'s `linkw %fp,#-2` at `0x185b4`. 184 is
  `ifrange.c`'s OWN module size (`0x1a7ea..0x1a8a2`; 66 + 44 + 74 = 184),
  which the same paragraph uses correctly two sentences earlier.
* **The same entry puts all three of `oprel`'s call sites two bytes too
  high** -- `0x1a88c`, `0x1a8e4`, `0x1a940` for instructions that begin at
  `0x1a88a`, `0x1a8e2`, `0x1a93e`. Committed `ifops.c` gives the three
  correct addresses for the same three instructions, and a byte search for
  `4eb9 0001 8504` agrees with `ifops.c`. The quoted addresses are the second
  word of each `jsr`'s extension. This is the same slip the last-nine revision
  reported in `rotscn.c` (`0x1b1cc` for `0x1b1ca`).

Everything else in `ifops.c`'s and `operand.c`'s headers was re-derived for
this revision and holds: the module range and the three function sizes
(88 + 92 + 44 = 224, `0x1a8a2..0x1a982`), the three `optab` longs at
`0x32e32`, `0x32e36` and `0x32da6` (`0x32d2a + 4 x 66`, `4 x 67`, `4 x 31`),
the local layout (`v` at -2, `rel` at -4, `w` at -6), the `(BYTE)` cast that
puts the `ext.w` between the `jsr` and the push, and `wpnok`'s own defect.

## The tactical viewport: the geometry the simulation depends on

Twelve routines, every address disassembled from `../OMEGA_flat.bin` and
matched statement by statement against the `recon/omega` module of the same
name. **This is not a renderer.** What is reconstructed is the arithmetic the
SIMULATION turns on -- whether a square is visible, where a square sits on the
pane, and what `if (!sndfx(SFX_BLAST)) delay(32L)` is answered with -- and the
drawing behind it is left as named seams.

| routine | Macintosh | entry | ST | ST module | verified |
|---|---|---|---|---|---|
| `optinit` | `0x5034` | — | `0x2026A` | `optinit.c` | yes |
| `optchk` | `0x5060` | — | `0x202AC` | `optchk.c` | yes |
| `optset` | `0x5098` | — | `0x202F4` | `optset.c` | yes |
| `inview` | `0x5134` | — | `0x203B4` | `inview.c` | yes |
| `vwleft` | `0x51E0` | 100 | `0x20490` | `vwleft.c` | yes |
| `vwtop` | `0x51F6` | 76 | `0x204B0` | `vwtop.c` | yes |
| `fldxy` | `0x5250` | — | `0x20518` | `fldxy.c` | yes |
| `fldvis` | `0x542E` | — | `0x20730` | `fldvis.c` | yes |
| `fldin` | `0x5636` | — | `0x20984` | `fldin.c` | yes |
| `sndfx` | `0x4EA4` | 80 | `0x20080` | `sndfx.c` | yes |
| `setclip` | `0xA930` | 285 | `0x2C2BA` | `setclip.c` | arithmetic only |
| `max` | `0x14DC2` | 386 | `0x30824` | `minmax.c` | yes |

Nine of the twelve are in **CODE 2**, beside the rest of the battlefield
engine; `setclip` and `max` are not, which is why neither could be assumed to
be anywhere. **None is in `optab[]`**, so none could be resolved the way every
opcode in this document was; each came off a call site or a constant instead.

**How `vwtop` and `vwleft` were told apart, which is the one resolution worth
recording.** They are the only two functions in the image that push `-3` into
`max`: the byte pattern `3f3c fffd` occurs exactly four times in
`../OMEGA_flat.bin` and the other two are a dialog at `0x10098` and a screen
at `0x2785C`, neither of which calls `max` at all. That gives the pair but not
which is which, because the two differ only in the A5 offset they read --
`-19305` at `0x51E0` against `-19306` at `0x51F6`. Two independent readings
settle it. `fldxy` (`0x5250`) calls `0x51E0` for the pixel COLUMN and
`0x51F6` for the pixel ROW. And `fldrc` (`0x520C`), the exact inverse next
door, writes the ROW from the same `-19306`. So `0x51E0` is `vwleft` over
`curcol` and `0x51F6` is `vwtop` over `currow`. `../omega_symbols.txt` then
numbers them entries 100 and 76, and the only cross-segment callers in the
image are `jsr %a5@(642)` at `0x1ED5A` and `jsr %a5@(834)` at `0x1ED6A`.

### Verified: the window's origin, and the clamp that is missing

`vwtop` is eight instructions and the whole of it is one expression:

```
0x51F6  linkw   %fp,#0
0x51FA  moveb   %a5@(-19306),%d0      currow
0x51FE  extw    %d0
0x5200  subqw   #4,%d0                - MAPVIEW / 2
0x5202  movew   %d0,%sp@-             argument one, pushed LAST
0x51FC  movew   #-3,%sp@-             argument two, pushed FIRST
        jsr     %a5@(3122)            max
```

`vwleft` is the same over `curcol`. **There is no second compare in either
one.** The low clamp is -3, which is what lets the window start three squares
above and left of the board -- the pane is wider than the map's corner -- and
there is NO HIGH CLAMP AT ALL, so a tank in row 63 puts the window's top at
row 59 and its last four rows off the board. `recon/omega/vwtop.c` and
`vwleft.c` are the same single `return (max(currow - MAPVIEW / 2, -3));`.
**This is the one rule in the slice a reader is most likely to "fix"**, and
`test_the_viewport_clamps_only_at_the_near_edge` asserts the absence on both
axes separately.

The frame also settles the argument ORDER, which this project has carried as a
guardrail for several revisions without reading it: the running value is
pushed LAST and is therefore argument one, with `-3` pushed first. `max`
itself (`0x14DC2`) is `cmpw %d6,%d7 / blts` over d7 = argument one, so the
Macintosh returns the FIRST argument on a tie. See the inert list below for
why that changes nothing and why committed `minmax.c`'s other spelling is not
a divergence.

### Verified: `inview`, the four-sided test, and the row first

`inview` (`0x5134`, 78 bytes) opens `linkw %fp,#-4` and caches both origins --
`vwtop` into `%fp@(-2)`, `vwleft` into `%fp@(-4)` -- then runs four compares
with `addiw #9` twice:

```
row >= trow && row < trow + MAPVIEW && col >= lcol && col < lcol + MAPVIEW
```

which is `recon/omega/inview.c` exactly, parameter order (row, col) included.
The caching is reproduced because the frame shows it, not because anything can
see it: see the inert list.

### Verified: `fldxy` adds one to the row and nothing to the column

```
0x5258  jsr   %pc@(0x51e0)    vwleft
        subw / aslw #3 / addiw #8008   -> *fp@(16)   the COLUMN, AT(8)
0x526A  jsr   %pc@(0x51f6)    vwtop
        subw / addqw #1,%d1            <-- 0x5274, the ROW ONLY
        aslw #3 / addiw #8013          -> *fp@(12)   the ROW, AT(13)
```

So the answer is a square's **lower** edge vertically and its **left** edge
horizontally -- `*py = AT(13) + (y - vwtop() + 1) * 8` against
`*px = AT(8) + (x - vwleft()) * 8`, which is `recon/omega/fldxy.c`. The
consequence is visible in `tnkfire`, which is where the asymmetry actually
bites: the shot's centre is built as `(y - 4, x + 4)` (`subqw #4` on both sy
values, `addqw #4` on both sx values at `0x588E..0x589A`) and the blast glyph
at the end puts the two 4s BACK THE OTHER WAY ROUND,
`Tdraw(sy2 + 4, sx2 - 4, 4, 44)` at `0x5A7A..0x5A92`. `fldxy` also emits its
COLUMN statement first, opposite to its own parameter order, where `fldrc`
next door writes the row first -- so the inversion is `fldxy`'s own and not a
house convention, as `recon/omega/fldrc.c` says.

### Verified: with animation off nothing is ever visible

```
0x542E  linkw  %fp,#0
0x5432  movew  #1,%sp@-              OPT_NOGRAPH
0x5436  jsr    %pc@(0x5060)          optchk
0x543A  tstw   %d0
0x543C  bnes   <return 0>            <-- past inview entirely
        jsr    %pc@(0x5134)          inview(y, x)
```

`recon/omega/fldvis.c` is `return (!optchk(OPT_NOGRAPH) && inview(y, x));`.
With the bit set this answers 0 for **every square on the board** and every
one of the original's eight callers does nothing. **That single fact is the
foundation of three seams this document already carries**: both movers' whole
animation is inside `if (fldvis(tnkrow, tnkcol))`, `explode()`'s five frames
are behind its own `fldvis`, and `tnkfire()` returns at its own `optchk(1)`
(`0x57D0`) before it reaches anything. And `fldvis` IS the routine `tnkfire`
consults -- `jsr %pc@(0x542e)` at `0x5A70` -- so the firing revision's claim
that `tnkfire`'s sink is *correct* rather than missing now rests on a
reconstructed routine rather than on an inference.

`optchk` (`0x5060`) is `(optword & mask) == mask`, reading the word at A5
`-23412`; `optset` (`0x5098`) is the or/and-not pair; and `optinit`
(`0x5034`) is `clrw` on the word, two `optset` calls for `OPT_B5` and
`OPT_B6` -- **two bits nothing in either image ever reads** -- and `curtank =
0`. `OPT_NOGRAPH` is left CLEAR. So a headless host is the original **with
the player's option turned on**, not with the option a battle starts in, which
is a sharper statement than this document previously made.

### Verified: `fldin`, with both uppers exclusive

`fldin` (`0x5636`, 46 bytes) is four inline `cmpiw` against 8013, 8085, 8008
and 8080 -- `sy >= AT(13) && sy < AT(85) && sx >= AT(8) && sx < AT(80)`,
`recon/omega/fldin.c` exactly. Both upper bounds are strict, so the pane's far
pixel row and column are OUTSIDE it, and the pane is 72 by 72 -- nine squares
of eight, which is the same `MAPVIEW` the predicate above uses.

### Verified as far as its own arithmetic goes: `setclip`

Reconstructed: the two clamps at zero, the two at the screen edge, and the
degenerate rule. Not reconstructed, and named seams: `scalexy` (`0xE5E2`,
entry 260), `scrhigh` (`0x9B50`, entry 280, answering 200 or 300) and
`scrwide` (`0x9B62`, entry 288, answering 320 or 480) -- the screen scaler and
the display size. Two details are worth recording. The near corner is clamped
only from BELOW and the far corner only from ABOVE, so a rectangle wholly off
the screen survives the four clamps with an impossible corner still in it; and
the empty test is `>=`, not `>`, so a one-unit rectangle survives while a
zero-width one is emptied. The store order in the image --
`cliprgt, clipbot, cliplft, cliptop` at `0xA9B0..0xA9BC`, A5 `-9028`, `-9026`,
`-9032`, `-9030` -- is the chained `cliptop = cliplft = clipbot = cliprgt = 0`
of `recon/omega/setclip.c` evaluated right to left.

### Verified: `sndfx`'s gate, its bound and its answer

```
0x4EA8  cmpiw  #1,%a5@(-1750)      simmode == SM_SIM
        moveq  #7 / moveq #3       SN_SOUND : EV_SOUND
        movew  #2 / movew #18      mnuqry(RS_MENU, item, MA_CHECK)
        jsr    %a5@(2802)          entry 346
        tstw   %d0 / bnes
        moveq  #0 / braw           sound off: answer 0
0x4ED4  <dense switch, entry 3>    bounds 0 and 8
0x501E  <default>                  Error("no sound effect %d", n)
0x502E  moveq  #-1,%d0             BOTH the nine arms and the default
```

The nine case displacements were read out of the inline table at `0x4ED8` and
each resolved **from its own address**, not from the following word:
`0102 0010 002e 011c 004a 006a 00b8 00d6 0094` give `0x4FE0`, `0x4EF0`,
`0x4F10`, `0x5000`, `0x4F30`, `0x4F52`, `0x4FA2`, `0x4FC2`, `0x4F82`. So the
effect numbers are READ rather than correlated: 0 is group 12 cut to five
units, 1 and 2 are the same sample on one voice and on two, 4 is group 11 for
100, 5 is the only two-entry one (group 12 then group 11 from 75 for 50), 6
and 7 are groups 13 and 14, 8 is group 9 on three voices and 3 is group 10.
The bodies come out in the source order 1, 2, 4, 5, 8, 6, 7, 0, 3, default,
which is `recon/omega/sndfx.c`'s own order statement for statement. The
samples are SOUND and are a seam.

**The default arm answers that it played.** `Error()` reports and then falls
into the same `moveq #-1` as the nine, so `sndfx(9)` plays nothing and reports
that it did -- which means the one caller that reads the answer would skip its
stand-in delay. That is reproduced, and
`test_an_unknown_sound_effect_still_answers_that_it_played` pins it.

**And the answer is not observable in a headless host. This was settled, not
assumed.** Six callers in either image. **Five discard it** (`addql #2,%sp`
and no test): `tnkfire`'s beam and projectile sounds at `0x5930` and
`0x59EC`, `tnkrot`'s turret notch at `0x5B90`, `tnkturn`'s hull notch at
`0x5C58`, and `simsfx` (`0x2CBC2`), the simulation layer's own gate
`if (curtank == simcur && !dspmode()) sndfx(fx)`. **Exactly one reads it**:

```
0x5A9C  movew  #4,%sp@-            SFX_BLAST
0x5AA0  jsr    %pc@(0x4ea4)
0x5AA6  tstb   %d0                 <-- a BYTE, which is the (BYTE) -1
0x5AA8  bnes   <skip>
0x5AAC  pea    0x20                32L
0x5AB0  jsr    delay
```

and that caller is inside `tnkfire`, inside `if (fldvis(row, col))` at
`0x5A70`. **So it is unreachable headless twice over**: `tnkfire` returns at
its own `optchk(OPT_NOGRAPH)` first, and even past that `fldvis` answers 0
while the bit is set. The contract is reconstructed because it is the
routine's whole content and a host that draws will need it, and it is **named
as a seam rather than claimed as a rule**.

### Verified: which writer of `currow`/`curcol` matters

`currow` and `curcol` are written by **nine** ST modules -- `btlscr.c`,
`ldfld.c`, `posset.c`, `seltank.c`, `teblock.c`, `tedctl.c`, `tefile.c`,
`terundo.c` and `tnkmov.c`, eleven write sites between them, against twelve
stores to the pair in the Macintosh image. Eight of the nine are screens, the
editor or the file layer. The one that matters for a battle pass is `tnkmov`
(`0x5DF0`), whose three-way repaint is:

```
0x5E7E  if (optchk(OPT_SATVIEW))  mapcell(orow, ocol); mapcell(row, col)
0x5EAC  else if (t == curtank)    currow = row; curcol = col     <-- 0x5EB8
0x5ECA                            mapset(curcol - 1, currow - 1); drwdisp()
0x5EE4  else                      fldvis()/fldrdw()/shwtank()/delay(12L)
```

`tnkmove` reaches `tnkmov` on every surviving step -- `jsr %a5@(786)` at
`0x2CF88`, 32 bytes before the battle mover's own `rts` at `0x2CFA6` -- so
**the window follows the running tank during a battle**, but only for
`curtank` and only while the satellite view is down. The middle arm's two
assignments are the only part of `tnkmov`'s repaint that is not drawing, and
they are the only part lifted.

### Inert by construction, named rather than counted

Each was mutated against the whole suite and each still passes, which makes
the claim a measurement.

* **Origin's `max` tie rule.** The Macintosh is `a < b ? b : a` (first
  argument on a tie); committed `recon/omega/minmax.c` is `a > b ? a : b`
  (second). **This is not a divergence**, because a tie means the two values
  are equal: `vwtop` ties only when `currow` is exactly 1, and -3 is -3 either
  way. The project's standing guardrail is literally true of the Macintosh and
  literally false of the ST, and neither fact is observable.
* **`inview` caching its two origins in the frame.** Calling `vwtop` and
  `vwleft` twice is the same function in a single-threaded host.
* **The two clamps `setclip` does NOT have.** Adding `if (top > scrhigh())` or
  `if (bottom < 0)` changes no answer, because any rectangle that reaches
  either fails the degenerate test afterwards.
* **The sign of `currow`/`curcol`.** Both readers widen with `moveb / extw`,
  but every writer puts a square from 0..63 there.
* **`optchk`'s whole-mask rule, from play.** `(optword & mask) == mask`
  differs from `& mask` only for a caller naming two bits, and no caller in
  either image names more than one. It is still counted among the
  revert-checked rules, because `omega_optchk()` is a routine a host can call
  and a test reaches it -- but the distinction shows in the instructions, not
  in the game.

### Comment errors found in `recon/omega/`, reported and not edited

Four, every one of them contradicted by a committed module in the same tree as
well as by the bytes. None affects anything built from the tree.

* **`tnkmov.c`** says both of `tnkmov`'s call sites are "in the
  debugger/monitor's 'set a register' path: 0xbd88 and 0x1bfba". `0x1bfba` is
  inside **`tnkmove`**, the battle mover: committed `recon/omega/tnkmove.c`
  owns `0x1bb32`, states 1212 bytes (so it runs to `0x1bfed`) and says in as
  many words that a surviving move calls `tnkmov()` with (simcur, row, col).
  A byte search of `OMEGA.PRG` for `4eb9 0002 124a` finds those two and
  nothing else, and both ARE instruction boundaries -- this is not the
  two-bytes-high slip. The Macintosh pair is `0x296A2` and `0x2CF88`, the
  second of which is in the battle mover. It matters because it is the
  sentence that decides whether the viewport follows a tank during a battle at
  all.
* **`clrdest.c`** says "the mover at 0x1bb32 reaches it when the fuel variable
  (24) is under 100 and the flag at block offset 11 is clear". Wrong three
  ways. Register **24 is `R_TREADDAMAGE`** (`tnkrec.h` in the same tree;
  `R_FUELLEVEL` is 18), the relation is **`>= DMG_MAX`** and the connective is
  **`||`**. Committed `tnkmove.c` writes the guard as
  `if (curtnk->tr_reg[R_TREADDAMAGE] >= DMG_MAX || !curtnk->tr_part[PART_DRIVE])`,
  and the Macintosh settles all three: `cmpib #100,%a0@(94)` at `0x2CC42`
  (offset 94 is 70 + 24) with `bges` INTO the arm, and `tstb %a0@(11) / bnes`
  past it, both reaching `jsr %pc@(0x2cba4)`. The rest of the entry is
  accurate, "the flag at block offset 11" included.
* **`sndfx.c`** says "effect 0, the turn notch tnkrot and tnkturn play, is
  group 12 cut to five units". `tnkrot` plays effect 0 and **`tnkturn` plays
  effect 1**, a different arm with a different duration. Committed `tnkrot.c`
  writes `sndfx(SFX_TURRET)`, committed `tnkturn.c` writes `sndfx(SFX_TURN)`,
  and the same file's own `sndfx.h` separates them -- 0 "the turret turning",
  1 "the hull turning". The Macintosh agrees: `clrw %sp@-` before the `jsr` at
  `0x5B90` against `movew #1,%sp@-` before the one at `0x5C58`, landing on
  `0x4FE0` (group 12, offset 0, duration 5) and `0x4EF0` (group 12, offset 0,
  duration **0**). Everything else the paragraph says about the arms is right.
* **`fldvis.c`** says "bit 1 is the one that restricts the player to the
  scanner window". `OPT_NOGRAPH` is the FIGURES bit: committed `options.h`
  calls `0x01` "the map as figures, not graphics" and committed `dspmode.h`
  calls it `DV_FIGURES`, "text instead of graphics (OPT_NOGRAPH)". What
  restricts anything to the scanner window is **`inview()`**, the other half of
  the very expression the sentence describes. The mildest of the four, but it
  reads as though setting the bit narrowed the view when what it does is turn
  the graphics off altogether.

Verified clean, for the record, with no error found: `inview.c`'s 102 bytes
and five call sites (`fldclr` occupies `0x2041a..0x20490`); `fldvis.c`'s eight
callers; `fldin.c`'s 62 bytes, one call site and the `0x20b44..0x20e9e` span;
`sndfx.c`'s 490 bytes, six callers, two-entry effect 5, body order and every
group, offset, duration and channel number; `fldrc.c`'s three call sites;
`clrdest.c`'s eleven call sites; and `onmap` at `0x2037a`.

## Still incomplete

The fuel model above is one slice of `simexec.c`, not the engine. Measured
against that one file, what a pass still does not do — **and as of the
last-two revision the answer for the OPCODE TABLE is "nothing": 108 of 108,
every byte `simexec()` can dispatch has a handler here.** What is left below
is the host's own gaps and the display:

* **Scanning** is now in, for the pass: `scnlock()` (`0x2CA42`),
  `tnkdist()` (`0x2CFA8`), `cansee()` (`0x2A8F4`) over `stpline()`
  (`0x2A79E`), `unlscn()` (`0x2C992`) and the `chg` flag with the original's
  uninitialised read of it -- see the section above. **And the player-facing
  half is in as of this revision**: `doscan()` (`0x2AB06`) and its six
  statements -- optab slots 10, 13, 20, 36, 37 and 58 -- with `rdscan()`
  (`0x26E16`) and `SCANTBL.DAT` behind them. `fldclip()` (`0x2A6EE`) now has
  all three of its original callers here. What is left of scanning is only
  the lock group below.
* **Locks** are now in, all thirteen statements -- `LOCK` (`0x2C1B2`, 24),
  `UNLOCK` (`0x2C992`, 25), `jamscan` (`0x2BEE0`, 33), `scanned` (`0x2BC96`,
  34), `notscan` (`0x2B93C`, 9), `launscn` (`0x2BF48`, 35) with `remavl`
  (`0x2BC52`, 45) and `remunav` (`0x2B924`, 46), and the four scanner-state IF
  forms (26, 27, 28, 29). `launscn` is where the two releases first diverge on
  BEHAVIOUR; the Macintosh is followed.
* **Firing** is now in and complete: `dofire()` (`0x2B04C`) with its two
  charges, its four refusals, the weapon classes, the **four-square walk**
  that is what a weapon's range actually is, `hittnk()` (`0x2A56A`),
  `hitfld()` (`0x2A64A`) and the three hit tables, and as of the last
  revision the **seven FIRE statements** that call it -- optab slots 3, 30,
  53, 90, 91, 92 and 99, `recon/omega/fireops.c`, Macintosh `0x2B2EC`,
  `0x2B30C`, `0x2B32C`, `0x2B34C`, `0x2B3A0`, `0x2B3C0` and `0x2B414`. See the
  two sections above. The one thing left in firing is `tnkfire()` (`0x57C0`,
  CODE 2, entry 88), which is the animation and is a sink here.
* **The other nine statements of `fireops.c` are in as of this revision**, so
  all nineteen of the module's statements are: the two ALIGN forms (`0x2B1CA`
  slot 38, `0x2B1DE` slot 80), the two Comm-Link data statements (`0x2B236`
  slot 88, `0x2B266` slot 62), `BEEP` (`0x2B1F2` slot 106) and `BREAK`
  (`0x2B204` slot 107), with `GET DISTANCE` (`0x2B434` slot 89) and the two
  `GET RANDOM` forms (`0x2B490` slot 104, `0x2B4A6` slot 105) re-derived --
  see the section above. The three DETECT forms (`0x2B2BC` slot 10, `0x2B2DC`
  slot 36, `0x2B2CC` slot 37) came in with the sweep engine. The module is
  `0x2B1CA`..`0x2B4BC` on the Macintosh and keeps the ST source's
  nineteen-function order exactly. What is left of it is the two sinks --
  `beep()` (entry 136) and `mnuitem()` (entry 350). The `R_DRAWDIR` write the
  two ALIGN forms share with the TURN/ROTATE statements, reported in that
  section and not closed then, was closed by the heading revision -- and
  "ten" is one short: there are eleven of them, thirteen heading statements
  in all.
* **Damage** is now in and complete: `tnkhurt()` (`0x2A4B8`) with `clsred[]`,
  wired to the mover's collision and terrain outcomes, and `shldsft[]`,
  `hitreg[]` and `hitdmg[]` with it, which came in with `hittnk()`. The guards
  that read `TREADDAMAGE`, `WEAPDAMAGE` and `SCANDAMAGE` are reachable from
  play two ways now: a wall is the only terrain that touches the last two, and
  a round touches all five.
* **Deaths** are now in: `simkill()` (`0x2C9B0`) at the end of a productive
  pass (`0x2D4E4`), `explode()` (`0x5F34`) behind it, and `R_ISDEAD` unified
  on the register with both of its readers kept as they are --
  `OmegaSimTank::dead` is gone. What is left of deaths is the SELF DESTRUCT
  opcode (`scnfor.c` `selfdst`, opcode 4), the register's third writer, and
  `explode()`'s animation, which is rendering. `selfdst` sits immediately
  after the three SCAN wrappers in `scnfor.c` and was deliberately left out
  of the sweep revision.
* **The map** is now in, and `try_move` is gone: see the CODE 2 section above.
  ~~What is left of it is the repaints -- `fldrdw`, `mapcell`, `drwdisp`,
  `fldvis`, `shwtank`, `delay`.~~ **`fldvis` (`0x542E`) came out of that list
  with the viewport revision**, together with `inview`, `vwtop`, `vwleft`,
  `fldxy`, `fldin`, the option word and `tnkmov`'s own recentring of the
  window (`0x5EB8`). What is left of it is the DRAWING: `fldrdw`, `mapcell`,
  `mapset`, `drwdisp`, `shwtank` and `delay`. ~~The two routines that
  *fill* the map~~ are **in as of the series revision**: `batlset.c`'s
  per-tank placement loop (`0x2D0BA`), which is `fldocc()`'s only original
  caller, and the random placer `fldrnd` (`0x6074`, entry 106), which is
  `fldok()`'s. A host no longer puts its own tanks on squares: `src/main.c`
  calls `omega_batlset()` and that is this revision's demonstration.
* **The stall counter** is now in: cleared at `0x2D326` and `0x2CC88`,
  counted up at `0x2D34A`, tested by `simover()` (`0x2D540`).
  `OmegaSimulation::rounds` counts passes, is never reset, and is still not
  that counter. All four of the counter's writers are now in, and so is the
  **battle driver** that acts on `simover()` -- `simidle()` (`0x26D36`) and
  `endbatl()` (`0x2D56A`), which is where the counter decides that a draw pays
  nobody.
* **Scoring a battle** is now in: `endbatl()` (`0x2D56A`) over Origin's
  `memchr()` (`0x15036`), driven by `simidle()` (`0x26D36`). And as of the
  series revision so is what happens **past** the end of a battle:
  `savesim()`'s in-memory half (`0x80C8`, entry 129) -- the two place counters
  and the two wipes, still the only thing in the game that clears `tkranks[]`
  or `numbatl` -- `simval()` (`0x2D67A`), `rstbatl()`'s simulation half
  (`0x27902`) with `batlset()` (`0x2D0BA`) under it, and `simidle`'s branch
  at `0x26DAA`. What stays a seam is the `.SIM` FILE itself (`wrtsim`,
  `0x80A4`, entry 126, one 272-byte `Fwrite`, whose record is documented field
  by field in `include/omega_simulation.h`), `statdrw()`, the message box and
  `nxtscr = SCR_PROMO`.
* **Who reads `R_WINS`.** Settled exhaustively by scanning
  `../OMEGA_flat.bin` for `movew #40,%sp@-` and classifying each of the 35
  hits: **two readers**, both rendering -- `promo.c`'s promotion board
  (`INVGet(0, 40)` at about `0x22CFE`) and **`statdrw()`'s battle panel**
  (`INVGet(curtank, 40)` at `0x2757C`, compared against `lastval[]` at A5
  `-1846`) -- and **three writers**: `ldtnk.c`'s `tr_reg[R_WINS] = 0` when a
  tank is loaded, `setbatl`'s roster-wide `INVSet(i, 40, 0)` loop at
  `0x27110`, and `endbatl`'s award (`0x2D5C6` read, `0x2D5D8` write).
  `batlset` neither writes nor clears it -- it PRESERVES it across the
  register wipe, which is the whole reason a series has a score.

* **The opcode table is CLOSED: 108 of 108.** The forty predicate IF
  statements took it from 57 to 97, the last nine statements that are not a
  comparison form from 97 to 106, and **slots 66 and 67 -- the last two --
  from 106 to 108 as of this revision**; see the sections above. They carry no
  defect of their own; `0x66` and `0x67` in the defects row are the ALLY TANK
  pair at slots 102 and 103, which is a different pair and has been in since
  the predicate-IF revision.

The cooldown tables are COMPLETE as of this revision -- all fourteen of
`recon/omega/tnkrec.h`'s `CY_*` now have a reconstructed charger and every
write to tank + 68 in the image is accounted for (see the section above) -- and
so is the Comm-Link, whose four statements and one mailbox are all in. The
`.SIM` FILE and the between-battle SCREENS, the UI and the rest of sound are
still untouched, and so is **all the DRAWING** -- but as of the viewport
revision the geometry drawing would be built on is not: `vwtop`, `vwleft`,
`inview`, `fldvis`, `fldxy`, `fldin`, the option word, `setclip`'s own
clamping and `sndfx`'s return contract are reconstructed and tested, with
`scalexy`, `scrhigh`, `scrwide`, the repaints and the sound samples left as
named seams. See the viewport section above for where that line falls and
why. Victory
processing is no longer among them, and neither is tank initialisation at
battle start: `batlset()` (`0x2D0BA`) is in, so the register wipe that keeps
`R_WINS`, the derived scanner, the fuel and clock loads, the placement and the
team bookkeeping are all reconstructed. No code
here claims otherwise. All of them exist, byte-identically for the Atari ST,
in `recon/omega/`; given how completely the routines above matched, that is
where the next slice should be read from and then checked at the corresponding
Macintosh address, rather than guessed from decompiler output.

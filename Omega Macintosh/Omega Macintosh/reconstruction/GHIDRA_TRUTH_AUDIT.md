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

**How much is verified.** Every address in the first table below has now been
disassembled and matched against its ST counterpart. That turned three of the
audit's "inferred" items into facts and turned up **five defects in the
reconstruction** that the decompilation had hidden. A later pass added the
fuel model the same way — `usefuel` at `0x2A3C6`, the two shield opcodes and
the scheduler's two fuel points, each disassembled and matched line for line
before it was written; that pass is in its own section below. Those are in their own
section; they are code bugs, not documentation nits.

**Addresses** are offsets into `OMEGA_flat.bin`. All of them are in CODE 7
(flat base 0x26000).

---

## Directly verified against the Macintosh code and the ST source

Each row was disassembled for this revision and compared statement by
statement with the named ST module.

| Behaviour | Macintosh | Atari ST counterpart | Result |
|---|---|---|---|
| Operand decoding | `0x2A1E8` | `operand.c` `opval` | identical, including reading user variables 32..47 out of bounds without a check |
| Assignment store | `0x2A24C` | `operand.c` `opset` | identical: clamp 0..100, destination masked to 5 bits, written to register 66 + n |
| Big-endian label read | `0x2A28A` | `operand.c` `oplab` | identical |
| Comparison | `0x2A336` | `operand.c` `oprel` | identical, **and readable** — see below |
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
| Death sweep | `0x2C9B0` | `simkill.c` `simkill` | called from the scheduler at the same point |
| Scanner lock tracking | `0x2CA42` | `scnlock.c` `scnlock` | same call site and guard |
| One-tile mover | `0x2CBE8` | `tnkmove.c` `tnkmove` | same caller and result use |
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
  the right answer, and it no longer rests on correlation.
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

## Host adaptations, not original-source claims

Unchanged from the original audit, and still accurate. The original uses
in-process pointers and fatal UI/error helpers; the reconstruction uses checked
program-relative offsets and explicit errors. Random, turning, collision,
damage, UI and rendering callbacks are host-side integration points, not
recovered original functions. `main.c` is a host `.TNK` runner, not the
classic Macintosh Toolbox entry point.

## Still incomplete

The fuel model above is one slice of `simexec.c`, not the engine. Measured
against that one file, what a pass still does not do:

* **Scanning.** `scnlock()` (`0x2CA42`) and `tnkdist()` (`0x2CFA8`) are not
  reconstructed at all, so the lock is never tracked and the tracked
  distances are never refreshed. The scheduler's fuel gate is in place around
  where they would be called, and the `chg` flag they feed — including the
  original's uninitialised read of it — is not modelled either.
* **Locks.** `LOCK` / `UNLOCK SCANNER`, the Listener and the Jammer
  (`lokscan.c`, `jamscan.c`), and `R_SCANLOCK` itself.
* **Firing.** `dofire()` and its two charges, the weapon table, shot types,
  ranges and `hittnk` / `hitfld` (`usefuel.c`'s other three functions).
* **Damage.** `tnkhurt()` (`0x2A4B8`), the chassis damage shift `clsred[]`,
  the shield shift `shldsft[]` and `hitdmg[]`. Nothing in the reconstruction
  can raise a damage register, so the guards that read `TREADDAMAGE`,
  `WEAPDAMAGE` and `SCANDAMAGE` can only be exercised by a test writing them
  directly.
* **Deaths.** `simkill()` (`0x2C9B0`), the sweep at the end of a productive
  pass, and `R_ISDEAD`. `OmegaSimTank::dead` is a flag a host sets; nothing
  sets it from play.
* **The map.** `fldmap[]`, `terrtyp[]`, `fldset()`, `tnkhere()` and the tank
  occupancy bit. The mover's `try_move` callback stands in for the whole of
  it, so terrain damage, crushing, water, walls and tank-on-tank collisions
  are absent, and so is the per-step `tr_wait` recharge with `mvcost[]` and
  `cpuadj[]` (the move keeps `setdest`'s flat 40).
* **The stall counter.** `simstat.stalltm`, which a move or a shot resets and
  the battle driver tests against 5120. `OmegaSimulation::rounds` counts
  passes but is never reset, so it is not that counter.

Collision occupancy, cooldown tables beyond `CY_MOVE` / `CY_ROTATE` /
`CY_RAISE` / `CY_LOWER`, the Comm-Link, tank initialisation from a battle
file, victory processing, UI, rendering and sound are still untouched. No code
here claims otherwise. All of them exist, byte-identically for the Atari ST,
in `recon/omega/`; given how completely the routines above matched, that is
where the next slice should be read from and then checked at the corresponding
Macintosh address, rather than guessed from decompiler output.

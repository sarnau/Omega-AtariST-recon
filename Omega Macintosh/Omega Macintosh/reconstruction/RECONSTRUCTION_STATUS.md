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
disassembled. The correspondence with the ST C is exact in every case. That
re-audit also found five defects in the code this ledger describes; all are
now fixed, each pinned by a test, and
[`GHIDRA_TRUTH_AUDIT.md`](GHIDRA_TRUTH_AUDIT.md) records what they were. The
fuel model was added afterwards on the same footing — `usefuel` (`0x2A3C6`),
the two shield opcodes and the scheduler's two fuel points were disassembled
and matched against `recon/omega` before any of it was written — and every new
rule was then checked by reverting it and watching a test fail.

Addresses are offsets into `../OMEGA_flat.bin`; all of them are in CODE 7,
whose flat base is 0x26000.

| Subsystem | State | Evidence / next boundary |
|---|---|---|
| p-code dispatcher | verified | `0x2D33E`. Accepts opcode `00..6B` and indexes the 108-entry table at A5 `-524`; the bound is `cmpib #108` at `0x2D410`. Identical to `recon/omega/simexec.c`, including its uninitialised read of `chg`. |
| Operands and labels | verified, implemented, tested | `0x2A1E8`, `0x2A28A` = `recon/omega/operand.c` `opval`, `oplab`. Bit 7 selects a variable; below 48 a user variable, from 48 a system register. Neither original bounds-checks the read. |
| Control flow | verified, implemented, tested | `0x2B572`, `0x2B53E`, `0x2B530`, `0x2C4EE` = `simthen`, `branch`, `opdo`, `opret`. `0x2C51C` is the second `RESUME` (opcode `0x00`), which restarts the program when the `DO` stack is empty; **not implemented**. |
| `DO` stack overflow | verified, implemented | `0x2B4BE` = `recon/omega/branch.c` `opcall`. Eight frames at tank offset 36; on overflow the oldest is discarded, the depth stays 8, and 32 bytes are moved where 28 would do — an original off-by-one, harmless because the last slot is overwritten immediately. No longer "deferred until emulator validation". |
| Variable arithmetic | verified, implemented, tested | `0x2C120`, `0x2C148`, `0x2C17C` over the store at `0x2A24C` = `asgops.c` + `operand.c` `opset`. The destination is masked to five bits and the value clamped to 0..100. |
| General conditional | verified, implemented, tested | `0x2BDF6` = `ifrange.c` `ifrel`: operand, operator byte, operand, then the `THEN` helper. |
| Comparison operators | **verified directly** | `0x2A336` = `operand.c` `oprel`. Both operands masked with 255; the inline jump table at `0x2A34E` (bounds 0/5) reaches `seq`, `sne`, `slt`, `sgt`, `sge`, `sle` and a default of 0. The previous entry said the switch was unreadable and the codes were correlated from `.DSN`/`.TNK` pairs; that correlation was right, and is no longer needed. |
| Distance and random | verified, implemented, tested | `0x2B434` = `fireops.c` `getdist`, Chebyshev distance into register 41 (`XYDIST`). `0x2B490` / `0x2B4A6` = `getrand` / `getrndt`, `rand(99)+1` and `rand(n)+1` into register 45 (`RANDOMNUM`). |
| Direction geometry | verified, implemented, tested | `0x2A9D6` is the original `calcdir` (`recon/omega/cansee.c`), 0..7 with North for the same square. It is **not** `dirto`, the other direction routine, which returns 1..8 with 8 for North and -1 for the same square; `dirto` is reached through A5 `1474` from `0x2B58A` and is not reconstructed. |
| Movement destination | implemented, fixed | `0x2C2A8` = `movshld.c` `setdest`: cooldown 40, row from register 23 via the row table at A5 `-772`, column from register 22 via the column table at A5 `-756`, each clamped to 0..63 and stored to registers 21 and 20. The reconstruction had `TANK_X`/`TANK_Y` and `DESTINATION_X`/`DESTINATION_Y` swapped, so it added the column step to the row and vice versa; corrected, and the register numbers are now pinned by raw index in the tests. The two delta tables it infers are correct (`simdrow`, `simdcol`). |
| Turning | verified, implemented, tested | `0x2AAAE` = `oprot.c` `opturn`: cooldown 16 unconditionally, then guards on tread damage < 100, the drive part being present, and fuel remaining, and only inside those guards the single `usefuel()` call. `0x2C8BA`, `0x2C8D4`, `0x2C8EE` are the three operand forms. |
| Scanner rotation | verified, implemented, tested | `0x2AA5A` = `oprot.c` `oprot`: cooldown 16, guarded on *weapon* damage (tank + 98), the weapon part (tank + 12) and fuel — the original really does gate a scanner rotation on the weapon, on both platforms. `0x2C53A`, `0x2C554`, `0x2C56E` are the three operand forms. |
| Shield opcodes | verified, implemented, tested | `0x2C384` = `movshld.c` `raishld` and `0x2C286` = `lowshld`. Both charge a `usefuel()` **before** their own tests; raising needs the Shield item and fuel and costs 10 cycles, lowering needs only the item and costs 5. |
| Fuel clock | verified, implemented, tested | `0x2A3C6` = `usefuel.c` `usefuel`, disassembled line by line (the audit tabulates the correspondence). Three ticks a call off the clock, refill from `cpuspd[]` by the **drive** part, doubled by the Energy Miser, one unit of register 18 burnt only when the clock runs out. `batlset.c`'s first fill is `omega_ccl_vm_load_fuel` and is **not** doubled. |
| Running dry | verified, implemented, tested | The charge that empties the tank clears register 60 and runs `simkill()`'s three booking lines — `tmlive[]`, `killist[]`, `numlive` — and does **not** set `R_ISDEAD`. The tank stays on the map and keeps running its program; it loses movement and scanning, and with them the fetch, because an opcode is fetched only at the destination. An already-empty tank keeps ticking, burns nothing and is never booked out twice. |
| Cooldowns | partly implemented | `CY_MOVE`, `CY_ROTATE`, `CY_RAISE` and `CY_LOWER` are charged into the byte at tank offset 68 and counted down by the scheduler. The rest of `recon/omega/tnkrec.h`'s `CY_*` belong to opcodes that are not implemented, and the mover's per-step recharge with `mvcost[]` + `cpuadj[]` is not modelled — a move keeps `setdest`'s flat 40. The full table is in `../OMEGA_Bytecode_Reference.md`. |
| Scheduler | implemented, fixed | `0x2D33E` = `simexec.c`. Two earlier divergences, both corrected: the alternate-pass test needs *both* special item 8 and a cooldown of ten or less (`cmpib #10` at `0x2D38A`), and the pass flag flips at the end of every pass, not only a productive one (`0x2D4E8`). The opcodes charge the cooldown the scheduler counts down, a raised shield spends a charge on every pass the tank acts (`0x2D466`) and the movement/scanning block is inside `if (FUELLEVEL)` (`0x2D474`). Still absent from the pass: `scnlock()`, `tnkdist()`, the `chg` flag and `simkill()`. |
| Per-tick movement geometry | implemented, boundary | `0x2CBE8` (`tnkmove.c`) over `0x2A742` (`cansee.c` `stepto`): each axis one square toward the destination, independently. The abandon-on-destroyed-treads-or-no-drive path and the step's two `usefuel()` calls — spent *before* the square is examined — are in. The collision, terrain and occupancy decision is injected through the `try_move` sink; `simstat.stalltm` is not modelled. |
| Live counts | implemented, tested | `simstat.numlive`, `simstat.tmlive[]` and `killist[]`, which takes a tank's number at slot `numtank - numlive`. Only `usefuel()` writes them here; `simkill()`'s other caller does not exist yet. |
| Original-bytecode fixtures | started | The suite runs the first two nested `DO` instructions from the real `ALPHA.TNK`, and `make run` now reads that file's parts and special items out of its header (`.TNK` bytes 0x02..0x06 and 0x07..0x0F) and arms its fuel, so the harness exercises the clock on real data. |
| Movement fixtures | implemented, tested | `MOVE TANK FORWARD n` and `BACKWARD n` from a known square for all eight headings, checked against `movshld.c` `setdest` and read back by raw register index; the 0..63 clamp on each axis; `stepto` for all eight relative directions; and a whole three-square move walked to its destination one pass at a time. Each heading is load-bearing: breaking one table entry fails the fixture. |
| Host entry point | implemented, tested | `src/main.c` loads a real `.TNK` and drives the scheduler. An integration harness, not the Toolbox entry point. |
| Opcode handlers | 20 of 108 | Implemented: `01 02 05 06 07 15 16 17 31 32 33 34 36 37 40 4D 4E 59 68 69`, plus `10 11 1F 20` as no-ops. The full 108-entry table, with statement text and cooldowns, is in `../OMEGA_Bytecode_Reference.md`. |
| Known original defects | preserved where applicable | `10`, `11`, `1F`, `20` leave their labels unconsumed — confirmed on both platforms (`recon/omega/simthen.c` for the fuel pair, `ifops.c` and `ifnot.c` for the weapon pair). `66`, `67` branch inside a loop and then advance the PC by 2 anyway (`simthen.c`), still untested here. `58` clears ten registers where `COPY` copies eight, destroying `KITSLEFT` and `REMOTESLEFT` (`fireops.c`) — not implemented here at all. |
| Tank and file formats | draft, **known wrong** | `../files/omega_src/file_formats.c` has the drive-system and fuel-cell bytes swapped in both the `.TNK` and `.DSN` headers and misreads the file-length word. The corrected layouts, with evidence from Macintosh files, are in `../OMEGA_Bytecode_Reference.md`. `Scripts/Tank_reader.py` is a working reader and decodes all 22 Macintosh tank files. |
| Simulation | partly reconstructed | The scheduler, the movement geometry and the fuel model. `recon/omega` has scanning, firing, damage and terrain byte-identically for the ST; each can be lifted and then confirmed at its Macintosh address, as the fuel slice was. |
| Rendering, UI, sound | not started | Needs resource-by-resource analysis. The Macintosh art (`.TLB`) is genuinely new; the `.CTL` set is near-identical to the ST tile libraries. |

## What a battle pass still does not do

Measured against `recon/omega/simexec.c`, the one file the scheduler is a
reconstruction of. The fuel model closed one of these; the rest are open, and
the reconstruction does not claim otherwise.

1. **Scanning.** `scnlock()` (`0x2CA42`) and `tnkdist()` (`0x2CFA8`), and the
   `chg` flag they feed — including the original's own bug, reading it before
   it is written. The fuel gate around them is in place; they are not.
2. **Locks.** `LOCK` / `UNLOCK SCANNER`, the Listener, the Jammer,
   `R_SCANLOCK`.
3. **Firing.** `dofire()` with its two charges, the weapons, ranges, shots,
   and `hittnk()` / `hitfld()`.
4. **Damage.** `tnkhurt()` (`0x2A4B8`) and its tables. Nothing here can raise
   a damage register, so the guards that read `TREADDAMAGE`, `WEAPDAMAGE` and
   `SCANDAMAGE` are only reachable from a test that writes them.
5. **Deaths.** `simkill()` (`0x2C9B0`) and `R_ISDEAD`. `OmegaSimTank::dead` is
   set by a host, never by play. Note that running out of fuel is *not* one of
   these — it books a tank out without killing it.
6. **The map.** `fldmap[]`, `terrtyp[]`, `fldset()`, `tnkhere()`, the tank
   occupancy bit, the terrain damage, and the mover's per-step `tr_wait`
   recharge from `mvcost[]` and `cpuadj[]`. The `try_move` sink stands in for
   all of it.
7. **The stall counter.** `simstat.stalltm`, reset by a move or a shot and
   tested against 5120 by the battle driver. `rounds` counts passes but is
   never reset, so it is not that counter.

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
  revert-checked one at a time.
* Every new rule has to be shown to be load-bearing: revert it by hand, watch
  a named test fail, restore it. A rule no test catches is a rule the next
  refactor will quietly drop.

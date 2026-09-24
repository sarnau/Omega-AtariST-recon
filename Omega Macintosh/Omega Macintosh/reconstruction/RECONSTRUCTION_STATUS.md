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
[`GHIDRA_TRUTH_AUDIT.md`](GHIDRA_TRUTH_AUDIT.md) records what they were.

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
| Turning | verified, implemented | `0x2AAAE` = `oprot.c` `opturn`: cooldown 16, then guards on tread damage < 100, the drive part being present, and fuel remaining. `0x2C8BA`, `0x2C8D4`, `0x2C8EE` are the three operand forms. |
| Scanner rotation | verified, implemented | `0x2AA5A` = `oprot.c` `oprot`: cooldown 16, guarded on *weapon* damage, the weapon part and fuel — the original really does gate a scanner rotation on the weapon, on both platforms. `0x2C53A`, `0x2C554`, `0x2C56E` are the three operand forms. |
| Cooldowns | **not implemented** | The reconstruction records the cooldown byte (tank offset 68) in a field called `last_action_code` and never charges it, so every opcode is free. The costs are `recon/omega/tnkrec.h`'s `CY_*` and are tabulated in `../OMEGA_Bytecode_Reference.md`. |
| Scheduler | implemented, fixed | `0x2D33E` = `simexec.c`. Two divergences, both corrected: the alternate-pass test needs *both* special item 8 and a cooldown of ten or less (`cmpib #10` at `0x2D38A`), and the pass flag flips at the end of every pass, not only a productive one (`0x2D4E8`). The opcodes now charge the cooldown the scheduler counts down. Fuel burn for a raised shield and the fuel gate on movement are still absent. |
| Per-tick movement geometry | implemented, boundary | `0x2CBE8` (`tnkmove.c`) and its cancel path; the collision/world decision is injected. |
| Original-bytecode fixtures | started | The suite runs the first two nested `DO` instructions from the real `ALPHA.TNK`. Beyond control flow it now pins the position register numbers by raw index, the cooldown each opcode charges and the two scheduler rules; the mover's collisions and the fuel clock are still uncovered. |
| Host entry point | implemented, tested | `src/main.c` loads a real `.TNK` and drives the scheduler. An integration harness, not the Toolbox entry point. |
| Opcode handlers | 18 of 108 | Implemented: `01 02 05 06 07 15 16 17 31 32 33 34 36 37 40 59 68 69`, plus `10 11 1F 20` as no-ops. The full 108-entry table, with statement text and cooldowns, is in `../OMEGA_Bytecode_Reference.md`. |
| Known original defects | preserved where applicable | `10`, `11`, `1F`, `20` leave their labels unconsumed — confirmed on both platforms (`recon/omega/simthen.c` for the fuel pair, `ifops.c` and `ifnot.c` for the weapon pair). `66`, `67` branch inside a loop and then advance the PC by 2 anyway (`simthen.c`), still untested here. `58` clears ten registers where `COPY` copies eight, destroying `KITSLEFT` and `REMOTESLEFT` (`fireops.c`) — not implemented here at all. |
| Tank and file formats | draft, **known wrong** | `../files/omega_src/file_formats.c` has the drive-system and fuel-cell bytes swapped in both the `.TNK` and `.DSN` headers and misreads the file-length word. The corrected layouts, with evidence from Macintosh files, are in `../OMEGA_Bytecode_Reference.md`. `Scripts/Tank_reader.py` is a working reader and decodes all 22 Macintosh tank files. |
| Simulation | not reconstructed | Beyond the scheduler skeleton. `recon/omega` has scanning, firing, damage, fuel and terrain byte-identically for the ST; each can be lifted and then confirmed at its Macintosh address. |
| Rendering, UI, sound | not started | Needs resource-by-resource analysis. The Macintosh art (`.TLB`) is genuinely new; the `.CTL` set is near-identical to the ST tile libraries. |

## Defects to fix before adding behaviour

1. `include/omega_ccl_vm.h`: `SYS_TANK_X`/`SYS_TANK_Y` and
   `SYS_DESTINATION_X`/`SYS_DESTINATION_Y` are swapped. `TANKX` is register 22
   (`0x16`), `TANKY` is register 23 (`0x17`). Verified from the Macintosh
   binary at `0x2C2A8` and from Macintosh data (`Resource/TEAMTANK.TNK` against
   `Resource/TEAMDEFE.CAP`).
2. `last_action_code` is the cooldown byte at tank offset 68. Charge it.
3. The alternate-pass condition is missing its cooldown half.
4. The pass flag must flip on every pass.

None of these is visible in the current test suite. A movement fixture — one
tank, eight headings, checked against `recon/omega/movshld.c` — would catch the
first.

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

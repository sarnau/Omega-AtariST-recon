# Omega source reconstruction (Macintosh)

**What this covers.** An incremental, evidence-led reconstruction of the
Macintosh Omega executable, currently the core of the cybertank p-code virtual
machine, its scheduler, its fuel model, the battlefield map, the mover's whole
decision and the damage routine, plus a host harness that can run a real
`.TNK` file over a real battlefield. It is a partial reconstruction: without
scanning, locks, firing or deaths this is several slices of the battle engine,
not the engine.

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
* distance and bounded random (`0x2B434`, `0x2B490`, `0x2B4A6`);
* movement destination (`0x2C2A8`), turning (`0x2C8BA`..) and scanner
  rotation (`0x2C53A`..), the last two with the original's own guards on the
  part, the damage register and fuel (`0x2AAAE`, `0x2AA5A`);
* raising and lowering the shield (`0x2C384`, `0x2C286`);
* four of the original's defective conditional handlers as compatibility
  behaviour.

`src/ccl_vm.c` also carries `operand.c`'s per-part tables, each by raw index:
`cpuspd[]`, `mvcost[]`, `cpuadj[]`, `amphib[]` and `clsred[]`.

Not implemented, and therefore an error rather than invented logic: everything
else. `omega_ccl_execute_opcode` covers 20 of the 108 opcodes.

## Third boundary: the battlefield, the mover and the damage

`src/field.c` is `fldmap[64][64]` and the routines over it: `onmap`
(`0x510A`), `fldclr` (`0x5182`), `clrtnks` (`0x505A`), `tnkat` (`0x545C`),
`fldset` (`0x558E`), `tnkmov` (`0x5DF0`), `fldok` (`0x63BE`), `fldocc`
(`0x6BDE`), `tnkhere` (`0x2A976`), `terrtyp[]` and `rdfld`. The first eight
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
marked only for the internals and the armour. Nothing acts on that mark --
`simkill()` is the next stage, and the ledger says where the seam is.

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
`tmlive[]`, `killist[]` and `numlive` — the three lines `simkill()` uses — but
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

55 tests, all passing as of this revision
(`CCL VM control-flow, fuel, movement, battlefield and damage tests passed`).
Do a `rm -rf build` first: a stale binary has produced a false pass here
before. What the suite covers:

* control flow, operands, labels, the `DO` stack and its overflow, the
  assignments and the general conditional, plus a control-flow fixture taken
  from the real `OMEGA_USER/ALPHA.TNK`, so it expects to run from this
  repository;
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

It does **not** cover scanning, locks, firing, deaths, the stall counter or
anything above the VM — none of which is implemented.

`make run` builds the host integration entry point, reads the tank's parts and
special items out of the `.TNK` header, runs `batlset.c`'s fuel setup, loads
`../Omega/OMEGA_DATA/AUSTIN.FL` through `rdfld`, puts the tank on a square and
marks it, and executes the first reconstructed scheduling step from
`../Omega/OMEGA_USER/ALPHA.TNK`. A second argument is the step count and a
third another battlefield. It is not a claim that the classic Macintosh
Toolbox `main` has been recovered, and the placement is the harness's own:
`batlset.c`'s per-tank placement loop is not reconstructed.

`make app` builds `build/Omega-Reconstruction.app`: a native macOS shell using
the original main-window dimensions and the OSI menu naming. Both are verified
against the resource fork — `WIND` 1 and 2 are each 480 x 300, and `MENU` 2 is
titled `Organization of Strategic Intelligence`. It is the beginning of the
host UI, not a claim of pixel-perfect rendering.

## Suggested next step

The map, the mover and `tnkhurt()` are in. What a pass still does not do,
against `simexec.c`, is scanning and deaths: `scnlock()` (`0x2CA42`) and
`tnkdist()` (`0x2CFA8`) with the `chg` flag they feed — including the
original's uninitialised read of it, and the mover's own return value, which
is what `chg` is or-ed with — and `simkill()` (`0x2C9B0`) with the rest of
`R_ISDEAD`, which `tnkhurt()` now sets and nothing reacts to.

`simkill()` is the shorter of the two and it has a clear seam waiting for it:
`tnkat()`/`tnkhere()` already test the register the way the original does, and
`OmegaSimTank::dead` is the host flag that should stop being a second copy of
it. After that, `dofire()` with `hittnk()` (`0x2A56A`) and `hitfld()`
(`0x2A64A`) — the other two functions of `usefuel.c`, which already has its
first two here — and then the two routines that fill the map, `batlset.c`'s
placement loop and the random placer at `0x6074`. The audit lists the whole
gap.

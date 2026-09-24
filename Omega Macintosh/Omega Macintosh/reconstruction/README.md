# Omega source reconstruction (Macintosh)

**What this covers.** An incremental, evidence-led reconstruction of the
Macintosh Omega executable, currently the core of the cybertank p-code virtual
machine and its scheduler, plus a host harness that can run a real `.TNK` file.

**What it is based on.** Originally: a Ghidra decompilation of
`../OMEGA_flat.bin`. As of this revision, also: direct 68000 disassembly of
that image, and `recon/omega/` — the byte-identical C reconstruction of the
Atari ST `OMEGA.PRG`, which `make -C recon omega-prg` rebuilds exactly.

**How much is verified.** Every Macintosh address the code cites has now been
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
* movement destination (`0x2C2A8` — **currently wrong, see the audit**),
  turning (`0x2C8BA`..) and scanner rotation (`0x2C53A`..);
* four of the original's defective conditional handlers as compatibility
  behaviour.

Not implemented, and therefore an error rather than invented logic: everything
else. `omega_ccl_execute_opcode` covers 18 of the 108 opcodes.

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

Passes as of this revision (`CCL VM control-flow tests passed`). The suite is
small on purpose: it locks down control flow before simulation or UI work is
added, and it includes a control-flow fixture taken from the real
`OMEGA_USER/ALPHA.TNK`, so it expects to run from this repository. It does
now also covers the movement destination (by raw register number, so a swap
in the header cannot pass), the cooldown each opcode charges, and the two
scheduler rules. It does **not** cover the mover's collision handling, the
fuel clock or anything above the VM.

`make run` builds the host integration entry point and executes the first
reconstructed scheduling step from `../Omega/OMEGA_USER/ALPHA.TNK`. It is not a
claim that the classic Macintosh Toolbox `main` has been recovered.

`make app` builds `build/Omega-Reconstruction.app`: a native macOS shell using
the original main-window dimensions and the OSI menu naming. Both are verified
against the resource fork — `WIND` 1 and 2 are each 480 x 300, and `MENU` 2 is
titled `Organization of Strategic Intelligence`. It is the beginning of the
host UI, not a claim of pixel-perfect rendering.

## Suggested next step

The five defects are fixed. What the VM still lacks against
`recon/omega/simexec.c` is the fuel side: a raised shield burning a charge each
pass, the fuel gate on movement and firing, and the clock itself
(`usefuel.c`). A movement fixture for all eight headings, checked against
`movshld.c`'s `setdest`, would widen the geometry cover beyond the single
eastward case the tests pin today.

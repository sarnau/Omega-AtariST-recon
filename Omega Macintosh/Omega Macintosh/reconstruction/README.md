# Omega source reconstruction

This directory is the incremental, evidence-led reconstruction of the
Macintosh Omega executable.  It is deliberately separate from
`files/omega_src`, an earlier draft that contains useful hypotheses but is not
yet a buildable or verified implementation.

## First implemented boundary: CCL VM core

`src/ccl_vm.c` implements the parts of the CCL virtual machine that have a
direct Macintosh-code basis:

* operand decoding (`0x0002A1E8`);
* big-endian label decoding (`0x0002A28A`);
* conditional true/false PC handling (`0x0002B572`);
* branch-or-gosub (`0x0002B53E`);
* explicit DO and RETURN control flow; and
* the six known defective conditional handlers as compatibility behavior.

The VM uses program-relative offsets rather than host pointers.  That makes
the code deterministic and safe on modern 64-bit hosts while preserving the
observable Macintosh program-counter behavior.

## Confidence policy

Every implemented behavior must identify either its original function address
or the Ghidra-validated helper it relies on.  Unknown behavior is represented
by an error, not invented game logic.  The `tests` target is intentionally
small at this stage: it locks down control flow before simulation or UI work
is added.

## Build and test

```
make test
```

`make run` builds the host integration entry point and executes the first
reconstructed scheduling step from the original `ALPHA.TNK`.  It is not a
claim that the classic Macintosh Toolbox `main` function has been recovered.

`make app` builds `build/Omega-Reconstruction.app`: a native macOS shell using
the original main-window dimensions (480×300) and its OSI menu naming. It is
the beginning of the host UI, not a claim of pixel-perfect rendering yet.

The suite includes a control-flow fixture from the original `ALPHA.TNK` and
therefore expects to run from this repository.  Later phases will add broader
differential fixtures and emulator snapshots.

# Design: Byte-identical C source reconstruction for OMEGA.PRG

Date: 2026-09-08
Status: approved

## Goal

Recreate the original C source of the Atari ST version of Omega such that
recompiling it with the original toolchain reproduces the shipped binaries
**byte for byte**.

The compiler has already been identified (see `Omega Game Code/COMPILER.md`):
Alcyon C (Digital Research, Atari ST Developer's Kit) with the `optimize`
(c368) peephole pass, assembled with `as68`, linked with `link68` + `relmod`.

## Milestone 1 (this spec): COMMAND.PRG

`Omega Game Code/AUTO/COMMAND.PRG` is the calibration target, not OMEGA.PRG.

Reasons:

- It is small: 1,080 bytes total.
- It **still has its symbol table**, so function names, boundaries and data
  addresses are known rather than inferred. OMEGA.PRG is stripped.
- It shares the exact same runtime startup as OMEGA.PRG (byte-identical for the
  first 0x74 bytes apart from relocation), so whatever we learn about the
  runtime transfers directly.
- If the loop cannot reach byte-identity here, it cannot on OMEGA.PRG either.

### Success criterion

The rebuilt file must equal the original across all five regions:

| region | size |
|---|---|
| GEMDOS header | 28 |
| text | 0x214 (532) |
| data | 0x68 (104) |
| symbol table | 0x17A (378) |
| relocations | 38 |

The symbol table is 378 of the 1,080 bytes. Matching it requires reproducing
all 27 entries -- including the `~`-prefixed as68 local symbols -- in the
linker's own ordering. This is demanding, but it is a genuine test of toolchain
equivalence and it is exactly what "byte-identical after linking" means here.

## Method

**Inner loop is assembly-level. The acceptance gate is the linked byte compare.**

For each function: write candidate C, run
`cp68` -> `c068` -> `c168` -> `optimize`, then compare the generated `.s`
against the target's disassembly for that function. Then link and byte-diff the
whole PRG as the gate.

Rejected alternatives:

- *Byte-diff only.* One wrong instruction shifts every later address, so the
  diff becomes undifferentiated noise with no way to localise the fault.
- *Per-object diff against carved-up originals.* Module boundaries are not
  recoverable from the linked image, so the "expected" objects would be
  guesswork.

## Components

```
recon/
  command/     crunts1.s, command.c            -- the reconstruction
  target/      per-function disassembly         -- ground truth
  tools/       build.sh, cmp.py, fdiff.py       -- harness
  MISMATCHES.md
```

- `build.sh` drives the canonical pipeline (order confirmed by the kit's own
  `c.bat`): preprocess, parse, generate, optimize, assemble, link, relmod.
- `cmp.py` is a segment-aware comparator: it reports mismatches per region
  (header / text / data / symbols / relocations) rather than as one flat diff.
- `fdiff.py` compares a candidate `.s` against the target disassembly for one
  function, normalising label names and addresses.

Ground truth is sliced at the exact boundaries the symbol table provides.

## Work order

1. Harness + ground-truth extraction.
2. `crunts1.s` -- assemble and compare text `0x00`-`0x73`. The correct bytes are
   already known, so this validates the assembler path before any C is written.
3. The C module, in link order: `_EndExt`, `__main`, `_doset`, `_main`,
   `__initar`, `_Load`, `_PTPut`, `_puts`, `_putchar`.
4. Link, diff all five regions, iterate.

## Compiler calibration

Treated as a first-class task, not an assumption.

The prebuilt `c168` in `/Users/sarnau/Hatari_C/hatari-c/bin/` is th-otto's
TOS-build variant. It differs from OMEGA.PRG's code generator in two measured
ways: it emits booleans as branch-around `move #1,R0` / `clr R0`, and it always
follows a call with `tst R0`. OMEGA.PRG uses `Scc` (215 sites) and elides the
`tst` (113 sites).

Task: build `src/orig` natively to obtain the dev-kit-identical `c168`. Known
obstacle: `src/orig/cgen` has no `SRCFILES` list, so it will not build
standalone; drive it from the top-level `src/orig/GNUmakefile`.

If that fails, fall back to the prebuilt generator and characterise the delta
explicitly rather than papering over it. Whether COMMAND.PRG matches *is* the
verdict on which revision Origin used.

## Known risk

`move.b #-1,d0` and the `Scc` booleans cannot come from the Atari headers,
which define `BOOLEAN int` and `TRUE 1`. Origin therefore had their own boolean
typedef -- most likely a `char`-width type with true as all-ones.

COMMAND.PRG is small and may not exercise this at all. Calibration could pass
while the construct that matters most for OMEGA.PRG stays unproven. Mitigation:
once COMMAND.PRG matches, write targeted probe programs against the *OMEGA*
byte patterns to pin the boolean typedef down before scaling up.

## Failure handling

If a function will not converge, record the function, the candidate C and the
byte delta in `recon/MISMATCHES.md` and move on. One stubborn construct must not
block the rest of the effort.

## Testing

The byte comparison is the test. A rebuild-and-assert script re-verifies every
previously matching function on each run so nothing silently regresses.

## Out of scope

Reconstructing OMEGA.PRG itself, the `.TLB` overlays, and the game data files.
Those follow once the loop is proven.

# COMMAND.PRG Byte-Identical Reconstruction Plan

> **For agentic workers:** Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Recreate the C and assembly source of `Omega Game Code/AUTO/COMMAND.PRG` so the
native Alcyon toolchain rebuilds all 1,080 bytes exactly.

**Architecture:** Assembly-level inner loop per function (compile candidate C, diff the
generated `.s` against ground truth sliced from the original's symbol table); linked
byte-compare of all five file regions as the acceptance gate.

**Tech Stack:** Native arm64 Alcyon toolchain at `/Users/sarnau/Hatari_C/hatari-c/bin`
(`cp68`, `c068`, `c168`, `optimize`, `as68`, `link68`, `relmod`); headers at
`/Users/sarnau/Hatari_C/hatari-c/TOOLS/INCLUDE`; `m68k-elf-objdump` for disassembly.

---

## File Structure

| path | responsibility |
|---|---|
| `recon/tools/extract_target.py` | DONE. Parses the PRG, derives function boundaries, writes ground truth. |
| `recon/tools/build.sh` | Drives the pipeline for one module; also links and relmods. |
| `recon/tools/cmp.py` | Segment-aware comparator: header/text/data/symbols/relocs. |
| `recon/tools/fdiff.py` | Candidate `.s` vs. ground-truth disassembly for one function. |
| `recon/command/crunts1.s` | Assembly runtime: `__start`, `_trap`, `_trap13`, `_trap14`. |
| `recon/command/command.c` | The C module: 9 functions, `_EndExt` .. `_putchar`. |
| `recon/target/` | DONE. Per-function disassembly + `manifest.json`. |
| `recon/MISMATCHES.md` | Functions that would not converge, with candidate C and byte delta. |

## Ground truth (extracted)

1,080 bytes = 28 header + 0x214 text + 0x68 data + 0x17A symbols + 0x26 relocs.
27 symbols, 12 of them `~` locals. Link order:

| range | size | symbol |
|---|---|---|
| 0x0000-0x0044 | 68 | `__start` |
| 0x0044-0x0054 | 16 | `_trap` |
| 0x0054-0x0064 | 16 | `_trap13` |
| 0x0064-0x0074 | 16 | `_trap14` |
| 0x0074-0x0082 | 14 | `_EndExt` |
| 0x0082-0x0090 | 14 | `__main` |
| 0x0090-0x00a6 | 22 | `_doset` |
| 0x00a6-0x00ea | 68 | `_main` |
| 0x00ea-0x00ec | 2 | `__initar` |
| 0x00ec-0x01aa | 190 | `_Load` |
| 0x01aa-0x01de | 52 | `_PTPut` |
| 0x01de-0x0200 | 34 | `_puts` |
| 0x0200-0x0214 | 20 | `_putchar` |

The first four are one assembly module; the remaining nine are one C module.

---

### Task 1: Pipeline driver

**Files:** Create `recon/tools/build.sh`

- [ ] **Step 1:** Write `build.sh` wrapping the canonical stage order confirmed by the
      kit's `c.bat`: `cp68` -> `c068` -> `c168` -> `optimize` -> `as68`, then
      `link68` + `relmod` for the final image.
- [ ] **Step 2:** Run it on the existing probe (`recon/tools/probe/t.c`) and confirm it
      emits a `.o`. Expected: exit 0, non-empty object.
- [ ] **Step 3:** Commit.

### Task 2: Segment-aware comparator

**Files:** Create `recon/tools/cmp.py`

- [ ] **Step 1:** Write `cmp.py` taking two PRG paths, reporting per region: equal, or
      first differing offset plus a hex window of both sides.
- [ ] **Step 2:** Run `python3 recon/tools/cmp.py A A` on the original against itself.
      Expected: all five regions report equal.
- [ ] **Step 3:** Commit.

### Task 3: Assembly runtime

**Files:** Modify `Omega Game Code/AUTO/CRUNTS1.S` -> copy to `recon/command/crunts1.s`

The correct bytes for `0x00`-`0x73` are already known from the original, so this
validates the assembler path before any C is written.

- [ ] **Step 1:** Assemble with `as68 -u`.
- [ ] **Step 2:** Extract the `.o` text and compare bytes against
      `recon/target/_text.bin[0x00:0x74]`, ignoring relocated address fields.
      Expected: instruction bytes match; address fields differ only where relocated.
- [ ] **Step 3:** Fix syntax until it assembles clean, then commit.

### Task 4: Compiler calibration

**Files:** none in this repo; builds `/Users/sarnau/Hatari_C/hatari-c/src/orig`

- [ ] **Step 1:** Build from the top-level `src/orig/GNUmakefile` (note: `src/orig/cgen`
      has no `SRCFILES`, so it will not build standalone).
- [ ] **Step 2:** Recompile the probe with the resulting `c168` and check whether it now
      emits `Scc` booleans and elides `tst` after calls, matching OMEGA.PRG.
- [ ] **Step 3:** Record the outcome in `Omega Game Code/COMPILER.md`. If `src/orig` will
      not build, keep the prebuilt generator and document the delta.

### Tasks 5-13: One per C function, in link order

For each of `_EndExt`, `__main`, `_doset`, `_main`, `__initar`, `_Load`, `_PTPut`,
`_puts`, `_putchar`:

- [ ] **Step 1:** Read `recon/target/<name>.s` and write candidate C into
      `recon/command/command.c`.
- [ ] **Step 2:** Build and run `fdiff.py` for that function.
      Expected: zero differing instructions.
- [ ] **Step 3:** If it differs, adjust the C (declaration order, types, expression
      shape) and repeat. After 5 failed attempts, log it in `recon/MISMATCHES.md`
      and move to the next function.
- [ ] **Step 4:** Commit each function that converges.

### Task 14: Link and gate

- [ ] **Step 1:** Link `crunts1.o` + `command.o` with `link68`, convert with `relmod`.
- [ ] **Step 2:** Run `cmp.py` against the original.
      Expected: all five regions equal.
- [ ] **Step 3:** If the symbol table differs, adjust module order and symbol
      declarations; the linker's ordering follows source order.
- [ ] **Step 4:** Commit, and record the result in `COMPILER.md`.

### Task 15: Regression guard

**Files:** Create `recon/tools/check.sh`

- [ ] **Step 1:** Write a script that rebuilds everything and asserts byte-identity,
      exiting non-zero on any regression.
- [ ] **Step 2:** Run it. Expected: exit 0.
- [ ] **Step 3:** Commit.

---

## Out of scope

OMEGA.PRG itself, the `.TLB` overlays, the game data. Those follow once this loop is
proven. Before scaling up, write probes against OMEGA's byte patterns to pin down the
boolean typedef (see the Known Risk section of the spec).

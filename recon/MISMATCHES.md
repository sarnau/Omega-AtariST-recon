# COMMAND.PRG per-function accounting

**What this file is.** The mismatch log for `COMMAND.PRG`, the 1080-byte loader in
`Omega Game Code/AUTO/`. It was written mismatch by mismatch as each one was chased
down, so it reads forward in time: a section states a difference, and a later section
says what it turned out to be. `COMMAND.PRG` was the pilot for `OMEGA.PRG` -- ten
functions with a symbol table to name them -- and almost every compiler flag the main
reconstruction uses was first derived here. `OMEGA.md` continues the story on the real
target; `FINDINGS.md` carries the toolchain side.

**How current: every mismatch in this file is resolved.** Nothing below is open.
`make -C recon verify` reports all ten functions byte-identical in the linked file, with
text, data and relocations matching the original exactly:

	region    orig  built  differing
	header      28     28  3
	text       532    532  0
	data       104    104  0
	sym        378    252  270
	reloc       38     38  0
	TOTAL     1080    954  273  ->  74% reproduced

The only thing left is the symbol table, and it is not a mismatch in the sense the rest
of this file uses the word: it is **unreachable** with any binary on hand, for three
independent reasons set out in the last section. It is not loaded or executed, so the
program that runs is byte-for-byte the original's. The three differing header bytes are
the field that records the table's length.

The analysis below is kept because it is the derivation of the flags, not a to-do list.

## The starting point

*Historical. This was the first per-function measurement, and every row of it has since
been closed -- see "The code image is done" near the end, where all ten functions are
byte-identical. The sizes in the "rebuilt" column are our build at that moment, and
several of the "target" figures were later re-read: `_putchar` is 18 bytes with 2 of
module padding, and `_Load` has 32 bytes of locals, not 28.*

Built with the fully authentic pipeline: `cp68`, `c068`, `c168` and `as68` all running
under Hatari (`recon/tools/hatari_cc.py`), with only `optimize` native.

| function | target | rebuilt | status (at the time) |
|---|---:|---:|---|
| `__start`, `_trap`, `_trap13`, `_trap14` | 116 | 116 | byte-identical modulo relocation |
| `_puts` | 34 | 34 | **byte-identical** |
| `_putchar` | 20 | 18 | **byte-identical** (the 2-byte gap is module padding) |
| `_PTPut` | 52 | 52 | byte-identical modulo relocation |
| `_EndExt` | 14 | 14 | `link a6,#0` vs `#-4` only |
| `__main` | 14 | 10 | `link`, plus `jsr` shortened to `bsr.s` |
| `_doset` | 22 | 26 | `link` reserve (+4); instruction sequence matches |
| `_main` | 68 | 56 | cascade of the reserve |
| `__initar` | 2 | 8 | not reachable from C |
| `_Load` | 190 | 156 | reserve cascade + 28 unaccounted local bytes |

## `_putchar` was already correct

The target's `_putchar` region is 20 bytes but its last instruction ends at `0x212`; the
final two bytes are `00 00`, padding the module to an even boundary. The function itself is
18 bytes and matches exactly.

## The reserve rule, and what it costs

***Resolved, and this reading of the rule did not survive `OMEGA.PRG`.** It is fitted to
the eight frames in this file. `OMEGA.PRG` puts a long in the slot 39 times against a
word 30, and 14 of its 34 slot-bearing frames also have locals, so neither "word
arguments" nor "no locals" is the determinant. The slot is a property of the **module**:
`c068`/`c168 -s` says a module has none, and in `COMMAND.PRG` exactly `cmd2` carries one
while `cmd1` and `cmd3` do not -- which is the same split this section observes, read one
level up. See `OMEGA.md`, "The slot is a per-module property -- settled".*

The original reserves the outgoing-argument slot only for **word** arguments. Every
obtainable `c168` reserves 4 bytes unconditionally (verified across four builds, six source
shapes, and every `c168` and `optimize` flag).

So the functions that pass word arguments through the slot -- `_puts`, `_putchar`, `_PTPut`
-- come out byte-identical, and the ones whose arguments are longs pushed with `pea` do
not. In `_main` the whole difference is that cascade: the target pushes both arguments
(`pea` ... `addq #8,sp`) where the rebuild uses the slot and cleans up 4.

## `__initar` cannot come from C

***Resolved** -- it is `command/initar.s`, and giving it its own module is also what puts
it between `_main` and `_Load`. See "__initar and the bra, both fixed" below. The
conclusion here was right; the module split it said it would need was found.*

The target is a bare `rts` with no frame at all. No `c168` emits that -- an empty function
still gets `link`/`unlk` -- so `__initar` was hand-written assembly or came from a library
object, not from COMMAND.C. Reconstructing it as C is not possible; it needs its own
assembly stub, which in turn requires knowing the module split.

## Module boundaries are visible in the call encodings

`c168` emits `jsr` for all 16 calls, so every `bsr` is an assembler decision. The target
contains exactly two, both to `_PTPut` (from `_puts` and `_putchar`). Everything else stayed
`jsr` -- including `_main` -> `_puts`, `_main` -> `_EndExt`, `_main` -> `_Load`, and
`__main` -> `_main`.

as68 will not shorten a reference it cannot resolve within the module, so those callees were
**external** to the module holding `_main` and `__main`. That is why the rebuild's `__main`
is 4 bytes short: with everything in one file, as68 legitimately shortens
`jsr _main` to `bsr.s`.

Splitting the source to match would fix `__main`, but the exact split is not yet determined.
`_Load`'s recursive self-call is encoded `jsr` too, which a single-module reading does not
explain.

***Resolved.** The split is five modules -- `crunts1.s`, `cmd1.c`, `initar.s`, `cmd3.c`,
`cmd2.c`, linked in that order -- and `_Load`'s self-call is a `jsr` because `cmd3`
assembles with `-j`, not because of the split.*

## Source facts recovered

- `trap()` returns `long`. The target tests its result with `tst.l`; declaring it `int`
  produces `tst.w`.
- The stack-shuffling guard is a **signed** comparison: `(long)&endadr > endadr` gives the
  target's `bles`. Writing it as a pointer comparison yields unsigned `blss` instead.
- `_Load` has about 28 bytes of locals that are never referenced anywhere in its body. Any
  28 bytes would reproduce the frame, so the actual declarations are unrecoverable from the
  binary and have deliberately not been invented here.
- Hex constants are fine in the source; the earlier `$4200000` was a defect in the natively
  built `c168`, not in the 1984 front end.

# The module split

## What the call encodings prove

`c168` emits `jsr` for every call, so each `bsr` is chosen downstream. as68 shortens any
reference it can resolve inside the module -- confirmed by experiment, and it does so for
`.globl` symbols too, so globality is not the discriminator. Making `PTPut` `static` does
remove its `.globl`, but as68 still shortened 10 of 16 calls, so that is not it either.

The target contains exactly two `bsr`, both to `_PTPut` from `_puts` and `_putchar`. The
other fifteen are `jsr`.

## Two modules, in the target's own address order

Splitting at that boundary reproduces the target's function order exactly:

| module | functions | target range |
|---|---|---|
| `cmd1.c` | `EndExt`, `_main`, `doset`, `main`, `_initar`, `Load` | 0x74-0x1aa |
| `cmd2.c` | `PTPut`, `puts`, `putchar` | 0x1aa-0x214 |

With `cmd1` assembled `-n` and `cmd2` without, the **combined text is exactly 416 bytes --
the target's C-module size** -- and `__main` reaches its correct 14 bytes, differing only in
the `link` displacement.

## But no single as68 setting reproduces the original

***Resolved**, by splitting `-n` into the separate behaviours it bundles -- see "The -n
conflict, fixed in as68" below. `as68 -j` keeps a `jsr` from becoming a `bsr` while
still letting conditional branches shorten, which is the combination this section says
no flag reproduces. `cmd1` and `cmd3` build with `-j -q -k` today, not `-n`. The reading
that the two `bsr` came from the compiler rather than the assembler was wrong: they come
from `as68` shortening a reference inside its own module, which is what `cmd2` (no `-j`)
does.*

The constraints are mutually exclusive:

- `_Load`'s conditional branches are **short** in the target (`bges`, `bles`, `bnes`,
  `bras`), so its module was assembled **without** `-n`.
- `_Load`'s recursive self-call is **`jsr`**, which this as68 only leaves unshortened
  **with** `-n`.
- `_EndExt` has no `bra` at all in the target. `c168` emits a redundant `bra L1` before
  `L1:`, `optimize` does not remove it (its "redundant bra's removed" counter stays 0), and
  only as68's branch optimisation eliminates it -- so `_EndExt`'s module also ran without
  `-n`.

So the original assembler **shortened conditional branches but did not convert `jsr` into
`bsr`**, which no flag on the available as68 reproduces. The two `bsr` to `_PTPut` therefore
came from the *compiler*, not the assembler -- consistent with `PTPut` being `static` in a
`c168` revision that emits `bsr` for a known-local function. The revision available to us
emits `jsr` unconditionally.

That is the same class of difference as the argument-slot reserve: this Alcyon revision is
uniformly less precise than the one Origin used.

## Practical consequence

***Superseded.** The choice stopped being a trade once `-n` was split -- `cmd1` and
`cmd3` take `-j -q -k`, which buys the `jsr` encodings without widening any branch, and
the last line's guess was right: for OMEGA the flags are set per module, in the
`Makefile`.*

Either setting costs a little:

| | `_EndExt` | `__main` | `_main` | `_Load` | total |
|---|---:|---:|---:|---:|---:|
| target | 14 | 14 | 68 | 190 | 416 |
| `cmd1` without `-n` | 14 | 10 | 58 | 166 | 386 |
| `cmd1` with `-n` | 18 | 14 | 66 | 180 | **416** |

The tree keeps the `-n` build, since it matches the target's total exactly and gets three of
the four function sizes closer. For OMEGA the branch-width behaviour matters far more than
the call encoding, so that choice should be revisited per module.

# Using the developer kit's headers

The kit's `OSBIND.H` reaches the OS through `gemdos()`, `bios()` and `xbios()`, declared
`extern long`. COMMAND.PRG calls `_trap`, `_trap13` and `_trap14` instead -- the same three
wrappers under different names, matching `crunts1.s` -- so Origin used a renamed variant of
that header. `recon/command/osbind.h` reconstructs it with just the bindings COMMAND.PRG
uses.

The sources now read as period code: `Cconout('\r')`, `Mshrink(0, _PSPVal, ...)`,
`Pexec(0, filename, " ", ...)`, `Pterm(0)`, `Supexec(doset)`.

Rebuilding through the macros produced **byte-for-byte identical objects**, which is a
useful independent check: the macro expansions match the calls that had been decoded by hand
from the disassembly.

Two things the header settles that had been inferred from the binary alone:

- **The `long` return type.** The kit declares these `extern long`, matching the `tst.l`
  seen in `_Load`. Declaring them `int` produces `tst.w`.
- **`Mshrink`'s leading zero.** The kit's own comment on that macro is
  "NOTE:Null parameter added", explaining the `clr.w -(sp)` in the target that sits between
  the address and the function number.

`Supexec` is not in this revision of the header (it is XBIOS 38, added later), so it is
defined alongside the rest.

There is no basepage structure anywhere in the kit's headers, so the environment pointer
stays as `((long *)_PSPVal)[11]` -- offset 44 -- which is what the original source would
have had to write too.

## BASEPAGE.H

Alcyon does ship one, with its CP/M-68K clib: `struct b_page` -- ltpa, htpa, lcode,
codelen, ldata, datalen, lbss, bsslen, freelen, a 20-byte reserved area, two FCBs, and
`buff[128]` for the command tail. That is exactly the layout `crunts1.s` walks: `$18` is
`lbss`, `$1c` is `bsslen`, `$80` is `buff`.

It does not cover what COMMAND.PRG needs, though. TOS repurposes the reserved area, and the
environment pointer at offset 44 falls inside it. `recon/command/basepage.h` therefore
follows the CP/M structure with the Atari tail filled in, so `_Load` reads

	Pexec(0, filename, " ", ((struct b_page *)_PSPVal)->p_env)

instead of indexing a `long *` by 11. Rebuilt byte-for-byte identical.

No basepage header ships with the ST kit itself -- `apstart.s` and `gemstart.s` just use raw
offsets with comments.

## A trap when writing headers for this compiler

The 1984 preprocessor takes `*/` literally wherever it appears. A comment containing
`char*/long` ends there, and everything after it is parsed as code -- which surfaced as a
cascade of unrelated errors ("old fashion initialization", "string cannot cross line" on an
apostrophe, "undefined label" for ordinary comment words) pointing at lines that looked
fine. Worth remembering for OMEGA, where the reconstruction will carry a lot of prose.

## PORTAB.H types

Applied only where the binary actually pins the width down:

| declaration | PORTAB type | evidence in the target |
|---|---|---|
| `PTPut`/`putchar` parameter `ch` | `BYTE` | `moveb %fp@(9),%d0`, `cmpib #10,%fp@(9)` |
| `puts` parameter `sp` | `BYTE *` | `moveb %a0@,%d0`, `tstb %a0@` |
| `Load` parameter `endadr` | `LONG` | `cmpl %fp@(8),%d0`, `movel %fp@(8),%sp@-` |
| `EndExt` return | `LONG` | `movel 0x21c,%d0` |
| `trap`/`trap14` return | `LONG` | `tstl %d0` after the call in `_Load` |
| `Load` return | `WORD` | `movew #0,%d0` on both error paths |
| `doset`, `main`, `_main`, `_initar` | `VOID` | reach `unlk` without setting `d0` |
| `_PSPVal`, `_endgbl` | `EXTERN LONG` | `movel 0x218,...` |

`Load`'s `filename` is the one weaker case: it is only passed through to `Pexec`, never
dereferenced, so all the binary shows is a 4-byte pointer. `BYTE *` is the natural spelling
for a filename and is used, but that is convention rather than evidence.

`basepage.h` now uses `BYTE`/`LONG` as the CP/M original does.

The rebuild is byte-for-byte identical, as it must be: `BYTE` is `char`, `WORD` is `int`,
`LONG` is `long` and `VOID` expands to nothing, so none of this can shift code generation.
That is what makes it safe cleanup rather than guesswork -- the types document what the
binary already proves, without asserting anything new.

`PORTAB.H` is copied from the kit into the build directory rather than vendored into this
repository.

**Not** applied: `PTPut` is left non-`MLOCAL`. The two `bsr` in the target are best explained
by a compiler that emits `bsr` for a known-local function, which would make `PTPut` static -
but that was tested and not confirmed, so marking it `MLOCAL` would encode an unverified
hypothesis in the source.

# Whole-file status

*The first whole-file measurement, at 35%. It is restated several times below as the
percentage moves, and the last of those, "The code image is done", is the one that
holds; the header of this file carries today's figures.*

`make` now links the modules and compares the result with the original, which is the
actual goal and should have been measured much earlier -- the per-function table above
describes code shape, not the file.

    region    orig  built  differing
    header      28     28    3
    text       532    532  348
    data       104    104   49
    sym        378    210  285
    reloc       38     38    8
    TOTAL     1080    912  693   ->  35% reproduced

## The symbol table: partly recovered

`link68` was stripping it. The linker takes `[SYMBOLS]`, which brings back all 15 global
symbols -- 210 of the 378 bytes -- and the count matches the original's exactly.

*The count no longer matches, deliberately. `crunts1.s` is shared with `OMEGA.PRG`, whose
C code calls the three trap wrappers by the developer kit's names, so each wrapper now
carries both: `_trap`/`_gemdos`, `_trap13`/`_bios`, `_trap14`/`_xbios`. That is three
`.globl` entries the original's table does not have, and the built table is 18 symbols
and 252 bytes. The code is unaffected -- the extra names are aliases at the same
addresses -- and the file reads as 74% reproduced rather than 72% because 252 of 378
bytes are present where 210 were.*

`[SYMBOLS,LOCALS]` does not finish the job: it emits 476 bytes against the original's 378,
because this `c068` revision produces 19 `~` locals where the original has 12. Same root
cause as everything else.

Two further differences remain in the entries that are present:

- **Values are shifted.** `_Load` sits at `0xf8` instead of `0xec`, `__main` at `0x86`
  instead of `0x82`, and so on -- the cascade from `_EndExt` being 4 bytes too long.
- **A type bit differs.** The original sets `0x0001` on `__start`, `_trap`, `_trap13`,
  `_trap14`, `__PSPVal`, `__endgbl`, `_PTPut` and `_putchar`, and leaves it clear on
  `_EndExt`, `__main`, `_doset`, `_main`, `__initar`, `_Load` and `_puts`. Ours are all
  clear. This is the `0xa200` versus `0xa201` distinction noticed when the symbol table
  was first dumped; it is now pinned to a specific set of symbols but its meaning is still
  unknown, and it does not follow module boundaries -- `_puts` is clear while `_PTPut` and
  `_putchar`, in the same module, are set.

## The data padding: not fixable from source

***Refuted by the next section.** The title is right that it cannot be fixed in the C;
it is wrong that it cannot be fixed at all. It belongs in `c068`, one line in
`outtstr()`, and the data segment has been byte-identical since.*

The original pads `"Can't free memory\n"` (19 bytes, so it ends odd) to an even boundary
before `" "`. Every literal in the original lands on an even address, and the segment adds
up as 12 + 10 + 19 + **1** + 2 + 16 + 32 = 92. Ours is 12 + 10 + 19 + 2 + 16 + 32 = 91 with
a single pad byte at the end, so the totals agree but everything after the third string is
off by one, costing 49 bytes.

This cannot be fixed in the C. `c168` emits the literals as consecutive `.dc.b` directives
with no `.even` between them, and the emulated and native builds produce byte-identical
data, so the alignment is not something the source or the assembler flags control. It is
another difference in the revision Origin used.

## The data padding, fixed in c068

The alignment turned out to be reachable after all, but not where I expected. `c168` never
emits the literals -- they arrive already formed in the `.1` intermediate, tagged with `(`
for pass-through -- so the change belongs in `c068`.

`parser/icode.c`, function `outtstr()`, which its own comment describes as handling strings
that cannot go straight to data space, "such as in the middle of expressions". It writes an
`L%d:` label and calls `outstr()` for the bytes, with no alignment. One line, using the
`OUTEVEN()` macro `parser.h` already defines:

	SAVESTATE(savep, sfil, sbol);
	OUTEVEN();                    /* literals start on an even address */
	oprintf("\tL%d:", lab);

The asymmetry that pointed here: `outstr()` has a second caller in `init.c`, the
array-initializer path, and that one *already* aligns, via `OUTEVEN()` at lines 39 and 471
and `OUTPAD()` at 600. This compiler aligned initialized data and not literals; the original
evidently aligned both.

**Result: the data segment is now byte-identical, 104 of 104 bytes.** The file went from 35%
to 40% reproduced, 693 differing bytes down to 644.

Two things worth recording. The linked file's `text` count did not move (348 either way),
though `cmd1.o`'s text *did* change -- an object holds data offsets inline before
relocation, and `" "` moved from +0x29 to +0x2a. And this is the first change made to the
compiler rather than to the reconstructed source, so it rests on inference: the evidence is
that every literal in the original lands on an even address and that this same source
already aligns initializers, but the binary does not prove what Origin's `c068` did.

`make compare` records the consequence. The native chain now deliberately differs from the
shipped `C068.PRG` in `cmd1.o`'s text, data and symbols, and those sections are listed as
expected so the check stays meaningful for everything else.

## The frame reserve, changed in both passes

`c068` decides the frame size and `c168` decides whether to use the `(sp)` slot, so matching
the original needed a coordinated change.

- `parser/icode.c`, `outbexit()`: `nlocs += 4` now happens only when a call in the function
  actually needs the slot, tracked by a new `usesslot` flag set in `tree.c` and reset per
  function in `decl.c`.
- `cgen/codegen.c`, `dofarg()`: the slot now holds only a **word-sized** deepest argument;
  anything else is pushed, as the original does.

The mechanism, for the record: when a function has register variables the prologue's `movem`
saves one register more than the epilogue restores, and the epilogue drops it with
`tst.l (sp)+`. That extra 4 bytes *is* the argument slot -- which explains the odd
save/restore mask asymmetry seen in OMEGA's library routines. With no register variables
there is no `movem`, so the slot has to come out of the frame instead.

**Result: `_main` is now the correct 68 bytes**, its `link a6,#0` matches the original, and
all three argument-cleanup sizes (`addq #4`, `#6`, `#8`) match. `_Load` moved from 180 to
188 against a target of 190.

### But the file percentage went down, 40% to 37%

The size errors that remain no longer cancel. Previously the C modules totalled exactly 416
bytes by luck -- `_main` was 2 short and `_Load` 10 short, offsetting `__initar` being 6
long and two functions 4 long. Now that `_main` and `_Load` are nearly right, the total is
426, so everything downstream is displaced and more bytes differ.

Per function the reconstruction is closer: six functions now have the correct size against
five before. By whole-file bytes it is worse. Both statements are true, and the aggregate
metric was flattering an accident.

### Two corrections this turned up

- **The reserve never affected `_EndExt` or `_doset`'s size.** A `link` is four bytes
  whatever its displacement. Their `+4` is the unshortened `bra`, a consequence of
  assembling that module with `-n`, and is unrelated to the frame.
- **`pea` does not come from the optimizer.** It reports zero immediate-to-`pea`
  conversions, and the generated assembly contains none. The original's `pea 0x220` was
  emitted by `c168` directly for an address constant, where ours emits
  `move.l #label,-(sp)`. That is a third `c168` difference, and closing it would likely make
  `_main` exact.

## pea for immediate pushes

`c168` cannot emit `pea` at all -- the string does not occur anywhere in its sources. Only
the optimizer has it, in `mv2pea1`/`mv2pea2`, and those produce `pea x(an)` from an address
register, never `pea <absolute>`. So the original's `pea 0x220` came from a capability ours
simply lacks.

Rather than add skeleton templates to `c168`'s table-driven generator, the transformation
went where `pea` already lives: a new `mvi2pea()` pass in `optimize.c`, modelled on
`samebra()`, rewriting

	move.l #x,-(sp)   ->   pea x

Both are six bytes, so this changes no sizes; `pea` is simply what the original emitted.
Checked first that the target never keeps an unfolded immediate push -- its only `move.l #`
is `_doset` storing to a frame slot, not a push.

**`_main` is now structurally identical to the original**: every instruction matches, and
the `pea` operands differ only because they are unrelocated in the object. Its differing
byte count fell from 22 to 16.

### A fourth c168 difference

One transposition remains in `_main`:

	original:  add.l #256,d0   then   move.l d0,-(sp)
	ours:      move.l d0,-(sp) then   addi.l #256,(sp)

The original computes into the register before pushing; ours pushes and then adjusts the
stack slot. Same effect, different instruction selection. This is the fourth measured
difference in this `c168` revision, after the argument slot, the literal alignment and the
absent `pea`.

The whole-file figure is unchanged at 37%, since none of this alters sizes.

## __initar and the bra, both fixed

**`__initar`** is now byte-identical. It could never come from C -- `c168` always emits a
frame, so an empty function is `link`/`unlk`/`rts`, eight bytes against the original's two.
It is hand-written assembly in `command/initar.s`, and giving it its own module is also what
places it between `_main` and `_Load`, which is where the original has it. That forced the
split of the old `cmd1.c` into `cmd1.c` (glue and entry point) and `cmd3.c` (the loader),
linked as `crunts1, cmd1, initar, cmd3, cmd2`.

**The `bra`** was two separate faults, not one.

- `_EndExt` really was a redundant `bra Lx` immediately followed by `Lx:`. Assembling
  without `-n` elides it, but `-n` is needed for the `jsr` encodings, so the removal went
  into the optimizer as a new `nextbra()` pass. `_EndExt` is now the right size, differing
  only in its relocated address.
- `_doset` was **not** a `bra` at all, despite my having said so. It was `move.l #$0,(R8)`,
  six bytes, where the original has `clr.l (a0)`, two. A second new pass, `mvi2clr()`,
  converts `move.x #0,<memory>` into `clr.x`. It deliberately leaves data-register
  destinations alone, because the original keeps `move.w #0,d0` in `_Load` while using
  `clr.w -(sp)` for a pushed zero. **`_doset` is now byte-identical.**

Four functions are now byte-identical: `_doset`, `__initar`, `_puts`, `_putchar`. The file
went from 37% to **49%**, and text from 384 differing bytes to 244.

### What still holds `_Load` back

Its remaining differences are all visible now:

- `link #-32` against our `#-4`: the 32 bytes of locals still not reconstructed. A source
  gap, not a compiler one.
- `lea 8(a6),a0` + `move.l a0,d0` against our `move.l a6,d0` + `addq.l #8,d0` -- different
  instruction selection for the same address, and two bytes shorter, which is the whole of
  the size difference.
- `bles`/`bges`/`bras` against our `blew`/`bgew`/`braw`. This is `-n`, which we need to stop
  as68 turning `jsr` into `bsr`, and which also forces every conditional branch to word
  size. Fixing it properly means changing as68 to separate the two behaviours, and then
  making `c168` emit `bsr` for calls to static functions so that `_puts` and `_putchar` keep
  the two short calls the original has.
- `move.w #0,d0` against our `clr.w %d0`: `c168` emits `clr` where the original emitted a
  move. A fifth difference in this revision, and not caused by the new passes -- they skip
  register destinations precisely so as not to introduce it.

## The -n conflict, fixed in as68

`-n` did two jobs at once. In `dir.c` it suppresses `pass1a()`, the pass that resolves short
branches, and that single pass both shortens a word-displacement `Bcc` and rewrites `jsr`
into `bsr`. We needed the second suppressed and the first left alone.

`pass1a.c` gates both on one condition, roughly
`(format == 6 && p1inlen == 4) || opcpt == jsrptr`. Adding a `-j` flag and guarding only the
`jsr` half separates them:

	(format == 6 && p1inlen == 4) || (!nojsropt && opcpt == jsrptr)

`cmd1.c` and `cmd3.c` now assemble with `-j` instead of `-n`. `crunts1.s` keeps `-n`, since
its `beq` at `0x14` is word-sized in the original and would otherwise be shortened. `cmd2.c`
still takes no flag, so its two calls to `PTPut` stay `bsr.s`.

**`_Load`'s conditional branches now match the original**: two `bges`, one `bles`, `bras`
for the rest.

### And the file went 49% back to 45%

The long branches had been padding `_Load` by 10 bytes and hiding the fact that its body is
12 bytes short. With them shortened it is 178 against 190, and everything after it is
displaced.

What is actually missing is source, not assembly:

- **The infinite loop.** The original is `nop`, `move.b #-1,d0`, `bne.s` -- eight bytes that
  materialise a byte-sized all-ones TRUE and branch on it. Ours is a two-byte `bra.s` to
  itself, from `for (;;)`. That accounts for six of the twelve. The `#-1` byte is the same
  all-ones boolean representation noticed at the very start of this work.
- **Taking the address of a parameter.** The original uses `lea 8(a6),a0` then
  `move.l a0,d0`; ours uses `move.l a6,d0` then `addq.l #8,d0`, two bytes shorter.
- `lea 12(sp),sp` against our `adda.w #12,sp`, and `move.w #0,d0` against our `clr.w d0` --
  same sizes, different selection.

`_Load` also still wants 32 bytes of locals, which changes its `link` displacement but not
its size.

## The endless loop, and two more as68 substitutions

The loop is a **do/while on a byte-typed all-ones constant**, not `for (;;)`. Written as
`for (;;)`, or as `do ; while (-1)`, or `while (1)`, this `c168` folds the condition away
and emits a two-byte `bra` to itself. Written as `do ; while ((BYTE)-1)` it materialises the
constant and tests it every iteration, which is the shape the original has:

	original:  nop / move.b #-1,d0 / bne.s
	ours:      moveq #-1,d0 / ext.w d0 / tst.b d0 / bne.s

Eight bytes either way. The `#-1` in a byte is the same all-ones boolean representation
noticed at the very beginning of this work.

Two further as68 substitutions had to be separated from branch shortening, the same way `-j`
separated the `jsr` rewrite:

- **`-q`** stops `move #n` becoming `moveq`. `_Load` returns zero twice, and the original
  emits `move.w #0,d0` where as68 was folding it to a two-byte `moveq`. Its existing gate
  already exempts explicit sizes, so suppressing it needed one condition.

**`_Load` is now the correct size, 190 bytes**, and the file reached **55%** -- text
differing bytes fell from 294 to 185, and relocations from 4 to 2.

What is left in `_Load` is instruction selection only, at equal size:

- `lea 8(a6),a0` + `move.l a0,d0` against our `move.l a6,d0` + `addq.l #8,d0`
- `lea 12(sp),sp` and `lea 16(sp),sp` against our `adda.w`
- the loop sequence above
- `link #-32` against `#-4`, the 32 bytes of locals still not reconstructed, which changes
  the displacement but not the size

## lea: stack cleanup fixed, address-of-parameter not

Two separate `lea` differences, with very different costs.

**Stack cleanup, fixed.** `popstack()` in `cgen/util.c` emitted `addq.l` up to 8 bytes and
`adda.l` beyond, which as68 then narrowed to `adda.w`. The original agrees on `addq` for
8 and under -- `_main` has `addq #4`, `#6`, `#8` -- but uses `lea` past that. One line:

	else if (nb > 0)
		oprintf("lea %d(sp),sp\n", nb);

`_Load`'s two cleanups, of 12 and 16 bytes, now match the original exactly.

**Address of a parameter, not fixed.** The original forms `&endadr` as
`lea 8(a6),a0` then `move.l a0,d0`; ours is `move.l a6,d0` then `addq.l #8,d0`, two bytes
shorter. That sequence does not come from `codegen.c` -- its `ADDR` case only handles a
special condition -- but from the table-driven skeletons in `cskels.c`, 2100 lines of
encoded templates. Those tables already emit `lea` in several places, so the capability
exists, unlike `pea`; what is needed is selecting it for `ADDR` of a frame object with a
register cookie.

An optimizer peephole is not a safe substitute here. The original's sequence uses `a0` as a
scratch, and a text pass cannot know whether `a0` is live.

### Why the byte count did not move

`_Load` still reports 147 differing bytes despite being the right size and gaining two
correct instructions. Almost all of those bytes are *correct code at the wrong offset*: the
address-of-parameter sequence is two bytes short, so everything from there to the loop is
displaced by two, and a compensating two bytes later brings the total back to 190.

That single two-byte difference is worth most of `_Load`. Closing it would collapse its 147
differing bytes to roughly the relocation count, which is around 140 of the file's remaining
483.

## The bisect: five of the seven changes are free, two are not

The corpus (112 objects, from `LIBF` and `GEMLIB`, compiled from the kit's own `libsrc`
and compared against the shipped archive members) scores an unmodified toolchain at
**62 byte-identical**. All seven changes applied together score **10**. Applying each
change alone to a pristine tree gives:

	change                                    corpus  cost
	literal alignment (c068)                      62     0
	argument-slot reserve (c068 + c168)           31   -31
	mvi2pea (optimize)                            61    -1
	mvi2clr + nextbra (optimize)             see note     0
	as68 -j flag  [control]                       62     0
	as68 -q + clr2mvi (optimize)             see note   -34
	popstack lea (c168)                           62     0

The two `see note` rows conflict with `mvi2pea` in `optimize.c` and will not apply to a
pristine tree, so they were measured cumulatively on top of it: `mvi2pea` 61,
`+ mvi2clr/nextbra` 62, `+ as68 -j` 62, `+ as68 -q + clr2mvi` 28.

`as68 -j` is a control. It only adds a flag the corpus never passes, so it must score 62
unchanged; it does, which is the evidence that the harness measures what it claims to.

### Reading the two failures

**`clr2mvi` (-34).** It rewrites `clr` back into `move #0`, the exact inverse of `mvi2clr`
in the change before it. Two peepholes pulling in opposite directions is not a compiler
feature, it is a pair of local patches each fitted to one function of `COMMAND.PRG`. The
corpus says the kit's own code overwhelmingly prefers `clr`, and pristine Alcyon already
gets it right. Note the damage is entirely `clr2mvi`: the corpus passes no `-q`, so the
as68 half of that commit contributes nothing to the -34.

**Argument-slot reserve (-31).** Less clear-cut. Reverting it does not merely shuffle
bytes in `COMMAND.PRG`, it shortens `_main` by 2 and `_Load` by 12 -- so the original's
frames really are larger than pristine Alcyon emits, and something genuine is being
modelled. But `nlocs += 4` is the wrong model: it costs half the corpus, which means the
kit's own compiler did not do this. Whatever produced the original's larger frames is
conditional in a way this rule is not.

### The subset that keeps the baseline

Everything except those two -- literal alignment, `mvi2pea`, `mvi2clr`/`nextbra`, the
as68 `-j` and `-q` flags, and `popstack lea`, with only the `clr2mvi` hunk of that commit
dropped -- scores **62 of 112**, exactly the pristine baseline. Five changes are free.

The cost of that subset on `COMMAND.PRG` is real and should not be hidden: 55% reproduced
and 4 byte-identical functions falls to 41% and 3. `_doset`, `_EndExt` and `__main`
regress by a byte or two apiece; `_main` and `_Load` come out 2 and 12 bytes short but
with zero differing bytes in the overlap, which suggests their reconstructed source is
closer than the earlier byte counts implied.

So the honest position is that 14 points of `COMMAND.PRG` were bought by breaking the
compiler on 52 independent objects. That trade is not worth taking, and the two changes
should not be kept in their current form.

## Two compiler revisions, not one wrong compiler

Reverting `clr2mvi` and re-deriving the frame rule from the corpus produced the
same answer twice, and it is not the answer the bisect implied.

### The frame rule is already right

`frames.py` lines up every `link a6,#d` our chain emits against the shipped one:
165 sites in 105 objects. Pristine agrees at **159 of 165**. The six that differ
are not frame-rule errors at all:

- `atof.o` (-34, +38) -- the same frame set `{-8, -42}` emitted in the other
  order. Function ordering, not size.
- `calloc.o` -- the original allocates a register variable for the multiply
  temporary where we allocate none, so `nds` is 1 and the `+4` correctly does
  not apply. Its prologue saves `%d6-%d7` and its epilogue restores only `%d7`;
  `d6` *is* the slot.
- `fabs.o`, `wrtchr.o`, `doscan.o` -- 4, 4 and 2 bytes of *locals*, not slot.

So `if (!nds && !nas) nlocs += 4;` is faithful, and the rule needs no
rederivation. Applying my conditional version to it cost 35 correct sites.

### But COMMAND.PRG cannot have been built by that rule

Not one function in `COMMAND.PRG` saves a register, so `nds == nas == 0`
throughout, and every frame would have to be at least `-4`. Three are
`link #0`. The rule cannot produce that binary.

`COMMAND.PRG` is internally consistent the other way, 8 functions out of 8:
`link #-4` exactly when the function writes into `(sp)` -- `_PTPut`, `_puts`,
`_putchar` -- and `link #0` when it does not, including `_main`, which makes
four calls and pushes every argument with `pea`. `_doset`'s `-4` is a real local
at `fp@(-4)`, not a slot. `_Load`'s `-32` is 32 bytes of locals.

The kit's library is equally consistent: `ctype.o` and `nodisk.o`'s first
function are empty leaves -- `link #-4; unlk; rts`, no call, no slot -- and
still reserve the 4.

Two self-consistent behaviours, no counterexample on either side. That is what
two compiler revisions look like, and it means the corpus cannot arbitrate this
change: it was built by the other one.

### The same shape, again, for register zeroing

`clr2mvi` is not overfitting either, for the same reason. The shipped library
has **194 `clr.[bwl] Dn` sites in 77 objects and zero `move.w #0,Dn`**.
`COMMAND.PRG` has the reverse -- two `move.w #0,%d0`, no register `clr` -- while
still using `clr` on the stack, which both revisions agree on (`clrw %sp@-`).
The COMMAND.PRG sample is only two sites, but nothing contradicts it.

This does not rehabilitate the bisect's verdict on `clr2mvi` as written. It ran
unconditionally, so it broke 34 corpus objects; the fault was making it
unconditional, not the transformation.

### Flags, not forks

All three revision differences are now flags, defaulting to the kit's behaviour,
joining `-j` and `-q` which were already this:

	c068 -s     reserve the (sp) slot only where a call uses it
	c168 -s     only a word-sized deepest argument goes in the slot
	optimize -r zero a data register with move #0 rather than clr

The corpus and `frames.py` pass none of them and score the kit's revision;
the `Makefile` passes all five and scores Origin's. Both now hold at once:

	corpus     62 byte-identical of 112, frames 159/165   (unchanged baseline)
	COMMAND.PRG   55% reproduced, 4 byte-identical functions

### make compare was broken and is fixed

It had been failing since `-j` was introduced: the emulated side runs the kit's
own `AS68.PRG`, which rejects `-j` and `-q`, so `cmd1.o` never built. The five
revision flags are now collected in one place so `compare` can clear them all
and run both sides as the kit's revision, which is what it is for.

With that, text and data are **identical in every module**. Only the symbol
tables differ, and `cmd1`'s two relocation words follow from that -- both are
type-4 external references whose symbol index shifts by one.

## lea for the address of a frame object: not cskels.c, and not a defect

The premise needed two corrections before anything could be fixed.

**It is not in `cskels.c`.** `ADDR` is opcode 60 and `icode.h` says outright that
only 1-59 are "entries in code gen optab"; the table has 59 rows. The address of
a frame object never reaches a skeleton, because `canon.c` rewrites it first:

	case ADDR:
		if (ltp->t_op == SYMBOL && ltp->t_sc == REGOFF)
		{
			tp->t_op = ADD;			/* &frameobj -> reg + offset */

So `&endadr` becomes `ADD(a6, 8)` and generates `move.l R14,R0` plus an add.

**It is not a defect.** `leascan.py` counts both forms across the corpus:
19 `lea d(a6),An` and 4 `move.l a6,Dn` in the shipped library, the same in ours,
and **not one object where the counts differ**. We already emit `lea` when the
destination is an address register -- `getw.o` is byte-identical and contains
`lea %fp@(-2),%a4` for `p = (char *) &w`. And the shipped `prtint.o` contains
our exact `_Load` form for the data-register case:

	32: movel %fp,%d0
	34: addl #-16,%d0
	3a: cmpal %d0,%a5

So the kit's compiler agrees with ours: `lea` into an address register, move plus
add into a data register. `COMMAND.PRG` uses `lea 8(a6),a0` then `move.l a0,d0`
even for a data register -- a fourth revision difference, handled the same way as
the other three.

	c168 -p     form &frameobj in a scratch address register

Under `-p`, `canon.c` leaves the `ADDR` node alone and a new case in
`codegen.c` emits the `lea` into `AREG(reg)`, then `outmovr` moves it to the
destination -- which is a no-op when the caller already wanted an address
register, so the `getw.o` path is unchanged.

	corpus        62 byte-identical of 112, frames 159/165   (unchanged)
	COMMAND.PRG   60% reproduced, text 532/532 -- the exact original size

Text differing bytes fell from 185 to 131, relocations from 2 to 1, and the
header from 4 to 3.

### What is left in _Load: two real errors that cancel

`_Load` now matches the original instruction for instruction except the loop.
Its remaining `+2` and the file's missing 2 bytes of padding are independent:

- The `do ; while ((BYTE)-1)` loop. The original writes it in 8 bytes,
  `nop` / `move.b #-1,d0` / `bne` -- the `move.b` sets the flags itself. We
  write it in 10, `move #-1,R0` / `ext.w R0` / `tst.b R0` / `bne`. Where the
  original's `nop` comes from is not yet known.
- The original's text ends `4e5e 4e75 0000`: two bytes of padding taking 530 to
  532, a multiple of 4. Ours ends at `4e75` with none.

So the 532/532 above is reached the wrong way -- 416 bytes of C module code and
no padding, rather than 414 and 2. `verify.py`'s baseline says so explicitly.
Fixing either one alone will make the total wrong until both are fixed.

`_Load`'s link displacement is still `#-4` against the original's `#-32`; a link
is four bytes whatever its displacement, so this costs no size, only the 32 bytes
of locals that have not been reconstructed.

## The loop: source form and condition fixed, one nop unexplained

The loop was wrong in three ways. Two are fixed; the third is a two-byte `nop`
that no configuration of this toolchain will produce.

### It is a while loop, not a do/while

The original's back-edge settles it:

	190: nop
	192: moveb #-1,%d0
	196: bnes 0x192          <- targets 192, the condition, not 190

`bne` lands on the condition, and something occupies the two bytes before it.
That is c168's `while` layout -- `bra L_test` / `L_body:` / `L_test:` / `bne
L_body`, with body and test coinciding because the body is empty. A `do/while`
emits `L_top:` with no entry branch at all, so nothing would sit at `0x190`.
`command/cmd3.c` now reads `while ((BYTE)-1) ;`.

### The condition is a byte constant: c168 -p becomes -s -p -b

`(BYTE)-1` reaches c168 as `TOCHAR(CINT -1)` -- c068 does not fold a cast onto a
constant -- and c168 expanded it at run time in eight bytes:

	move #-1,R0 / ext.w R0 / tst.b R0

against the original's four, `move.b #-1,d0`, whose own flags feed the `bne`.
The new `-b` flag generates a constant `TOCHAR` directly and skips the `tst`
under `FORCC`. The condition is now byte-exact.

Folding this in c068 instead does not work: the constant then becomes an
ordinary `CINT`, `condbr()` folds it, and the whole test collapses to `bra`.
The node has to stay a `TOCHAR` to survive that far, so the fix belongs in c168.

The corpus is untouched -- it passes none of these flags -- and it has no
opinion here anyway: **zero** `move.b #imm,Dn` in the shipped library, and 62
`ext.w Dn` against our 59, so our unflagged behaviour is the kit's.

### The nop is not reachable from here

Every `_Load` instruction now matches the original. What is left is one `nop`,
and the obvious explanation is wrong:

- as68 does turn a branch to the next instruction into a `nop` (`pass2.c`), but
  only if it ever reaches pass 2. `pass1a.c`'s reduction pass gets there first:
  `if (ival.l == 2) /* branch to next instr - delete */`.
- **Verified against the kit's own AS68.PRG**, not just the reconstructed
  source: assembling `bra L1 / L1:` gives 20 bytes with no `nop`, and the same
  for `bra L11 / L10:L11:`, the exact two-label form c168 emits here.
- `-n` does not help: it sets `didorg`, suppressing the whole reduction pass, so
  every branch stays word-sized -- and pass 2 then writes *two* nops for a
  4-byte branch. The original has short branches (`bles`, `bges`, `bras`) and a
  single nop.
- The shipped library contains **zero** `nop`s in 112 objects. `COMMAND.PRG`
  contains exactly one.

A single nop needs a *short* branch to the next instruction, which this as68
never emits: it either shortens a branch or deletes it, and deletion wins for
displacement 2. Producing one requires an as68 whose reduction pass lacks that
special case -- another revision difference, but on a sample of one site, and
unverifiable with the binaries available. It is not implemented.

An earlier `nextbra()` pass of mine is removed. It duplicated what as68 already
does, and it did it worse: made to emit a `nop` it fired on `_EndExt`, which the
original has *without* one, and missed `_Load`, which has one.

### The text padding needs the nop first

The original's text ends `4e5e 4e75 0000`: 530 bytes of code padded to 532, a
longword. Both surviving Origin binaries have 4-aligned text, and `link68`
already rounds the data and bss bases the same way, to 2:

	opt->ovdtbase = Dflag ? datastart : (textbase + 1) & ~1;

Rounding that to 4 is not enough on its own. `textbase` is re-accumulated during
pass 2, so `finalwr()`'s `textsize + textstart != textbase` check fires -- the
pad has to be emitted into the text image, not just into the arithmetic.

It is also unobservable today. Without `_Load`'s nop our text is 528, which is
already a multiple of 4, so padding changes nothing. The two are one problem:
the nop takes the text to 530, and only then does the padding take it to 532.

### Where this leaves the numbers

	corpus        62 byte-identical of 112, frames 159/165   (unchanged)
	COMMAND.PRG   58% reproduced, text 528/532

That is down from 60%, and the drop is an artifact rather than a regression. The
previous 60% came from a `_Load` that was the right *size* by accident -- a
10-byte loop where the original has 8, cancelling the 2 bytes of padding. Now
the loop content is right and the function is 2 bytes short, so everything after
it is displaced and the differing-byte count rises from 131 to 149. Measured by
content rather than by offset, `_Load` went from three wrong instructions to
one missing one.

`_Load`'s only other difference is same-size: the original passes `Pterm`'s
argument on the stack, `clr -(sp)` with `addq #4`, where the argument slot rule
gives us `clr (sp)` with `addq #2`. The original's `_Load` never uses the slot
at all, and its `link #-32` is 32 bytes of locals with no slot in them.

## as68 -k and the text padding: 58% -> 71%

Both were implemented, and they had to land together -- the padding is invisible
without the nop, because 528 is already a multiple of 4.

### as68 -k

`pass1a.c`'s reduction pass deletes a branch to the next instruction before
pass 2 can turn it into a `nop`:

	if (ival.l == 2 && !keepnextbr)
		i = 4;		/* branch to next instr - delete */
	else			/* reduce long branch to short */
		i = 2;		/* -k leaves it for pass 2 to nop */

With `-k` the branch is merely shortened to two bytes, so its displacement
becomes 0 and `pass2.c`'s existing rule makes it a `nop` -- one nop, not the two
that `-n` would give by leaving the branch word-sized.

`-k` alone is not enough, and this is what made the earlier attempt look
contradictory. `_EndExt` also ends in a redundant branch, `bra L1` before
`L1:unlk R14`, and the original has *no* nop there. The two cases differ in the
assembly text: `_EndExt`'s target is the label that starts the next line, while
`_Load`'s `bra L11` is followed by `L10:L11:`, where the target is the *second*
label. So `nextbra()` is restored, deleting exactly the first kind, and `-k`
nops what survives. `_EndExt` stays 14 bytes and `_Load` gets its nop.

That is why removing `nextbra()` and making it emit nops both failed: one pass
has to delete and the other has to nop, and which applies depends on the label
form. `nextbra()` scored zero against the corpus when bisected, and still does.

### The padding

`link68` pads the text segment to a longword, the same way it already pads the
data and bss bases to a word:

	textend = (textbase + 3) & ~3;
	opt->ovdtbase = Dflag ? datastart : textend;

`rtxsize` comes from `textend`, so addresses and relocations account for the pad.
The bytes themselves are written in `finalwr()`, because the text goes straight
to the output file while the data is buffered in a temp file and appended after:

	pad = (textsize + textstart) - textbase;
	...
	while (pad-- > 0)
		putc(0, obuf);

The size check that used to demand exact equality now allows 0..3 and reports
anything else. Our text ends `619c 4e5e 4e75 0000`, identical to the original's,
padding included.

### What is left

	corpus        62 byte-identical of 112, frames 159/165   (unchanged)
	COMMAND.PRG   71% reproduced

	region    orig  built  differing
	text       532    532  9
	data       104    104  0
	reloc       38     38  0

Nine bytes of text, from three known causes and nothing else:

- `0xd6`-`0xdc` -- `_main` adds before pushing, `add.l #$100,d0` then
  `move.l d0,-(sp)`, where we push and then `add.l #$100,(sp)`.
- `0xef` -- `_Load`'s `link #-32` against our `#-4`: the 32 bytes of locals that
  have not been reconstructed. One byte, and no size cost.
- `0x199` and `0x1a4` -- `_Load` passes `Pterm`'s argument in the slot,
  `clr (sp)` with `addq #2`, where the original pushes it, `clr -(sp)` with
  `addq #4`. The original's `_Load` never uses the slot at all.

Data and relocations are now exact. The remaining shortfall is almost entirely
the symbol table -- 292 of the 304 differing bytes -- which is the native c068
omitting the `~` locals, a known and deliberate divergence.

## _Load's 32 bytes of locals: 71% -> 72%, and _Load is exact

The 32 bytes are never referenced. There is not one `%fp@(-n)` anywhere in the
original `_Load` -- the frame is allocated and untouched. What they are for is
the test at the top:

	if ((long)&endadr > endadr)
		Load(endadr, filename);

`_Load` compares the address of its own parameter against `endadr` and recurses
until the stack has descended past it, so that the `Mshrink` below can free
everything above. Padding the frame makes each level of that descent bigger.
`command/cmd3.c` declares them as `BYTE stkpad[32]`, with a comment saying they
are never read.

### The slot rule needed one more condition

Declaring them alone gave `link R14,#-36`: 32 locals plus the 4-byte argument
slot, against the original's `#-32`. The original's `_Load` reserves no slot at
all, and pushes `Pterm`'s argument -- `clr -(sp)` with `addq #4` -- where we used
the slot with `addq #2`.

All eight functions in the file agree on a mechanical rule: **the (sp) slot is
only available when the frame bottom is free, which it is not once there are
locals.**

	fn        locals  slot   why
	_EndExt        0    no   no calls
	__main         0    no   its one call takes no arguments
	_main          0    no   every call's last argument is a long
	_doset         4    no   no calls
	_Load         32    no   has locals
	_PTPut         0   yes   trap(2,13), trap(2,c) -- word last arguments
	_puts          0   yes   PTPut(c)
	_putchar       0   yes   PTPut(c)

So c068's condition gains `!nlocs`:

	if (!nds && !nas && (!sflag || (usesslot && !nlocs)))

c168 has to agree, or it would write to `(sp)` in a frame that reserved nothing
and corrupt a local. It cannot work this out for itself -- it sees one call at a
time, not the whole frame -- so c068 marks a slot-bearing frame with a `*slot`
line in the link file, which c168 already copies verbatim at function entry.
c168 notes it, drops it, and `dofarg()` becomes:

	} else if (stacksize || (sflag && (!hasslot || cdsize(tp) != 2)))

### Where this leaves it

	corpus        62 byte-identical of 112, frames 159/165   (unchanged)
	COMMAND.PRG   72% reproduced

	region    orig  built  differing
	text       532    532  6
	data       104    104  0
	reloc       38     38  0

**Nine of the ten functions are byte-identical in the linked file.** `verify.py`
now says so directly: its per-function table compares objects, where every
external reference still reads as a difference, which is why `_Load` shows 24
differing bytes there while being exact in the program.

One difference is left in the text, six bytes, all in `_main`:

	orig   d0bc 0000 0100   add.l #$100,d0
	       2f00             move.l d0,-(sp)
	ours   2f00             move.l d0,-(sp)
	       0697 0000 0100   add.l #$100,(sp)

The original evaluates `EndExt() + 0x100L` and then pushes it; we push and add in
place. Same size, same effect, different order -- and the last instruction
selection difference in the file.

The remaining shortfall is now entirely the symbol table: 292 of the 301
differing bytes, which is the native c068 omitting the `~` locals the original
emits, plus the 3 header bytes that record its length.

## _main's add-before-push: the code image is now byte-identical

`Load(EndExt() + 0x100L, "OMEGA.PRG")` came out as

	move.l R0,-(sp)
	add.l #$100,(sp)

against the original's

	add.l #$100,d0
	move.l d0,-(sp)

c168 emits this itself, before the optimizer. `optab`'s row for `ADD` is
`{ I_ADD, I_INC, I_NULL, FC_FIX, FS_OP, FR_ADD }`, whose columns are
I / I2 / effect / cc's / **stack** / register, and `smatch.c` maps `FORSTACK` to
column 4. `FS_OP` is a skeleton that operates on `(sp)` in place. With no
skeleton there, `codegen()` already falls back the way we want:

	} else if (cookie != FORREG)
	{
		r = fixresult(tp, cookie, ucodegen(tp, FORREG, reg));
	}

-- evaluate into a register, then let `fixresult()` push it.

The corpus says this is a revision difference and not a defect: the shipped
library uses arithmetic written straight to `(sp)` in 4 places and we emit 3, so
the kit's compiler does use that column. The original `COMMAND.PRG` uses it
**zero** times. So `c168 -r` suppresses the stack column for binary operators
only -- leaves are untouched, so constants and symbols still push directly, and
`mvi2pea` still folds them into `pea`.

	case FORSTACK:
	case FORSP:
		if (rflag && bop)
			return 0;
		i = 4;

### The code image is done

	corpus        62 byte-identical of 112, frames 159/165   (unchanged)
	COMMAND.PRG   72% reproduced

	region    orig  built  differing
	header      28     28  3
	text       532    532  0
	data       104    104  0
	sym        378    210  292
	reloc       38     38  0

*This is where `COMMAND.PRG` finished, and it has not moved since. The one change to the
numbers came later and from outside: `crunts1.s` was shared with `OMEGA.PRG` and gained
the kit's `_gemdos`/`_bios`/`_xbios` names alongside `_trap`/`_trap13`/`_trap14`, so the
table is now 252 bytes over 18 symbols and the file reads 74%, 270 differing. The code
image is untouched -- text, data and relocations are still 0 differing.*

**All ten functions are byte-identical in the linked file, and so are the text,
data and relocation sections in full.** Everything that executes now matches the
original byte for byte.

What is left is the symbol table alone: 210 bytes against 378, and the 3 header
bytes that record its length. That is the one divergence documented from the
start -- the natively built c068 does not emit the `~` local and debug symbols
that the original emits by default, which `make compare` has always reported and
still does. It changes nothing about the program that runs.

The five flags that select Origin's revision over the kit's are now:

	c068 -s      reserve the (sp) slot only where a call uses it, and only
	             when the frame has no locals
	c168 -s      only a word-sized last argument goes in that slot
	c168 -p      form &frameobj in a scratch address register
	c168 -b      (char)const is a byte immediate, not an int plus ext.w
	c168 -r      a stack-bound binary operation goes via a register
	optimize -r  zero a data register with move #0 rather than clr
	as68 -j      keep jsr from becoming bsr
	as68 -q      keep move #n from becoming moveq
	as68 -k      nop a branch to the next instruction rather than deleting it

None of them is passed by `corpus.py` or `frames.py`, which score the kit's own
revision and are unchanged at 62/112 and 159/165 throughout.

*That list is where `OMEGA.PRG` started, and it is worth leaving as the measure of how
far ten functions can take you. Four of the nine were later found to be fitted to
constructs `COMMAND.PRG` happens to contain, and three of those were re-derived against
the larger binary -- `-s` became a per-module property rather than a per-frame rule, and
`-p` and `-r` became operand-class tests. By the time `OMEGA.PRG` was byte-identical
there were 46 single-letter and 151 named `c168` flags, eleven `c068` ones,
`optimize -r`/`-x`, and `as68 -j -q -k -m -g -r -c -x -D`, set per module in the `Makefile`.
Every one is still off by default, so `corpus.py` and `frames.py` keep scoring the kit's
revision and are still unchanged. `OMEGA.md` is the record of how they were derived.*

## The symbol table: not reproducible, but the toolchain gap is closed

`COMMAND.PRG`'s symbol table cannot be matched with the binaries available, and
three independent pieces of evidence say so. What *could* be fixed was a real
gap in our toolchain, and that is now closed.

### Why the original's table is out of reach

**The flag bit.** 20 of the original's 27 symbols carry `0x0001` in their flags
(`0xa201` where we write `0xa200`). Nothing in this toolchain sets it: the
shipped `LIBF` and `GEMLIB` archives hold **3113 symbols and not one has it**,
the only low bytes present being `0x00` and `0x40`. Neither our as68 nor the
kit's own `AS68.PRG` produces it.

**The label convention.** The original carries `~puts` five times, at `_puts`'s
entry and at each of its four generated labels -- exactly the addresses of our
`L3`-`L6`, which link68 drops because their names begin with `L`. Same for
`~PTPut` (3) and `~putchar` (2). But the kit's compiler emits a different
scheme: `~~puts` once at the entry, plus `~sp`-style parameter equates. And the
names cannot have been the branch targets, because **both** our as68 and the
original `AS68.PRG` turn a reference to a `~` label into an external reference
rather than binding it -- verified with a probe assembled by each.

**The order.** The original's symbols are not in definition order, and not in
bucket order for link68's hash either (it sums the 8 name bytes mod 64; the
emitted sequence is not non-decreasing in that value, and `_putchar` and `_trap`
share bucket 22 while sitting 20 entries apart).

All three point the same way as every other difference in this file: a different
as68/link68 revision. Since the symbol table is not loaded or executed, it
changes nothing about the program.

### What was actually broken, and is now fixed

Our natively built c068 was emitting *fewer* debug symbols than the kit's own
binaries do, which is what `make compare` had reported since the beginning. Two
causes, both in the reconstruction rather than in the original:

- `OUTFLAB` gated the `~~name` function marker behind `-g`, and `outlocal()`
  returned early without it, so parameter equates were never emitted. The kit's
  `C068.PRG` emits both **without** `-g` -- visible in any `LIBF` member. Only
  the line labels and `_EnD__` actually need `-g`, so `_EnD__` moved behind it
  and the other two came out.
- `.globl` was suppressed for `extern` data by `sp->s_sc != DEXTERN`, carrying
  the comment "BUG: causes assembler to spit out unresolved reference". It is
  not a bug: that global external reference is exactly what the kit's objects
  carry, and dropping it is why `__PSPVal` was missing from our `cmd1.o`
  entirely and `__endgbl` lacked its `SYGL` bit.

	                        before          after
	crunts1.o   sym       identical       identical
	cmd1.o      sym       266 vs 280      identical
	cmd1.o      reloc     differed        identical
	cmd2.o      sym       154 vs 238      identical

**`make compare` now reports every section of every module identical**, and its
list of expected divergences is empty, so any that reappear are regressions.
`COMMAND.PRG` is untouched by this -- link68 drops local symbols and external
references from the linked table -- and the corpus is unchanged at 62/112.

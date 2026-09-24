# Reconstruction findings

**What this file is.** The running record of what was learned about the *toolchain*
while the reconstruction was being built: which Alcyon binaries exist, which of them
built the originals, what each pass does, and which of our early diagnoses were wrong.
It is a record of the investigation, not a description of the tree today. Sections are
in the order they were written and later ones correct earlier ones in place, so read it
top to bottom; where an entry has been overtaken, a **Resolved** note says how.

**How current.** Superseded by the finished reconstruction. The toolchain question the
file opens with is closed: `recon/toolchain` holds native builds of `cp68`, `c068`,
`c168`, `optimize`, `as68`, `link68`, `relmod` and `ar68` that reproduce the kit's own
objects exactly (`make -C recon compare` reports every section of every module
identical), and the differences between the kit's revision and Origin's are expressed
as flags rather than as a missing binary. `make -C recon omega-prg` rebuilds
`OMEGA.PRG` byte for byte. The narrative below is kept because it is the evidence for
those flags.

## Status

*Historical: this was the state when the file was started, with only part of
COMMAND.PRG matching. **Resolved** -- all ten functions of `COMMAND.PRG` are now
byte-identical in the linked file, and so are its text, data and relocation sections in
full; see the end of `MISMATCHES.md`.*

| module | status (at the time) |
|---|---|
| `crunts1.s` (`__start`, `_trap`, `_trap13`, `_trap14`) | byte-identical modulo relocation |
| `_puts` | **byte-identical** |
| `_PTPut` | byte-identical modulo relocation (only the unresolved `_trap` address differs) |
| `_EndExt` | one real difference: `link a6,#0` vs `#-4` |
| `__main`, `_doset`, `_main`, `__initar`, `_Load`, `_putchar` | size differs |

## Toolchain facts established

- Stage order (from the kit's `c.bat`): `cp68` -> `c068` -> `c168` -> `optimize` -> assembler.
- `as68` requires comments in column 1; an indented `*` is the location counter.
- `as68` ignores a `.w` suffix on branches. Word-displacement branches need the global
  `-n` flag, so hand-written assembly assembles with `ASFLAGS=-n` while C modules must
  not (their short branches have to stay short).
- `as68` performs peephole work of its own: it turns `move #1,R0` into `moveq #1,d0`
  and shortens `jsr` to `bsr.s` for backward references.
- `optimize` performs the `mv2pea` fold; `-s` *disables* it in favour of an `adda.l`
  improvement, so `-s` is not the default behaviour.
- `c168` is faithful. Fed the original `ATOD.1`/`ATOD.2` intermediates it reproduces the
  original `ATOD.S` exactly (the only diff is CRLF vs LF line endings).

## Root blocker: c068 is a different revision

*Half **resolved**, half **refuted**, both later in this file. The symbol-naming half
stands and is still the reason `COMMAND.PRG`'s symbol table cannot be matched. The frame
reserve half is wrong: it is not a `c068` revision the local copy lacks, and point 1
below misstates the rule -- see "The link reserve is a compiler revision difference"
below, and then `OMEGA.md`'s "The slot is a per-module property -- settled", which is
where it actually ends. The `(sp)` argument slot turned out to be a property of the
**module**, selected by `c068`/`c168 -s`, not of the function or of its argument widths.*

`c068` assigns the stack frame layout and names local symbols, and the local copy is not
the revision that built the reference files.

Feeding the **original** `ATOD.I` to the local `c068` and comparing against the original
`ATOD.1`:

- without `-g`, the original emits `~~atod:`, `~num=8`, `~str=R13`, `~i=R7`, `~res=-4`,
  `~base=-8`; the local one emits none of these.
- with `-g`, the local one emits `~_EnD__=12` and an extra `~_lE40:` label that the
  original does not have.

`.2` is identical in both cases; only `.1` differs.

This single difference explains both open problems:

1. **Frame reserve.** The local `c068` reserves 4 bytes in every function's `link`. The
   original reserves the slot only when it actually stores a *word*-sized argument there.
   Target `_PTPut`/`_puts`/`_putchar` do use it (`link #-4`, and `_puts` is byte-identical
   as a result); target `_EndExt`, `__main` and `_main` do not (`link #0`), because their
   call arguments are longs pushed with `pea`. The local compiler uses the slot for longs
   too, which is why `_main` diverges.
2. **Symbol naming.** COMMAND.PRG's symbol table contains `~puts` x5, `~PTPut` x3,
   `~putchar` x2, `~_PSPVal` x2 -- one per control-flow point, all named after the
   enclosing function. The local `c068` produces `L%d` (no `-g`) or `~~name`/`~_lE%d`
   (with `-g`). Neither shape matches.

## Compiler copies available locally are all the same build

`comparison/ALCYON`, `Compiler/Alcyon/alcyon2` and `Compiler/ATARI_DK/DISK_1/COMPILER`
hold byte-identical `C068.PRG` / `C168.PRG` / `CP68.PRG` (matching MD5s), so there is no
alternative revision on hand to try.

Note also that the kit's `c.bat` assembles with `mac -6` (MAC.PRG), not `as68`. MAC.PRG is
present in `ATARI_DK/DISK_1/COMPILER` but has no native build, so its behaviour is untested.

## Consequence

*Written before the toolchain was modified, and **refuted** by what followed. The
conclusion assumed the tools had to be taken as shipped. Once the revision differences
were expressed as flags in our own builds of them, byte-identity was reached for all of
`COMMAND.PRG`'s text, data and relocations and for the whole of `OMEGA.PRG`. The one
part that did stay out of reach is `COMMAND.PRG`'s symbol table, for the reasons at the
end of `MISMATCHES.md` -- and `OMEGA.PRG` has none, so it never mattered there.*

Byte-identity for the whole file is not reachable with the toolchain as it stands. What is
reachable today is byte-identity for functions whose frame layout happens to coincide --
already demonstrated by `_puts`, `_PTPut` and the entire assembly runtime.

## Attempt to build the authentic c068 (unsuccessful)

`src/orig/parser` is a genuinely different source tree from `src/parser` -- every `.c`
file differs -- and it is the one documented to compile to a binary identical to the
developer kit's `C068.PRG`. It does build natively on arm64 with these flags:

```
make CPPFLAGS="-I ../hostinc -include compiler.h -include sys/types.h \
      -include unistd.h -include stdlib.h -include string.h -include stdarg.h \
      -Dsighandler_t=sig_t" \
     CFLAGS="-w -Wno-error=implicit-function-declaration \
      -Wno-error=int-conversion -Wno-error=incompatible-pointer-types"
```

Notes on getting that far: the target `include/stdio.h` must be kept off the include
path (under `__GNUC__` it declares `extern FILE *stderr`, which has no host definition),
`compiler.h` must be force-included because it was previously reached only via those
target headers, and `hostinc/stdarg.h` -- not `varargs.h` -- provides ANSI-compatible
`_va_alist`/`_va_dcl` macros that coexist with the prototypes in `parser.h`.

**The resulting binary parses correctly but segfaults before writing its output.** It
emits exactly the same diagnostics as the reference compiler on `ATOD.I`, then dies with
a null `FILE *` inside stdio.

Cause: the `orig` sources are built around their own "klib" I/O layer, which uses the
target's `struct _iobuf` rather than the host's `FILE`. That layer lives in
`src/orig/libsrc`, which is the *target* C library -- it includes 68000 assembly
(`crt0.S`, `aldiv.S`, `almul.S`) and cannot be linked on arm64. Porting the I/O layer to
the host is exactly the work th-otto did in the modified tree, and that port is what
changed the observable behaviour, so redoing it would defeat the purpose.

## Emulation is not currently available either

***Resolved** by the next section: Hatari was installed, and `make -C recon compare`
still runs the kit's own binaries under it today (`HATARI_MCP` in the `Makefile`). Kept
because it is what prompted that step.*

`/Applications/Hatari.app` is a 936-byte macOS alias file, not an application, and no
`hatari` binary is installed (Homebrew has only a stale formula lock). So the authentic
`C068.PRG`, `C168.PRG` and `MAC.PRG` cannot be run at present.

Installing Hatari would unblock this without needing an MCP server: it can mount a host
directory as a GEMDOS drive and auto-start a program, which is enough to drive the
original compiler from a script. It would also make `MAC.PRG` testable -- the kit's own
`c.bat` assembles with `mac -6`, not `as68`, and that path is currently untested.

## Hatari makes the authentic front end usable (and corrects the diagnosis)

Hatari is at `~/Downloads/Hatari` (patched emulator + `hatari-mcp`). When the MCP server is
not registered in the session, its Python API can be driven directly:

```bash
cd ~/Downloads/Hatari/hatari-mcp && uv run python -c "
from hatari_mcp import server; server.start()
server.run_program('/host/dir/C068.TTP', args=r'C:\\X.I C:\\X.1 C:\\X.2 C:\\X.3',
                   wait=True, timeout_s=120)"
```

The program's directory becomes the ST's `C:` drive, so it is host file in, host file out.
`recon/tools/hatari_cc.py` wraps this for `cp68` -> `c068` -> `c168`.

**Oracle verified.** Fed the reference `ATOD.I`, the emulated `C068.PRG` reproduces `ATOD.1`
and `ATOD.2` **byte-exactly**.

### The native c168 has a real defect: long constants come out word-swapped

***Refuted**, by this file's own last section: there is no defect. The two chains must
not be mixed, which is what this experiment did. Kept because the correction only makes
sense beside it.*

`c068` encodes a long constant in the `.1` intermediate as a high/low word pair
(`44.14.0.420` for `0x420`). The natively-built `c168` recombines those the wrong way round
and emits `#$4200000` -- `0x00000420` with its words exchanged. `0x10000L` likewise becomes
`$1`. Every spelling is affected, decimal included, so it is not a literal-parsing issue.

Running the authentic `C168.PRG` under Hatari emits `#$420` correctly.

This matters well beyond COMMAND.PRG: OMEGA.PRG is full of long constants, so the native
back end cannot be trusted for the main reconstruction. Use `hatari_cc.py` through `c168`.

ATOD did not catch this because it exercises no long constants.

### The link reserve is a compiler revision difference, not a source or host issue

***Resolved, and the rule stated here is not the one that held.** The reserve is real and
is now `c068`/`c168 -s`, but "reserve only what is needed", read per function and per
argument width, was fitted to `COMMAND.PRG`'s eight frames and does not survive
`OMEGA.PRG`: 39 of the slot writes there are longs against 30 words, and 14 of the 34
slot-bearing frames also have locals. The slot is a property of the **module** -- see
`OMEGA.md`, "The slot is a per-module property -- settled". `COMMAND.PRG`'s own split
says the same thing: exactly `cmd2` carries a slot, `cmd1` and `cmd3` do not.*

Earlier this file blamed the `c068` revision. That was only half right: the revision explains
the `~` symbol naming (the authentic front end now emits `~~EndExt`-style entry labels), but
**not** the frame reserve, which survives the fully authentic pipeline unchanged.

Six function shapes probed through the authentic front end -- empty body, `int` and `long`
returns, a local, a call, a parameter -- all produce `link R14,#-4`. No C source yields the
target's `link a6,#0`.

The rule the original follows is *reserve only what is needed*: `_PTPut`, `_puts`,
`_putchar` and `_doset` reserve (and `_puts` is byte-identical as a result), while `_EndExt`,
`__main` and `_main` reserve nothing because their call arguments are longs pushed with
`pea`. This Alcyon always reserves at least 4.

Only one ST Alcyon revision exists on this machine: `comparison/ALCYON`,
`Compiler/Alcyon/alcyon2`, `Compiler/ATARI_DK/DISK_1/COMPILER` and all five `STD*.IMG`
floppy images carry the same `C068.PRG` (51968) and `C168.PRG` (47104).

### MAC.PRG is not the answer

The kit's real `C.BAT` is `cp68` -> `c068 -f` -> `c168` -> `as68 -l -u`, with no optimize
pass (the `mac -6` line belongs to the older CP/M-era `c.bat`). Assembling with `MAC.PRG`
anyway gives a worse result than `as68` + `optimize`: no `~` symbols at all, no `pea`
folding (`_puts` 44 bytes against the target's 34), and nothing byte-identical.

## The search for an older compiler revision is closed

*Still true, and it is the conclusion the whole project was built on: no second Alcyon
revision was ever found, so Origin's was reconstructed instead, as flags on our own
builds of the kit's sources. By the end there were 46 single-letter and 151 named
(`-@name`) `c168` flags, eleven `c068` ones, `optimize -r`/`-x`, and `as68 -j -q -k -m
-g -r -c -x -D`. Every one of them is off by default, so the tools still behave as the kit's
when the flags are cleared -- which is what `make compare` checks.*

Every avenue checked, all negative:

| source | result |
|---|---|
| Local: `comparison/ALCYON`, `Compiler/Alcyon/alcyon2`, `ATARI_DK`, all five `STD*.IMG` | one revision |
| `SegHaxx/atari-st-devkit` (independent GitHub archive of the kit) | identical sizes |
| `dev-docs.atariforge.org/files/atari_dk.zip`, recovered from the Wayback Machine | `cp68`/`c068`/`c168`/`as68` **byte-identical** to the local copies (the local `ATARI_DK` is this archive extracted). Its only extra is a second, different `mac.prg` under `DISK_3/madmac` -- Atari's MadMac assembler, same filename, different program |
| atarimania | lists a distinct 1986 Alcyon C toolkit, but the dump is missing and downloads are zero |
| archive.org | the 1985 "Development Kit 1/2" items are documentation, not software |
| atari-forum | no working download links |

**More usefully, the premise is falsified.** Four independent `c168` builds -- the authentic
1990 `C168.PRG`, th-otto's native build, `tos1x/bin/tos/c168.ttp` (TOS 1.x era) and
`tos3x` -- all emit `link R14,#-4`. So do all six probe source shapes, every `optimize`
flag (`-l`, `-s`, `-q`), and every `c168` option (`-L`, `-a`, `-d`, `-g`). `MAC.PRG` as the
assembler is worse than `as68` in every respect.

The difference is narrower than "older revision". The target shows *two* behaviours
coexisting: `_PTPut`/`_puts`/`_putchar` reserve the slot and use it for **word** arguments
-- and those are exactly the functions that come out byte-identical -- while
`_EndExt`/`__main`/`_main` reserve nothing, their arguments being **longs** pushed with
`pea`. Every obtainable `c168` reserves unconditionally.

That is the thing to attack, not the compiler catalogue.

## A native toolchain, and a correction

Everything now lives in one folder. *It has since moved into this repository, at
`recon/toolchain` (4.3M), with the `src/` it is built from, so a clone builds without
further setup; `make ALCYON=/path/to/toolchain` still overrides it. The layout is
unchanged:*

	bin/      native arm64 builds of cp68, c068, c168, optimize, as68,
	          link68, relmod, ar68
	include/  the developer kit headers, plus as68's data files
	orig/     the original Atari binaries, for running under Hatari
	src/      the sources the bin/ tools are built from (make tools)

`make` uses the native chain and takes about two seconds; `make EMULATED=1`
runs the originals under Hatari and takes about three minutes; `make compare`
builds both ways and checks them section by section.

**The two chains generate identical code.** Text, data and relocations match
exactly in all three modules, and `crunts1.o` matches completely, symbol table
included, since only `as68` is involved there. The C modules differ *only* in
their symbol tables -- the native `c068` omits the `~` local and debug symbols
the original emits by default (`cmd1.o` 406 bytes against 532).

*The symbol-table gap was **resolved** later, in this project's own sources rather than
by finding another binary: `make compare` now reports text, data, relocations **and**
symbols identical for all three modules, and its list of expected divergences is empty.
See the last section of `MISMATCHES.md` for the two causes.*

That still matters for the end goal: COMMAND.PRG is 1080 bytes of which 378 are
its symbol table, so reproducing the whole file needs the emulated chain.
Running the native `c068` with `-g` does not close the gap -- it emits
`~_EnD__` and `~_lE` labels the original does not have.

*That last paragraph is **wrong in its conclusion**: the emulated chain does not close it
either. `COMMAND.PRG`'s symbol table is out of reach with any binary on hand -- three
independent pieces of evidence, at the end of `MISMATCHES.md` -- and it is the one part
of that file still unreproduced. `OMEGA.PRG` carries no symbol table at all, so it never
stood in the way of the main target.*

### Correction: the long-constant word swap is a mixing hazard, not a c168 bug

This file previously recorded the native `c168` as defective because it turned
`0x420` into `$4200000`. That is wrong, and the fix matters.

`c068` and `c168` must come from the **same** chain. The native and original
pairs encode a long constant differently in the `.1` intermediate, so feeding
the original `c068`'s output to the native `c168` swaps the two halves of every
long constant. Each pair on its own is correct: the fully native chain emits
`move.l #$420` exactly as the fully emulated one does.

The earlier conclusion came from a hybrid build -- emulated front end, native
back end -- which is precisely the combination that breaks. Neither tool is at
fault; mixing them is.

## Where this ended

Everything above was written while the outcome was still in doubt. It is not any more,
and the four suites in `recon/Makefile` say so on every run:

	make -C recon omega-prg    OMEGA.PRG IS BYTE-IDENTICAL
	                           header 28, text 199568, data 22776, reloc 11279,
	                           0 bytes differing in any of them; linked 233651,
	                           original 233651
	make -C recon omega        199568 of 199568 text bytes reconstructed (100.00%)
	                           1037 of 1037 functions
	make -C recon verify       COMMAND.PRG: 10/10 functions byte-identical,
	                           text/data/reloc 0 differing; only the symbol table
	                           is left
	make -C recon names        no name hazards
	make -C recon corpus       112 library objects, 62 byte-identical
	make -C recon compare      only the documented divergences (the list is empty)

The corpus stays at 62/112 by design: it scores the *kit's* revision, with every flag in
this file cleared, so it is the guard against collateral damage rather than a measure of
progress. `make -C recon all` runs `verify` and `omega-prg`.

`recon/omega/` holds the reconstructed source that produces this -- 417 `.c` files, 9
hand-written `.s` files and 445 headers. With `crunts1.s` and `cmd2.c`, which come from
`recon/command/` and are shared with `COMMAND.PRG`, that is 428 objects in the link.

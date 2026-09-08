# Reconstruction findings

## Status

| module | status |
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

`c068` encodes a long constant in the `.1` intermediate as a high/low word pair
(`44.14.0.420` for `0x420`). The natively-built `c168` recombines those the wrong way round
and emits `#$4200000` -- `0x00000420` with its words exchanged. `0x10000L` likewise becomes
`$1`. Every spelling is affected, decimal included, so it is not a literal-parsing issue.

Running the authentic `C168.PRG` under Hatari emits `#$420` correctly.

This matters well beyond COMMAND.PRG: OMEGA.PRG is full of long constants, so the native
back end cannot be trusted for the main reconstruction. Use `hatari_cc.py` through `c168`.

ATOD did not catch this because it exercises no long constants.

### The link reserve is a compiler revision difference, not a source or host issue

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

Everything now lives in one folder, `/Users/sarnau/Hatari_C/toolchain` (948K):

	bin/      native arm64 builds of cp68, c068, c168, optimize, as68,
	          link68, relmod, ar68
	include/  the developer kit headers, plus as68's data files
	orig/     the original Atari binaries, for running under Hatari

`make` uses the native chain and takes about two seconds; `make EMULATED=1`
runs the originals under Hatari and takes about three minutes; `make compare`
builds both ways and checks them section by section.

**The two chains generate identical code.** Text, data and relocations match
exactly in all three modules, and `crunts1.o` matches completely, symbol table
included, since only `as68` is involved there. The C modules differ *only* in
their symbol tables -- the native `c068` omits the `~` local and debug symbols
the original emits by default (`cmd1.o` 406 bytes against 532).

That still matters for the end goal: COMMAND.PRG is 1080 bytes of which 378 are
its symbol table, so reproducing the whole file needs the emulated chain.
Running the native `c068` with `-g` does not close the gap -- it emits
`~_EnD__` and `~_lE` labels the original does not have.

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

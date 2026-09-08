# COMMAND.PRG per-function accounting

Built with the fully authentic pipeline: `cp68`, `c068`, `c168` and `as68` all running
under Hatari (`recon/tools/hatari_cc.py`), with only `optimize` native.

| function | target | rebuilt | status |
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

The original reserves the outgoing-argument slot only for **word** arguments. Every
obtainable `c168` reserves 4 bytes unconditionally (verified across four builds, six source
shapes, and every `c168` and `optimize` flag).

So the functions that pass word arguments through the slot -- `_puts`, `_putchar`, `_PTPut`
-- come out byte-identical, and the ones whose arguments are longs pushed with `pea` do
not. In `_main` the whole difference is that cascade: the target pushes both arguments
(`pea` ... `addq #8,sp`) where the rebuild uses the slot and cleans up 4.

## `__initar` cannot come from C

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

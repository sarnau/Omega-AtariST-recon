# Toolchain Identification — OMEGA.PRG (Atari ST)

**Conclusion: Alcyon C (Digital Research), the compiler shipped in the Atari ST
Developer's Kit, with the `optimize` (c368) peephole pass enabled.
Assembled with `as68`, linked with `link68`/`lo68`.**

This document records the evidence, because it constrains how the original C
source can be reconstructed (see *Consequences for source reconstruction* at the
end).

---

## 1. Starting point

`OMEGA.PRG` is a stripped GEMDOS executable:

| field | value |
|---|---|
| magic | `0x601A` |
| text  | `0x30B90` (199,568 bytes) |
| data  | `0x058F8` |
| bss   | `0x04B68` |
| symbol table | `0` (stripped) |
| flags | `0` |

With no symbols, identification has to come from code generation. Fortunately a
sibling binary survived *unstripped*.

## 2. `AUTO/COMMAND.PRG` — the Rosetta stone

`AUTO/COMMAND.PRG` is Origin's own bootstrap loader (it prints `Loading...`,
clears `memvalid` at `0x420` via `Supexec` to force a cold boot, then `Pexec`s
`OMEGA.PRG`). It is 1,080 bytes and **still has its symbol table**: 27 entries in
the **DRI 14-byte format** (8-byte name, 2-byte type, 4-byte value).

Its first `0x74` bytes are byte-identical to `OMEGA.PRG`'s, apart from relocated
addresses — same C runtime startup, same toolchain:

```
COMMAND.PRG  206f0004 23c80000 0218 ...
OMEGA.PRG    206f0004 23c80003 0b94 ...
                      ^^^^^^^^^^^^^ __PSPVal, relocated
```

Symbols recovered:

| symbol | COMMAND.PRG | OMEGA.PRG | role |
|---|---|---|---|
| `__start`  | `0x000` | `0x000` | entry point |
| `_trap`    | `0x044` | `0x044` | GEMDOS (trap #1) wrapper |
| `_trap13`  | `0x054` | `0x054` | BIOS (trap #13) wrapper |
| `_trap14`  | `0x064` | `0x064` | XBIOS (trap #14) wrapper |
| `_save_ssp`| data+0 (`0x214`) | data+0 (`0x30B90`) | saved return address for the wrappers |
| `__PSPVal` | data+4 (`0x218`) | data+4 (`0x30B94`) | basepage pointer |
| `__endgbl` | data+8 (`0x21C`) | data+8 (`0x30B98`) | end-of-BSS pointer |
| `__main`   | `0x082` | `0x2F614` | C-level entry, called by `__start` |
| `__initar` | `0x0EA` | — | empty stub (`rts`) |
| `_EndExt`  | `0x074` | — | returns `__endgbl` |

## 3. Evidence

### 3.1 `~`-prefixed symbols are an `as68` convention

`COMMAND.PRG` carries `~puts` (×5), `~PTPut` (×3), `~putchar` (×2), `~_PSPVal`
(×2) — all text-relocatable addresses *inside* the correspondingly named
function, one per control-flow point (entry, loop head, loop test, exit).

DRI's assembler source (`as68/symt.c`) treats a leading `~` as the marker for
**local** symbols: entries whose `name[0] == '~'` bypass the global chain lookup,
so they can repeat without colliding at link time.

Genuine dev-kit libraries carry the same marker:

| Alcyon dev-kit file | `~` symbols |
|---|---|
| `gemlib`  | 649 (`~sp`, `~fp`, `~buf`, `~i`, `~fmt`, `~L1`, `~L3`, …) |
| `aesbind` | 300 |
| `libf`    | 113 |
| `bcd.o`   | 6 |

### 3.2 The OS bindings are DRI's `osbind.o`

`OMEGA.PRG` at `0x44` / `0x54` / `0x64`:

```
move.l  (sp)+,_save_ssp
trap    #1 / #13 / #14
move.l  _save_ssp,-(sp)
rts
```

The dev kit's own `osbind.o` is the identical (non-reentrant) construct, with the
global named `saveret` and the entries named `_gemdos` / `_bios` / `_xbios`.
Origin renamed them `_trap` / `_trap13` / `_trap14`.

### 3.3 Calling convention: outgoing-argument slot reserved in the frame

The distinctive Alcyon trait is that the compiler reserves outgoing-argument
space with `link a6,#-N` and writes the *deepest* argument straight to `(sp)`
rather than pushing it, then pushes the rest and cleans up only those:

```
_PTPut:  link    a6,#-4
         cmpi.b  #10,9(a6)
         bne.s   L1
         move.w  #13,(sp)        * deepest arg written into the reserved slot
         move.w  #2,-(sp)        * Cconout opcode pushed normally
         jsr     _trap
         addq.l  #2,sp           * only the pushed word is removed
```

The dev kit's `hello.prg` does exactly the same thing (113 sites; `OMEGA.PRG` has
69 — see below for why the count is lower).

### 3.4 The `pea` discrepancy resolves to the optimizer

`OMEGA.PRG` uses `pea` 1,797 times; *no* dev-kit binary uses it at all. That
initially looks like a different compiler. It isn't — the kit's samples were
simply built without the `optimize` (c368) pass.

Unoptimized Alcyon forms `&local` as `move.l a6,(sp)` + `subq.l #8,(sp)`. The
optimizer's `mv2pea1`/`mv2pea2` fold precisely that pair into `pea -8(a6)`. The
before/after distribution is unambiguous:

| idiom | OMEGA.PRG (1037 funcs) | dev-kit hello.prg (96 funcs) |
|---|---|---|
| `pea d(a6)` — folded address-of | **672** | **0** |
| `move.l a6,(sp)` — unfolded | 12 | 9 |
| `subq/add #n,(sp)` — unfolded | 1 | 22 |
| `pea ABS.L` | **1102** | **0** |
| `move.l #imm,-(sp)` — unfolded | 13 | 19 |
| `link a6` | 1037 | 96 |

Same code generator; one extra pass. The residual unfolded forms in `OMEGA.PRG`
are the cases the peephole matcher could not match — which is itself consistent
with a peephole rather than a different code generator.

### 3.5 Supporting code-generation traits

Measured over the 199 KB text segment:

- **`int` is 16 bits.** `__start` pushes the command-line length as a *word*;
  `muls.w` (317) and `divs.w` (80) dominate over any 32-bit path; 1,596 `ext.w`
  and 477 `ext.l` from char/int/long promotions.
- **Frame pointer always.** 1,037 `link a6` / 1,038 `unlk` — no leaf-function
  optimization.
- **No register allocation beyond explicit `register`.** Only 95 `movem` in 1,037
  functions; the rest keep every local in the frame, frequently storing and
  immediately reloading the same slot.
- **No small-constant peephole.** 315 × `move.w #0,d0`; the 51 `moveq` all sit in
  hand-written library assembly.
- **`switch` is a compare chain emitted *after* the case bodies**, with forward
  `bra` out of each case to a dispatch tail.
- **Calls are `jsr abs.l`** (4,906), with `bsr.s` (23) only where the assembler
  could shorten them.
- **32-bit division is a helper** at `0x30996`: shift/subtract loop, forces a
  divide-by-zero exception with `divs.w #0,d0` when the divisor is 0, and stashes
  the remainder in a BSS global at `0x390BE` so the `lrem` entry at `0x30A48` can
  return it.

## 3.6 Boolean results are returned in the condition codes

The code generator can compile an expression **for its condition codes** rather
than into a register.  In the Alcyon `c168` sources this is an explicit code
generator "cookie" named `FORCC`, with a companion `ccflag`:

- `ccflag == 1` -> emit a compare-against-zero at the end to set the CC
- `ccflag == 2` -> `OUTCCRESTORE(r)`, restore previously saved condition codes

Both halves are visible in `OMEGA.PRG`.  The save/restore pair appears 14/6
times, e.g. in the reverse byte-search helper at `0x30956`, where the flags of a
comparison must survive an intervening pointer decrement:

```
3097c: cmp.w   d1,d0
3097e: move.w  sr,d0          * save condition codes
30980: subq.l  #1,a5          * would clobber them
30982: move.w  d0,ccr         * OUTCCRESTORE
30984: bne.s   ...
```

More importantly, it is a **calling convention**: a function returning a boolean
leaves the answer in the CCR, because `unlk`, `rts`, `movem.l (sp)+,...` and
`move.l (sp)+,an` do not touch the condition codes.  Callers therefore branch
straight off the `jsr`:

| pattern | count |
|---|---|
| call immediately followed by `Bcc`, **no** `tst` | 113 |
| call immediately followed by `tst` | 20 |

The giveaway that the CCR — not `d0` — is the real contract is that the operand
widths are inconsistent between a function's own exit paths:

```
_f: ...
     714: move.w  #0,d0        * false
     718: bra.s   .ret
     71a: move.b  #-1,d0       * true -- only the LOW BYTE is written
    .ret:
     71e: unlk    a6
     720: rts
                               * caller: jsr _f / bne.s ...
```

After the `move.b` path, the upper byte of `d0` still holds whatever was there
before, so `d0` is *not* a valid 16-bit `int`.  Only the Z/N flags are
meaningful.

Boolean *values* (when one is actually materialised) are all-ones, not 1:

| instruction | count |
|---|---|
| `move.b #-1,d0` | 341 |
| `move.w #-1,d0` | 37 |
| `move.w #0,d0` | 315 |
| `moveq #1,d0` | 4 |
| `Scc` into a register (`seq` 97, `slt` 32, `sge` 32, `sne` 28, `sle` 15, `sgt` 11) | 215 |

`Scc` produces `0x00`/`0xFF`, matching the `#-1` convention.  (The reconstructed
`c168` variant used to build TOS materialises 0/1 via branch-around in
`hardrel()` instead; the dev-kit build behind `OMEGA.PRG` clearly used the
`Scc`/all-ones form.  Treat the exact compiler revision as unconfirmed.)

**For source reconstruction:** wherever the decompilation shows `jsr f` followed
directly by a conditional branch, `f` returned a boolean and the source almost
certainly read `if (f(...))` / `while (f(...))`.  Do not model the return as a
numeric `int` — and do not trust the upper bits of `d0`.

## 4. What the startup actually does

```
__start:  a0 = basepage (4(sp))
          __PSPVal = a0
          clear BSS with clr.w/dbf over p_bbase/p_blen
          __endgbl = end of BSS
          a2 = basepage+0x80 (command tail)
          d0 = *a2++            (length byte)
          push d0 as a WORD, push a2 as a LONG
          suba.l a6,a6          (null frame pointer)
          jsr __main
```

So `__main` has the signature `__main(char *cmdtail, int len)`. In `COMMAND.PRG`
it **ignores both arguments** and simply does `jsr _main` — nothing builds
`argc`/`argv`, and there is no `Mshrink`. This is *not* the kit's stock
`apstart.s` (which does call `Mshrink` and sets up its own stack); Origin wrote
their own startup.

The three instructions after `jsr __main` (`moveq #0,d0` / `trap #2` /
`unlk a6` / `rts`) are unreachable: `main` never returns, and programs exit
through `Pterm` (GEMDOS `0x4C`). The `moveq #0,d0; trap #2` pair is the CP/M-68K
BDOS "system reset" convention inherited from DRI's runtime — on TOS, trap #2 is
AES/VDI, so this path would not terminate cleanly anyway. `unlk a6` with a6 = 0
confirms it is dead code.

## 5. Consequences for source reconstruction

1. **`int` is 16 bits.** Anything in the original that had to hold more than
   32,767 was declared `long`. When you see a `long` in the decompilation, it was
   `long` in the source; when you see word arithmetic, it was `int`.
2. **External identifiers are significant to 8 characters only** (DRI object
   format limit). The dev-kit binaries show the truncation plainly:
   `grect_to_array` → `_grect_t`, `far_draw` → `_far_dra`, `gl_item` →
   `_gl_item`. Expect the original source to have used short or
   deliberately-disambiguated global names.
3. **K&R parameter declarations**, no prototypes — Alcyon C predates ANSI C.
4. **The runtime is Origin's own**, not the kit's: `__PSPVal`, `__endgbl`,
   `__initar`, `_EndExt`, `_trap`/`_trap13`/`_trap14` are their glue, and
   `__main` is a one-line wrapper around `main()`.
5. **The optimizer was on**, so `pea` sequences, folded address arithmetic and
   the absence of some redundant stack traffic are artifacts of c368 — do not try
   to reproduce them in the reconstructed C.

## 6. Reproducing the analysis

```bash
# split the GEMDOS segments
python3 -c "import struct;d=open('OMEGA.PRG','rb').read();tl=struct.unpack('>I',d[2:6])[0];open('text.bin','wb').write(d[28:28+tl])"
m68k-elf-objdump -D -b binary -m m68k:68000 text.bin > text.dis
```

Reference material used for comparison:

- [th-otto/tos3x — Alcyon compiler, assembler and optimizer sources](https://github.com/th-otto/tos3x/tree/master/alcyon)
  (`alcyon/as/symt.c` for the `~` local-symbol rule, `alcyon/orig/optimize/optimize.c`
  for `mv2pea1`/`mv2pea2`, `alcyon/cgen/` for the code generator)
- [ggnkua/Atari_ST_Sources — Digital Research Alcyon developer kit](https://github.com/ggnkua/Atari_ST_Sources/tree/master/C/Digital%20Research%20Inc/alcyon)
  (`hello.prg`, `osbind.o`, `gemlib`, `libf`, `aesbind` — the unoptimized
  reference binaries)

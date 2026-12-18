# Audit of the OMEGA Misc Tools

`Additional Files/OMEGA Misc Tools/` holds about 4,100 lines of C written by
community members in the 1990s, their data files, and nine ZIP archives.  The
root `README.md` catalogues the tree as period community material; until this
audit nothing in it had been checked against the reconstruction.

**These results are kept separate on purpose.**  Nothing here is project truth.
The tools are a third party's reading of OMEGA, sometimes right where this
project was later right, sometimes wrong, and occasionally right where this
project is wrong.  Each file below records claims with a verdict and evidence on
both sides; none of it has been folded into `recon/`, `Scripts/`, `Omega_Python/`
or any other document, and the audit changed no project data.

The truth throughout is `recon/omega/*.c` and `*.h` — the source that rebuilds
`OMEGA.PRG` byte for byte — and the real data files.  No `.md` in this
repository was used as evidence for any verdict.

## The results

| File | Covers | What it found |
|---|---|---|
| [distnk.md](distnk.md) | `distnk.c`, `omega.p`, `omega.v`, `OMEGA-CMDS.TXT`, and the working notes in `Other Files/text.zip` | 234 claims, 192 agreeing. `omega.p` has all 108 opcodes right, operand count included. Two decoders over the corpus agreed on 62,419 instructions. |
| [tnktools.md](tnktools.md) | `tnkprice.c`, `readsym.c`, `anatnk.c`, `rechk.c` | 363 of 363 tank prices agree exactly with the model in `crdok.c`. `readsym.c` had the `.SYM` header right where this tree has the two groups transposed. |
| [misctools.md](misctools.md) | `varenum.c`, `omega.v`, `rdtxt.c`, `mkfon.c`, `rem80.c`, `strul.c` | The `0xB1` numbering is correct, not off by one. `rdtxt.c` is right about a BTX field this tree describes loosely. `mkfon.c` cannot build a font OMEGA loads. |
| [sim.md](sim.md) | `sim/sim.c`, `sim/defs.h` | 100 claims, 50 agreeing. A front half without a back half: the tables are often exact, but 22 of 108 opcodes are stubs and `f_Move` never moves a tank. |
| [fldtools.md](fldtools.md) | `readtlb.c`, `readterr.c`, `fld2/3/4bmp.c`, `banfld.c`, `mkfld.c` | They are MS-DOS tools on MS-DOS data, which explains nearly every mismatch. The DOS tile library is the 68000 one byte-swapped, with identical pixels. |
| [other-files.md](other-files.md) | the nine ZIP archives | An uninfected copy of the Amiga disc, which supplies the 488 bytes of `CREDITS.TLB` this project had written off. |

## What the community got right

The point of the audit is not the tools' bugs.  It is that several people, working
decades earlier from the binary alone, recovered tables this project recovered
again from scratch — and the agreement is exact, not approximate:

- `terrtyp[]`, the 96-entry terrain classification, appears identically in
  `sim.c` and in all three `fld*bmp.c`.  It exists only inside the binary.
- `hitdmg[][8]`'s 40 damage values appear in `sim.c` transposed, and in
  `cycle.txt` in `hitreg[]` order.
- `shldsft[]`'s shield divisors, `clsred[]`'s ten hull-armour classes, every
  part name and cost in `parts[]`, and all 108 opcode slots with their operand
  widths.
- `move_cycles()` in `sim.c` reaches `CY_MOVE + mvcost[hull] + cpuadj[drive]` by
  a completely different formula that agrees on all 100 hull-drive pairs.

## What the community knew that this project did not

- **The `.SYM` header's two groups are transposed in `recon/omega`.**
  `readsym.c` reads byte 0 as the variable count and byte 1 as the label count,
  and the data agrees: `ptokstr.c:124` increments `numlbl` once per user variable
  and caps it at 32, while `rdsym.c:62-63` reads `(numvar + 1) * 2` offsets into
  a 112-entry `varofs`.  The bytes written are right; the identifiers mislead.
- **A fourth release.**  `Other Files/omega.zip` is the MS-DOS version, with
  `OMEGA.EXE` and `INIT.OVL`, and almost certainly the data its author worked from.
- **An uninfected Amiga disc**, and with it the lost 488 bytes of `CREDITS.TLB`.
- **The DOS font's provenance**: its 12 rows are not any selection of the ST
  font's 16, where the Amiga's 8 are exactly the ST's odd rows.
- Smaller: `th_reserved` in a BTX file is the total file length, not the body
  length; `banfld.c` names `0x52` as the wall round the map.

## Method

Each audit reimplemented the tool's logic in Python and ran it against real data
rather than reasoning from the source alone — 379 tanks, 36 battlefields, the
tile libraries of four releases.  Where a tool and the reconstruction disagreed
about the same bytes, a real file decided.  Nothing in the tree was compiled or
executed; `distnk/distnk`, which turns out to be a 32-bit i386 ELF build of
`distnk.c`, was identified and left alone.

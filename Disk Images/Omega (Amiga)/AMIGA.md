# OMEGA (Amiga) — what the release is

**What this covers.** What is on the Amiga release's 880K floppy, how the
Amiga material relates to the Atari ST release that this repository has
reconstructed byte-identically in `recon/omega/`, and the state of the
extracted tree in `Omega - OMEGA/`, which was damaged by a virus on the
original floppy, not by the extraction, and has been repaired with
`repair_lamer.py` in this directory.

**What it is based on.** A from-scratch parse of `Omega - OMEGA.adf` (OFS
block structure and checksums, verified), a from-scratch Amiga MFM decode of
`Omega - OMEGA.hfe` used to check the `.adf` against the flux, the
`Applesauce Extraction Log.txt`, byte comparison of every extracted file
against `Disk Images/Omega (Atari ST)/Omega - Omega/`, disassembly of the
game's hunk executable with `m68k-elf-objdump -b binary -m m68k:68000 -D`,
and the ST C in `recon/omega/`.

**How much is verified.** The filesystem type, the file inventory, the
Amiga-versus-ST data comparison, the exact form of the disk damage and its
repair, the string-literal count, the opcode table, and every routine named
in the tables below were re-derived from the files in this repository and are
stated as fact. Nothing here rests on the Macintosh investigation: the
Amiga/ST correspondence was established from the Amiga binary directly. Where
something is a reading rather than a measurement it says so, and the open
questions are listed at the end.

---

## Headline

**The Amiga release is the same C program as the Atari ST release, compiled
by a different compiler.** 843 of the 903 string literals in the ST
`OMEGA.PRG` data segment appear verbatim in the Amiga executable; the
cybertank interpreter uses the ST's `struct tnkrec` offsets and the ST's
register numbering; the opcode table has the ST's 108 entries; and whole
source modules — `cansee.c` and `rand.c` among them — reappear function for
function, **in the ST's order, including two functions that are dead code on
the ST**. The code generator is not the ST's Alcyon C and not the
Macintosh's either: `int` is 32 bits, globals are addressed off **A4**,
frames are **A5**, locals and parameters live in registers, and intra-hunk
calls are PC-relative.

The version string in the binary reads `      O M E G A    1.1`, against the
ST's `1.3` and the Macintosh's `1.4`. The credits run is the same run as on
the other two releases, with the platform word swapped:

```
      O M E G A    1.1 / Copyright 1989 by / Stuart B. Marks /
All Rights Reserved / Adapted for the / Amiga / by / MicroMagic
```

(The ST binary has `Atari ST` and the Macintosh `Macintosh` at that point.)
So all three ports are MicroMagic's.

---

## The disk

* `Omega - OMEGA.adf`, 901,120 bytes = 1760 blocks of 512.
* Boot block signature is `DOS\0`: **OFS** (the Old File System). Not FFS and
  not the international variant — bit 0 and bit 1 of the signature byte are
  both clear. Confirmed structurally: the data blocks carry OFS's 24-byte
  headers (`type` 8, `header_key`, `seq_num`, `data_size`, `next_data`,
  checksum) and the file sizes come out right only when those 24 bytes are
  skipped.
* Root block 880: `type` 2, `sec_type` 1 (`ST_ROOT`), `ht_size` 72, checksum
  valid, volume name `OMEGA`. The name field still holds the tail `of OMEGA`
  after the 5-byte name — a longer earlier volume name overwritten in place.
* 110 files, 493,482 bytes of file data, in the root plus `c`, `devs`, `l`,
  `resource`, `s`, `user`.
* `s/startup-sequence` is three lines: `echo " "`, `echo "Loading OMEGA ..."`,
  `tanc.ago`, `loop.ago`. The game is **`tanc.ago`** (180,380 bytes);
  `c/loop.ago` is a seven-kilobyte program that opens a console and prints
  `Please re-boot your system.`, i.e. what you get when the game exits.
* Every file header block and every data block reachable from the directory
  tree verifies its OFS checksum **except the thirty-two described in the next
  section**.

---

## The state of `Omega - OMEGA/` — virus damage, not a platform difference

**The extracted tree has since been repaired.** `repair_lamer.py` in this
directory undoes the damage described below, and the tree here is its output:
30 of the 31 damaged files were rewritten (`DISK.CFG` needed nothing), and
`CREDITS.TLB`, which the virus destroyed rather than enciphered, has since
been completed from an uninfected copy of the same floppy. The `.adf`,
`.hfe`, `.mfi` and `.a2r` images are left exactly as the floppy was read, so
the damage is still there to examine, and the repair can be reproduced from
them at any time. Run the script from this directory; it is idempotent.

Twenty-four of the thirty-one became byte-identical to their ST counterparts
once repaired, and `tanc.ago` now begins with the Amiga hunk header
`00 00 03 F3`.

The extracted tree was a faithful extraction of the `.adf`; I re-extracted
independently and got the same bytes for every affected file. The `.adf` is
in turn a faithful image of the floppy. The damage was on the floppy.

**Characterise it precisely, because it is easy to mistake for a difference
between the Amiga and ST versions of a file.**

### The `IRAK` blocks (31 blocks, 31 files, recoverable)

Thirty-one OFS data blocks begin with the ASCII tag `IRAK` where the block
type longword (`0x00000008`) belongs, and **every other longword of the block
— longs 1..127, that is bytes 4..511 — is XORed with the constant
`blocknumber × 512`**, the block's own byte offset in the image. Because that
constant has the form `0x000X_YZ00`, only the bytes at offsets ≡ 1 and ≡ 2
(mod 4) change, and only where the corresponding key byte is non-zero. That
is the whole of the "bytes at ≡1 and ≡2 differ for exactly the first 488
bytes" effect: 488 is the OFS data-block payload (512 − 24), and the affected
block is in every case the file's **first** data block.

Worked example, `ERRORS.BTX` (header block 882, first data block 883, key
`0x0006E600`): the ST file begins `TEXT`, the extracted Amiga file begins
`T`, `0x43`, `0xBE`, `T` — and `0x45 ^ 0x06 = 0x43`, `0x58 ^ 0xE6 = 0xBE`.
244 of the first 488 bytes differ, all at ≡1/≡2, and the files are identical
from byte 488 on.

**The repair is exact and self-checking.** Restore long 0 to 8 and XOR longs
1..127 with `blocknumber × 512`. All thirty-one blocks then produce:

* a valid OFS block checksum — and the checksum field is itself inside the
  XORed region, so this is an independent test: solving long 0 from the
  checksum constraint gives exactly 8 in all thirty-one cases;
* the right `header_key` (the owning file's header block) and `seq_num` 1;
* a `data_size` that matches the file's length — `488` for long files, and
  `1` for `DISK.CFG`, `248` for `TERMINA.IBM`, `345` for `ENGINE.IBM`, `232`
  for `devs/system-configuration`;
* a `next_data` pointer that matches the pointer the (undamaged) file header
  block holds for its second data block.

Independent confirmations of the repaired bytes: `c/echo` is a stock
AmigaDOS command and now begins `00 00 03 F3` (`HUNK_HEADER`);
`c/loop.ago`, `devs/system-configuration` and `tanc.ago` likewise become
well-formed; `BUTTONS.DAT`, `SYNTAX.DAT`, `NEW_SYN.DAT`, `SCANTBL.DAT`,
`ERRORS.BTX`, `MESSAGES.BTX` and sixteen `.TLB` files become **byte-identical
to their ST counterparts**.

The thirty-one files affected: `ALWAYS.TLB`, `BUTTONS.DAT`, `CHASSIS.TLB`,
`COLLIDE.IBM`, `COMBAT.TLB`, `CREDITS.TLB`, `DEBUG.TLB`, `DISK.CFG`,
`EDIT.TLB`, `ENGINE.IBM`, `ERRORS.BTX`, `EXPL_2.IBM`, `IOBOX.TLB`,
`LASER1.IBM`, `LASER2.IBM`, `MAINSCR.TLB`, `MESSAGES.BTX`, `NEW_SYN.DAT`,
`OMEGA.FON`, `OMEGA.TLB`, `SCANTBL.DAT`, `SPLASH.TLB`, `START.TLB`,
`SYNTAX.DAT`, `TANKS.TLB`, `TERMINA.IBM`, `WIN_LOOP.IBM`, `c/echo`,
`c/loop.ago`, `devs/system-configuration`, `tanc.ago`. (`DISK.CFG` is one
byte long and that byte sits at a ≡0 position, so it survives untouched; the
damage there is confined to the block header.)

### The `LAMER!` block (1 block, destroyed here, recovered elsewhere)

Block 877 is filled with the ASCII string `LAMER!` repeated 84 times and then
`LAMER!!!` — 512 bytes exactly. It is
data block 20 of `CREDITS.TLB`, so **bytes 9272..9759 of `CREDITS.TLB` were
gone**. Unlike the other thirty-one blocks this one was overwritten, not
enciphered, so nothing on this floppy can compute them back.

They came instead from a second copy of the disk. `omegaorg.adf`, inside
`Additional Files/OMEGA Misc Tools/Other Files/omega_amiga.zip`, is the same
release without the virus: a stock 42-byte AmigaDOS boot block where this
one has the infected loader. Its `CREDITS.TLB` agrees with this one byte for
byte outside the 488-byte window, which is what licenses the splice, and
`repair_lamer.py` checks that before writing anything.

The recovered bytes decode. `Scripts/Tile_reader.py` now reads the file
without complaint — a 16-colour palette and one 320×200 tile, the title
screen crediting `ORIGIN`, a `MicroMagic` adaptation, and Stuart B. Marks —
where before it stopped at *body runs past the end of the file*.

**What this adds is confirmation, not new content.** The recovered 488 bytes
are identical to the ST's, so the whole 11,564-byte file is now known to be
the ST's file unchanged. Splicing in the ST bytes would have produced the
same result; the second floppy is what turns that from a reasonable guess
into a measurement.

### Where it came from

The boot block is not AmigaDOS's. Its code and strings are obfuscated with a
one-byte XOR of `0x11`; decrypted, it contains `trackdisk.device` and

> `The LAMER Exterminator !!!`

— the 1989 Amiga boot-block virus of that name, whose documented behaviour is
to overwrite randomly chosen blocks with `LAMER!`. That accounts for block
877. The string `IRAK` does not appear in the boot block, so this document
does **not** claim the same program wrote both patterns; what it claims is
that both are on the floppy.

**That the damage is physical, and not an artefact of imaging or of the
repo's extraction, is established three ways:**

1. The Applesauce log says `No issues were encountered with the extraction
   process.`
2. I decoded the raw MFM out of `Omega - OMEGA.hfe` myself — sync `4489 4489`,
   odd/even half merge, and the Amiga data checksum (XOR of the odd and even
   halves' longs masked `0x55555555`). Seventeen of the thirty-one `IRAK`
   blocks and the `LAMER!` block **decode with a valid Amiga MFM data
   checksum and are byte-identical to the `.adf`**. They were written to the
   disk as proper sectors.
3. The OFS block checksum stored *inside* each damaged block is itself XORed
   with the same key and is consistent with the damaged payload only under
   that key — i.e. the transformation was applied to a complete, already
   checksummed block, after AmigaDOS wrote it.

### One more difference between the repo tree and the disk

The repo's extracted tree has had **CRLF translated to LF** in the text files
(`user/*.CAP`, `resource/TEAM*.CAP`). On the disk those files use CRLF. That
is an extraction convenience, not disk content, and it is why their sizes in
the repo tree do not match the disk's directory entries.

---

## What is shared with the ST as data

Comparison of all 110 extracted files (after repair) against
`Disk Images/Omega (Atari ST)/Omega - Omega/`, including `RESOURCE/` and
`USER/`:

| | count |
|---|---:|
| byte-identical to the ST | **68** |
| same size, different bytes | 1 |
| different size | 29 |
| Amiga only | 12 |
| ST only | 2 |

**Byte-identical (68).** The three battlefields `AUSTIN.FL`, `HOUSTON.FL`,
`SMALL.FL` and their `USER/*.FLD` copies; all eight stock tanks
`BUSTER/DINKY/DUCKY/EIDOLON/INTREPID/MIRAGE/OGRE/PANDA.TN`; the whole of
`RESOURCE/` except the four team capsules (that is, every `.DSN`/`.TNK` pair,
including `TEAMTANK.DSN`/`.TNK`); the parser and editor tables
**`SYNTAX.DAT`, `NEW_SYN.DAT`, `BUTTONS.DAT`**; the scanner ray table
**`SCANTBL.DAT`**; both `.BTX` texts **`MESSAGES.BTX`, `ERRORS.BTX`**;
`DISK.CFG`; all seven `.IBM` animation files; and **eighteen of the
nineteen tile libraries** — `CHASSIS`, `COMBAT`, `CREDITS`, `DEBUG`, `DUP`,
`EDIT`, `IOBOX`, `MAINSCR`, `OMEGA`, `POSIT`, `PROMO`, `SIMULAT`, `SPLASH`,
`START`, `TANKS`, `TEAM`, `TEREDIT`, `TERRAIN`.  (`CREDITS.TLB` joins them
only once the virus damage is undone; see the `LAMER!` block below.)

This is the sharpest contrast with the Macintosh release, where the tile art
was redrawn: **the Amiga runs the Atari ST's graphics unchanged.** It also
means the Amiga reads the ST's tile format exactly as `recon/omega/tile.h`
documents it.

**Same size, different bytes (1).** `USER/ORIENTAT.SIM` — 5 bytes of 272 differ, all `0x00` on the ST and `0x01`
on the Amiga, at offsets 2, 170, 175, 183 and 188.  `struct simcpu`
(`recon/omega/commons.h`) names all five: offset 2 is `numbatl`, the battles
fought so far, and the other four fall inside `tkranks[NTANK][7]`, the times
each tank has finished in each place — tank 0 at place 3, tank 1 at place 1,
tank 2 at place 2 and tank 3 at place 0.  Four tanks, four distinct places,
one finish apiece, with `numbatl` agreeing: **the Amiga's copy of the
orientation tutorial has one battle recorded in it and the ST's has none.**
The rest of the record is identical on both, and decodes as `numtank` 4 on
the battlefield `SMALL` with a roster of four copies of `VIPER`.

**Different size (29), of which 24 are a line-ending difference only.** Every
`.CAP` capsule — twenty in `user/` and the four team capsules in `resource/`
— is **exactly the ST text with LF replaced by CRLF**, verified
mechanically. The five that are genuinely different:

| File | Amiga | ST | What |
|---|---:|---:|---|
| `ALWAYS.TLB` | 6,252 | 7,012 | a different library: `tl_count` 54 against 63, first differing entry 35. The only tile library on the disk that is not the ST's; see [below](#alwaystlb--the-st-added-the-horizontal-scroll-bar) |
| `OMEGA.FON` | 1,024 | 2,048 | see below |
| `USER.UID` | 19 | 22 | the ST's is 22 zero bytes; the Amiga's carries a filled-in registration record (a flag byte and a personal name typed by whoever registered the original floppy) |
| `user/VIPER.DSN` | 93 | 1,704 | a user tank, different on each disk |
| `user/VIPER.TNK` | 136 | 269 | likewise |

**Amiga only (12).** Seven stock AmigaDOS system files (`c/echo`,
`devs/parallel.device`, `devs/serial.device`, `devs/system-configuration`,
`l/Disk-Validator`, `l/port-handler`, `s/startup-sequence`); the game
`tanc.ago` and its companion `c/loop.ago`; `user/VIPER.SYM`;
`user/ABORTIFD.CAP` (two lines, `L.ABORT = 1` / `RESUME` — the same capsule
the Macintosh disk carries and the ST disk does not); and **`spindisk`**,
which despite the name is not a program: it begins `TLBR`, is 13,454 bytes
with `tl_count` 96 — the same size and count as `TERRAIN.TLB` — and differs
from `TERRAIN.TLB` in 3,556 bytes. An alternative terrain library left on the
disk under a working name.

**ST only (2).** `OMEGA.PRG` and `AUTO/COMMAND.PRG`.

### `OMEGA.FON` — the one that needed the C read

The ST's font is 2,048 bytes. `recon/omega/ldfont.c` reads it in two pieces,
`Fread(fhandle, fontdat, 1536)` and then `Fread(fhandle, &fontdat[1536],
512)`, and `rdfont` returns `FALSE` if the first read does not deliver 1536
bytes. So a 1,024-byte file is **not** a short ST font: on the ST it would be
rejected outright, `fontext` would stay clear and the built-in `fontdat`
would be used. The Amiga file is a different format.

What it actually is: **the Amiga `OMEGA.FON` is exactly the odd-numbered
bytes of the ST `OMEGA.FON`** — `st[1::2] == amiga`, all 1,024 bytes. The
ST's glyphs are 8 pixels wide and 16 rows tall (128 glyphs × 16); the Amiga's
are the same 128 glyphs at 8 rows, being the ST glyph's odd scanlines. The
ST's even scanlines are not simple duplicates, so the ST font is a
vertically-stretched rendering and the Amiga's is the un-stretched one.
(Which screen mode the Amiga port runs in, and how that squares with its
using the ST's tile art unchanged, is **not** settled here — see the open
questions.)

---

## What the executable shows

### Shape

`tanc.ago` is an AmigaDOS hunk executable, `HUNK_HEADER` with three hunks:

| hunk | kind | allocated | in file |
|---|---|---:|---:|
| 0 | `HUNK_CODE` | 167,588 | 167,588 |
| 1 | `HUNK_DATA` | 21,004 | 7,732 |
| 2 | `HUNK_CODE` | 0 | 0 |

There is no `HUNK_BSS`. The data hunk is allocated larger than the
`HUNK_DATA` body, and the startup code zeroes the difference itself: at code
offset 0x0A it does `lea <data+0x1E34>,a3 / moveq #0,d1 / move.l #0xCF6,d0`
and a `move.l d1,(a3)+ / dbf` loop — 3,318 longs = 13,272 bytes = exactly
21,004 − 7,732. Relocations: 549 in the code hunk (441 to code, 108 to data)
and 687 in the data hunk (580 to code, 107 to data).

**A4 is the small-data base.** The startup does `lea <data+0>,a4` (relocation
at code offset 6), so throughout the program `%a4@(N)` is data-hunk offset
`N`, and every global is reached that way — 4,129 instructions in the linear
disassembly carry an `%a4@(...)` operand. Absolute long addressing appears
exactly **six** times in the whole program, and all six are Amiga custom-chip
registers: `0xDFF096` (DMACON) and `0xDFF0D0`/`0xDFF0D4`/`0xDFF0D6` (Paula
audio channel 0). That is the sound layer the port had to rewrite, and it is
the only place in the program that names a machine address.

**String literals live in the code hunk**, interleaved with the functions
that use them, immediately after an `rts`. There is no separate string
segment of the kind the ST's data segment or the Macintosh's `STRS` resource
provides.

### The string literals

Counted by the same rule as the Macintosh audit — NUL-terminated runs of four
or more printable ASCII characters, duplicates included — the ST `OMEGA.PRG`
data segment holds **903** literals. Of those, **843 (93.4%) appear verbatim
in `tanc.ago`**; 832 in the code hunk and 11 more in the data hunk. By unique
string, 710 of 769.

The 60 that do not appear are not a puzzle:

* **42** are not strings at all. They are printable runs inside the ST's
  initialised font bitmap `fontdat[]` (`<~fffffffff~<`, `~~```xx````~~`, and
  so on, all between data offsets 0x3F53 and 0x44DC). The Amiga build has no
  built-in font table — it loads `OMEGA.FON` and nothing else — so they are
  absent for a reason, not missing.
* **11** are GEMDOS/Atari path handling: `Drive A:` through `Drive F:`,
  `%c:\`, `\etc`, `\bin`, `/. X`, and `:.;,=+<>|/"[]\*?` (the ST's illegal
  filename character set).
* **2** are the platform words already discussed: `      O M E G A    1.3`
  and `Atari ST`.
* **1** is a counting artefact: the ST literal `==-Lab 0x%x/0x%x tnk %d off
  0x%x` picks up the three bytes of the preceding literal because no NUL
  separates them. `Lab 0x%x/0x%x tnk %d off 0x%x` itself **is** in the Amiga
  binary.
* **4** others: `D%d%( %)`, `=>?@ABCDHIJKRSUVWX\^DEBUG`, `^Performance: %s`,
  `.None`.

**The p-code engine's diagnostics are all present**, at code 0x133E2 onward,
in the same order and adjacency as the ST:

```
Lab 0x%x/0x%x tnk %d off 0x%x
Tank not found at %d %d %x
Opcode %d tnk %d off 0x%x
```

as are `no sound effect %d`, `Out of memory` / `for loading tanks.` /
`Any stroke to cancel.`, `Bad checksum on`, `Wrong version of`,
`OSI/CACD SYSTEM 2` / `DESIGN CONTROL MODULE` / `VERSION 24/4279.3`.

### The tank record and the register file

The Amiga interpreter uses `recon/omega/tnkrec.h`'s `struct tnkrec` offsets
unchanged — parts at 9, special items at 14, the shield item at 21, `tr_wait`
at 68, `tr_depth` at 69, `tr_reg` at 70, `tr_mem` at 168. This is not a
coincidence of layout: `struct tnkrec` is built out of `BYTE` arrays and
`LONG`s and contains no `WORD`, so its layout does not move when the
compiler's `int` width changes. That is also why the `.TNK` files are shared
byte for byte.

The operand decoder at code **0x1339C** is `operand.c`'s `opval`, and it
fixes the register numbering:

```
a0 = curtnk ; d7 = *pc++ ; if (d7 & 0x80) {
    d0 = d7 & 0x7f ; a3 = a0 + d0
    if (d0 >= 48)  d7 = a3@(22)      /*  -> tr_reg[d0 - 48]  */
    else           d7 = a3@(136)     /*  -> tr_reg[66 + d0]  */
}
```

— the same 48-variable encoding boundary, the same "user variable *n* is
register 66 + *n*", and the same absence of any bounds check that the
Macintosh audit records for `0x2A1E8`.

**The opcode table is 108 entries.** In the data hunk at offset 0x13C6 there
is a run of exactly 108 consecutive longword relocations into the code hunk —
108 distinct handler addresses — matching `recon/omega/opcodes.h`'s
`NOPCODE 108` and the Macintosh's `cmpib #108`. Spot-checking the table
against `recon/omega/movshld.c`:

* entry 78, `OP_LOWERSHIELD`, code 0x150A4:
  `bsr usefuel` — **first, before any test** — then
  `tstb a0@(21)` (the Shield item, `tr_spcl[SI_SHIELD]`), and on success
  `clrb a0@(130)` (register 60) and `moveb #5,a0@(68)` (`CY_LOWER`).
  It does **not** test fuel.
* entry 77, `OP_RAISESHIELD`, code 0x15186:
  `bsr usefuel` first, then `tstb a0@(21)` **and** `tstb a0@(88)` (register
  18, `R_FUELLEVEL`), then `moveb #1,a0@(130)` and `moveb #10,a0@(68)`
  (`CY_RAISE`).

Both are `movshld.c`'s `lowshld` and `raishld` statement for statement,
including the odd ordering that charges fuel before deciding whether the
opcode does anything.

`usefuel` itself is at code 0x1356E and opens `subqw #3,%a3@` on
`tkclock[simcur]` (`CLK_STEP` = 3), refills from `cpuspd[]` indexed by the
drive part at tank + 11, doubles the refill when `tr_spcl[0]` (the Energy
Miser) is set, and then takes one off register 18 at tank + 88 — the whole of
the Macintosh audit's fuel table, in the same order.

`setdest` is at 0x150BE: `moveb #40,a0@(68)` (`CY_MOVE`), then
`simdrow[dir] * dist + tank@(93)` clamped to 0..63, then the column. The
direction tables are in the data hunk at offsets 4816 and 4848 and read
`{-1,-1,0,1,1,1,0,-1}` and `{0,1,1,1,0,-1,-1,-1}` — `operand.c`'s `simdrow`
and `simdcol`, here as 32-bit arrays.

### Whole modules, in the ST's order

This is the strongest evidence, and it is what rules out "similar game, new
code".

**`cansee.c`.** All six of its functions are present, consecutive, in the
source's order, and the module is followed — as on the ST — by `oprot.c`:

| `recon/omega/cansee.c` | ST text offset | Amiga code offset |
|---|---|---|
| `fldclip` | 0x18986 | 0x13814 |
| `stepto` | 0x189DA | 0x1384C |
| `stpline` | 0x18A36 | 0x13886 |
| `cansee` | 0x18B90 | 0x1399C |
| `tnkhere` | 0x18C3A | 0x13A18 |
| `calcdir` | 0x18CA6 | 0x13A72 |
| (`oprot.c` `oprot`) | 0x18D26 | 0x13AC2 |

Each one matches statement for statement. `fldclip` reads `*row`, clamps
below at 0 and above at 63, then does the same for `*col`. `stepto` steps
each axis independently by one. `cansee` calls `stpline(sr, sc, &r, &c, r2,
c2)` — passing the addresses of its own parameters — returns `-1` when
`r == r2 && c == c2`, then `btst #7` on `fldmap[r][c]` (`FM_TANK`) and
`cmpib #4` against `terrtyp[t]` (`TT_TREES`), with the loop never testing the
square it starts on, exactly as `cansee.c`'s comment says. `stpline` uses
`asr.l #1` for `dy >> 1` — the source form `cansee.c` pins by a byte, `>> 1`
and not `/ 2` — and calls `abs()` (code 0x22486) rather than inlining it.
`tnkhere` walks `simcpu.numtank`, calls `INVGet` with 23, 22 and 61 in that
order and returns `i`, or `-1`. `oprot` opens `moveb #16,a0@(68)`, then
guards on `a0@(98)` (weapon damage) `< 100`, `a0@(12)` (the weapon part) and
`a0@(88)` (fuel) — the ST's odd choice of the *weapon* to gate a *scanner*
rotation is on the Amiga too.

`tnkat.c`'s `tnkat` is separately at code 0x1412 and is distinguishable from
`tnkhere` exactly as `tnkat.c` describes: the same three `INVGet` calls, but
it returns `++i` and `0` for none. The Amiga compiler even hoists the
increment to the top of the loop body so the same register serves the return
value and the loop step.

**`rand.c`.** The whole module, in order, near the end of the code hunk:

| `recon/omega/rand.c` | ST text offset | Amiga code offset |
|---|---|---|
| `bonk` | 0x1584A | 0x281F6 |
| `dirto` | 0x158CA | 0x2825C |
| `rndinit` | 0x15956 | 0x282B8 |
| `rndterm` | 0x1596A | 0x282C2 |
| `rand` | 0x15972 | 0x282C4 |
| `clrscrn` | 0x159F4 | 0x28320 |
| `txtfgbg` | 0x15A22 | 0x28354 |

`bonk` turns the key click off, plays one note on voice `SV_C` = 2 at
`SND_FULL` = 127, idles five ticks (`addq.l #5`), silences the voice, idles
one more (`addq.l #6`), and turns the click back on — `rand.c`'s `bonk` call
for call. The only thing that changed is the pitch argument: `sndfrq.h`'s
`NOTE_E5` is 189, an ST YM2149 divider, and the Amiga passes 0x1533 = 5427, a
Paula sample period. Same statement, adapted constant. `dirto` returns 7, 1, 8, 5, 3, 4, 6, 2 and -1 in the
ST's order, comparing signs only. `rndinit` is one call and a store;
`rndterm` is a bare `rts`; `rand` is `if (n <= 1) return 0`, then
`seed = seed * 27941 + 1` (`move.l #27941,d1`) and
`(seed & 0x3fffffff) / ((0x3fffffff + n) / n)`.

**`clrscrn` and `txtfgbg` are the point.** `rand.c` records that these two
have no reference of any kind in the ST image — no absolute long, no
PC-relative anything — they are dead code the compiler emitted because the
source file declared them. They are in the Amiga binary too, in the same
place in the same module: 0x28320 calls `scrhigh()` and `scrwide()` and
passes `(0, 0, h, w, colour)` to `fillrec`, and 0x28354 computes
`txtclr = (bg << 4) + fg` and clears `txtgray`. Two functions nobody calls do
not survive a rewrite. They survive a recompilation of the same `.c` file.

A linker-built table of long-jump islands at code 0x1632E..0x16382 and
0x1938C.. confirms the identifications independently: the island at 0x16334
targets 0x282C4 (`rand`) and the island at 0x16364 targets 0x2825C (`dirto`),
adjacent in the island table in the same order they occupy in `rand.c`; the
island at 0x19398 targets 0x0ABA, which is `INVGet`; the island at 0x1938C
targets 0x22486, which is `abs`.

### The code generator is a third one

Not Alcyon C, and not whatever produced the Macintosh binary.

| | Atari ST (`OMEGA.PRG`) | Macintosh | Amiga (`tanc.ago`) |
|---|---|---|---|
| frame pointer | `link a6` | `link a6` | `link a5`, and omitted entirely where no local needs an address |
| globals | absolute long | A5-relative | **A4-relative small data**, base set by the startup |
| `int` | 16 bits | 16 bits | **32 bits** |
| locals, parameters | always in the frame | in the frame | **in registers**; callee-saves d4–d7/a2–a3 with `moveml` |
| immediate to memory | `move.w #4,-2(a6)` | `moveq #4,d0` then `move.w d0,-2(a6)` | used where the destination really is memory (`moveb #16,%a0@(68)`), otherwise `moveq #n,dN` into the register holding the variable |
| intra-module calls | `jsr abs.l` | A5 jump table | **PC-relative `bsr.w` / `jsr pc@()`**, with linker-inserted `jmp abs.l` islands for long range |
| 32-bit multiply, divide | — | — | helpers at 0x28718 and 0x28738 taking operands **in d0/d1**, not on the stack |
| arguments | pushed as words | pushed as words | pushed as longs (`pea`, `move.l`) |

`portab.h`'s `#define WORD short` does not survive the move: in the Amiga
build `WORD` parameters, locals and return values are 32 bits throughout, and
some `WORD` globals are too (`simdrow`, `simdcol` and `txtclr` are 32-bit
arrays/variables there). But not all of them — `tkclock[]` and `cpuspd[]` are
still 16-bit arrays, read with `movew` and indexed ×2. So the port's header
set is not simply "`WORD` became `int`", and exactly what it is has not been
settled.

One visible consequence of the optimiser: `calcdir` on the ST writes
`dir = DIR_E; dir++` as two instructions on the frame slot
(`move.w #2,-2(a6)` then `addq.w #1,-2(a6)`); the Amiga folds it to a single
`moveq #3,d4`. Same source, constant-folded.

**No compiler is named here.** `tanc.ago` carries no compiler or runtime
signature of any kind — no `Aztec`, `Manx`, `Lattice`, `SAS` or library
version string. `VERSION 24/4279.3` in the binary is in-game text (it belongs
with `OSI/CACD SYSTEM 2` / `DESIGN CONTROL MODULE`) and is on the ST too. The
traits above narrow the field but they do not identify a product, and this
document will not guess one. (`c/loop.ago`, incidentally, uses `link a6`
frames and was evidently built with something else again.)

---

## The two tile libraries that are not the ST's

Both were open questions when this document was first written; both are now
answered, from `recon/omega/`.

### `ALWAYS.TLB` — the ST added the horizontal scroll bar

Split both libraries the way `tlbread.c` does — the 10-byte `TLBHDR`, then
`tl_count + 1` **long** offsets (`LONG toffset[8][97]`, `commons.c`), then the
bodies — and the two line up entry for entry:

| | |
|---|---|
| tiles, ST / Amiga | 63 / 54 |
| byte-identical at the same index | 50 |
| differing at the same index | 35, 39, 44, 45 |
| in the ST only | 54..62 |

**The nine the Amiga lacks are one widget.** `dialog.h` names them:
`IMG_HTHUMB` is 54 with `IMG_NPHASE` 8 phases, so 54..61 are the eight
positions of a **horizontal scroll bar's thumb**, and `IMG_HTROUGH` is 62,
its trough. The thumb needs a tile per phase because it can sit on any
column; the vertical bar, which needs no sub-column phase, is `IMG_VTHUMB`
34 and `IMG_VTROUGH` 38 and is in both libraries. So the Amiga library is
the one from before the horizontal scroll bar existed.

**Three of the four differing entries are tiles the ST blanked.** `dlgbox()`
adds a state to a widget's tile — `IMG_ON` 1, `IMG_DIM` 2, `IMG_LIT` 3 — so
the short button at `IMG_SHORT` 42 owns 43, 44 and 45, and the vertical
trough at 38 owns 39. In the ST library entries 39, 44 and 45 are 12-byte
stubs, one row of one byte, drawing nothing; the Amiga has real art there (8
and 10 rows). `dlgbtn.c` explains why the ST could throw them away: it folds
`DF_DISABLED` and `DF_HILITE` into a single `hl = 1` and draws the tile plus
`IMG_ON`, so the `IMG_DIM` and `IMG_LIT` faces are never asked for. Entry 35,
the fourth, is `IMG_VTHUMB + 1`; the Amiga's is byte-identical to the ST's
entry 58, one of the new horizontal thumb phases.

Read together: the Amiga shipped the older library, and the ST's is the same
library with four unused faces emptied and the horizontal scroll bar
appended. Both carry the same 50 tiles in between, which is why every other
screen matches.

### `spindisk` — a second terrain set, which nothing opens

`spindisk` is a `TLBR` library of 96 tiles, `TERRAIN.TLB`'s exact size and
count, and every tile has the battlefield square's geometry: 16 rows, two
bytes wide, `TY_COPYB`. 69 of the 96 differ from `TERRAIN.TLB`, in their
pixels only. Rendered through this repository's `Scripts/Tile_reader.py`,
they are plainly the same terrain — forest, rock, water margins, roads — in
a different drawing: the clumps and edges are placed differently and some
squares use different colours. It is a second revision of the battlefield
art, not a different kind of file.

Nothing loads it. `TLoad()` appends `.TLB` to the name it is given
(`tload.c`), the startup sequence runs only `tanc.ago` and then `loop.ago`,
and the string `spindisk` appears nowhere in the Amiga executable or in
`recon/omega/`. The name is AmigaDOS's own for a drive-spinning utility, so
the likeliest reading is that a working copy of the tile set was written over
a file of that name and left on the release disk. Which revision came first
is not established.

## The Amiga disc was played on; the others were not

Four of this disc's differences from the ST are the same difference, and it
is not a platform difference at all: somebody used this disc.

* `USER.UID` holds a registered employee.  The ST's and the Macintosh's hold
  none -- 22 and 512 bytes of zero respectively.
* `user/VIPER.DSN` is the only design file in this repository, of 71 across
  all three platforms, whose `cybpass` access code is set, and it is
  byte-for-byte this disc's own employee password.  (The code itself is not
  reproduced here.  It is a real person's, and this repository is public.)
  `edopen()` therefore opens that design for that employee and nobody else.
* `user/VIPER.SYM` exists on no other disc.  `authscr.c` writes a `.SYM`
  beside a design when the design is *authorized*, so VIPER was taken through
  the authorization screen here.
* `user/ORIENTAT.SIM` carries one fought battle, four `VIPER`s on `SMALL`, as
  decoded above.

Taken together: the employee designed or edited `VIPER` on this disc, locked
it with their password, authorized it, set four of them against each other on
the small battlefield and ran one battle -- and the disc was imaged in that
state.  Nothing here reflects on the Amiga release; the ST and Macintosh
images are simply unplayed copies.  It does explain why so much of `user/`
differs from the ST's: that directory is a player's, not a publisher's.

## What could not be determined

* **Which compiler.** See above: no signature, so no name. The register
  conventions, the A4 small-data model, the PC-relative call sequence and the
  d0/d1 arithmetic helpers are recorded so that somebody who can match them
  against period Amiga C runtimes can finish the job.
* **The type model of the port.** `WORD` is 32-bit in some places and 16-bit
  in others (`simdrow` versus `tkclock` and `cpuspd`). Whether the port
  edited `portab.h`, edited the declarations, or used a second header set is
  unknown.
* **Screen geometry.** The Amiga uses the ST's tile libraries byte for byte
  but half the ST's font height. Nothing here establishes the Amiga's screen
  mode, how the tiles are unpacked to the Amiga's bitplanes, or how the two
  facts are reconciled. The tile loader was not read.
* **`.CTL` versus `.TLB`.** The Macintosh disk carries both sets; the Amiga
  disk carries only `.TLB`, and those are the ST's. That is consistent with
  the Macintosh report's unproven reading that `.CTL` is the inherited ST art
  — but it is a consistency, not a proof, and the Macintosh loader question
  stays open.
* **`c/loop.ago`.** Read only far enough to see that it opens a console and
  prints `Please re-boot your system.`, and that it was built by a different
  compiler from `tanc.ago`.
* **The rest of the executable.** Of 167,588 bytes of code, this audit read
  `cansee.c`'s six functions, `oprot`, `tnkat`, `rand.c`'s seven, `opval`,
  `usefuel`, `setdest`, `lowshld`, `raishld`, `tnkmove`'s head, three runtime
  helpers and the startup. Everything else — the editor, the parser, the UI,
  the sound, the file layer, the rest of the opcode table — is unread. Given
  how completely the routines above matched, `recon/omega/` is where to read
  them from and the Amiga address is where to check them.
* **`USER/ORIENTAT.SIM`'s five bytes**, and whether the Amiga `USER.UID`
  format is the ST's with a record filled in or a different layout.
* **Who wrote the `IRAK` blocks.** The boot block identifies itself as the
  Lamer Exterminator, which explains the `LAMER!` block. The `IRAK` tag and
  the XOR-with-block-offset pattern are recorded here as what they are; this
  document does not attribute them to a named program.

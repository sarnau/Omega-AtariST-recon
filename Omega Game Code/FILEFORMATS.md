# File formats

Every format below is read out of the byte-identical C reconstruction in
[`../recon/omega/`](../recon/omega/); the C file names are the citations,
and each format's reader and writer are named. Multi-byte values are
Motorola big-endian, with **one exception**: the length word in a `.TNK`
header, which the C assembles byte by byte little-endian.

All file work goes through `fileact(disk, name, mode, proc, retry)` and
`fileproc(disk, name, mode, proc)` (`fileact.c`), where `proc` is a small
callback given the open handle. `disk` is `DISK_SYSTEM` (0), `DISK_OPS`
(1, the Operations disk) or `DISK_USER` (2, the player's ID disk).

The readers in [`../Omega_Python/omega_sim/data/file_readers.py`](../Omega_Python/omega_sim/data/file_readers.py)
and [`../Scripts/`](../Scripts/) were checked against the C; the places
where they differ are noted at the end.

## Summary

| Extension | Written by | Read by | Contents |
|---|---|---|---|
| `.DSN` | `wrtdsn.c` | `edcmds.c` `rdcyb` | a design: chassis, password, program source |
| `.CAP` | `edinsdel.c` `wrtsrc` | `editscr.c` `rdsrc` | a capsule: plain text |
| `.TN` / `.TNK` | `prserr.c` `wrttnk` | `ldtnk.c`, `rdtnk.c` | an authorized tank: chassis + p-code |
| `.SYM` | `wrtsym.c` | `rdsym.c` | its symbol table |
| `.SIM` | `wrtsim.c` | `rdsim.c`, `rdsim2.c` | a line-up: `struct simcpu`, 272 bytes |
| `.SIP` / `.EIP` | `rstbatl.c` `wrtbatl` | `rdbatl.c` | a battle in progress |
| `.FL` / `.FLD` | `tedctl.c` `tefldwr` | `rdfld.c` | a 64×64 battlefield, 4096 bytes |
| `.BLK` | `tedctl.c` `teblkwr` | `tedctl.c` `teblkrd` | forty 5×5 terrain blocks, 1000 bytes |
| `.TLB` | — | `tlbread.c`, `tload.c` | a tile library |
| `.BTX` | — | `txtres.c`, `btxtext.c` | a text resource |
| `.FON` | — | `ldfont.c` | the font, 2048 bytes |
| `.DAT` | — | `prserr.c`, `rdnsyn.c`, `butinit.c`, `rdscan.c` | the parse, panel and scanner tables |
| `.IBM` | — | `grpmem.c` `grpappf` | a sound sample |
| `.UID` | `imprint.c` `wrtuid` | `iddisk.c` | the user record, 20 bytes |
| `DISK.CFG` | — | `dlgtone.c` | one byte |

## .DSN — a design

`wrtdsn()` writes four fields and then the text, as four separate calls:

```c
return (Fwrite(fh, cybdsgn.cybname, sizeof(cybdsgn.cybname)) == ...
     && Fwrite(fh, cybdsgn.cybpart, ...)
     && Fwrite(fh, cybdsgn.cybspcl, ...)
     && Fwrite(fh, cybdsgn.cybpass, ...)
     && wrtsrc(fh));
```

| Offset | Size | Field |
|---|---|---|
| 0 | 9 | `cybname` — the design's name |
| 9 | 5 | `cybpart` — class, fuel cells, drive, weapon, scanner, as indices into `parts[]` |
| 14 | 9 | `cybspcl` — the nine special-item flags |
| 23 | 9 | `cybpass` — **the author's password**, copied from `usrrec.ur_pass` when the design is created |
| 32 | … | the program source, `\r\n` line endings |

There is no validation beyond short reads. The password is checked
*outside* the reader, in `edopen()` (`edcmds.c`): a design whose
`cybpass` does not match the logged-in employee's is refused with the
copy-protection box and the design is dropped.

## .CAP — a capsule

Plain text, no header. `wrtsrc()` (`edinsdel.c`) turns the editor's bare
`\n` into `\r\n` and a soft word-wrap mark into a single space, writing
512 bytes at a time. `rdsrc()` (`editscr.c`) deletes **every byte above
126 and every byte below 32 that is not `\n` or tab**, which is how the
`\r` disappears again. The shipped capsules use bare `\n` and load
identically. A capsule may be at most `EDLEN_CAPSULE` = 4096 characters.

## .TN / .TNK — an authorized tank

Written by `wrttnk()` (`prserr.c`): a 128-byte header, zeroed first, then
the compiled program.

| Offset | Size | Field |
|---|---|---|
| 0 | 2 | never written; `ldtnk` forces them to zero before checksumming |
| 2 | 5 | the five chassis choices → `tr_part[]` |
| 7 | 9 | the nine special-item flags → `tr_spcl[]` |
| 16 | 2 | the file's total length, including the header — **little-endian** |
| 18 | 1 | the checksum byte |
| 19 | 1 | version, must be 1 |
| 20 | 108 | zero |
| 128 | length − 128 | the p-code program, ending in the four zero bytes `authscr.c` appends |

```c
hdr[16] = len;
hdr[17] = len >> 8;
hdr[19] = 1;
for (i = cksum = 0, p = hdr; i < 128; i++) cksum += *p++;
...
hdr[18] = -cksum;
```

So the whole file sums to 0 mod 256. `ldtnk.c` re-checks it with bytes 0
and 1 forced to zero — which works only because the writer leaves them
zero — and refuses a file whose version is not 1 ("Wrong version of tank
file") or whose sum is not zero ("Bad checksum on …"). It also refuses a
tank that would not fit the work pool.

`rdtnk.c`, the reloader for a saved battle, is different: it seeks to 16,
takes the length, checks it against the block size the `.SIP` recorded
("The tank has changed since the file was saved."), and reads the program
from offset 128. It checks neither the version nor the checksum.

`.TN` files are the O.S.I. tanks on the Operations disk; `.TNK` files are
the player's, next to the `.SIM` that names them.

The special-item bytes are not limited to 0 and 1 — `OGRE.TN` carries 4,
7 and 9 — and the game only ever tests them for non-zero. What a value
other than 1 was meant to mean is not determined by the C. Nor is the
purpose of header bytes 0–1.

## .SYM — the symbol table

Written by `wrtsym.c` when a tank is authorized, and only if the `.TNK`
write succeeded; read by `rdsym.c` for a test run.

| Part | Size | Content |
|---|---|---|
| byte 0 | 1 | the **user-variable** count (the C's `numlbl`) |
| byte 1 | 1 | the **label** count (the C's `numvar`) |
| offsets | (labels + 1) × 2 | the labels' p-code offsets, ascending, closed by the program length |
| names | variables × 14 | one NUL-padded name per user variable, in slot order |
| names | labels × 14 | one per label, in offset order |

If no label sits at offset 0, a synthetic `"START"` entry is written for
it. The two counts are the other way round from the names the
reconstruction gives them: `numlbl` is the user-variable count and `numvar`
the label count, as `wrtsym.c`, `shwcode.c` and `varshow.c` all use them.
The names are this project's own — the shipped binary is stripped — and are
kept because every earlier note and the Ghidra database use them for those
addresses; `commons.h` and `rdsym.c` now say what each one holds.

`simstrt.c` refuses a test run or an evaluation when the tank has no
`.SYM`.

## .SIM — a line-up

`struct simcpu` (`commons.h`), 272 bytes, written and read whole
(`wrtsim.c`, `rdsim.c`, `rdsim2.c` — the second exists only because two
callers open the file in a different mode).

| Offset | Size | Field |
|---|---|---|
| 0 | 1 | `numtank`, the roster size (signed) |
| 1 | 1 | pad |
| 2 | 1 | `numbatl`, **battles fought so far** — not the number to run |
| 3 | 1 | pad |
| 4 | 135 | `tanknam[15][9]`, the roster; slot 0 is the primary tank |
| 139 | 15 | `tkteams[15]`: team in the low nibble (0, 1 or 2), place within the team in the high nibble |
| 154 | 9 | `fldname`, the battlefield's name |
| 163 | 2 | `strty`, the two teams' HQ start rows (0 = none) |
| 165 | 2 | `strtx`, their columns |
| 167 | 105 | `tkranks[15][7]`, how often each tank finished in each of seven places |

How many battles to run is not in the file: it is `nbattle`, set on the
battle screen, or `RS_NEVAL` = 10 for an evaluation (`runsim.c`).
`savesim.c` numbers each team's tanks 1, 2, … in roster order and clears
`tkranks` and `numbatl` before writing; `loadsim.c` throws the place
nibble away on load and zeroes the whole image if the read fails.

## .SIP / .EIP — a battle in progress

Written by `wrtbatl()` (`rstbatl.c`), read by `rdbatl.c`. `.SIP` is a
simulation, `.EIP` an evaluation.

| Order | Size | Content |
|---|---|---|
| 1 | 272 | `simcpu` |
| 2 | 4096 | `fldmap`, **with the tank bit still set** on occupied squares |
| 3 | 48 | `simstat` (`wrtstat.c` / `rdstat.c`) |
| 4 | 2 + 170, per tank | a big-endian word giving the tank's whole block length, then its 170-byte `struct tnkrec` |
| 5 | 4 | `curtank`, `batltot`, `batlcur`, `usrrec.ur_clr` |

Total: 4420 + 172 × `numtank` bytes.

**The programs are not in the file.** Only the 170-byte record is saved;
`resume.c` reloads each tank's `.TNK` (or `.TN` for an evaluation's
opponent) through `rdtnk`, which checks the block length against the
recorded word.

`tr_pc` and the eight `tr_seg[]` entries point into `tr_mem` while a
battle runs, but are stored as **offsets from `tr_mem`**: the writer
subtracts the base and puts it back afterwards, the reader adds it
(`tnkrec.h`).

The trailing clearance byte is checked on resume: an `.EIP` whose
clearance is not the current employee's is refused with the
copy-protection box ("Security Breach / Illegal Cybertank"). A `.SIP` is
not graded and skips the test.

## .FL / .FLD — a battlefield

4096 bytes, row-major: `fldmap[y][x]` is byte `y * 64 + x`. Read whole by
`rdfld()`, written whole by `tefldwr()`.

Each byte is a terrain code 0…95, indexing TERRAIN.TLB directly, with
`FM_TANK` (0x80) set while a tank stands on the square — or, in the
battlefield editor, while the square is marked. `rdfld` does **not** clear
that bit; `fldclr()` does, from `ldfld()` and from the editor's load. A
map embedded in a `.SIP` keeps it.

The terrain classes are `terrtyp[]` (`operand.c`) — see [SIM.md](SIM.md).
The codes the simulation writes itself are `TR_CRATER` 79, `TR_STUMPS`
80, `TR_BLAST` 81, `TR_EDGE` 82, `TR_HQ` 83, `TR_HQRUIN` 84 (`tile.h`).

`.FL` is the extension on the Operations disk, used by the clearance
evaluation; `.FLD` is the player's, in the `.SIM` file's own folder. The
format is the same.

Saving from the editor is the one place a map is validated: it must have
thirty squares a tank could start on, or "Invalid Battlefield! / Must have
thirty spaces for tanks." (`tefile.c`).

## .BLK — the editor's blocks

1000 bytes, read and written whole (`teblkrd`, `teblkwr`): **forty blocks
of 25 bytes**, each a 5×5 grid of terrain codes, row-major. An empty cell
is −1 (0xFF); clearing a block memsets its 25 bytes to −1. No `.BLK` file
ships with the game.

## SCANTBL.DAT

Exactly 1024 bytes, read into the first kilobyte of the memory pool
(`rdscan.c`).

| Offset | Size | Content |
|---|---|---|
| 0 | 80 | 40 big-endian words, indexed `angle * 8 + heading`: the offset of that ray stream, counted from byte 80 |
| 80 | 944 | the streams: four-byte records of signed deltas `(dRow, dCol)` for each end of the scan line |

`angle` is the `SCANANGLE` register, 1…4 for the scanner's four arcs;
**row 0 is the obstruction detector**, which always walks three steps
(`doscan.c`). A record whose first byte has the high nibble 8 is not a
delta but a restart: the stream continues at `base + (byte & 15)`.

## SYNTAX.DAT

1364 bytes, read in two pieces by `rdsyntx()` (`prserr.c`):

| Offset | Size | Content |
|---|---|---|
| 0 | 952 | the syntax bytes |
| 952 | 412 | 206 big-endian word offsets into them — 205 usable entries, since the walker needs `[idx + 1]` |

An entry is a run of two-byte pairs; the byte alphabet is in
[COMPILER.md](COMPILER.md).

## NEW_SYN.DAT

1024 bytes (`syntax.h`, `rdnsyn.c`):

| Offset | Size | Content |
|---|---|---|
| 0 | 218 | 109 big-endian word offsets — one per opcode plus one past the last |
| 218 | 806 | each statement's token text, offsets counted from here |

Statement *op* runs from `txt[ofs[op]]` to `txt[ofs[op + 1]]`. In the
shipped file the last offset is 662, so 144 bytes are unused. The opcode
numbers here are `SYNTAX.DAT`'s and `optab[]`'s, so the two data files
must match the binary.

## BUTTONS.DAT

2048 bytes (`buttons.h`, `butinit.c` `rdbut`):

| Offset | Size | Content |
|---|---|---|
| 0 | 904 | 226 index entries of `{UWORD code; UWORD off;}` |
| 904 | 1144 | the records; record *i* runs from `text[off[i]]` to `text[off[i+1]]` |

`code` is a *butword* — the menu path to the record. A record's first two
bytes are its type and argument: 60 a variable page, 70 a `NEW_SYN.DAT`
preview, 252 "enter this statement", anything else a panel of *type* rows
by *argument* columns whose labels follow.

## .BTX — a text resource

`text.h` and `txtres.c`; the magic is `'TEXT'`.

| Offset | Size | Field |
|---|---|---|
| 0 | 4 | `th_magic`, `'TEXT'` |
| 4 | 4 | `th_reserved` — the absolute offset where the last string ends, which is the file's length |
| 8 | 2 | `th_flags` — never read by any code |
| 10 | 2 | `th_count` |
| 12 | count × 4 | big-endian long offsets, absolute from the start of the file |
| … | … | the strings, **not** NUL-terminated: a string's length is the difference between its offset and the next |

`btx_text(group, id, buf)` (`btxtext.c`) refuses an id outside
0…`th_count` with `Error("invalid text id (%d,%d/%d)")`. The loader's
offset buffer is 560 bytes, so at most 140 entries.

| File | Bytes | Entries | Loaded by |
|---|---:|---:|---|
| `MESSAGES.BTX` | 8034 | 87 | `mainscr.c` |
| `ERRORS.BTX` | 1222 | 24 | `authscr.c` |

`btxres.h` names the entries: the 24 compiler errors, and for MESSAGES
the banner, the greetings, 22 news items, 11 memos and 46 mottoes.

## .TLB — a tile library

`tile.h`, `tlbread.c`, `tload.c`. See [GRAPHICS.md](GRAPHICS.md) for the
tile formats themselves.

| Offset | Size | Field |
|---|---|---|
| 0 | 4 | `tl_magic`, `'TLBR'` |
| 4 | 4 | `tl_size`, the file's own length |
| 8 | 2 | `tl_count`; **negative marks a Huffman library** |
| 10 | (count+1) × 4 | big-endian long offsets, relative to the end of this table; the first is 0 and the last is the body length |
| … | … | the bodies, each an 8-byte `TILEHDR` and its data |

`Tlbread()` rejects a bad magic ("Tile library invalid at header.") and a
short offset table ("Tile library read error on offsets"). It then
reserves an `(n+1)`-word size table at the head of the group image and
adds its length to every offset, so `toffset[group][i]` is measured from
the start of the group, not the file.

**At most 96 tiles**: every size array in the loader is `[97]`, as is
`toffset[][97]`. TERRAIN.TLB, with exactly 96, sits on the ceiling.

The Huffman branch exists but cannot run: `dbbase`, the decode buffer, is
never allocated anywhere in the image, the decode table is never loaded,
there is no `TABLE.DEC` on any disk, and all 19 shipped libraries have a
positive count.

| File | Bytes | Tiles | | File | Bytes | Tiles |
|---|---:|---:|---|---|---:|---:|
| ALWAYS.TLB | 7012 | 63 | | POSIT.TLB | 5154 | 14 |
| TERRAIN.TLB | 13454 | 96 | | PROMO.TLB | 7850 | 2 |
| TANKS.TLB | 5110 | 45 | | CHASSIS.TLB | 2886 | 1 |
| OMEGA.TLB | 29034 | 9 | | MAINSCR.TLB | 1694 | 1 |
| SPLASH.TLB | 21046 | 80 | | SIMULAT.TLB | 2114 | 1 |
| START.TLB | 15112 | 4 | | TEAM.TLB | 2712 | 1 |
| CREDITS.TLB | 11564 | 2 | | TEREDIT.TLB | 6872 | 9 |
| EDIT.TLB | 2154 | 6 | | DUP.TLB | 2640 | 1 |
| COMBAT.TLB | 3984 | 3 | | IOBOX.TLB | 2294 | 3 |
| DEBUG.TLB | 2560 | 2 | | | | |

343 tiles in all; `tl_size` equals the file size in every one.

## .FON — the font

2048 bytes, read in two pieces by `rdfont()` (`ldfont.c`):

| Offset | Size | Content |
|---|---|---|
| 0 | 1536 | 96 glyphs of 16 rows, one byte each — ASCII 0x20…0x7F |
| 1536 | 512 | 32 more glyphs, for the control codes 0x00…0x1F — **optional** |

The first read must succeed; the second may fail, and only sets `fontext`
if it does. A glyph's byte is one 8-pixel row, bit 7 leftmost. Character
*c* maps to glyph `c - 32`, or `c + 96` for `c < 32` when the extension
was loaded, and to glyph 0 otherwise. `fontdat[]` also has a built-in
copy compiled into the binary, so the game draws text even with no file.

`OMEGA.FON` is the only one, loaded once by `main()`.

## .IBM — a sound sample

No format-specific reader: `grpload()` appends the file verbatim into
group memory. The layout is determined by the player,
`play_sound_effect()` (`sndplay.c`):

| Offset | Size | Field |
|---|---|---|
| 0 | 2 | the sample rate in Hz; the YM timer period is `(614400 + rate/2) / rate`, and `rate / 200` is the byte "unit" the start offset and duration are counted in |
| 2 | 4 | the sample length in bytes |
| 6 | that many | the sample data |

All seven shipped files satisfy `6 + length == file size`:

| File | Rate | Length |
|---|---:|---:|
| COLLIDE.IBM | 8300 | 2080 |
| ENGINE.IBM | 7000 | 339 |
| EXPL_2.IBM | 8000 | 8664 |
| LASER1.IBM | 7000 | 946 |
| LASER2.IBM | 7000 | 1505 |
| TERMINA.IBM | 7000 | 242 |
| WIN_LOOP.IBM | 9000 | 20416 |

The sample encoding below that header is not visible in the C — the
playback loop is hand-written assembler (`sndplay2.s`).

## USER.UID — the user record

`USRREC` (`user.h`), 20 bytes, written whole by `wrtuid()` and read whole
by `iddisk.c`:

| Offset | Size | Field |
|---|---|---|
| 0 | 1 | `ur_clr`, the clearance level 1…10 |
| 1 | 9 | `ur_name`, the employee name |
| 10 | 10 | `ur_pass`, the password |

There is no retina pattern in the record: the retina scan is an animation
(`retscan.c`), and the login check is the password, compared without
regard to case. An all-zero name means the disk has not been imprinted.

In floppy mode the file is literally `USER.UID`, looked for on drives A, B
and C in turn; in hard-drive mode it is `<name>.UID` picked through the
file selector, and a new user's folder is populated from `PROTO.USR`
(`imprint.c`).

The shipped `USER.UID` is **22 bytes**, all zero. The C reads and writes
only the first 20; why the file is longer is not determined.

## DISK.CFG

One byte, read into `hdmode` by `fileio_read_disk_config()` (`dlgtone.c`),
once, from `main()`. Zero is floppy mode; anything else is hard-drive
mode, in which the game never asks for a disk to be inserted and the ID
record is found through the file selector. Nothing in the binary writes
this file. The shipped one is `0x00`.

## Where the Python readers differ from the C

- **`.SYM` header bytes.** `file_readers.py` reads them as
  `nvar, nlab = data[0], data[1]`, which is semantically right — byte 0
  really is the variable count — and is the opposite of the C's own
  identifier names. The C's names are the trap, not the Python.
- **`.TN` bytes 0–1** are called a password in the Python. The C
  establishes only that they are written as zero and excluded from the
  reader's checksum.
- **`load_scantbl`** does not document the index (`angle * 8 + heading`,
  angle 0 being the obstruction detector) or the `0x8n` restart escape;
  `Scripts/SCANTBL_DAT_reader.py` does handle the escape.
- **`load_font`** reads 2048 bytes as one block. The game accepts a
  1536-byte font and simply has no control-code glyphs.
- **`load_battlefield`** masks the tank bit off inside the reader. In the
  C that masking is `fldclr()`, called after the load — and a `.SIP`'s
  embedded map keeps the bit.
- **`BUTTONS_DAT_reader.py`** walks the index by position and ignores the
  `code` word, which is enough for a dump but not for reproducing the
  panel's navigation.
- Nothing in the Python covers `.SIP`/`.EIP`, `.BLK`, `.IBM`, `USER.UID`,
  `DISK.CFG` or `.CAP`.

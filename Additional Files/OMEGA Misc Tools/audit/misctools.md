# Audit: OMEGA Misc Tools / misctools

Six community artefacts from the 1990s — `varenum.c`, `omega.v`, `rdtxt.c`,
`mkfon.c`, `rem80.c`, `strul.c` — audited claim by claim against `recon/omega`,
the reconstruction that rebuilds OMEGA.PRG byte for byte. The reconstruction
decides; the tools are read-only evidence.

## Summary

| artefact | claims | AGREES | DIFFERS | UNVERIFIABLE | notes |
|---|---|---|---|---|---|
| `varenum.c` | 5 | 5 | 0 | 0 | 1 |
| `omega.v`   | 5 | 5 | 0 | 0 | 0 |
| `rdtxt.c`   | 11 | 10 | 1 | 0 | 2 |
| `mkfon.c`   | 8 | 2 | 5 | 1 | 1 |
| `rem80.c`   | 3 | 2 | 1 | 0 | 1 |
| `strul.c`   | 2 | 0 | 1 | 1 | 0 |

The headline results:

* **The 0xB1 question is settled: `varenum.c` is not off by one.** A system
  register's p-code operand byte is `0x80 | (VAR_SYS + n)` = `0xB0 + n`
  (`ptokstr.c:127`, `tnkrec.h:104`), so register 1 — SCANDIR, the first entry in
  `omega.v` — is operand 0xB1 exactly. The tool numbers operand bytes, not
  register indices; that is a different indexing, correctly done, not an error.
* **`omega.v` is a perfect match for `tnkrec.h`.** 51 of its 58 names equal the
  `R_*` register they land on, and the other seven are `SVxx` placeholders whose
  hex digits are precisely the operand byte of the unnamed register they stand
  for. Zero discrepancies.
* **`rdtxt.c` has the BTX format right**, including the 12-byte header, the
  big-endian longs, the absolute offsets and the second long being the total
  file length (confirmed on all 14 shipped BTX copies). Its one divergence is a
  reading, not a bug: it treats the header's last four bytes as one count where
  the original has a flags word and a count word.
* **`mkfon.c` does not build a font OMEGA can load.** It writes 12 bytes per
  glyph in `ofon.txt`'s order; `ldfont.c` reads 16 bytes per glyph in character-code
  order, 96 glyphs then 32 more. `fldtools/omega.fon` (1536 bytes) is a
  12-byte-per-glyph font and shares none of its 96 glyphs with the game's
  2048-byte OMEGA.FON.

Truth sources used: `recon/omega/tnkrec.h`, `recon/omega/ptokstr.c`,
`recon/omega/operand.c`, `recon/omega/txtres.c` (`varword`, `cmdtab`),
`recon/omega/shwcode.c`, `recon/omega/text.h`, `recon/omega/btxres.c`,
`recon/omega/btxtext.c`, `recon/omega/ldfont.c`, `recon/omega/drwchar.c`,
`recon/omega/dsgscr.c`, `recon/omega/rdtnk.c`, `recon/omega/prserr.c`.

---

## 1. `misctools/varenum.c` — the system-variable numbering

`varenum` prints `#define <name> 0x<nn>` for each line of `omega.v`, starting the
counter at 0xB1.

### The encoding, from the original

`ptokstr.c:127`, inside `pemit()`, is the whole answer:

```
code = memchr(varword, NSYSVAR, idx) + (128 | VAR_SYS);
```

`VAR_SYS` is 48 (`tnkrec.h:104`), so `128 | 48` = **0xB0**, and `memchr` here is
Origin's — it returns an **index**, not a pointer (`mem.c:41-52`). The index it
returns is the register number: `varword[n]` is the `cmdtab` entry for system
register *n* (`txtres.c:111-122`). So

> **operand byte = 0xB0 + register number.**

The decoder agrees: `operand.c:295-301` takes a byte with bit 7 set, masks it to
seven bits, and reads `tr_reg[v - VAR_SYS]` when `v >= VAR_SYS` — `0xB1 & 0x7f`
is 49, 49 − 48 = 1 = `R_SCANDIR`. `ptokstr.c:19` states the same thing in words:
"a system register (varword index + 176)", and 176 is 0xB0.

| # | claim in `varenum.c` | verdict | evidence — tool | evidence — truth |
|---|---|---|---|---|
| 1 | The system variables carry consecutive numbers, one per `omega.v` line | AGREES | `varenum.c:21` — `i++` per line | `ptokstr.c:127` — the operand is a register index plus a constant, so consecutive registers give consecutive operands |
| 2 | **The first one is 0xB1** | AGREES | `varenum.c:16` — `i=0xB1` | `0x80 \| (VAR_SYS + 1)` = `0xB0 + 1` = 0xB1, with `VAR_SYS` 48 (`tnkrec.h:104`) and register 1 = `R_SCANDIR` (`tnkrec.h:34`). `omega.v:1` is `ScanDir`. **Not an off-by-one** |
| 3 | The number is the value that appears *in a program*, not a register index | AGREES | the tool's own words, "their unique numbers"; the `#define`s it emits are meant to be matched against .TNK bytes | `ptokstr.c:127` emits it into `pcode[]`; `operand.c:295` reads it back out of the p-code stream. A register *index* would be 1..58; the tool's 0xB1..0xEA is the operand form |
| 4 | 58 entries span 0xB1..0xEA with no wrap in an `unsigned char` | AGREES | `varenum.c:11,16,21` | 0xB0 + 58 = 0xEA; `tnkrec.h:91` — `R_ALLYHQY` is register 58, the last a program can name. `NSYSVAR` is 59 (`tnkrec.h:101`), counting register 0 |
| 5 | Every line of `omega.v` maps to exactly one number | AGREES | `varenum.c:17-23` | one `varword[]` slot per register (`txtres.c:111-122`, 59 entries) |
| — | *(gap)* it never emits 0xB0 | note | the counter starts at 0xB1 | Operand 0xB0 is register 0, `R_UNUSED0` — "never read or written by name" (`tnkrec.h:33`), and `varword[0]` is 0 (`txtres.c:112`). Nothing is lost; `omega.v` simply starts at register 1 |

**Why 0xB1 looks like an off-by-one and is not.** Registers 0..58 are the system
variables and `varword[0]` is a null entry, so a table that starts at register 1
"skips" a slot. But `omega.v` is not a register table — it is a table of operand
bytes, and 0xB1 is the first operand byte that names anything. Had the tool
started at 0xB0 it would have been wrong by one in the other direction.

---

## 2. `misctools/omega.v` — the register name table

58 lines, one per system register. Byte-for-byte identical to
`distnk/omega.v` (`diff` reports no difference); that copy is another agent's
subject and is not discussed here.

Checked mechanically against `recon/omega/tnkrec.h`'s `R_*` constants, pairing
`omega.v` line *i* with register *i*:

| # | claim in `omega.v` | verdict | evidence — tool | evidence — truth |
|---|---|---|---|---|
| 1 | There are 58 nameable system registers | AGREES | 58 lines | `tnkrec.h:34-91` — `R_SCANDIR` 1 … `R_ALLYHQY` 58; `NSYSVAR` 59 includes register 0 (`tnkrec.h:101`) |
| 2 | Line *i* is register *i* (`ScanDir` = 1) | AGREES | `omega.v:1` … `omega.v:58` | `tnkrec.h:34` … `tnkrec.h:91`. **51 of the 58 names equal the `R_*` register name exactly**, case aside |
| 3 | Seven slots have no program-visible name | AGREES | `omega.v:2,3,12,20,21,27,40` are `SVB2 SVB3 SVBC SVC4 SVC5 SVCB SVD8` | `tnkrec.h:26-28` — "an unnamed slot (0, 2, 3, 12, 20, 21, 27, 40) is one only the simulator writes"; `txtres.c:112-118` has 0 in exactly those `varword[]` positions. The tool's set is that set minus register 0, which it does not list at all |
| 4 | Each placeholder's hex digits are its own operand byte | AGREES | `SVB2` ↔ register 2, `SVD8` ↔ register 40 | 0xB0 + 2 = 0xB2, 0xB0 + 3 = 0xB3, 0xB0 + 12 = 0xBC, 0xB0 + 20 = 0xC4, 0xB0 + 21 = 0xC5, 0xB0 + 27 = 0xCB, 0xB0 + 40 = 0xD8. **All seven match.** The author knew the operand encoding and named the gaps after it |
| 5 | The spelling of a named register is the spelling a program uses | AGREES | e.g. `ObstacleDist`, `AllyEnemyDir`, `CopyEnemyDist` | `txtres.c:65-89` `cmdtab[]` holds OBSTACLEDIST, ALLYENEMYDIR, COPYENEMYDIST; `txtres.c:111-122` `varword[]` points each register at its entry. `omega.v` is case-folded (the parser upper-cases every token at `ptokniz.c:55-56`) but letter-for-letter identical |

What the reconstruction adds that `omega.v` could not: the seven unnamed
registers now have meanings rather than placeholders — `R_SCANRANGE` (the
scanner's range, 20/35/50), `R_SCANANGLE` (1..3 by part, 4 the widest),
`R_ENEMYTYPE`, `R_TANKDESTX`/`R_TANKDESTY` (where a move is heading),
`R_TANKWEAPON`, `R_WINS` (battles survived, kept across battles) —
`tnkrec.h:35-73`.

---

## 3. `misctools/rdtxt.c` — the BTX text format

The format is `TEXTHDR` (`text.h:7-12`) plus a long offset per string plus the
string bodies. `btxres.c:36-47` loads one; `txtres.c:26-48` reads it;
`btxtext.c:30-57` pulls one string out.

| # | claim in `rdtxt.c` | verdict | evidence — tool | evidence — truth |
|---|---|---|---|---|
| 1 | The file opens with the four ASCII bytes `TEXT` | AGREES | `rdtxt.c:48-57,59-62` | `txtres.c:24,34` — `#define TEXT_MAGIC 0x54455854L`, compared against `hdr.th_magic`; `text.h:8` |
| 2 | The header is 12 bytes: the signature and two 32-bit fields | AGREES | `rdtxt.c:104` — `4 + sizeof(ULONG)*(2+strcnt)` | `text.h:7-12` — `LONG + LONG + WORD + WORD` = 12; `txtres.c:37` adds exactly `12` to group memory; `btxtext.c:47` skips `12` before the offset table |
| 3 | Multi-byte values are big-endian | AGREES | `rdtxt.c:25-46` — `getULONG`/`putULONG` reverse the bytes | 68000 host; `txtres.c:33` reads the struct raw |
| 4 | The second long is the **total file length** | AGREES | `rdtxt.c:104,114,116` builds it as 12 + 4·n + Σ string lengths; `rdtxt.c:154` uses it as the end of the last string | `btxtext.c:49-50` — `len = hdr.th_reserved - start` for the final string. Checked on all 14 shipped copies: ERRORS.BTX `th_reserved` = 1222 = its size; MESSAGES.BTX = 8034 = its size. (`btxtext.c:11-12` calls it "the body length"; it is the whole file's length, which the offsets being absolute requires) |
| 5 | **The third long is the string count** | DIFFERS (reading, not bytes) | `rdtxt.c:117,144` | The original's header has two 16-bit fields there, `th_flags` then `th_count` (`text.h:10-11`); `txtres.c:40` and `btxtext.c:43-44,49` use `th_count` alone. Reading the pair as one 32-bit count is only right because `th_flags` is 0 — which it is in every shipped BTX (verified on all 14). A file with a non-zero flags word would make `rdtxt` read a count in the millions |
| 6 | One 32-bit offset per string follows the header | AGREES | `rdtxt.c:118-122,147-153` | `txtres.c:40-44` — `n = hdr.th_count << 2`, read and appended |
| 7 | The offsets are absolute, measured from the start of the file | AGREES | `rdtxt.c:105` starts `addr` at the header-plus-table size | `btxtext.c:55` — `group_get_ptr(group) + start`, the group holding the file from byte 0. Verified: ERRORS.BTX offset[0] = 108 = 12 + 4·24, MESSAGES.BTX offset[0] = 360 = 12 + 4·87 |
| 8 | String *i*'s length is `offs[i+1] − offs[i]`, and the last runs to the file length | AGREES | `rdtxt.c:148-154` | `btxtext.c:49-54` — exactly that, `th_reserved` for the last |
| 9 | Strings carry no terminator and no separator | AGREES | `rdtxt.c:125` writes `strlen(s)` bytes, no NUL; `rdtxt.c:158` terminates in its own buffer | `btxtext.c:56` — `buf[len] = 0`, terminated in the **caller's** buffer. Verified: no CR or LF occurs inside any string of either shipped BTX |
| 10 | The extension is `.BTX` | AGREES | the tool's header comment | `btxres.c:44` — `addext(path, "btx", (BYTE) -1)` |
| 11 | A string fits in 256 bytes | AGREES (just) | `rdtxt.c:73,157-158` | The longest shipped string is 252 bytes (MESSAGES.BTX, "OSI Memo 6974/3…"), so `txtbuf[252] = '\0'` is inside the array. 255 is the true ceiling; the game itself imposes none |
| — | *(tool-local)* create mode opens with `S_IREAD` only | note | `rdtxt.c:89` | The file it writes is read-only on MS-DOS. Harmless; mentioned because it is the one thing that will surprise someone re-running it |
| — | *(tool-local)* `lens[4096]` | note | `rdtxt.c:68` | MESSAGES.BTX has 87 strings, ERRORS.BTX 24. Ample |

Verified header census (all identical across the ST, Amiga, Macintosh and
`Omega_Python` copies):

| file | magic | `th_reserved` | size on disk | `th_flags` | `th_count` | offset[0] |
|---|---|---|---|---|---|---|
| ERRORS.BTX | `TEXT` | 1222 | 1222 | 0 | 24 | 108 |
| MESSAGES.BTX | `TEXT` | 8034 | 8034 | 0 | 87 | 360 |

(`btxres.h:17-37` names the 24 ERRORS.BTX messages and `btxres.h:43-53` the
MESSAGES.BTX runs; `rdtxt` is a correct reader for both.)

---

## 4. `misctools/mkfon.c` — the font format

The truth is short. `ldfont.c:30-38`:

```
if (Fread(fhandle, fontdat, 1536) != 1536) return (FALSE);
if (Fread(fhandle, &fontdat[1536], 512) == 512) fontext = (BYTE) -1;
```

and `drwchar.c:58-68`:

```
c &= 0x7f;
if (c < 32) { if (fontext) c += 96; else c = 0; }
else          c -= 32;
fp = &fontdat[c << 4];
```

So OMEGA.FON is a flat array of **16-byte glyphs** — sixteen rows of one byte —
in **character-code order**: slots 0..95 are codes 0x20..0x7F, then slots 96..127
are codes 0x00..0x1F, present only if the file carried the second 512 bytes
(`ldfont.c:3-8`). In mono all sixteen rows are drawn; in low resolution the plotter
starts at `fp + 1` and steps by 2, using the eight odd rows (`drwchar.c:108,130`).

The shipped Atari ST OMEGA.FON is 2048 bytes = 1536 + 512 = 128 × 16, exactly.

| # | claim in `mkfon.c` | verdict | evidence — tool | evidence — truth |
|---|---|---|---|---|
| 1 | The output file is called `omega.fon` and has no header of any kind | AGREES | `mkfon.c:53` | `ldfont.c:46-47` builds "omega" + "FON"; `ldfont.c:33` reads straight into `fontdat` with no header skip |
| 2 | Glyphs are fixed-size records, written one after another | AGREES | `mkfon.c:78-87` | `drwchar.c:68` — `fp = &fontdat[c << 4]`, a flat indexed array |
| 3 | **A glyph is 12 bytes** | DIFFERS | `mkfon.c:83-86` writes 3 + 3 + 2 + 4 = **12** bytes per character | A glyph is **16** bytes: `drwchar.c:68` scales the index by 16, and the mono loop runs `cnt = 16` rows (`drwchar.c:81`) |
| 4 | **The file holds `charnum` glyphs, `charnum` coming from `ofon.txt`** | DIFFERS | `mkfon.c:48-49,78`; `ofon.txt` is 128 bytes, so 128 × 12 = **1536** bytes | **2048** bytes: 96 glyphs (`ldfont.c:33`) plus an optional 32 (`ldfont.c:35`). The ST disks' OMEGA.FON is 2048 bytes |
| 5 | **Glyph order is `ofon.txt`'s order** | DIFFERS | `mkfon.c:80-81` emits glyphs in the order the characters appear in `ofon.txt` | The order is fixed by `drwchar.c:58-67`: slot = `(c & 0x7f) − 32` for codes 32..127, and `(c & 0x7f) + 96` for codes 0..31. `ofon.txt` is `0x20`..`0x7E` (95 entries, so already one short of the 96 printable slots), then `0xFB`, `0xB1`, `'A'`..`'U'`, and ten `'-'` |
| 6 | **Slots 96..127 are spare and may be filled with anything** | DIFFERS | `ofon.txt` fills positions 97..117 with `'A'`..`'U'` and 118..127 with `'-'` | Those slots are the glyphs for control codes 0..31, and the game uses them. `dsgscr.c:86` names a tank class `"Olympia \026\027"` and `dsgscr.c:106-108` writes the scanner ranges as `"20 Hm - 30\036"`. Codes 0o026, 0o027 and 0o036 are slots 118, 119 and 126 — in the real font the two halves of Olympia's device and the degree sign; in `ofon.txt` all three are `'-'`. A font built by `mkfon` renders "Olympia --" and "20 Hm - 30-" |
| 7 | **`ofon.txt` entry 95 is slot 95** | DIFFERS | `ofon.txt[95]` = 0xFB, `[96]` = 0xB1, and `mkfon.c:80-81` indexes the source font at `charlist[i] − 32`, i.e. 219 and 145 — far past any glyph the source font has | Slot 95 is code 0x7F and slot 96 is code 0x00 (`drwchar.c:62-67`) |
| 8 | The input is a `.FNT` whose first/last character codes sit at 0x5F and whose glyph offset table sits at 0x76 | UNVERIFIABLE | `mkfon.c:42,65-74` | Nothing in `recon/omega` reads a `.FNT` — OMEGA only ever reads its own OMEGA.FON — and no `.FNT` file exists in this repository. For what it is worth, these are not GEM `.FNT` header positions either (GEM puts `first_ade` at 36 and `off_table` at 72, with an 88-byte header), so the input is some other editor's format and cannot be checked from here |
| — | *(tool-local)* the offset table is read two words at a time into one slot | note | `mkfon.c:72-73` — two `read(…,&offs[i-first],2)` calls to the same address | The second read overwrites the first, so `offs[k]` ends up holding table entry 2k+1. Whatever the source format is, this consumes it twice as fast as the loop assumes |

### Checked on disk

| file | size | reading |
|---|---|---|
| `OMEGA/OMEGA.DSK/OMEGA.FON` | 2048 | 128 glyphs × 16 — what `ldfont.c` reads |
| `Disk Images/Omega (Atari ST)/Omega - Omega/OMEGA.FON` | 2048 | the same |
| `Omega_Python/disk/OMEGA.FON` | 2048 | the same |
| `Disk Images/Omega (Amiga)/…/OMEGA.FON` | 1024 | the Amiga port's own font, out of scope here |
| `Additional Files/OMEGA Misc Tools/fldtools/omega.fon` | 1536 | **a 12-byte-per-glyph font** |

The community `omega.fon` is not a truncated copy of the game's: its first
difference from `OMEGA/OMEGA.DSK/OMEGA.FON` is at byte 12, and **none** of its
first 96 sixteen-byte blocks equals the corresponding real glyph. Read at a
stride of 12 it is a correct font in `ofon.txt`'s order — record 33 (`ofon.txt`
position of `'A'`) renders a clean twelve-row `A`, against the game's sixteen-row
`A` at glyph 33. So the 12-byte record size is real, and it is the game's font
that `mkfon`'s output does not match.

(It is *not* byte-for-byte what `mkfon.c` as committed would produce: that code's
duplicating writes would make bytes 2 and 3, 5 and 6, and 7 and 8 of every record
equal, and in `fldtools/omega.fon` that holds for only 59 of the 128 records. So
`fldtools/omega.fon` came from some other revision of the program, and the audit
of `mkfon.c` above rests on the committed source, not on that file.)

---

## 5. `misctools/rem80.c` — strip 0x80 bytes

| # | claim | verdict | evidence — tool | evidence — truth |
|---|---|---|---|---|
| 1 | A .TNK's header is exactly 0x80 bytes | AGREES | `rem80.c:22-23` | `rdtnk.c:122` — `Fseek(fh, 128L, 0)` before reading the program; `prserr.c:170,185` — `BYTE hdr[128]`, written whole ahead of the code |
| 2 | What follows the first 0x80 bytes is the p-code | AGREES | `rem80.c:24-25` | `rdtnk.c:123` — `Fread(fh, tk + 168, len)`; `ldtnk.c:160` |
| 3 | **Everything after byte 0x80 is p-code** | DIFFERS | `rem80.c:24-25` copies to end of file | The program is `(hdr[16] \| (hdr[17] << 8)) − 128` bytes long (`rdtnk.c:116`, `ldtnk.c:146`); anything past that is disk padding. 275 of the 363 tanks in `Tanks/tanks.zip` carry such padding, up to 110 bytes of it |
| — | *(tool-local)* the copy loop | note | `rem80.c:24-25` — `while(!feof(stdin)) putchar(getchar())` | `getchar()` returns EOF once before `feof()` becomes true, so the output gains one spurious 0xFF byte |

---

## 6. `misctools/strul.c` — the "upper half" character table

| # | claim | verdict | evidence — tool | evidence — truth |
|---|---|---|---|---|
| 1 | **OMEGA has a character set in codes 128..255** | DIFFERS | `strul.c:11-12` prints codes 128..254 as a table | `drwchar.c:58` — `c &= 0x7f` is the plotter's first act, so code 0x80+n draws glyph n's character and nothing above 127 exists as a distinct glyph. The font is 128 glyphs: codes 0x20..0x7F and 0x00..0x1F (`ldfont.c:33-35`, `drwchar.c:59-67`). The game's "extra" symbols live **below** 32, not above 127 — `dsgscr.c:86,106` use 0o026, 0o027 and 0o036 |
| 2 | What the table shows | UNVERIFIABLE | `strul.c:12` — `printf("%d:\t%c\n", i, i)` | It renders whatever the host terminal's code page draws, not what OMEGA draws. Nothing in `recon/omega` is involved. (It also stops at 254: `i < 255` with an `unsigned char` counter never reaches 255) |

---

## What these tools knew

* **The p-code operand encoding.** `varenum.c`'s 0xB1 and `omega.v`'s seven
  `SVxx` placeholders together encode exactly `0x80 | (VAR_SYS + n)` with
  `VAR_SYS` = 48. The author had the constant, the bias and the set of unnamed
  registers right, from .TNK files alone. `ptokstr.c:127` and `tnkrec.h:26-28,104`
  confirm every part of it.
* **The complete register order.** 51 names in the right 51 places is a full,
  independent reconstruction of `varword[]` (`txtres.c:111-122`).
* **The BTX format.** `rdtxt.c` reads and writes files the game would accept,
  including the absolute offsets and the total-length field — the one piece
  `btxtext.c`'s own comment describes loosely.
* Against that, `mkfon.c` is the one artefact here whose format claims are
  substantively wrong: a 12-byte glyph in `ofon.txt` order where the game wants
  a 16-byte glyph in code order, with the game's sub-32 symbols overwritten by
  filler.

## Method

Format checks were run as throwaway Python (`python3 -I`) reading the shipped
BTX, FON, SYM, DSN and TNK files in this repository; the `omega.v`/`tnkrec.h`
pairing was generated mechanically from both files. Glyph comparisons rendered
`OMEGA/OMEGA.DSK/OMEGA.FON` and `fldtools/omega.fon` as bitmaps at both strides.
Scratch scripts live outside the repository at
`/private/tmp/claude-501/s/484275606249/scratchpad/work/`. Nothing in
`Additional Files/` was compiled or executed.

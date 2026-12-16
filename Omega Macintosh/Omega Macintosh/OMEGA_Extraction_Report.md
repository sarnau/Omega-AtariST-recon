# OMEGA (Macintosh) — extraction report

**What this covers.** What is on the Macintosh release's 800K floppy: the
application's resource fork, the module data files, and how the Macintosh
material relates to the Atari ST release that this repository has reconstructed
byte-identically in `recon/omega/`.

**What it is based on.** The resource fork dump in
`files/omega_extract_all/OMEGA.rsrc` and its catalog, the Applesauce extraction
log (which carries every file's Finder type and dates), `OMEGA_flat.bin`,
direct comparison of every data file against
`Disk Images/Omega (Atari ST)/Omega - Omega/`, and the ST C in `recon/omega/`.

**How much is verified.** The resource inventory, the palette, the window
size, the version string, the segment layout of `OMEGA_flat.bin`, and the
Macintosh-versus-ST data file comparison were all re-derived from the files in
this repository for this audit and are stated as fact. The mapping of CODE
segments to game subsystems is still a **guess** except for CODE 7, which is
confirmed. Anything resting only on the Ghidra decompilation is labelled.

**Corrections to the earlier revision of this report**, each explained in place
below:

* `.CTL` files are **not** "control definitions". Both `.CTL` and `.TLB` are
  `TLBR` tile libraries; the `.CTL` set is the Atari ST's art re-packed from
  bitplanes into 4-bit chunky pixels for colour, proved byte for byte, and the
  `.TLB` set is the newer Macintosh black-and-white art.
* The `.TNK` and `.DSN` header tables had drive and fuel swapped and several
  other fields misread. They have been moved into
  `OMEGA_Bytecode_Reference.md`, corrected, with the evidence.
* `BUTTONS.DAT` is the editor's statement table, not button graphics.
* "628 functions" is 628 *jump-table entries*, which is not the same thing.
* CODE 0 is 5040 bytes, not 5038.
* The data-file inventory omitted the three battlefields and `EXPLODE.IBM`.

---

## Disk and application

* Source: `Disk Images/Omega (Macintosh)/omega.dsk`, 819,200 bytes, Macintosh
  HFS, volume `Omega`. 122 files; the Applesauce log reports no extraction
  problems.
* Application `OMEGA`, type `APPL`, creator `MAG%`: empty data fork,
  227,673-byte resource fork (`files/omega_extract_all/OMEGA.rsrc`).
* `MAG% 0` (39 bytes) is the version resource and reads
  **`OMEGA Version 1.4 for the MAC 11/15/89`**. The application's Finder dates
  are created 17 Oct 1989, modified 20 Nov 1989.
* `MAG%` = MicroMagic: confirmed, not inferred. The `STRS` string pool contains
  `Adapted for the` / `Macintosh` / `by` / `MicroMagic`, and the Atari ST
  `OMEGA.PRG` contains the same run with `Atari ST` in place of `Macintosh`
  (ST offset 0x34432). Both ports are MicroMagic's; the game itself is credited
  to Stuart B. Marks in the same run. The earlier claim that MicroMagic "also
  did the IBM conversion" is not supported by anything in this repository and
  is dropped.
* Finder types used on the disk: `APPL` 1, `TLBR` 38, `GAME` 66, `DATA` 14,
  `BTXT` 2. The bundle also declares an `SLBR` type (FREF 134) for which no
  file is present on this disk.

## The Macintosh binary is the same C program as the Atari ST binary

This is the single most useful fact for reading the rest of this directory, and
it is established rather than assumed:

* The Mac `STRS` resource — the program's C literal pool — contains 695 of the
  903 string literals in the ST `OMEGA.PRG` data segment, verbatim, including
  runtime diagnostics such as `Opcode %d tnk %d off 0x%x`,
  `Lab 0x%x/0x%x tnk %d off 0x%x`, `no sound effect %d`,
  `Bad Shot from %d,%d to %d,%d` and the `Out of memory` / `for loading tanks.`
  / `Any stroke to cancel.` triple, which appears twice in both binaries
  because the source writes it twice.
* Disassembling `OMEGA_flat.bin` shows the Mac's cybertank interpreter reading
  exactly the ST's `struct tnkrec` offsets (parts at 9, special items at 14,
  PC at 32, `DO` stack at 36, cooldown at 68, depth at 69, registers at 70,
  program at 168) and running exactly the ST's routine bodies. Details and
  addresses are in `reconstruction/GHIDRA_TRUTH_AUDIT.md`.
* Twenty-five of the sixty-five data files in `OMEGA_DATA`, and every file in
  `Resource/`, are byte-identical to the Atari ST originals.

What the Macintosh port replaces: the tile art, the screen geometry, the font,
the sound, the file system layer and the Toolbox front end.

## Resource fork inventory

Re-counted from `OMEGA.rsrc` for this audit; the earlier table was accurate
apart from the CODE 0 size.

| Type | IDs | Notes |
|---|---|---|
| `CODE` | 0-9 | 5040, 1126, 30228, 23370, 32678, 27104, 30134, 30430, 14622, 2214 = 196,946 bytes |
| `CREL` | 2-9 | per-segment code relocations (none for segments 0 and 1) |
| `DATA` | 0 | 4718 bytes — the initialised A5 world |
| `ZERO` | 0 | 1392 bytes — zero-initialised A5 globals |
| `DREL` | 0 | 1340 bytes — data relocations |
| `STRS` | 0 | 13,250 bytes — the C string pool (see above) |
| `SIZE` | -1 | flags 0x4000, preferred and minimum size both 512K |
| `DITL` | 200-203 | 4 dialog item lists |
| `DLOG` | 201-203 | 3 dialog templates |
| `ALRT` | 200 | 1 alert |
| `MENU` | 1, 2 | Apple menu (`About OMEGA...`) and `Organization of Strategic Intelligence` |
| `WIND` | 1, 2 | both 480 x 300: ID 1 at (32,8)-(332,488) procID 2, ID 2 at (39,8)-(339,488) procID 12 |
| `clut` | 128 | 16 entries |
| `pltt` | 2 | 272 bytes |
| `ICN#` | 128, 129 | application icons |
| `NFNT` | 27105, 28822 | bitmap fonts |
| `FOND` | 512 | `Moebius` |
| `FREF` | 130-135 | `APPL`, `TLBR`, `BTXT`, `GAME`, `SLBR`, `DATA` |
| `BNDL` | 128 | signature `MAG%` |
| `MAG%` | 0 | the version string |

### Colour table (`clut` 128) — verified

All sixteen entries decoded from the resource; the earlier table was correct.

| Index | RGB | | Index | RGB |
|---|---|---|---|---|
| 0 | (0, 0, 0) | | 8 | (255, 85, 85) |
| 1 | (255, 255, 255) | | 9 | (255, 255, 85) |
| 2 | (0, 170, 0) | | 10 | (85, 85, 85) |
| 3 | (0, 170, 170) | | 11 | (170, 170, 170) |
| 4 | (85, 255, 85) | | 12 | (255, 85, 255) |
| 5 | (0, 0, 170) | | 13 | (170, 136, 0) |
| 6 | (85, 85, 255) | | 14 | (170, 0, 170) |
| 7 | (170, 0, 0) | | 15 | (85, 255, 255) |

## CODE segments and the flat image

`OMEGA_flat.bin` (208,896 bytes = 0x33000) is a working image built for Ghidra
from the CODE resources only. Each segment's body — that is, the resource
contents past its 4-byte segment header — sits at a fixed base:

| Segment | Flat base | Size | JT entries |
|---|---|---|---|
| 1 | 0x00000 | 1,126 | 10 |
| 2 | 0x01000 | 30,228 | 139 |
| 3 | 0x09000 | 23,370 | 99 |
| 4 | 0x0F000 | 32,678 | 121 |
| 5 | 0x17000 | 27,104 | 32 |
| 6 | 0x1E000 | 30,134 | 39 |
| 7 | 0x26000 | 30,430 | 139 |
| 8 | 0x2E000 | 14,622 | 46 |
| 9 | 0x32000 | 2,214 | 3 |

CODE 0, the 5,040-byte jump table, is not in the flat image. Neither are
`DATA`, `ZERO` or `STRS`, which is why A5-relative data reads as absent in
Ghidra: every initialised table and every string literal the code refers to
lives outside the file.

Three consequences worth stating plainly:

* An address quoted anywhere in this directory — `0x2A1E8`, `0x2D33E` and so
  on — is an offset into `OMEGA_flat.bin`, not a runtime address and not a
  segment-relative address. All of the ones used in
  `reconstruction/` fall inside CODE 7.
* `omega_symbols.txt` (637 entries) is the jump table, one label per entry,
  addressed in the same flat scheme. It therefore lists only *inter-segment*
  entry points; a function called only from within its own segment is not in
  it, and none of the interpreter routines the reconstruction works on appear
  there. "628 functions" in the earlier revision is really 628 jump-table
  slots (10+139+99+121+32+39+139+46+3 = 628), which undercounts the program's
  functions considerably.
* The Ghidra project in `OMEGA.rep/` holds the analysis; nothing in the tracked
  text files reproduces it, so claims that rest on Ghidra naming alone cannot
  be checked from the repository and are labelled as such.

### Which segment holds what

**Confirmed:** the cybertank p-code runtime — operand fetch, labels, control
flow, arithmetic, comparison, movement, turning, scanning hooks and the
round-robin scheduler — is in **CODE 7**, flat 0x26000-0x2D6DE. Verified by
disassembling the routines listed in `reconstruction/GHIDRA_TRUTH_AUDIT.md`
and matching them line for line against `recon/omega/`.

**Not confirmed:** everything else. The earlier revision's table of "likely
subsystems" and its rationale ("CODE 4, the largest, maps to the AI editor +
CCL parser; CODE 7 maps to the combat simulation; CODE 2 is the main UI")
were inferred from segment size and jump-table entry counts alone. CODE 7's
identification happens to have held up. The rest remain hypotheses; no segment
other than 7 has been read.

## Data files

`OMEGA_DATA` holds 65 files. Comparing each against the Atari ST disk:

**Byte-identical to the Atari ST (25):** `AUSTIN.FL`, `HOUSTON.FL`, `SMALL.FL`
(the three battlefields, 4096 bytes each = the 64 x 64 grid);
`BUSTER.TN`, `DINKY.TN`, `DUCKY.TN`, `EIDOLON.TN`, `INTREPID.TN`, `MIRAGE.TN`,
`OGRE.TN`, `PANDA.TN` (the stock tanks); `BUTTONS.DAT`, `NEW_SYN.DAT`,
`SYNTAX.DAT`, `SCANTBL.DAT`, `DISK.CFG`; `MESSAGES.BTX`, `ERRORS.BTX`;
`COLLIDE.IBM`, `ENGINE.IBM`, `EXPL_2.IBM`, `LASER1.IBM`, `LASER2.IBM`,
`TERMINA.IBM`, `WIN_LOOP.IBM`.

Every file in `Resource/` (26 files: the stock `.DSN`/`.TNK` pairs and the team
capsules) is byte-identical to the ST `RESOURCE/` directory, and every file in
`OMEGA_USER/` is byte-identical to the ST `USER/` directory except for two
Macintosh additions, `ABORTIFD.CAP` and a copy of `ALPHA.TNK`.

**Differs from the Atari ST:** the nineteen `.TLB` files and `USER.UID`
(512 bytes on the Mac, 22 on the ST).

**Macintosh only:** nineteen `.CTL` files and `EXPLODE.IBM`.

**Atari ST only:** `OMEGA.FON` (the ST's bitmap font, replaced on the Mac by
the `NFNT`/`FOND` `Moebius` resources) and `OMEGA.PRG`.

### `.CTL` and `.TLB` are both tile libraries — correction

The earlier revision described each module as having "a `.CTL` (control
definitions) and a `.TLB` (tile/bitmap library)". That is wrong. Both carry the
Finder type `TLBR`, both begin with the `TLBR` magic and the `tl_size` /
`tl_count` header that `recon/omega/tile.h` documents, and each one's size word
matches its own file length.

What actually distinguishes them:

* The `.CTL` set is the Atari ST's `.TLB` set, barely touched. Thirteen of the
  nineteen are the exact size of the ST file of the same name, and ten of those
  differ in ten bytes or fewer: `CHASSIS`, `DUP`, `MAINSCR`, `SIMULAT` and
  `TEAM` in exactly two bytes each, `CREDITS` in 3, `DEBUG` and `PROMO` in 4,
  `IOBOX` in 6, `START` in 10. (The other same-size three — `COMBAT`, `EDIT`,
  `TERRAIN` — differ in 209, 28 and 7,969 bytes.) All nineteen are dated
  16 Oct 1989.
* The `.TLB` set is new and is dated 28 Oct - 11 Nov 1989, after the `.CTL`
  set. Sizes differ from the ST in both directions.

Which of the two the shipped application loads, and for what, is **not
established**. The obvious reading — that `.CTL` is the inherited low-resolution
ST art and `.TLB` the Macintosh art for the 480 x 300 window — fits the dates
and the sizes but has not been checked against the loader.

#### What a `.CTL` body actually holds — the Atari ST art re-packed for colour

The split the sizes show — some files differing in two bytes, `TERRAIN` in
7,969 — is not two kinds of edit. It is one conversion applied to the tiles
that could take it:

* **An uncompressed tile is re-packed from planes to chunky pixels.** The ST
  stores four bitplanes one after another, `width` bytes a row each; the `.CTL`
  stores the same picture as 4 bits a pixel, two pixels a byte. The header
  records that: `th_width` becomes the bytes a row of the chunky data, which is
  the ST's width times four, and `th_type` carries bit `0x80`.
* **A masked tile also expands its mask**, from one bitplane to the same
  chunky form with nibbles of 0 and 15, and stores it *first*, so the body is
  exactly twice the colour data. `TANKS` tile 0 is 256 bytes against the ST's
  160.
* **A compressed tile is copied verbatim** and only its header is restamped —
  two bytes a tile, the width and the type. That is why `CHASSIS`, `DUP` and
  `MAINSCR` differ in exactly two bytes (one RLE tile each) and `DEBUG` in four
  (two), while `TERRAIN`, whose 96 tiles are all plain copies, differs almost
  everywhere.

This is mechanical, not approximate. Converting the ST art by that rule
reproduces the `.CTL` bodies **byte for byte**: all 96 of `TERRAIN`'s plain
tiles, and all 63 masked tiles across `TANKS` (45), `POSIT` (10) and `SPLASH`
(8). Rendered as 4 bits a pixel through the `clut` the application carries, the
terrain tiles come out as coherent art; read as the one-plane image their
`0x80` bit would mean on the ST, they are noise. So on the Macintosh that bit
does not mean "mono", whatever it means in `recon/omega/tile.h`.

**Still open, and narrowed.** The loader does choose between the two: `CTL` and
`TLB` sit as a pair of adjacent C strings in `STRS_0.bin`, twice (`0xfc6` and
`0xfe6`), among this family's own error messages — "Tile read error on
offsets", "No such group (%d) '%s'", "Invalid TPallette". Which one a given
screen asks for has not been read out of the code. Two facts bear on it without
settling it: the `.TLB` battlefield tiles are 24 x 24 and one plane, which is
the Macintosh's own screen geometry, while the `.CTL` ones are the ST's 16 x 16
in colour; and the `clut` 128 resource gives sixteen colours, which only the
`.CTL` form could use. Nor is it established how a *compressed* `.CTL` tile is
meant to decode, since its payload was left in the ST's planar form.

### Module libraries, by name

`ALWAYS`, `CHASSIS`, `COMBAT`, `CREDITS`, `DEBUG`, `DUP`, `EDIT`, `IOBOX`,
`MAINSCR`, `OMEGA`, `POSIT`, `PROMO`, `SIMULAT`, `SPLASH`, `START`, `TANKS`,
`TEAM`, `TEREDIT`, `TERRAIN` — nineteen names, one `.CTL` and one `.TLB` each.
`recon/omega/tile.h` names the six library slots the ST loads them into
(`ALWAYS`, the screen's own, its panel, `TERRAIN`, `TANKS`, `IOBOX`), which is
carried-over ST information and has not been checked on the Mac.

### Other data files

| File | Size | What it is |
|---|---|---|
| `BUTTONS.DAT` | 2,048 | the editor's **statement table**: each statement as a run of command-table indices, then `0xFC`, then its opcode. Not button graphics. (`Scripts/BUTTONS_DAT_reader.py`) |
| `SYNTAX.DAT` | 1,364 | the parser's keyword/statement table (`Scripts/SYNTAX_DAT_reader.py`) |
| `NEW_SYN.DAT` | 1,024 | 109 big-endian offsets and one command-index run per opcode, in opcode order — the table that renders a p-code opcode back to its statement text (`Scripts/NEW_SYN_DAT_reader.py`) |
| `SCANTBL.DAT` | 1,024 | the scanner ray table: five rows (the obstruction detector, then the 30°/45°/60°/90° arcs) by eight headings (`Scripts/SCANTBL_DAT_reader.py`) |
| `MESSAGES.BTX` | 8,034 | email, OSI memos, quotes |
| `ERRORS.BTX` | 1,222 | authorisation error messages |
| `*.IBM` | 248-20,422 | animation and collision data; the Mac binary refers to them in lower case (`termina.ibm`, `collide.ibm`, `expl_2.ibm`, `engine.ibm`, `laser1.ibm`, ...). `EXPLODE.IBM` exists only on the Mac |
| `*.FL` | 4,096 | battlefields, 64 x 64 bytes |
| `USER.UID` | 512 | user identity; differs from the ST's 22-byte file |

## File formats

The `.TNK`, `.DSN` and `.CAP` layouts that used to be in this report were
wrong in several fields. They now live, corrected and with their evidence, in
[`OMEGA_Bytecode_Reference.md`](OMEGA_Bytecode_Reference.md).

## Where to go next

1. Read the rest of CODE 7 — the scanning, firing, damage and fuel routines —
   against `recon/omega`, which already has them byte-identically for the ST.
   The correspondence has held for every routine tried so far.
2. Locate the p-code compiler. It is not in CODE 7; the ST's editor side is the
   obvious guide.
3. Settle which of `.CTL` and `.TLB` the application loads, and why both ship.
4. Decide whether the segment-to-subsystem table above can be turned into fact
   by matching the ST's module boundaries — `recon/OMEGA.md` records them — to
   the Mac's jump-table entries.

# Graphics

Everything OMEGA draws it draws itself: there is no VDI and no AES. The
renderer writes bitplanes directly, through one clip rectangle, one mouse
cursor and one coordinate decoder that makes a single screen layout fit
more than one resolution.

Every statement below is read out of the byte-identical C reconstruction
in [`../recon/omega/`](../recon/omega/); the C file names are the
citations. [`../Omega_Python/PLAYFIELD_RENDERING.md`](../Omega_Python/PLAYFIELD_RENDERING.md)
documents the battlefield view from the same C and agrees with it.

## Screen modes

`scrinit()` (`scrinit.c`) is the only place that decides:

```c
scrrez = Getrez();
ismono = (scrrez == 2);
scrdraw = Logbase();
scralt = scrdraw - 32768L;
scrshow = -1;
for (i = 0; i < 16; i++) scrpal[i] = Setcolor(i, scrpal[i]);
iscolor = (ismono == 0);
if (scrrez == 1) Setscreen(-1L, -1L, 0);
...
if (ismono) { nplanes = 1; linewds = 40; }
else        { nplanes = 4; linewds = 80; }
```

| Mode | `ismono` | `iscolor` | `nplanes` | `linewds` | `scrwide()` | `scrhigh()` |
|---|---|---|---|---|---|---|
| 320×200, 4 planes | 0 | 1 | 4 | 80 | 320 | 200 |
| 640×400, 1 plane | 1 | 0 | 1 | 40 | 640 | 400 |

**Medium resolution is not supported.** `Setscreen(-1L, -1L, 0)` pushes a
640×200 screen down to low before anything is drawn, and
`iscolor = (ismono == 0)` leaves no third state. The source clearly once
had a medium-resolution path and the dead code is still there —
`numplan()` can return 2, `drwmove()` and `drwchar()` each have a third
branch, `blkclr.c` and `fillrec.c` have 2-plane special cases — but none
of it can run, and `Trender()`'s `switch (planes)` has only `case 1` and
`case 4`, so a 2-plane screen would leave its locals uninitialised.

`pixshft()` returns a constant 3 (`scrwide.c`): eight pixels per byte of a
bitplane. It is not a resolution scale — the scaling is entirely in the
coordinate decoder.

## Two pages

Two 32,000-byte screens, `scrdraw` (the page being drawn into) and
`scralt` (the other), with `scrshow` true when `scrdraw` is also the page
the shifter shows (`scrdiss.c`, `scrback.c`).

| Function | File | What it does |
|---|---|---|
| `setshow(show)` | `scrdiss.c` | swaps the two pointers if `show` differs from `scrshow`. Bookkeeping only — the hardware is untouched |
| `scrflip()` | `scrflip.c` | `Setscreen` on the other page, swaps the pointers, `Vsync()`; the mouse is lifted and re-laid around it |
| `scrcopy()` | `scrcopy.c` | copies the shown page onto the hidden one, 32,000 bytes |
| `scrdiss()` | `scrdiss.c` | reveals the hidden page pixel by pixel, through the assembler `dissolv()` |

A screen paints with `setshow(0)` (draw into the hidden page), draws, and
ends with `scrflip()`. The battle view has its own bracket: `drwbeg()`
does `scrcopy(); setshow(0)` when drawing is currently visible, and
`drwshow()` does `scrflip(); setshow(-1)` (`drwbeg.c`, `drwshow.c`).

`scrsave.c` saves and restores the *clip* rectangle, not the screen.
`setclip()`/`scrfull()` set `cliptop`, `clipbot`, `cliplft`, `cliprgt`,
which every renderer tests first.

## Coordinates

Every drawing and dialog call takes logical coordinates, decoded by
`scalexy()` (`keyget.c`). A value up to 1000 is pixels; above that it is
cells counted from an anchor (`coords.h`):

| Macro | Base | Anchor | Unit |
|---|---:|---|---|
| `CELL(n)` | 2000 | top / left | whole cell |
| `CELL_FAR(n)` | 4000 | bottom / right | whole cell |
| `CELL_MID(n)` | 6000 | centre | whole cell |
| `AT(n)` | 8000 | top / left | half cell |
| `AT_FAR(n)` | 10000 | bottom / right | half cell |
| `AT_MID(n)` | 12000 | centre | half cell |

A whole cell is `CELLPX` = 8 pixels, or `CELLPX_LOW` = 4 in low
resolution; a half cell is therefore 4 or 2 pixels. The screens are laid
out in half cells almost everywhere. `AT_FAR(n)` is written with `n <= 0`,
counting back from the far edge.

```c
scale = iscolor ? CELLPX_LOW : CELLPX;
if (y > CO_HALF - CO_SPAN) {                    /* 8000-family */
        if (y > CO_HALFFAR - CO_SPAN) {
                if (y > CO_HALFMID - CO_SPAN)
                        *ry = (y - CO_HALFMID) * (scale >> 1) + (scrhigh() >> 1);
                else    *ry = (y - CO_HALFFAR) * (scale >> 1) + scrhigh();
        } else          *ry = (y - CO_HALF) * (scale >> 1);
}
else if (y > CO_CELLMID - CO_SPAN) *ry = (y - CO_CELLMID) * scale + (scrhigh() >> 1);
else if (y > CO_CELLFAR - CO_SPAN) *ry = (y - CO_CELLFAR) * scale + scrhigh();
else if (y > CO_CELL    - CO_SPAN) *ry = (y - CO_CELL)    * scale;
else                               *ry = y;
```

The x ladder is the same with `scrwide()`. `scalrel()` (`scalrel.c`) adds
an *extent* to an already-decoded corner: above `EX_HALF` (4000) it is
half cells, above `EX_CELL` (2000) whole cells, otherwise pixels —
`HALVES(n)` is the macro for the first. `unscale()` (`unscale.c`) is the
inverse: it picks the unit from the origin's own encoding and floor-divides.

`CHR` = 4 half cells is both a character's width and a text line's height,
so a glyph is 8×8 pixels in low resolution and 16×16 in mono. `CHRSH` = 2
is its log, used wherever a text row is turned into a coordinate.
`TITLEW(n)` = `(n + 2) * CHR` is a title plate's width — the text plus one
character either side.

## Tiles

### The library

`tile.h`:

```c
typedef struct { LONG tl_magic; LONG tl_size; WORD tl_count; } TLBHDR;
typedef struct {
        WORD th_rows;    /* height, in pixels */
        WORD th_y;       /* hot spot, y */
        WORD th_x;       /* hot spot, x */
        BYTE th_width;   /* width, in BYTES per plane row */
        BYTE th_type;
} TILEHDR;
```

A `.TLB` is a 10-byte header, then `tl_count + 1` long offsets relative to
the end of that table, then the tiles, each an 8-byte `TILEHDR` and its
body. `th_width` is a byte count: the pixel width is `th_width << 3`, and
one plane of a tile is `th_rows * th_width` bytes. `th_x` is subtracted
from the pixel column by `Tdrawp()` before the format dispatch, so the hot
spot applies to every format; `th_y` is subtracted by whichever renderer
is chosen.

`TLoad(disk, name, group)` (`tload.c`) appends `.TLB`, reserves the group,
reads the file through `Tlbread()` — which checks the magic `'TLBR'` — and
biases every offset. A group's offset table is `toffset[group][97]`, so a
library may hold at most 96 tiles; `TERRAIN.TLB` has exactly 96. There are
eight table slots (`toffset[8][97]`, `tlbhdr[8]`, `commons.c`) and six are
used. `Tfree(group)` releases one.

`tl_count` is negative for a Huffman-compressed library, but that path is
dead: `thuffrd.c` records that no shipped `.TLB` is compressed and that
the decode table is never set. `Tconv()` and `Tsetmap()` are likewise
empty on the ST, so the tile maps passed around in `omega.c` and
`runsim.c` have no effect in this build.

### The groups

| Slot | Constant | Library |
|---|---|---|
| 0 | `TG_ALWAYS` | ALWAYS.TLB for the whole run; the splash and credits screens borrow the slot |
| 1 | `TG_SCREEN` | the screen's own: START, EDIT, CHASSIS, DUP, DEBUG, SIMULAT, TEAM, PROMO, SPLASH |
| 2 | `TG_PANEL` | its panel: MAINSCR, COMBAT, POSIT or TEREDIT |
| 3 | `TG_TERRAIN` | TERRAIN.TLB |
| 4 | `TG_TANKS` | TANKS.TLB |
| 5 | `TG_IOBOX` | IOBOX.TLB, for the whole run |

Tile 0 of every screen and panel library is its backdrop, drawn at
`AT(0), AT(0)` over ALWAYS.TLB's plate (`TL_BACKDROP`, `AL_BACKDROP`).

### The formats

`th_type`'s low nibble is the format and bit 7 (`TY_MONO`) says the body
has one plane whatever the screen has.

| Value | Name | Body |
|---|---|---|
| 0 | `TY_COPY` | *n* planes, copied a word at a time |
| 1 | `TY_COPYB` | the same, a byte at a time |
| 2 | `TY_MASK` | a mask plane first, then *n* planes |
| 3 | `TY_MASKB` | the same, a byte at a time |
| 5 | `TY_RLE` | run-length rows of 4-bit chunky pixels |
| 7 | `TY_PACKED` | one opcode stream plus one pixel stream per plane |
| 8, 9 | `TY_COMP` | composite: 4-byte sub-tile records |
| 10 | `TY_COMPMASK` | not a picture — a palette block |
| 13 | `TY_COMP6` | composite: 6-byte sub-tile records |
| 14 | `TY_TALL` | a masked body over a plain last 36 rows |
| 15 | `TY_SPLIT` | a masked top over a plain bottom |

The libraries use 0–3, 5, 7, 9 and 10 (`tile.h`).

### The dispatch

```
Tdraw(y, x, group, tile)      scalexy, then Tdrawp
Tdrawp(y, x, group, tile)     Tlocate; x -= th_x; then
   (type & TY_KIND) == TY_COMP6   -> Tdraw13
   (type & TY_COMPMASK) == TY_COMP -> Tdraw8
   otherwise                       -> Tdrawn -> Trender
```

**Composites** (`tdrawn.c`). For types 8/9 and 13, `th_y`'s low byte is
the hot spot and its **high byte is the number of sub-tile records**. A
record is `{tile, dy, dx}` in 4 bytes (`Tdraw8`) or 6 (`Tdraw13`), and
each is drawn by calling `Tdrawp()` again — so a composite may contain any
other format, recursively.

**`Trender`** (`trender.c`) is the rest. It rejects the tile outright if
it lies wholly outside the clip rectangle, chooses `planes` = 1 for a
`TY_MONO` body and `numplan()` otherwise, and then:

- `TY_TALL` recurses twice: the rows above the last 36 as a mono masked
  tile, the last 36 as a mono plain one. The split point is `2 * width *
  (rows - 36)` bytes — mask plane plus one image plane.
- `TY_SPLIT` does the same with a top of 42 rows in mono or 24 in colour,
  and a split of `2 *` or `5 *` `width * (rows - top)` — mask plus one or
  four planes.
- Everything else is clipped: `top` rows skipped at the top, `rows` cut at
  the bottom, `skipl`/`skipr` whole bytes cut at the sides. Note that the
  per-plane stride is computed from the *unclipped* height.
- `TY_PACKED` splits the body into an opcode stream and one pixel stream
  per plane and calls `rleplot()` once per plane.
- `TY_RLE` goes to `Trle()`.
- 0–3 go to `Tplane()`.

**`Tplane`** (`tplane.c`) walks the planes, calling `setplan(i)` and
`drwmove(y, x)` and then one of four blitters. An **odd** byte width falls
through — by a missing `break` that is in the original — from the word
blitter to the byte blitter, so `TY_COPY` with an odd width behaves as
`TY_COPYB` and `TY_MASK` as `TY_MASKB`. The byte blitters step the
destination through the ST's word interleave:

```c
*p = *image++;
if ((WORD) p & 1) p += nplanes + nplanes - 1;
else              p++;
```

**`Trle`** (`tplane.c`) decodes one row at a time into a 160-byte chunky
buffer with `unrle()`, converts it to four 40-byte planes with
`toplane()`, and blits each plane. `unrle()` (`gfxasm.s`) is PackBits: a
negative control byte repeats the next byte `-control + 1` times, a
non-negative one copies `control + 1` literal bytes. `toplane()` takes
two 4-bit pixels per byte, the high nibble on the left.

**`rleplot`** (`rleplot.c`) is the `TY_PACKED` decoder, one plane at a
time, from an opcode stream shared by all the planes:

| Opcode | Meaning |
|---|---|
| `0xC0 \| n` | *n* literal bytes from the pixel stream |
| `0x80 \| n` | one byte from the pixel stream, repeated *n* times |
| `0x40 \| n` | *n* masked bytes: the mask inline from the opcode stream, the pixels from the pixel stream — `*dp = *dp & ~b \| *sp++ & b` |
| `0x00 \| n` | *n* transparent bytes: the destination is stepped over |
| `0x00` | end of row |

## The battlefield view

`MAPVIEW` = 9 (`commons.h`): the view shows nine squares each way, centred
on `currow`/`curcol` — the square of the tank the display is following.

```c
WORD vwtop()  { return (max(currow - MAPVIEW / 2, -3)); }
WORD vwleft() { return (max(curcol - MAPVIEW / 2, -3)); }
```

A square's logical corner (`fldxy.c`):

```c
*px = AT(8)  + (x - vwleft()) * 8;
*py = AT(13) + (y - vwtop() + 1) * 8;
```

So one square is 8 half cells — **16×16 pixels in low resolution, 32×32 in
mono** — and the window spans `AT(13)…AT(85)` by `AT(8)…AT(80)`, 72 half
cells each way: 144×144 pixels low, 288×288 mono. The `+ 1` on the row
makes `py` the square's *bottom* edge, because terrain tiles hang from a
bottom-left hot spot. `fldrc.c` is the inverse and `fldin.c` the
pixel-space bounds test.

`drwfld()` (`drwfld.c`) fills the window black and draws the nine by nine
squares, `Tdraw(y, x, TG_TERRAIN, code & FM_CODE)`, skipping anything off
the map. `fldrdw()` (`fldrdw.c`) repaints one square — the tank on it if
there is one, otherwise the terrain — and `fldrdp()` repaints the four
squares one 8×8 cell can overlap.

`drwdisp()` (`drwdisp.c`) picks one of three displays from `dspmode()`:

| Mode | What is drawn |
|---|---|
| `DV_CLOSE` | the terrain view plus every tank |
| `DV_FIGURES` | a black window with "SIMULATION / IN / PROGRESS" (or "EVALUATION") centred in it — the graphics are off |
| `DV_SATELLITE` | the whole 64×64 map, one logical unit per square |

`mapdraw()` (`mapdraw.c`) draws the satellite view at `AT(21), AT(12)`,
one row per 75 Hz tick so that it sweeps down like a scan, colouring each
square through `terrcol[96]` (`sndfx.c`), and then outlines the nine by
nine window in yellow. `mapcell()` repaints one square, `drwblip()` one
tank, and `mapblnk()` flips a blink flag every 30 ticks and redraws every
blip — dead tanks first, live ones over them, the followed tank last.

Tanks are drawn by `drwtank()` (`drwtank.c`): with the numbers option on,
`prntat(y + -6, x + 0, TX_NORMAL, "%02d", t + 1)`; otherwise the hull tile
`TNK_BODY + dir` and the turret tile `TNK_TURRET + dir` over it, where a
heading of 0 uses index 7. `drwstep()` flashes the scanner arc
(`TNK_SCAN + dir`) on the square in front, and `drwstrt()` paints the two
HQ squares.

`tnkfire()` (`tnkfire.c`) animates a shot. A laser is one `drwline()` from
the muzzle to the target in white, held for 40 ticks. Anything else steps
a sprite along the line in `max(|dy|, |dx|) / 2` steps — four per square —
drawing into the hidden page and flipping each time; `drwshot()` picks the
sprite as `TNK_SHOT + shotpic[kind] + 5 * (x & 3)`, four pre-shifted banks
of five frames, so the sub-half-cell position is encoded in the tile
number. Either way the target square then gets `TNK_BLAST` (tile 44 of
TANKS.TLB).

`explode()` (`explode.c`) flashes terrain tile `TR_BLAST` and the tank
alternately, five times, 80 ms apart.

## The status panel

`statdrw()` (`statdrw.c`) redraws only what changed: `lastval[]`
(`commons.h`) caches the value last drawn in each of `NLASTVAL` = 18
fields, and starts at `LV_UNSET`.

- Six bar gauges, `gaugreg[]` = FUELLEVEL, INTDAMAGE, ARMORDAMAGE,
  TREADDAMAGE, SCANDAMAGE, WEAPDAMAGE (`runsim.c`). `drwgaug()`
  (`setbatl.c`) fills a bar between `AT_MID(34)` and `AT_MID(59)`: the
  fuel gauge is scaled to 70 and drawn green-then-red, the five damage
  gauges are scaled to 100 and drawn red-then-green.
- A compass rose of lamps, `drwlamp()` with the offsets `lampx[]`/
  `lampy[]` (`runsim.c`): the hull heading and the scanner heading, the
  same colour when they agree.
- Three state lamps to the right — scanner lock, shield, listener.
- A scanner blip, `scnblip()`, which compresses the offset to the sensed
  square into a small dot field.
- Four number boxes: battles in the run, the battle now under way, the
  tank's wins, and the live count.

## Text

The font is `fontdat[2048]` — 128 glyphs of 16 rows, one byte each
(`scrinit.c` holds a built-in copy; `ldfont.c` reads `OMEGA.FON` over it).
`rdfont()` needs the first 1536 bytes, the 96 glyphs for ASCII 0x20–0x7F,
and takes another 512 if they are there — 32 more glyphs for the control
codes 0x00–0x1F, which is what sets `fontext`:

```c
c &= 0x7f;
if (c < 32) { if (fontext) c += 96; else c = 0; }
else        c -= 32;
fp = &fontdat[c << 4];
```

`drwchar(y, x, c, colour, gray)` (`drwchar.c`) plots one glyph and returns
its width:

| Screen | Glyph | How |
|---|---|---|
| mono 640×400 | 16×16 | all 16 font rows; each byte doubled to 16 pixels by `dblbits()` |
| low 320×200 | 8×8 | only the odd rows of the glyph; four plane bytes at stride 2 |

The half-tone `gray` pattern `0x5555` is applied on the mono branch only —
grey text in low resolution is a colour, not a stipple. `plnmask()`
(`plnmask.c`) reduces the colour byte to a mask and an XOR value per
plane, and `drwchar` caches the four pairs so a run of glyphs in one
colour computes them once.

A colour byte is `INK(fg, bg)` = `bg << 4 | fg` (`dialog.h`), indexing
ALWAYS.TLB's palette: `INK_TEXT` is black on white, `INK_LABEL` white on
teal (a button), `INK_CHOSEN` red on teal, `INK_DIMMED` grey on white,
`INK_HEADING` blue on white. `txtcolr()` (`txtprnt.c`) also takes the
three negative shorthands `TX_NORMAL` (white on black), `TX_INVERSE`
(black on white) and `TX_GREY`.

Text goes through the game's own formatter:

```
prntat(y, x, colour, fmt, ...)  ->  txtcolr, txtpos (scalexy), txtprnt
txtprnt(fmt, ...)               ->  doprnt(fmt, args, txtputc, "vka", ...)
txtputc(c)                      ->  txtx += drwchar(txty, txtx, c, txtclr, txtgray)
```

`doprnt()` (`doprint.c`) is not C's printf. Besides `%c %d %u %x %o %s
%l`, it has:

| Directive | Effect |
|---|---|
| `%r` | recursion — takes a format and an argument pointer and re-enters |
| `%z` | emit *N* NULs |
| `%g` | reposition the argument pointer |
| `%N(` … `%)` | repeat the block *N* times, where *N* is the argument |
| `%[` `%;` `%:` `%]` | select the alternative the argument names |
| `%+ %- %* %/ %\ %# %& %\| %^ %~ %< %> %b` | rewrite the current argument in place and re-parse without consuming it |

and a caller may pass a parse table of its own. `txtprnt` passes `"vka"`,
so inside any string `prntat()` prints, **`%Nv` moves the pen to logical
row *N*, `%Nk` to column *N*, and `%Na` sets colour *N*.** The printer
side uses the same formatter with the padding directives `%27 ` and
`%(_%)`.

`ctrtext()` centres on screen by backing up half of `CHR` per character;
`ctrline()` centres inside an 80-column line for the printer.

## Palette

`setpal(p)` (`setpal.c`) takes a 64-byte block of sixteen `{pad, R, G, B}`
entries on a 0…255 scale and divides each gun by 36 — 255 becomes 7 and 0
stays 0 — into the ST's `$0RGB` shifter words:

```c
for (i = 0; i < 16; i++) {
        p++;
        stpal[i]  = ((*p++ & 0xff) / 36) << 8;
        stpal[i] += ((*p++ & 0xff) / 36) << 4;
        stpal[i] +=  (*p++ & 0xff) / 36;
}
Setpallete(stpal);
```

Those blocks are **tiles**: `TPallette(group, tile, ...)` (`tmouse.c`)
refuses any tile whose format is not 10, copies its 64 bytes and installs
them. `main()` calls `TPallette(TG_ALWAYS, 0, 0)` immediately after
loading ALWAYS.TLB, so the palette the whole game runs in is tile 0 of
ALWAYS.TLB — and the screens that want their own, such as SPLASH and
CREDITS, carry another one.

The only palette in the binary is `scrpal[16]` (`scrinit.c`):

```c
0x000, 0x777, 0x131, 0x053, 0x361, 0x006, 0x347, 0x700,
0x740, 0x761, 0x333, 0x555, 0x321, 0x532, 0x505, 0x643
```

but it is not the game's palette. `scrinit()` *swaps* it with the
hardware — `scrpal[i] = Setcolor(i, scrpal[i])` — so after startup the
array holds TOS's colours, and `screxit()` swaps them back. It is the boot
palette, live only until the first `TPallette()` call. Accordingly the
index names in `colours.h` (`CLR_WHITE` 1, `CLR_RED` 2, `CLR_TEAL` 13, …)
describe ALWAYS.TLB's palette, which is in the tile library and not in the
C; they do not match `scrpal[]`'s values.

`newpal()` (`scrsize.c`) is `Vsync(); setpal(pal); scrflip();` — its
`speed` argument is accepted and ignored, so there is no fade in this
build. `setcolr()` (`scrback.c`) sets a single entry.

## The mouse pointer

The pointer is a 16×16 software sprite redrawn once per VBL (`mouvbl.c`),
with the IKBD's 640×400 motion space mapped down to the screen
(`iscolor ? x >> 1 : x`, `ismono ? y : y >> 1`).

`Tmouse(group, tile)` (`tmouse.c`) makes a tile into the pointer: the
tile's hot spot becomes the sprite's, the first 32 bytes of the body are
the mask, and the plane bodies follow — a `TY_MONO` tile clears planes 1
to 3. `moudef()` (`mouse.c`) compares the new shape with the installed one
and does nothing if they are the same. The four shapes (`tile.h`) are

| Constant | When |
|---|---|
| `PTR_ITEM` (1) | over a dialog item or a menu entry |
| `PTR_IDLE` (2) | over nothing |
| `PTR_BUSY` (3) | the hourglass, while the disk works |
| `PTR_BLANK` (4) | none: a message box is up |

and `dlgpoll()` sets one of the first two on every poll unless the item
under the pointer names its own in `di_cursor`. In the ST's ALWAYS.TLB the
first two tiles are the same pointing hand.

Hiding is a nesting counter, not a flag. `mouhide(y, x, y2, x2)` bumps
`gmhide` and lifts the cursor **only if it overlaps the rectangle** — with
a special case for a cursor in the last word of a line, whose right half
is drawn into the first word of the next. `moudraw()` decrements the
counter or redraws. Every renderer brackets its writes with the pair, and
`scrflip()` carries the cursor's backing store across the page swap.

## The libraries on the disk

Entry counts read from the files' own headers (`../Omega_Python/disk/`):

| File | Entries | | File | Entries |
|---|---:|---|---|---:|
| ALWAYS.TLB | 63 | | POSIT.TLB | 14 |
| TERRAIN.TLB | 96 | | PROMO.TLB | 2 |
| TANKS.TLB | 45 | | CHASSIS.TLB | 1 |
| OMEGA.TLB | 9 | | MAINSCR.TLB | 1 |
| SPLASH.TLB | 80 | | SIMULAT.TLB | 1 |
| START.TLB | 4 | | TEAM.TLB | 1 |
| CREDITS.TLB | 2 | | TEREDIT.TLB | 9 |
| EDIT.TLB | 6 | | DUP.TLB | 1 |
| COMBAT.TLB | 3 | | IOBOX.TLB | 3 |
| DEBUG.TLB | 2 | | | |

343 tiles in all. TERRAIN.TLB's 96 are the battlefield's terrain codes, in
the order `fldmap` stores them; TANKS.TLB's 45 are eight hull directions,
eight turrets, eight scanner arcs, twenty shot frames and the explosion
(`tile.h`).

# OMEGA Playfield Rendering: how the battle screen is drawn

This document describes how `OMEGA.PRG` draws the battlefield and the status
panel while a battle runs. The only reference is the byte-identical C
reconstruction in `recon/omega/`: every function below is named as its C file
names it. The addresses are text offsets as the C file headers give them; add
`0x10000` to get the Ghidra address, so `drwfld` at `0x2059e` is `0x3059e` in
Ghidra. The last section says how the Python renderer (`omega_sim/render`)
compares.

Several C file headers were written before the names were settled, and a few
of them still say "colour 3" where the code passes the tile group `TG_TERRAIN`
(3) to `Tdraw`. Where a header and the code disagree, this document follows
the code.

## 1. Coordinates

### Logical screen coordinates (`coords.h`)

Every drawing call takes logical coordinates, and `scalexy()` (`keyget.c`)
turns them into pixels:

| Value range | Meaning | Macro |
|---|---|---|
| up to 1000 | pixels | — |
| around 2000 / 4000 / 6000 | whole cells from the top-left / bottom-right / centre | `CELL`, `CELL_FAR`, `CELL_MID` |
| around 8000 / 10000 / 12000 | half cells from the top-left / bottom-right / centre | `AT`, `AT_FAR`, `AT_MID` |

A cell is `CELLPX` = 8 pixels, or `CELLPX_LOW` = 4 pixels when `iscolor` is
set (the colour low-resolution screen). So `AT(n)` is `n` half cells: 2 pixels
each in colour, 4 pixels each on the monochrome screen. `CHR` = 4 half cells
is the height of one text line.

### Battlefield squares

The map is `fldmap[64][64]` (`MAPSIZE`), one byte per square:

| Bits | Meaning |
|---|---|
| 0..6 (`FM_CODE`) | the terrain code, which is also the tile number in `TERRAIN.TLB` (0..95) |
| 7 (`FM_TANK`) | a cybertank stands on this square |

Row 0, row 63, column 0 and column 63 are the brick edge (`TR_EDGE` 82).
`terrtyp[96]` (`operand.c`) sorts the codes into the classes of `tile.h`:
`TT_ROAD` 0, `TT_GROUND` 1, `TT_WATER` 2, `TT_DEBRIS` 3, `TT_TREES` 4,
`TT_HOUSE` 5, `TT_WALL` 6. The codes the battle itself writes are
`TR_CRATER` 79, `TR_STUMPS` 80, `TR_BLAST` 81, `TR_HQ` 83 and `TR_HQRUIN` 84.

The tank bit is maintained by:

* `fldocc(row, col)` (`0x221e4`): sets bit 7 at battle setup;
* `tnkmov(t, row, col)` (`0x2124a`): sets bit 7 on the new square, then clears
  it on the old one;
* `fldset(y, x, code)` (`0x208b6`): writes a new terrain code and puts bit 7
  back if `tnkat()` still finds a tank there (except for `TR_HQ`);
* `fldclr()` (`0x2041a`): clears bit 7 on all 4096 squares. Its callers are
  `clrtnks.c`, `ldfld.c` and the terrain editor.

`tnkat(y, x)` (`0x20762`) walks the roster and returns the index plus one of
the tank whose registers 23/22 (`R_TANKY`/`R_TANKX`) are that square. It skips
a tank whose `R_ISDEAD` is negative (`DEAD_GONE`) and returns 0 when no tank is
there.

### The 9x9 view (`MAPVIEW`)

`commons.h` defines `MAPVIEW` = 9. The view is centred on the global square
`currow`/`curcol`, which is the followed tank's square:

```c
WORD vwtop()  { return max(currow - MAPVIEW / 2, -3); }   /* 0x204b0 */
WORD vwleft() { return max(curcol - MAPVIEW / 2, -3); }   /* 0x20490 */

WORD inview(row, col)                                     /* 0x203b4 */
{   return row >= vwtop() && row < vwtop() + MAPVIEW
        && col >= vwleft() && col < vwleft() + MAPVIEW; }

WORD fldvis(y, x)                                         /* 0x20730 */
{   return !optchk(OPT_NOGRAPH) && inview(y, x); }

WORD onmap(row, col)                                      /* 0x2037a */
{   return row >= 0 && row < MAPSIZE && col >= 0 && col < MAPSIZE; }
```

`inview()` returns true when the square is inside the view. `fldvis()` also
requires that the graphic view is up. The window can hang over the map edge,
which is why every square goes through `onmap()` before `fldmap` is read.

`fldxy(y, x, &py, &px)` (`0x20518`) turns a square into the logical corner
`Tdraw` takes:

```c
*px = AT(8)  + (x - vwleft()) * 8;
*py = AT(13) + (y - vwtop() + 1) * 8;
```

A square is 8 half cells, which is 16 pixels in colour. The `+ 1` makes `py`
the square's lower edge. The view therefore covers `AT(13)..AT(85)` by
`AT(8)..AT(80)`, which is 144 by 144 pixels in colour.

The functions that go the other way are:

* `fldrc(y, x, &row, &col)` (`0x204d0`): turns a logical point back into a
  square, as `currow - MAPVIEW/2 + (y - AT(13)) / 8`. It does not apply the
  `-3` clamp that `vwtop()`/`vwleft()` apply. The clamp only matters when the
  followed tank stands on row or column 0.
* `fldin(sy, sx)` (`0x20984`): tests whether a logical point lies inside the
  view rectangle.

`fldstep(row, col, dir, &nrow, &ncol, lim)` (`0x21a3c`) gives the neighbouring
square in compass direction `dir`, using `stpdrow`/`stpdcol` (N = 0,
clockwise). It returns false and hands back the old square when the result
falls outside the limit pair `stplo[lim]`/`stphi[lim]`.

## 2. Display modes and options

The display options are bits in one option word, which `optchk(mask)`
(`0x202ac`) tests (all bits of the mask must be set) and `optset()` writes
(`options.h`):

| Bit | Name | Meaning |
|---|---|---|
| 0x01 | `OPT_NOGRAPH` | no graphic view (the text view, and also set together with `OPT_SATVIEW`) |
| 0x02 | `OPT_SATVIEW` | the satellite view |
| 0x04 | `OPT_TERRED` | the battlefield editor is running |
| 0x08 | `OPT_BLOCKS` | the editor edits blocks |
| 0x10 | `OPT_PLOP` | the editor's plop mode |
| 0x80 | `OPT_NUMBERS` | tanks are drawn as numbers instead of icons |

`dspmode()` (`0x202ca`) folds these into one of three views (`dspmode.h`):

```c
return optchk(OPT_SATVIEW) ? DV_SATELLITE : optchk(OPT_NOGRAPH);
/* DV_CLOSE 0, DV_FIGURES 1, DV_SATELLITE 2 */
```

`btlopts()` (`btlscr.c`, the "default display options" menu item) clears both view bits. `batmenu()`
(`batmenu.c`) changes them from the menu:

* **Satellite** sets both `OPT_SATVIEW` and `OPT_NOGRAPH` and calls
  `drwdisp()`. Turning it off clears both and calls
  `seltank(curtank, TRUE)`, which redraws the close view.
* **Graphics** switches between the close view (both bits clear) and the text
  view (`OPT_NOGRAPH` only).
* **Numbers** toggles `OPT_NUMBERS` and calls `drwdisp()`.

Because the satellite view also sets `OPT_NOGRAPH`, `fldvis()` is false
whenever the satellite view is up. So no tactical-view drawing happens in
satellite mode.

## 3. The whole-view redraw: `drwdisp` (`0x2167c`)

```c
mode = dspmode();
if (mode == DV_CLOSE) {
    drwfld(0, TRUE);          /* the terrain */
    drwtnks();                /* the tanks on top */
} else if (mode == DV_FIGURES) {
    drwbeg();
    fillrec(AT(13), AT(8), AT(85), AT(80), CLR_BLACK);
    /* three centred lines at AT(39), AT(47), AT(55), white on black:
       "SIMULATION" / "IN" / "PROGRESS", or "EVALUATION" / "IN" /
       "PROGRESS" in an evaluation (simtxt[]) */
    drwshow();
} else {
    drwshow();
    mapdraw();                /* the satellite map */
}
```

`drwdisp()` is called in these places:

* when the battle screen is built (`runsim.c`);
* after `rstbatl()` starts the next battle of a series (`simidle`, and the
  Restart menu item);
* from `seltank()` when the followed tank changes;
* from `tnkmov()` each time the followed tank moves (§6).

`drwbeg()` and `drwshow()` bracket drawing on the hidden page:

* `drwbeg()`: if `scrback()` says drawing goes to the back page, it copies the
  page (`scrcopy`) and calls `setshow(0)`;
* `drwshow()`: otherwise it presents the page with `scrflip()` and
  `setshow(TRUE)`.

### `drwfld(blocks, show)` (`0x2059e`): the terrain

```c
mark = optchk(OPT_TERRED) && !optchk(OPT_PLOP);
mode = optchk(OPT_BLOCKS);
drwbeg();
fillrec(AT(13), AT(8), AT(85), AT(80), CLR_BLACK);
for (row = trow = vwtop(), y = AT(21); row < trow + MAPVIEW; row++, y += 8)
    for (col = lcol = vwleft(), x = AT(8); col < lcol + MAPVIEW; col++, x += 8)
        if (onmap(row, col)) {
            c = fldmap[row][col];
            Tdraw(y, x, TG_TERRAIN, c & FM_CODE);
            if (mark && ((mode == 0 && row == currow && col == curcol)
                      || (mode == 1 && (c & FM_TANK))))
                fldmark(row, col);
        }
if (blocks) drwblk(0);
if (show)   drwshow();
```

Squares off the map stay black. The marker is only used by the battlefield
editor (`OPT_TERRED`). `fldmark()` (`0x20556`) XORs the square with
`CLR_INVERT`. In battle `drwfld` is always called as `drwfld(0, TRUE)`; the
other callers are the editor (`temode.c`, `teblock.c`, `tepalet.c`) and the
HQ placement screen (`posset.c`).

### `drwtnks()` (`0x21896`) and `drwtank()` (`0x2178e`): the tanks

`drwtnks()` loops over every tank. For each one it calls `tnkcur(i)`, and if
`inview(tnkrow, tnkcol)` is true it calls
`drwtank(tnkrow, tnkcol, tnkhul, tnkdir, i, FALSE)`.

`tnkcur(t)` (`0x2031a`) caches four registers of tank `t` in globals:

| Global | Register |
|---|---|
| `tnkrow` | 23 (`R_TANKY`) |
| `tnkcol` | 22 (`R_TANKX`) |
| `tnkhul` | 19 (`R_TANKDIR`) |
| `tnkdir` | 62 (`R_DRAWDIR`, the direction the turret is drawn facing) |

```c
VOID drwtank(row, col, face, turn, t, erase)
{
    fldxy(row, col, &y, &x);
    if (erase)
        Tdraw(y, x, TG_TERRAIN, fldmap[row][col] & FM_CODE);
    if (INVGet(t, R_ISDEAD) < DEAD_NO)     /* DEAD_GONE: nothing to draw */
        return;
    if (optchk(OPT_NUMBERS))
        prntat(y - 6, x, TX_NORMAL, "%02d", t + 1);
    else {
        Tdraw(y, x, TG_TANKS, face ? face - 1 : TNK_BODY + 7);
        Tdraw(y, x, TG_TANKS, turn ? TNK_TURRET - 1 + turn : TNK_TURRET + 7);
    }
}
```

A live tank is two `TANKS.TLB` tiles on top of each other:

* the hull, tile `(dir - 1) mod 8` (0..7);
* the turret, `8 + (dir - 1) mod 8` (8..15).

With `OPT_NUMBERS` set, the hull and turret are replaced by the tank's 1-based
number. A tank that has been blown up (`DEAD_GONE`) is not drawn at all; its
square shows the wreck tile that `explode()` wrote (§6).

`shwtank(t, bg)` (`0x2174c`) is `tnkcur(t)` followed by
`drwtank(..., t, bg)`. The incremental paths use it with `bg = TRUE`, so the
terrain is repainted first.

`TANKS.TLB` (`TG_TANKS`, `tile.h`) holds, eight compass directions per run:

| Tiles | Contents |
|---|---|
| 0..7 (`TNK_BODY`) | hulls |
| 8..15 (`TNK_TURRET`) | turrets |
| 16..23 (`TNK_SCAN`) | scanner arcs |
| 24..43 (`TNK_SHOT` + pic) | shot frames |
| 44 (`TNK_BLAST`) | the big explosion |

### HQ squares

In a battle, a team's HQ is simply terrain code `TR_HQ` on its start square,
which `batlset.c` writes. `drwfld` draws it like any other square, and a
destroyed HQ becomes `TR_HQRUIN` through `hitfld()`/`fldset()`. `drwstrt()`
(`0x2220a`) draws `TR_HQ` on both start squares, but its only caller is the
HQ placement screen (`posset.c`), not the battle. A clearance evaluation
places no HQs.

## 4. One-square repaint: `fldrdw(row, col, mode)` (`0x207d2`)

```c
t = 0;
if (!fldvis(row, col)) {
    if (optchk(OPT_SATVIEW))
        mapcell(row, col);                 /* the satellite map's pixel */
} else if (onmap(row, col)) {
    if (mode == 2)
        t = tnkat(row, col);
    fldxy(row, col, &y, &x);
    if (t)
        shwtank(--t, TRUE);                /* terrain, then the tank */
    else
        Tdraw(y, x, TG_TERRAIN, fldmap[row][col] & FM_CODE);
}
```

Callers pass `mode` 2, which means a tank on the square is redrawn with it,
or 0. The main callers are:

* `fldset()`, which repaints every terrain change;
* `drwstep()`;
* `fldrdp()`, which repaints four squares;
* `tnkfire()`;
* `tnkmov()`, for the square a tank has left.

The same call does the right thing in all three views:

* **close view:** the square is redrawn if it is in the window;
* **satellite view:** its pixel is repainted;
* **text view:** nothing is drawn.

## 5. The satellite view

### `mapdraw()` (`0x21dee`)

1. Clears the view rectangle `AT(13)..AT(85)` by `AT(8)..AT(80)`, then prints
   "OSICOM I Orbital" at `AT(13), AT(12)` and "Satellite  Relay" at
   `AT(17), AT(12)`.
2. Paints all 4096 squares. Square `(y, x)` becomes a one-unit `fillrec` at
   `AT(21) + y, AT(12) + x` in colour `terrcol[code]`. `terrcol[96]`, defined
   in `sndfx.c`, is the terrain colour table. One unit is 2 pixels in colour,
   so the map is 128 by 128 pixels. After each row the loop waits for the next
   75 Hz tick (`timrd()`, calling `idle_tick()`), so the map builds up row by
   row at 75 rows a second.
3. If `OPT_NOGRAPH` is clear, it draws a yellow `drawbox` one unit outside the
   9x9 window, clipped to the map. In practice this never happens, because
   the satellite view always sets `OPT_NOGRAPH`.
4. Resets the blink timer: `blinktm = 0` and `blink = 0`.

The routines that keep the map up to date are:

* **`mapcell(y, x)` (`0x22126`)** repaints one square. A square with the tank
  bit blinks: the followed tank alternates colour 4 (yellow) with colour 7
  (dark blue), and any other tank alternates `blink`, which is colour 0 or 1.
  Any other square gets `terrcol[code]`.
* **`mapblnk()` (`0x22066`)** runs from `simidle()` while the satellite view
  is up. At most every 30 ticks (0.4 s) it flips `blink` and repaints every
  tank's blip. It paints the dead tanks first, then the live ones, and the
  followed tank last.
* **`drwblip(n)` (`0x21f94`)** paints one blip, a one-unit `fillrec` at the
  tank's square:

  | Tank | Colour |
  |---|---|
  | `R_ISDEAD` set | 2 (red), or 3 on the bright phase when it is the followed tank |
  | live, followed | 4 / 7 |
  | live, other | `blink` (0 / 1) |

  A destroyed tank therefore stays on the map as a red blip.

When `OPT_SATVIEW` is set, `tnkmov()` repaints only the old and the new
square with `mapcell()`.

## 6. What the battle draws as it runs

Nothing redraws the view once per tick. The simulation draws while it runs,
from inside the routines that change the state, and all the waiting is
synchronous: `delay(n)` (`0x2095a`) calls `idle_tick()` until the 75 Hz clock
`timrd()` has advanced `n` ticks, and the battle does not advance meanwhile.

### Moves: `tnkmov(t, row, col)` (`0x2124a`)

`tnkmove()` calls this for each square a tank steps into. After updating
registers 23/22 and the tank bits:

```c
if (optchk(OPT_SATVIEW)) {
    mapcell(orow, ocol);
    mapcell(row, col);
} else if (t == curtank) {           /* the followed tank */
    currow = row; curcol = col;
    mapset(curcol - 1, currow - 1);
    drwdisp();                       /* the whole view, re-centred */
} else {
    if (fldvis(orow, ocol)) fldrdw(orow, ocol, 0);
    if (fldvis(row, col))   shwtank(t, TRUE);
    delay(12L);
}
```

Each step of the followed tank redraws the whole view, so there is no
scrolling: the window jumps one square. In the text view that means
redrawing the three text lines. A step by any other tank costs a 12-tick
(160 ms) `delay`. That `delay` is outside the visibility tests, so it happens
even in the text view; only the satellite view skips it.

### Turns and turret rotation

* **`tnkturn(tank, dir, turret)` (`0x20ff0`)** turns the hull. `opturn()`
  calls it for every TURN statement, with `turret` set. If the tank is
  visible (`fldvis`):
  1. With `turret` set, it first swings the turret round to the hull's
     heading using `tnkrot`.
  2. It then steps the hull one notch (45°) at a time with `dirstep()`
     (`0x20e9e`). Each step redraws the tank, plays `SFX_TURN` if it is the
     followed tank, and waits 20 ticks (the last step does not wait).

  At the end it writes `R_TANKDIR`, and with `turret` also `R_DRAWDIR`.
* **`tnkrot(tank, dir)` (`0x20f16`)** swings the drawn turret the same way,
  one notch at a time with `SFX_TURRET` and 12 ticks per notch, and then
  writes `R_DRAWDIR`. It is called:
  * by `oprot()` (the ROTATE SCANNER statements);
  * by `doscan()` for every DETECT, and for every SCAN the scanner can make
    (a wrecked or missing scanner, or an empty tank, returns first), turned to
    the direction being looked at;
  * by `tnkfire()` before a shot.

`R_DRAWDIR` (register 62) is what `drwtank` draws as the turret. It is not
the scanner register `R_SCANDIR` (1). For example, a DETECT at another
heading turns the drawn turret but leaves `SCANDIR` alone.

### The scan arrow: `drwstep(tank)` (`0x21110`)

`doscan()` calls this right after `tnkrot()`. It takes the square next to the
tank in direction `R_DRAWDIR` (`fldstep(..., 1)`). If that square is visible,
it draws the scanner-arc tile `TNK_SCAN + (dir - 1) mod 8` (16..23) there,
waits 8 ticks, and puts the square back with `fldrdw(y, x, 2)`. Every SCAN and
every DETECT flashes this arrow once.

### Shots: `tnkfire(tank, row, col, kind)` (`0x20b44`)

`dofire()` calls this with the square where the shot stopped and the shot
kind. The shot walks at most four squares along the line and stops early at a
tank or at terrain of class `TT_DEBRIS` or higher (`dofire.c`). The kinds are:

| Kind | Weapons |
|---|---|
| `SH_SHELL` 0 | Piercing, Explosive, HEAT, Nuke |
| `SH_GAUSS` 1 | Gauss Gun |
| `SH_PLASMA` 2 | Plasma Gun |
| `SH_BEAM` 3 | Laser, Turbo Laser |

The routine runs in this order:

1. With `OPT_NOGRAPH` set it returns at once. This covers the text and
   satellite views, so the turret is not turned and `R_DRAWDIR` is not
   written for this shot. The damage is still done by `dofire()`, which
   calls `hittnk()`/`hitfld()` after `tnkfire()` returns.
2. It sets the clip rectangle to the view. `flddir()` (`0x20a52`) works out
   the compass direction between the two squares from their screen corners;
   an unexpected result is reported as "Bad Shot from %d,%d to %d,%d". Then
   `tnkrot()` swings the turret round.
3. It computes the start point: the centre of the firing square
   (`y - 4, x + 4`), moved half a square (`shtdrow`/`shtdcol`, ±4) along the
   heading to the muzzle. The end point is the centre of the target square.
   Then `scrcopy()`.
4. It draws the shot:
   * **Beam** (Laser and Turbo Laser), only if the firing square or the
     target is in the view: one white line from the muzzle to the target
     (`drwline`, `0x1d9c8`), `SFX_BEAM`, a 40-tick delay, `scrflip()`.
   * **Every other kind** travels. The number of steps is
     `n = max(|dy|, |dx|) / 2` in half-cell units, which is four steps per
     square. Each step whose point is inside the view (`fldin`):
     1. plays `SFX_SHOT + kind` (first step only);
     2. calls `drwshot()` on the hidden page and `scrflip()`s;
     3. waits out the rest of two ticks;
     4. `scrcopy()`s and repaints the four squares under the sprite with
        `fldrdp(y + 4, x - 4)` (`0x20ac2`), which calls `fldrdw(..., 2)` on
        (row-1, col), (row, col), (row-1, col+1) and (row, col+1).
5. If the target square is visible, it draws `TNK_BLAST` (tile 44) on it. If
   `sndfx(SFX_BLAST)` played nothing (sound off), it waits 32 ticks instead,
   so the sound is the timing. Then it repaints the square with
   `fldrdw(row, col, 2)`.
6. It ends with `scrfull()`, which lifts the clip.

`drwshot(y, x, kind, step)` (`0x209c2`) draws one frame. It handles only
kinds 0..2; the beam has no sprite. It computes

```
pic = shotpic[kind]              (0, 1, 3)
    + 1 on alternating steps     (Gauss and Plasma only)
    + 5 * (x & 3)
```

and draws tile `TNK_SHOT + pic` at `(y + 4, (x & ~3) - 4)`. The sprite's
position is snapped to a 4-unit grid, and the low two bits of `x` choose one
of four banks of five frames, so the sub-square position is encoded in the
frame choice.

### Terrain changes

`hitfld()` (`usefuel.c`) and `tnkmove()` change terrain through `fldset()`,
and `fldset()` repaints the square through `fldrdw(y, x, 2)`, so every change
shows at once in whichever view is up. The changes are:

* a shot that stops on terrain turns the square into `TR_CRATER` 79, except
  for water and walls (classes 2 and 6);
* bridges 90/91 become water 52;
* an HQ becomes `TR_HQRUIN`;
* a tank that crushes trees leaves `TR_STUMPS` 80;
* a tank that crushes a house or HQ leaves crater 79.

### Deaths: `explode(tank, crater)` (`0x213ca`)

At the end of every pass in which a tank acted, `simkill()` (`0x1b80e`)
handles each tank whose `R_ISDEAD` is positive (`DEAD_HIT`). It sets the tank
to `DEAD_GONE` and calls `explode(t, TRUE)`, which does the following:

1. Writes `TR_BLAST` 81 to the tank's square with `fldset()`, unless the
   square is water. This is the permanent wreck.
2. If the square is visible, flashes it five times: the blast tile for 6
   ticks, then `shwtank()` for 6 ticks. Because the tank is already
   `DEAD_GONE`, `shwtank()` only repaints the terrain.
3. Draws the square's final terrain.

A tank that runs out of fuel is not exploded. It stays on the map, drawn
normally.

## 7. The status panel: `statdrw()` (`0x6024`)

`simidle()` (`simchar.c`, `0x05936`), the battle screen's idle step, calls
`statdrw()` after every `simexec()` call. The key handler `simchar()` calls it
too when the followed tank changes. Each item keeps its last drawn value in
`lastval[]` and is redrawn only when that value changes:

| Item | Drawn as |
|---|---|
| panel title | `"%s-%d"`: the followed tank's name and 1-based number |
| six gauges (`gaugreg`: registers 18, 17, 25, 24, 4, 28 = FUEL, INTDAMAGE, ARMORDAMAGE, TREADDAMAGE, SCANDAMAGE, WEAPDAMAGE) | `drwgaug(row, v, i)` (`0x5f24`) draws a bar at rows `AT(15)`, `AT(23)`, `AT(29)` and on in steps of 6. The fuel gauge (i = 0) has a full scale of 70, green for what is left and red for the rest. The damage gauges have a full scale of 100, red for damage and green for the rest. |
| battles in the series | `"%2d"`, or two special glyphs from 100 up |
| number of this battle | `batlcur % 100` |
| `R_WINS` of the followed tank | `"%2d"`, or `"--"` from 100 up |
| live tanks | `simval(0)` = `numlive` |
| direction lamps | `drwlamp()` (`0x5d80`). The hull direction (`R_TANKDIR`, 0 shown as 8) is lit in colour 2; the scanner direction (`R_SCANDIR`) in colour 6; one lamp in colour 10 when they agree. |
| lock lamp | `R_SCANLOCK` non-zero, colour 5 |
| shield lamp | `R_SHIELDUP` non-zero, colour 5 |
| "being scanned" lamp | the followed tank carries the Listener and some tank's `R_SCANLOCK` names it in its low nibble, colour 5 |
| scanner blip | `scnblip(delrow, delcol, 1)` (`0x5e1a`) marks where the last scan by the followed tank found something (`simval(1)`, `simval(2)`). Offsets up to ±4 squares are drawn one unit per square; beyond that they are compressed to a third, up to 20 squares. The old blip is erased first. |

In test mode (`SM_TEST`) the title is drawn and then `varshow(0)` draws the
register page instead of the gauges and lamps.

`delrow`/`delcol` are set by `doscan()`, `launscn()` and `scnlock()` when the
running tank is the followed one. `simval(3)` clears them after each battle,
and `picktnk()` clears them when the followed tank changes.

## 8. Order of events in one idle step

1. `simidle()` calls `simexec()`, which runs passes over the roster until one
   tank executes an opcode. The drawing described in §6 happens inside that
   call: `tnkmove` → `tnkmov`, `oprot`/`opturn` → `tnkrot`/`tnkturn`,
   `doscan` → `tnkrot` + `drwstep`, `dofire` → `tnkfire` + `fldset`, and at
   the end of the pass `simkill` → `explode`.
2. If `simover()` says the battle is over, `simidle()` calls `endbatl()`,
   counts the battle, clears the blip, calls `statdrw()`, and either ends the
   series or calls `rstbatl()` + `drwdisp()` for the next battle.
3. `statdrw()` runs.
4. In the satellite view, `mapblnk()` runs.

## 9. Other files in the brief

* `simdraw.c` (`0x25022`) is not battle drawing. It repaints the name fields
  ("Primary Tank", the "Other Tanks" list, "Battlefield") of the simulation
  setup screen.
* `scanner.c` (`0x1378e..0x13cc2`) is the identification disk's retina-scan
  animation, not the tank scanner. The tank scanner is drawn by `drwstep()`.

## 10. The Python renderer (`omega_sim/render`)

The Python renderers are a debugging view, not a copy of the game's screen.
`renderer.py` (SDL2) and `web_renderer.py` (PIL, served by `web_server.py`)
share `_layout.py`. They correspond to the game as follows:

| Game (C) | Python |
|---|---|
| 9x9 view centred on the followed tank (`vwtop`/`vwleft`, clamp -3), redrawn whole when that tank moves | `VIEW_TILES_X/Y` = 24 squares centred on `state.tracked_tank`, redrawn every frame (`draw_frame`); squares off the map are filled with `OOB_COLOR` |
| `Tdraw(TG_TERRAIN, fldmap & FM_CODE)` | `TERRAIN.TLB` tile `battlefield.get_tile_index()` (the byte & 0x7f), 16 pixels a square (`TILE_SIZE`) times `scale`, with each tile's hot spot subtracted; a missing texture falls back to a colour by `get_type()` (`TILE_TO_TYPE`, 7 for a tank square) |
| hull tile `(R_TANKDIR - 1) mod 8`, turret `8 + (R_DRAWDIR - 1) mod 8` | the same hull tile; the turret is taken from `SCANDIR`, not from register 62 |
| `OPT_NUMBERS` shows the tank number | not implemented; tanks are tinted by team (`TEAM_TINTS`) and the tracked tank gets a white ring |
| a `DEAD_GONE` tank is not drawn, its square shows `TR_BLAST` | the wreck tile is in the map as in the game, but `is_dead` tanks are still drawn, tinted grey (`DEAD_TINT`) |
| synchronous turn, turret and scan-arrow animations, `delay()` pacing | none; the simulation never waits for drawing |
| `tnkfire`: travelling sprites 24..43, a white line for lasers, blast tile 44 | `SimState.visual_events`, a queue of point and trail events with lifetimes in frames (explosion 8, projectile 4 or the path length, laser 2, plasma 3), aged by `vm._advance_visual_events()`. Projectiles are drawn with tile 44 (`SPRITE_EXPLOSION`) sliding along the path, beams as a coloured line. |
| satellite map: `terrcol[]` colours, 1 unit a square, blinking blips (`mapcell`, `mapblnk`, `drwblip`) | `_draw_satellite`: colours by terrain class (`FALLBACK_TILE_COLORS`), live tanks as steady team-coloured 2x2 squares, dead tanks omitted; `renderer.py` also draws a minimap in the panel |
| `statdrw` gauges, lamps and blip | a debug panel with each tank's parts, damage bars, special items and, optionally, a live code trace (`code_trace.py`) |

The simulation itself (`omega_sim/sim`) keeps the game's state that drawing
depends on: the tank bit in the map byte, `R_DRAWDIR` written by turns,
rotations and scans, and the terrain changes made through
`SimState.fldset`/`hitfld`/`explode`. The renderers only read that state.

## 11. Source map

| C function | File | Text offset | Role |
|---|---|---|---|
| `drwdisp` | drwdisp.c | `0x2167c` | redraw the view for the current mode |
| `drwfld` | drwfld.c | `0x2059e` | 9x9 terrain |
| `drwtnks` | drwtnks.c | `0x21896` | all tanks in the view |
| `drwtank` | drwtank.c | `0x2178e` | hull and turret, or the number |
| `shwtank` | shwtank.c | `0x2174c` | `tnkcur` + `drwtank` |
| `tnkcur` | tnkcur.c | `0x2031a` | cache registers 23, 22, 19, 62 |
| `fldrdw` | fldrdw.c | `0x207d2` | repaint one square in any view |
| `fldrdp` | fldrdp.c | `0x20ac2` | repaint four squares under a shot |
| `fldset` | fldset.c | `0x208b6` | write terrain and repaint |
| `fldocc` / `fldclr` | fldocc.c / fldclr.c | `0x221e4` / `0x2041a` | set / clear tank bits |
| `tnkat` | tnkat.c | `0x20762` | which tank is on a square (+1) |
| `onmap` | onmap.c | `0x2037a` | square is on the map |
| `inview` / `fldvis` | inview.c / fldvis.c | `0x203b4` / `0x20730` | square is in the view (/ and graphics on) |
| `vwtop` / `vwleft` | vwtop.c / vwleft.c | `0x204b0` / `0x20490` | view origin |
| `fldxy` / `fldrc` | fldxy.c / fldrc.c | `0x20518` / `0x204d0` | square to screen and back |
| `fldin` | fldin.c | `0x20984` | screen point in the view |
| `fldstep` | fldstep.c | `0x21a3c` | neighbouring square |
| `fldmark` | fldmark.c | `0x20556` | XOR marker (editor) |
| `dspmode` / `optchk` | dspmode.c / optchk.c | `0x202ca` / `0x202ac` | view mode / option bits |
| `seltank` | seltank.c | `0x211ca` | follow a tank |
| `tnkmov` | tnkmov.c | `0x2124a` | move a tank and draw it |
| `tnkturn` / `tnkrot` | tnkturn.c / tnkrot.c | `0x20ff0` / `0x20f16` | animated hull / turret turn |
| `dirstep` | dirstep.c | `0x20e9e` | one notch toward a heading |
| `drwstep` | drwstep.c | `0x21110` | scan arrow flash |
| `tnkfire` | tnkfire.c | `0x20b44` | shot animation |
| `flddir` | flddir.c | `0x20a52` | direction of a shot |
| `drwshot` | drwshot.c | `0x209c2` | one shot frame |
| `explode` | explode.c | `0x213ca` | wreck and blast flashes |
| `simkill` | simkill.c | `0x1b80e` | explode the dead after a pass |
| `mapdraw` | mapdraw.c | `0x21dee` | satellite map |
| `mapcell` | mapcell.c | `0x22126` | one satellite square |
| `mapblnk` | mapblnk.c | `0x22066` | blink timer |
| `drwblip` | drwblip.c | `0x21f94` | one satellite blip |
| `drwstrt` | drwstrt.c | `0x2220a` | HQ markers (placement screen) |
| `drwshow` | drwshow.c | `0x2044a` | present the hidden page |
| `delay` | delay.c | `0x2095a` | wait n 75 Hz ticks |
| `statdrw` | statdrw.c | `0x6024` | status panel |
| `drwlamp` / `scnblip` / `drwgaug` | setbatl.c | `0x5d80` / `0x5e1a` / `0x5f24` | lamps, blip, gauges |
| `simval` | simval.c | `0x1c8e6` | live count and blip offsets |
| `simidle` / `simchar` | simchar.c | `0x05936` / `0x056f0` | idle step / key handler |
| `batmenu` | batmenu.c | `0x0517a` | view menu items |

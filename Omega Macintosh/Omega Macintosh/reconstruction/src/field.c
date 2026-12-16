/*
 * The battlefield grid and the routines that read and write it.
 *
 * Each function below was disassembled in `../OMEGA_flat.bin' and compared
 * statement by statement with the `recon/omega' module named in its comment;
 * `include/omega_field.h' lists the addresses together.  Every one of them is
 * in CODE 2 except tnkhere, which CODE 7 keeps to itself.
 */
#include "omega_field.h"
#include "omega_simulation.h"
#include "omega_viewport.h"

#include <stdio.h>

/*
 * terrtyp[] -- recon/omega/operand.c, 96 bytes at 0x32F1E on the ST and
 * A5 -740 on the Macintosh, where tnkmove reads it at 0x2CD6E.
 */
uint8_t omega_terrtyp(uint8_t code)
{
    static const uint8_t terrain_type[OMEGA_TERRAIN_CODES] = {
        OMEGA_TT_ROAD,   OMEGA_TT_GROUND, OMEGA_TT_GROUND, OMEGA_TT_GROUND,
        OMEGA_TT_GROUND, OMEGA_TT_GROUND, OMEGA_TT_GROUND, OMEGA_TT_GROUND,
        OMEGA_TT_GROUND, OMEGA_TT_GROUND, OMEGA_TT_ROAD,   OMEGA_TT_GROUND,
        OMEGA_TT_GROUND, OMEGA_TT_GROUND, OMEGA_TT_ROAD,   OMEGA_TT_GROUND,
        OMEGA_TT_GROUND, OMEGA_TT_ROAD,   OMEGA_TT_GROUND, OMEGA_TT_GROUND,
        OMEGA_TT_ROAD,   OMEGA_TT_GROUND, OMEGA_TT_GROUND, OMEGA_TT_GROUND,
        OMEGA_TT_GROUND, OMEGA_TT_GROUND, OMEGA_TT_GROUND, OMEGA_TT_GROUND,
        OMEGA_TT_GROUND, OMEGA_TT_GROUND, OMEGA_TT_GROUND, OMEGA_TT_GROUND,
        OMEGA_TT_GROUND, OMEGA_TT_GROUND, OMEGA_TT_GROUND, OMEGA_TT_GROUND,
        OMEGA_TT_GROUND, OMEGA_TT_GROUND, OMEGA_TT_GROUND, OMEGA_TT_GROUND,
        OMEGA_TT_GROUND, OMEGA_TT_GROUND, OMEGA_TT_GROUND, OMEGA_TT_GROUND,
        OMEGA_TT_WATER,  OMEGA_TT_WATER,  OMEGA_TT_WATER,  OMEGA_TT_WATER,
        OMEGA_TT_WATER,  OMEGA_TT_WATER,  OMEGA_TT_WATER,  OMEGA_TT_WATER,
        OMEGA_TT_WATER,  OMEGA_TT_ROAD,   OMEGA_TT_TREES,  OMEGA_TT_ROAD,
        OMEGA_TT_ROAD,   OMEGA_TT_GROUND, OMEGA_TT_GROUND, OMEGA_TT_GROUND,
        OMEGA_TT_GROUND, OMEGA_TT_WALL,   OMEGA_TT_WALL,   OMEGA_TT_WALL,
        OMEGA_TT_WALL,   OMEGA_TT_HOUSE,  OMEGA_TT_HOUSE,  OMEGA_TT_HOUSE,
        OMEGA_TT_HOUSE,  OMEGA_TT_ROAD,   OMEGA_TT_WATER,  OMEGA_TT_WATER,
        OMEGA_TT_HOUSE,  OMEGA_TT_HOUSE,  OMEGA_TT_HOUSE,  OMEGA_TT_HOUSE,
        OMEGA_TT_TREES,  OMEGA_TT_GROUND, OMEGA_TT_ROAD,   OMEGA_TT_ROAD,
        OMEGA_TT_DEBRIS, OMEGA_TT_DEBRIS, OMEGA_TT_WALL,   OMEGA_TT_HOUSE,
        OMEGA_TT_DEBRIS, OMEGA_TT_WALL,   OMEGA_TT_WALL,   OMEGA_TT_WALL,
        OMEGA_TT_TREES,  OMEGA_TT_GROUND, OMEGA_TT_GROUND, OMEGA_TT_GROUND,
        OMEGA_TT_WALL,   OMEGA_TT_TREES,  OMEGA_TT_WALL,   OMEGA_TT_ROAD
    };

    if (code >= OMEGA_TERRAIN_CODES) {
        return OMEGA_TT_ROAD;
    }
    return terrain_type[code];
}

/* onmap.c (0x510A): the plain array-bounds test on the map. */
int omega_onmap(int16_t row, int16_t col)
{
    return row >= 0 && row < OMEGA_MAP_SIZE && col >= 0 &&
           col < OMEGA_MAP_SIZE;
}

/*
 * fldclr.c (0x5182): walk all 4096 cells with `&= 127'.  The bulk inverse of
 * fldocc -- it wipes the tanks off the map and leaves the terrain alone.
 */
void omega_fldclr(OmegaField *field)
{
    uint8_t *p;
    int i;

    for (p = &field->cell[0][0], i = 0;
         i < OMEGA_MAP_SIZE * OMEGA_MAP_SIZE; p++, i++) {
        *p &= OMEGA_FM_CODE;
    }
}

/* clrtnks.c (0x505A): a bare forwarder to fldclr, and nothing else. */
void omega_clrtnks(OmegaField *field)
{
    omega_fldclr(field);
}

/* fldocc.c (0x6BDE): the "a tank is here" primitive. */
void omega_fldocc(OmegaField *field, int16_t row, int16_t col)
{
    field->cell[row][col] |= OMEGA_FM_TANK;
}

/* rdfld.c: one read of the whole grid, true only on a full-length read. */
bool omega_rdfld(OmegaField *field, const char *path)
{
    FILE *file = fopen(path, "rb");
    size_t read;

    if (file == NULL) {
        return false;
    }
    read = fread(field->cell, 1, sizeof(field->cell), file);
    (void)fclose(file);
    return read == sizeof(field->cell);
}

/*
 * fldclip() -- recon/omega/cansee.c, Macintosh 0x2A6EE, all twelve
 * instructions of it:
 *
 *   0x2A6F2  t = *row -- the pointer is fp@(8), the value parked at fp@(-2)
 *   0x2A6FA  tstw / bges: below zero, `clrw %a0@'
 *   0x2A708  cmpiw #63 / bles: above MAPLAST, `moveq #63 / movew %d0,%a0@'
 *   0x2A718  the same four again for *col, whose pointer is fp@(12)
 *
 * The two clamps are separate `if / else if' chains over the one scratch
 * word, which is why the pointer is reloaded for every store.  MAPLAST is a
 * literal 63 in the image, not the array bound: it is the last INDEX.
 *
 * INERT, and said so rather than left looking covered: the upper test is
 * `> MAPLAST' because the image's is (`cmpiw #63 / bles'), but no test can
 * tell it from `>= MAPLAST' -- the two differ only at MAPLAST itself, where
 * one leaves the value alone and the other writes MAPLAST over MAPLAST.  The
 * same is true of the lower test's `< 0' against `<= 0'.
 */
void omega_fldclip(int16_t *row, int16_t *col)
{
    int16_t t;

    t = *row;
    if (t < 0) {
        *row = 0;
    } else if (t > OMEGA_MAP_LAST) {
        *row = OMEGA_MAP_LAST;
    }
    t = *col;
    if (t < 0) {
        *col = 0;
    } else if (t > OMEGA_MAP_LAST) {
        *col = OMEGA_MAP_LAST;
    }
}

/*
 * stpline() -- recon/omega/cansee.c, Macintosh 0x2A79E, statement for
 * statement.  The frame's four words are dy at -2, dx at -4, n at -6 and m
 * at -8, and the two halves of the `if' are the same code with the axes
 * exchanged (0x2A7D6 and 0x2A866).
 *
 *   0x2A7A2  dy = abs(sr - dr), dx = abs(sc - dc) -- jsr %a5@(2954), which
 *            is jump-table entry 365, the library abs() at 0x14DE4
 *   0x2A7CE  cmpw %fp@(-4),%d0 / bltw -- `dy >= dx' picks the major axis
 *   0x2A7EC  n = abs(*r - dr); a zero returns with nothing written
 *   0x2A7F2  n--
 *   0x2A7F6  *r = sr < dr ? dr - n : dr + n
 *   0x2A81E  m = (n * dx + (dy >> 1)) / dy -- mulsw, asrw #1, extl, divsw
 *   0x2A838  *c = sc < dc ? dc - m : dc + m
 */
void omega_stpline(int16_t sr, int16_t sc, int16_t *r, int16_t *c, int16_t dr,
                   int16_t dc)
{
    int16_t dy;
    int16_t dx;
    int16_t n;
    int16_t m;

    dy = (int16_t)(sr - dr);
    if (dy < 0) {
        dy = (int16_t)-dy;
    }
    dx = (int16_t)(sc - dc);
    if (dx < 0) {
        dx = (int16_t)-dx;
    }
    /*
     * `>=' and not `>', which is the image's `bltw' at 0x2A7D2 -- and the
     * ONE line in this function with no test of its own, because the two
     * spellings differ only when dy == dx, and on a pure diagonal the two
     * arms draw the same squares: m comes out n in both.  Kept because the
     * image has it, and said so here rather than pretended otherwise.
     */
    if (dy >= dx) {
        n = (int16_t)(*r - dr);
        if (n < 0) {
            n = (int16_t)-n;
        }
        if (n == 0) {
            return;
        }
        n--;
        *r = sr < dr ? (int16_t)(dr - n) : (int16_t)(dr + n);
        m = (int16_t)((int16_t)(n * dx + (int16_t)(dy >> 1)) / dy);
        *c = sc < dc ? (int16_t)(dc - m) : (int16_t)(dc + m);
    } else {
        n = (int16_t)(*c - dc);
        if (n < 0) {
            n = (int16_t)-n;
        }
        if (n == 0) {
            return;
        }
        n--;
        *c = sc < dc ? (int16_t)(dc - n) : (int16_t)(dc + n);
        m = (int16_t)((int16_t)(n * dy + (int16_t)(dx >> 1)) / dx);
        *r = sr < dr ? (int16_t)(dr - m) : (int16_t)(dr + m);
    }
}

/*
 * cansee() -- recon/omega/cansee.c, Macintosh 0x2A8F4:
 *
 *   0x2A8F8  sr = r, sc = c -- the ENDS of the line are kept, and the walk
 *            moves (r, c) itself
 *   0x2A904  stpline(sr, sc, &r, &c, r2, c2) -- jsr %pc@(0x2A79E), the top
 *            of a `while ((BYTE) -1)'
 *   0x2A924  arrived: return (BYTE) -1
 *   0x2A93C  t = fldmap[r][c] (A5 -23402, asl #6 on the row)
 *   0x2A956  btst #7: a tank blocks sight
 *   0x2A962  terrtyp[t] (A5 -740) `cmpib #4 / blts': TT_TREES or more blocks
 *
 * The starting square is never tested -- the loop steps first -- and the
 * walk is computed from the destination, which is what makes the answer
 * asymmetric.  Both are the original's; see omega_field.h.
 */
int8_t omega_cansee(const OmegaField *field, int16_t r, int16_t c, int16_t r2,
                    int16_t c2)
{
    int16_t sr;
    int16_t sc;
    int16_t t;

    sr = r;
    sc = c;
    for (;;) {
        omega_stpline(sr, sc, &r, &c, r2, c2);
        if (r == r2 && c == c2) {
            return (int8_t)-1;
        }
        t = (int16_t)(int8_t)field->cell[r][c];
        if (t & OMEGA_FM_TANK) {
            return 0;
        }
        if (omega_terrtyp((uint8_t)t) >= OMEGA_TT_TREES) {
            return 0;
        }
    }
}

/*
 * tnkat.c (0x545C): three INVGet() calls a tank against numtank, and the
 * answer is the tank's number PLUS ONE so that zero can mean "none".  The
 * R_ISDEAD test comes last, after both coordinates have matched, and it is
 * signed: a wreck no longer occupies its square.
 */
int16_t omega_tnkat(const struct OmegaSimulation *simulation, int16_t y,
                    int16_t x)
{
    int16_t i;

    for (i = 0; i < (int16_t)simulation->tank_count; i++) {
        if (omega_invget(simulation, i, OMEGA_CCL_SYS_TANK_Y) != y) {
            continue;
        }
        if (omega_invget(simulation, i, OMEGA_CCL_SYS_TANK_X) != x) {
            continue;
        }
        if (omega_invget(simulation, i, OMEGA_CCL_SYS_IS_DEAD) <
            OMEGA_CCL_DEAD_NO) {
            continue;
        }
        return (int16_t)(i + 1);
    }
    return 0;
}

/* tnkhere (0x2A976): the same scan, returning the number itself or -1. */
int16_t omega_tnkhere(const struct OmegaSimulation *simulation, int16_t y,
                      int16_t x)
{
    int16_t i;

    for (i = 0; i < (int16_t)simulation->tank_count; i++) {
        if (omega_invget(simulation, i, OMEGA_CCL_SYS_TANK_Y) != y) {
            continue;
        }
        if (omega_invget(simulation, i, OMEGA_CCL_SYS_TANK_X) != x) {
            continue;
        }
        if (omega_invget(simulation, i, OMEGA_CCL_SYS_IS_DEAD) <
            OMEGA_CCL_DEAD_NO) {
            continue;
        }
        return i;
    }
    return -1;
}

/*
 * fldset.c (0x558E).  The write is the whole cell byte, so it clears
 * FM_TANK; the bit is put back by asking tnkat(), whose non-zero answer is
 * used as a truth value only.  Code 83 -- the start marker drwstrt.c paints
 * -- skips that restore, because those squares must not be left flagged.
 *
 * The three gates are the original's three unbraced `if (...) return;'.
 * fldrdw(y, x, 2), the repaint that closes it, is a seam.
 */
void omega_fldset(struct OmegaSimulation *simulation, int16_t y, int16_t x,
                  int8_t code)
{
    if (code < 0) {
        return;
    }
    if (code >= (int8_t)OMEGA_TERRAIN_CODES) {
        return;
    }
    if (!omega_onmap(y, x)) {
        return;
    }
    simulation->field.cell[y][x] = (uint8_t)code;
    if (code != OMEGA_TR_HQ && omega_tnkat(simulation, y, x)) {
        simulation->field.cell[y][x] |= OMEGA_FM_TANK;
    }
}

/*
 * fldok.c (0x63BE).  noenter[] is terrain no tank may ever enter and
 * nostart[] terrain that is passable but may not be a start square; both are
 * terrain codes, which are ASCII characters.  recon/omega/sndfx.c defines
 * them at 0x3388C and 0x337EA; the Macintosh reads them at A5 -19222 and
 * A5 -19250, with the loop bounds 20 and 11 in the image (0x646C, 0x64AE).
 *
 * nostart[] is declared `BYTE nostart[12]' from an 11-character initialiser,
 * so the loop runs to sizeof - 1 and never looks at the terminator.
 */
int8_t omega_fldok(const struct OmegaSimulation *simulation, int16_t y,
                   int16_t x, int16_t t)
{
    static const uint8_t noenter[20] = {
        '=', '>', '?', '@', 'A', 'B', 'C', 'D', 'H', 'I',
        'J', 'K', 'R', 'S', 'U', 'V', 'W', 'X', '\\', '^'
    };
    static const uint8_t nostart[12] = ",-./01234FG";
    int8_t ok;
    int i;

    ok = -1;
    if (simulation->field.cell[y][x] & OMEGA_FM_TANK) {
        if (omega_tnkat(simulation, y, x) - 1 != t) {
            ok = 0;
        }
    }
    for (i = 0; i < OMEGA_START_SQUARES && ok; i++) {
        if (y == simulation->start_y[i] && x == simulation->start_x[i]) {
            ok = 0;
        }
    }
    for (i = 0; i < (int)sizeof(noenter) && ok; i++) {
        if (simulation->field.cell[y][x] == noenter[i]) {
            ok = 0;
        }
    }
    if (t < 0) {
        for (i = 0; i < (int)sizeof(nostart) - 1 && ok; i++) {
            if (simulation->field.cell[y][x] == nostart[i]) {
                ok = 0;
            }
        }
    }
    return ok;
}

/*
 * fldrnd.c (0x6074, CODE 2, jump-table entry 106) -- the random placer.  See
 * include/omega_field.h for the instruction-by-instruction correspondence.
 *
 * TWO THINGS HERE ARE DELIBERATE AND MUST NOT BE TIDIED.
 *
 * The occupancy bit is set BY HAND and not through omega_fldocc(): the
 * Macintosh is `bset #7,%a0@' at 0x617E on a pointer built as
 * `fldmap + (row << 6) + col', where batlset's other arm four instructions
 * earlier calls the out-of-line fldocc() instead (`jsr %a5@(842)' at
 * 0x2D192).  The two spellings do the same thing to the same byte, and the
 * original really does carry both.
 *
 * Both loops hand fldok() the literal -1 and not `n'.  That is not an
 * oversight either: the square has to be free of EVERY tank including this
 * one, because a tank being replaced has already left its old square, and
 * `-1' is also what turns on fldok()'s second, larger terrain refusal.
 */
int8_t omega_fldrnd(struct OmegaSimulation *simulation, int16_t n)
{
    int16_t i;
    int8_t ok;
    int16_t row;
    int16_t col;

    /*
     * `for (i = ok = 0; i < 500 && !ok; i++)'.  rand(62) + 1 is 1..62 --
     * rand() answers 0..n-1 -- so neither axis can be 0 or MAPLAST and a
     * placed tank is never on the wall border.
     */
    row = col = 0;
    for (i = ok = 0; i < OMEGA_FLDRND_DARTS && !ok; i++) {
        row = (int16_t)(omega_simulation_rand(simulation, 62) + 1);
        col = (int16_t)(omega_simulation_rand(simulation, 62) + 1);
        ok = omega_fldok(simulation, row, col, -1);
    }
    if (!ok) {
        for (row = 1; row < OMEGA_MAP_LAST; row++) {
            for (col = 1; col < OMEGA_MAP_LAST; col++) {
                if ((ok = omega_fldok(simulation, row, col, -1)) != 0) {
                    break;
                }
            }
            if (ok) {
                break;
            }
        }
    }
    if (ok) {
        if (n < 0) {
            /*
             * A TEAM's start marker, at `-1 - n': fldrnd(-1) is team one's
             * and fldrnd(-2) team two's.  Both are stored as the low byte of
             * the WORD the loop left (`moveb %fp@(-5)' / `moveb %fp@(-7)' at
             * 0x6132 and 0x6142) and NO occupancy bit is set, because a
             * start square is terrain and not a tank.
             */
            omega_simulation_set_start_square(simulation,
                                              (unsigned)(-1 - n),
                                              (uint8_t)row, (uint8_t)col);
        } else {
            omega_invset(simulation, n, OMEGA_CCL_SYS_TANK_Y, row);
            omega_invset(simulation, n, OMEGA_CCL_SYS_TANK_X, col);
            simulation->field.cell[row][col] |= OMEGA_FM_TANK;
        }
    }
    return ok;
}

/*
 * tnkmov.c (0x5DF0): the occupancy half, and -- as of the viewport revision --
 * the one line of its repaint tail that is not drawing.  The old square comes
 * out of registers 23 and 22 through INVGet, the new pair goes in through
 * INVSet, and then FM_TANK moves across the grid -- fldocc()'s primitive
 * inlined twice, which is exactly what the Macintosh does at 0x5E64 and
 * 0x5E7A.
 *
 * THE REPAINT SPLITS THREE WAYS and the middle arm MOVES THE VIEWPORT, which
 * is why it is here and the other two are not:
 *
 *   0x5E7E  if (optchk(OPT_SATVIEW))        -- the satellite view is up
 *   0x5E8C      mapcell(orow, ocol); mapcell(row, col)      BOTH RENDERING
 *   0x5EAC  else if (t == curtank)          -- the tank the display follows
 *   0x5EB8      currow = row; curcol = col                  THE VIEWPORT
 *   0x5ECA      mapset(curcol - 1, currow - 1); drwdisp()   BOTH RENDERING
 *   0x5EE4  else
 *   0x5EEC      if (fldvis(orow, ocol)) fldrdw(...)         ALL RENDERING
 *               if (fldvis(row, col)) shwtank(...); delay(12L)
 *
 * So the 9x9 window FOLLOWS THE RUNNING TANK during a battle -- tnkmove()
 * calls this on every surviving step (`jsr %a5@(786)' at 0x2CF88, which is
 * inside the battle mover and 32 bytes before its `rts') -- but only for
 * curtank and only while the satellite view is down.  A tank the display is
 * not following moves the grid and not the view, and under the satellite view
 * nobody moves the view at all.  The two stores are BYTES of the WORD
 * arguments (`moveb %fp@(11)' / `moveb %fp@(13)'), unmasked, which is what
 * makes commons.h's BYTE currow carry a square and nothing wider.
 *
 * `mapset' and `drwdisp' stay seams, so the reconstruction ends where the
 * drawing begins; see include/omega_viewport.h for what the window's two
 * numbers are then used for.
 */
void omega_tnkmov(struct OmegaSimulation *simulation, int16_t t, int16_t row,
                  int16_t col)
{
    int16_t orow;
    int16_t ocol;

    orow = omega_invget(simulation, t, OMEGA_CCL_SYS_TANK_Y);
    ocol = omega_invget(simulation, t, OMEGA_CCL_SYS_TANK_X);
    if (row == orow && col == ocol) {
        return;
    }
    omega_invset(simulation, t, OMEGA_CCL_SYS_TANK_Y, row);
    omega_invset(simulation, t, OMEGA_CCL_SYS_TANK_X, col);
    simulation->field.cell[row][col] |= OMEGA_FM_TANK;
    simulation->field.cell[orow][ocol] &= OMEGA_FM_CODE;
    if (omega_optchk(simulation, OMEGA_OPT_SATVIEW)) {
        /* mapcell(orow, ocol); mapcell(row, col) -- rendering, seams. */
    } else if (t == (int16_t)simulation->curtank) {
        simulation->cur_row = (int8_t)row;
        simulation->cur_col = (int8_t)col;
        /* mapset(curcol - 1, currow - 1); drwdisp() -- rendering, seams. */
    } else {
        /* fldvis()/fldrdw()/shwtank()/delay(12L) -- rendering, seams. */
    }
}

/*
 * explode.c (0x5F34, jump-table entry 82), disassembled for this revision and
 * matched statement by statement:
 *
 *   0x5F38  y = INVGet(tank, 23), x = INVGet(tank, 22) -- jsr %pc@(0x83AC)
 *   0x5F5C  tstb %fp@(11): the BYTE `crater' argument
 *   0x5F62  terrtyp[fldmap[y][x] & 127] (A5 -23402, A5 -740) against 2
 *   0x5F8E  i = 81, TR_BLAST                     -- the wreck tile
 *   0x5F96  i = fldmap[y][x] & 127               -- the square as it stands
 *   0x5FC0  fldset(y, x, i)                      -- jsr %pc@(0x558E)
 *   0x5FC6  fldvis(y, x) and everything after it: the five-frame animation
 *           (Tdraw, delay, shwtank) and the closing repaint at 0x603C.
 *           All rendering, and a seam here.
 *
 * `i' does double duty in the original -- the tile, then the animation's loop
 * counter -- which the frame slot at -2 shows; only the first use survives
 * here because the loop is the part that is not reconstructed.
 *
 * The occupancy bit is not touched directly: fldset() rewrites the whole cell
 * byte, which clears FM_TANK, and only puts it back if tnkat() still finds a
 * tank.  simkill() writes DEAD_GONE BEFORE it calls this, so tnkat()'s signed
 * test skips the wreck and its square comes free -- unless a second, live
 * tank is standing on it, in which case the bit goes straight back.
 */
void omega_explode(struct OmegaSimulation *simulation, int16_t tank,
                   int8_t crater)
{
    int16_t i;
    int16_t y;
    int16_t x;

    y = omega_invget(simulation, tank, OMEGA_CCL_SYS_TANK_Y);
    x = omega_invget(simulation, tank, OMEGA_CCL_SYS_TANK_X);
    if (crater && omega_terrtyp((uint8_t)(simulation->field.cell[y][x] &
                                          OMEGA_FM_CODE)) != OMEGA_TT_WATER) {
        i = OMEGA_TR_BLAST;
    } else {
        i = (int16_t)(simulation->field.cell[y][x] & OMEGA_FM_CODE);
    }
    omega_fldset(simulation, y, x, (int8_t)i);
}

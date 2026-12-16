#ifndef OMEGA_FIELD_H
#define OMEGA_FIELD_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/*
 * THE BATTLEFIELD.
 *
 * commons.h's `BYTE fldmap[MAPSIZE][MAPSIZE]' -- 64 x 64 cells, one byte
 * each.  A cell carries the terrain code in bits 0..6 (FM_CODE) and "a
 * cybertank stands here" in bit 7 (FM_TANK).  The outer ring, row or column
 * 0 or MAPLAST, is the wall border; the random placer draws its candidates
 * from rand(62) + 1 in both axes, so 1..62 is the playable interior.
 *
 * Every routine here was disassembled in `../OMEGA_flat.bin' and matched
 * against the named `recon/omega' module.  The Macintosh keeps fldmap at
 * A5 -23402 and simcpu at A5 -2176, which is how each address below was
 * recognised.  The addresses are offsets into the flat image; these are in
 * CODE 2 (flat base 0x1000), not CODE 7, because that is where the Macintosh
 * build put the battlefield engine -- CODE 7's `tnkmove' reaches `fldset'
 * through the A5 jump table (jsr %a5@(666) = entry 79) rather than
 * pc-relative.
 *
 *   onmap    0x510A   onmap.c
 *   fldclr   0x5182   fldclr.c        (jump-table entry 104)
 *   clrtnks  0x505A   clrtnks.c       (entry 75)
 *   tnkat    0x545C   tnkat.c
 *   fldset   0x558E   fldset.c        (entry 79)
 *   tnkmov   0x5DF0   tnkmov.c        (entry 94)
 *   explode  0x5F34   explode.c       (entry 82)
 *   fldok    0x63BE   fldok.c         (entry 95)
 *   fldocc   0x6BDE   fldocc.c        (entry 101)
 *   tnkhere  0x2A976  usefuel.c/tnkmove.c's coined name, in CODE 7
 *
 * And the sight geometry the scanning half of a pass needs, which is in
 * CODE 7 as well -- `recon/omega/cansee.c' is one module of six functions,
 * and the Macintosh keeps them in the same order the ST source has them:
 *
 *   fldclip  0x2A6EE   cansee.c
 *   stepto   0x2A742   cansee.c        inlined in the mover
 *   stpline  0x2A79E   cansee.c
 *   cansee   0x2A8F4   cansee.c
 *   tnkhere  0x2A976   cansee.c
 *   calcdir  0x2A9D6   cansee.c        omega_ccl_direction_from_yx()
 *
 * All six are now in.  fldclip() was the one scanning did not reach -- its
 * callers are the two scan opcodes and dofire() -- and it came in with the
 * firing revision, which is dofire()'s.
 *
 * NOT reconstructed, and deliberately left as seams: every repaint the
 * originals end with -- fldrdw() from fldset(), and mapcell()/drwdisp()/
 * fldvis()/shwtank()/delay() from tnkmov().  Those are rendering, which this
 * directory has not started.
 */

enum {
    OMEGA_MAP_SIZE = 64,                /* commons.h MAPSIZE */
    OMEGA_MAP_LAST = 63                 /* MAPLAST */
};

enum {
    OMEGA_FM_TANK = 0x80,               /* commons.h FM_TANK */
    OMEGA_FM_CODE = 0x7f                /* FM_CODE */
};

/*
 * terrtyp[]'s classes (tile.h).  From OMEGA_TT_DEBRIS up a square stops
 * shots, from OMEGA_TT_TREES up it blocks sight too.
 */
enum {
    OMEGA_TT_ROAD = 0,
    OMEGA_TT_GROUND = 1,
    OMEGA_TT_WATER = 2,
    OMEGA_TT_DEBRIS = 3,
    OMEGA_TT_TREES = 4,
    OMEGA_TT_HOUSE = 5,
    OMEGA_TT_WALL = 6
};

/* The terrain codes the simulation itself writes (tile.h). */
enum {
    OMEGA_TR_CRATER = 79,
    OMEGA_TR_STUMPS = 80,
    OMEGA_TR_BLAST = 81,
    OMEGA_TR_EDGE = 82,
    OMEGA_TR_HQ = 83,
    OMEGA_TR_HQRUIN = 84
};

/* The size of terrtyp[], and so the bound fldset() puts on a code. */
enum { OMEGA_TERRAIN_CODES = 96 };

/* The two start squares, simcpu.strty[]/strtx[] (commons.h). */
enum { OMEGA_START_SQUARES = 2 };

/*
 * How many random candidates fldrnd() draws before it gives up and sweeps the
 * interior instead: `cmpiw #500,%fp@(-2) / bges' at 0x60BC.
 */
enum { OMEGA_FLDRND_DARTS = 500 };

struct OmegaSimulation;

typedef struct OmegaField {
    uint8_t cell[OMEGA_MAP_SIZE][OMEGA_MAP_SIZE];
} OmegaField;

/*
 * terrtyp[] (operand.c, Macintosh A5 -740): terrain code 0..95 to class.
 * Out of range answers OMEGA_TT_ROAD; the original indexes the 96-byte
 * table with whatever it is handed, and fldset() is what keeps a cell's
 * code inside it.
 */
uint8_t omega_terrtyp(uint8_t code);

/* onmap.c (0x510A): row and column both inside the 64 x 64 grid. */
int omega_onmap(int16_t row, int16_t col);

/* fldclr.c (0x5182): wipe FM_TANK from all 4096 cells, terrain untouched. */
void omega_fldclr(OmegaField *field);

/* clrtnks.c (0x505A): a named forwarder to fldclr(), nothing else. */
void omega_clrtnks(OmegaField *field);

/* fldocc.c (0x6BDE): `fldmap[row][col] |= 0x80'.  No bounds test -- the
   original has none either, so the caller owes it an on-map square. */
void omega_fldocc(OmegaField *field, int16_t row, int16_t col);

/*
 * rdfld.c (0x21D3E on the ST): a single read of the whole 4096-byte grid,
 * true only on a full-length read.  The original takes a GEMDOS file
 * handle; taking a path is this reconstruction's host adaptation.  The
 * Macintosh `.FL' files are byte-identical to the Atari ST's, so the three
 * shipped battlefields load here unchanged.
 */
bool omega_rdfld(OmegaField *field, const char *path);

/*
 * fldclip() (0x2A6EE) -- pull a square onto the board, in place.  Each axis
 * is clamped to 0..OMEGA_MAP_LAST independently, so a target off two edges is
 * pulled in on both.
 *
 * It asks nothing about the grid and it is not a sight or legality test: all
 * it guarantees is that fldmap[*row][*col] is in bounds.  dofire() runs it on
 * its OWN two parameters before the walk, which is why a FIRE at a square off
 * the board still fires -- at the edge square the clamp produces.
 */
void omega_fldclip(int16_t *row, int16_t *col);

/*
 * stpline() (0x2A79E) -- one square along the straight line from (sr, sc) to
 * (dr, dc), given the square (*r, *c) that the walk has reached.
 *
 * It is NOT a step forward from where you are: the walk is computed from the
 * DESTINATION backwards.  n is `abs(*r - dr) - 1' on the major axis, the new
 * major coordinate is dr +/- n, and the minor one is rounded with
 * `(n * dx + (dy >> 1)) / dy' -- an integer divide, so the rounding is
 * towards the destination.  A zero distance on the major axis returns
 * without writing anything.
 *
 * `dy >> 1' and not `dy / 2' (0x2A82A `asrw #1'), and the divide is the
 * 68000's own `divsw' (0x2A830).
 */
void omega_stpline(int16_t sr, int16_t sc, int16_t *r, int16_t *c, int16_t dr,
                   int16_t dc);

/*
 * cansee() (0x2A8F4) -- is the sight line from (r, c) to (r2, c2) clear?
 * Returns the original's BOOLEAN: (BYTE) -1 for yes, 0 for no.
 *
 * `while ((BYTE) -1)': step with stpline(), stop with -1 when the walk has
 * arrived, and otherwise refuse the square if FM_TANK is set or its terrain
 * class is OMEGA_TT_TREES or above.  Two consequences of that shape, both
 * the original's and both kept:
 *
 *   - the square the walk STARTS on is never tested, because the first
 *     thing the loop does is step.  A tank standing inside a wall can see
 *     out of it.
 *
 *   - cansee() is NOT symmetric.  stpline() walks from the destination and
 *     rounds the minor axis towards it, so the two directions of the same
 *     pair of squares can take different lines: A can see B while B cannot
 *     see A.  That is the original's behaviour on both platforms.
 *
 * The cell byte is read sign-extended and indexes terrtyp[] unmasked
 * (0x2A94E, 0x2A962); the FM_TANK test at 0x2A956 is what keeps the index
 * inside 0..127 and fldset() is what keeps a code inside 0..95.
 */
int8_t omega_cansee(const OmegaField *field, int16_t r, int16_t c, int16_t r2,
                    int16_t c2);

/*
 * The four that consult the tank roster as well as the grid.  They take the
 * simulation because the originals reach tnkptr[]/simcpu through globals.
 */

/* tnkat.c (0x545C): the number, PLUS ONE, of the tank standing on (y, x),
   or zero.  Skips a tank whose R_ISDEAD is negative (DEAD_GONE). */
int16_t omega_tnkat(const struct OmegaSimulation *simulation, int16_t y,
                    int16_t x);

/* tnkhere (0x2A976): the same scan, but the number itself, and -1 for
   none.  tnkmove.c uses this one and fldok.c/mapcell.c the other. */
int16_t omega_tnkhere(const struct OmegaSimulation *simulation, int16_t y,
                      int16_t x);

/*
 * fldset.c (0x558E): bound the code to 0..95 and the square to the map,
 * write the WHOLE cell byte -- which clears FM_TANK -- and then put the
 * occupancy bit back by asking tnkat(), except for code 83, the start
 * marker, whose squares must not be left flagged.
 */
void omega_fldset(struct OmegaSimulation *simulation, int16_t y, int16_t x,
                  int8_t code);

/*
 * fldok.c (0x63BE): may a cybertank stand on (y, x)?  `t' is the tank
 * asking: a number from 0 up is the mover's question, and that tank's own
 * square is allowed; -1 is the placer's, which also refuses the terrain in
 * nostart[].  Returns the original's BYTE: -1 for yes, 0 for no.
 *
 * NOTE: fldok() is NOT in the battle mover's path, on either platform.  Its
 * Macintosh callers are the random placer (0x60AE, 0x60EE), the interior
 * sweep (0x6650) and the monitor's "set a register" path (0x29688, which
 * pushes curtank and then calls tnkmov()).  tnkmove() tests FM_TANK and
 * terrtyp[] itself.
 */
int8_t omega_fldok(const struct OmegaSimulation *simulation, int16_t y,
                   int16_t x, int16_t t);

/*
 * fldrnd() -- recon/omega/fldrnd.c, Macintosh 0x6074, CODE 2, jump-table
 * entry 106 (`jsr %a5@(882)', which is batlset's own call at 0x2D19E and the
 * only one in the image that is not fldrnd.c's own two).  The random placer:
 * fldok()'s one caller besides the mover, and the half of the map that
 * FILLS it.
 *
 *   0x6082  rand(62) + 1 for the row and again for the column -- which is
 *           what makes row 0, row 63, column 0 and column 63 the wall border
 *           no placed tank ever stands on
 *   0x60AE  fldok(row, col, -1), the PLACER's question: the start squares
 *           and nostart[]'s twelve codes are refused as well as noenter[]'s
 *           twenty, and the -1 means "free of EVERY tank, this one
 *           included", because this tank's old square has already been
 *           vacated
 *   0x60BC  500 darts (`cmpiw #500,%fp@(-2) / bges')
 *   0x60DA  and then, only if all 500 missed, a straight sweep of the
 *           interior, row 1..62 by column 1..62 (`cmpiw #63 / blts' on both
 *           axes), taking the first square that passes
 *
 * THE ARGUMENT IS SIGNED AND BOTH SIGNS ARE USED (`tstw %fp@(8) / bges' at
 * 0x6120).  From 0 up it is a TANK: the square goes into its own registers
 * 23 and 22 through INVSet (0x6154, 0x6166) and the occupancy bit is then
 * set BY HAND -- `bset #7,%a0@' at 0x617E on `fldmap[row] + col', the ST's
 * `*(col + fldmap[row]) |= 0x80' -- and NOT through fldocc(), which this
 * routine's own caller uses for the other arm.  A NEGATIVE argument is a
 * TEAM's start marker instead, at index `-1 - n' (`moveq #-1,%d0 / subw
 * %fp@(8),%d0' at 0x6126 and 0x6136): fldrnd(-1) places team one's square
 * and fldrnd(-2) team two's, into simcpu.strty[]/strtx[] (A5 -2013, -2011)
 * and with NO occupancy bit at all.
 *
 * It answers fldok()'s own BYTE -- 0 when the board has no free square left,
 * which is the only way batlset() can fail.
 */
int8_t omega_fldrnd(struct OmegaSimulation *simulation, int16_t n);

/*
 * tnkmov.c (0x5DF0): put tank t on (row, col).  Reads the old square out of
 * registers 23/22 with INVGet, returns at once if it has not changed, writes
 * the new pair with INVSet and then moves FM_TANK across the grid --
 * fldocc()'s primitive inlined twice.  The repaint that follows it in the
 * original is a seam here.
 */
void omega_tnkmov(struct OmegaSimulation *simulation, int16_t t, int16_t row,
                  int16_t col);

/*
 * explode.c (0x5F34, jump-table entry 82): what a dying cybertank leaves
 * behind.  The square comes out of the tank's own registers 23 and 22 with
 * INVGet; with `crater' set it becomes TR_BLAST, the wreck tile, unless its
 * terrain CLASS is TT_WATER -- water cannot carry wreckage -- and with
 * `crater' clear it is written back as it stands.  Either way the write goes
 * through fldset(), which is what makes the occupancy bit follow: fldset()
 * rewrites the whole byte and then asks tnkat() whether to put FM_TANK back,
 * and simkill() has already written DEAD_GONE, so tnkat() no longer counts
 * the wreck and the square comes free.
 *
 * Its only caller is simkill() (0x2C9E6, `jsr %a5@(690)'), which always
 * passes (BYTE) -1.  The five-frame animation that follows the fldset() --
 * fldvis(), fldxy(), Tdraw(), delay(), shwtank() and the closing repaint at
 * 0x603C -- is rendering and is a seam here.
 *
 * Like fldocc() and tnkmov() it does not bound the square it reads; neither
 * does the original, which indexes fldmap[] with whatever the registers hold.
 */
void omega_explode(struct OmegaSimulation *simulation, int16_t tank,
                   int8_t crater);

#endif

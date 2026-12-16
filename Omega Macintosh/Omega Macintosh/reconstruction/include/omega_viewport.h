#ifndef OMEGA_VIEWPORT_H
#define OMEGA_VIEWPORT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/*
 * THE TACTICAL VIEWPORT'S GEOMETRY, AND sndfx()'S RETURN CONTRACT.
 *
 * THIS IS NOT A RENDERER.  What is here is the arithmetic the SIMULATION
 * depends on -- the window's origin, the four-sided range test, the square to
 * pixel map and its inverse question, the clip rectangle's clamp, and the one
 * sound answer a reconstructed routine reads.  Drawing (QuickDraw, the tile
 * blitter, the sprite walk, the sound samples) is deliberately out, and every
 * routine below that reaches drawing names its seam rather than guessing at
 * it.
 *
 * Every routine was disassembled in `../OMEGA_flat.bin' and matched statement
 * by statement with the named `recon/omega' module.  Addresses are offsets
 * into the flat image.  The viewport helpers are in CODE 2 (flat base
 * 0x1000) with the rest of the battlefield engine; setclip and the screen
 * metrics are in CODE 3.
 *
 *   optinit  0x5034            optinit.c   (ST 0x2026A)
 *   optchk   0x5060            optchk.c    (ST 0x202AC)
 *   optset   0x5098            optset.c    (ST 0x202F4)
 *   inview   0x5134            inview.c    (ST 0x203B4)
 *   vwleft   0x51E0  entry 100 vwleft.c    (ST 0x20490)
 *   vwtop    0x51F6  entry  76 vwtop.c     (ST 0x204B0)
 *   fldxy    0x5250            fldxy.c     (ST 0x20518)
 *   fldvis   0x542E            fldvis.c    (ST 0x20730)
 *   fldin    0x5636            fldin.c     (ST 0x20984)
 *   sndfx    0x4EA4  entry  80 sndfx.c     (ST 0x20080)
 *   setclip  0xA930  entry 285 setclip.c   (ST 0x2C2BA)
 *   max      0x14DC2 entry 386 minmax.c    (ST 0x30824)
 *
 * HOW EACH ADDRESS WAS RESOLVED.  None of these is in `optab[]`, so none of
 * them came from the opcode table.
 *
 *   vwtop and vwleft are the only two functions in the image that push -3
 *   into max (`3f3c fffd' occurs four times in all; the other two are a
 *   dialog at 0x10098 and a screen at 0x2785C).  They were then told apart
 *   by fldxy, which calls 0x51E0 for the pixel COLUMN and 0x51F6 for the
 *   pixel ROW, and corroborated by fldrc (0x520C), whose row statement reads
 *   the same A5 -19306 that 0x51F6 reads.  `../omega_symbols.txt' gives
 *   entries 76 and 100, and the only cross-segment callers are
 *   `jsr %a5@(642)' at 0x1ED5A and `jsr %a5@(834)' at 0x1ED6A.
 *
 *   inview is the only function that calls BOTH of them once each and parks
 *   the two answers in a `linkw %fp,#-4' frame; fldvis is the only caller of
 *   inview that is a two-instruction gate in front of it; fldxy and fldin
 *   were found by their constants (8013/8008 and 8013/8085/8008/8080).
 *
 *   sndfx is `jsr %pc@(0x4ea4)' at 0x592C in tnkfire with the literal 8 --
 *   SFX_BEAM -- pushed in front of it, and its body is the simmode/menu gate
 *   plus the nine-arm dense switch below.
 *
 *   setclip is `jsr %a5@(2314)' = entry 285, the call tnkfire makes at
 *   0x57E4 with (8013, 8008, 8085, 8080).
 *
 * NO MACINTOSH/ST DIVERGENCE anywhere in the ten; the differences are code
 * generation only (a dense switch where the ST compiled a compare chain, a
 * `moveq #-1' where the ST has a byte `move.b #-1', `asl #3' for the x 8).
 */

struct OmegaSimulation;

/*
 * commons.h's MAPVIEW: the tactical window is MAPVIEW squares each way,
 * centred on currow/curcol.  The literal is `addiw #9' twice in inview
 * (0x5156, 0x516E) and `MAPVIEW / 2' is the `subqw #4' in vwtop (0x51FA)
 * and vwleft (0x51EA).
 */
enum { OMEGA_MAPVIEW = 9 };

/*
 * THE LOW CLAMP, AND THERE IS NO HIGH ONE.  vwtop()/vwleft() answer
 * max(centre - MAPVIEW / 2, -3) and NOTHING ELSE: the window is allowed to
 * run off the map's BOTTOM and RIGHT edges without limit, so a tank at row 63
 * puts the window's top at row 59 and its last four rows past the board.
 * -3 is the push at 0x51E6 / 0x51FC; there is no second compare in either
 * function's eight instructions.  Reproduced, not corrected.
 */
enum { OMEGA_VIEW_LOW_CLAMP = -3 };

/*
 * coords.h's logical coordinate system, which scalexy() decodes.  CO_HALF is
 * the half-cell anchor and AT(n) is n half cells from the top or the left.
 * The viewport's own four numbers are AT(13), AT(8), AT(85) and AT(80) --
 * 8013, 8008, 8085, 8080 -- which is the origin and that origin plus nine
 * squares of eight units each way.
 */
enum { OMEGA_CO_HALF = 8000 };
#define OMEGA_AT(n) ((int16_t)(OMEGA_CO_HALF + (n)))

enum {
    OMEGA_VIEW_TOP = 8013,              /* AT(13) */
    OMEGA_VIEW_LEFT = 8008,             /* AT(8) */
    OMEGA_VIEW_BOTTOM = 8085,           /* AT(85) */
    OMEGA_VIEW_RIGHT = 8080,            /* AT(80) */
    OMEGA_VIEW_CELL = 8                 /* coords.h CELLPX */
};

/*
 * options.h's optword bits, the word at A5 -23412 that optchk() tests.  Only
 * the first two matter to anything reconstructed here: OPT_NOGRAPH is what
 * fldvis() negates and what makes tnkfire() return at once, and OPT_SATVIEW
 * is the branch tnkmov() takes before it recentres the view.
 */
enum {
    OMEGA_OPT_NOGRAPH = 0x01,
    OMEGA_OPT_SATVIEW = 0x02,
    OMEGA_OPT_TERRED = 0x04,
    OMEGA_OPT_BLOCKS = 0x08,
    OMEGA_OPT_PLOP = 0x10,
    OMEGA_OPT_B5 = 0x20,
    OMEGA_OPT_B6 = 0x40,
    OMEGA_OPT_NUMBERS = 0x80
};

/*
 * max() -- recon/omega/minmax.c, Macintosh 0x14DC2, jump-table entry 386.
 *
 * ORIGIN'S max, AND THE TIE RULE IS THE MACINTOSH'S SPELLING.  0x14DC2 is
 * `cmpw %d6,%d7 / blts' over d7 = argument one and d6 = argument two, so it
 * is `a < b ? b : a' and on a TIE IT RETURNS THE FIRST ARGUMENT -- which is
 * the project's standing guardrail, read off this routine at last.  The ST's
 * committed minmax.c writes the other spelling, `a > b ? a : b', which
 * returns the SECOND on a tie; the two cannot be told apart, because a tie
 * means the two values are equal.  So the rule is INERT BY CONSTRUCTION
 * everywhere, here included, and is named rather than claimed: vwtop ties
 * only when currow is exactly 1, and -3 is -3 either way.
 *
 * It is spelled the Macintosh's way here because that is the binary this
 * directory follows.
 */
int16_t omega_max(int16_t a, int16_t b);

/*
 * optchk() -- recon/omega/optchk.c, 0x5060.  ARE ALL OF THESE BITS SET?
 * `(optword & mask) == mask', not `optword & mask': a two-bit mask is
 * refused unless both bits are there.  Every call site in either image passes
 * a single bit, so the distinction shows in the instructions and not at run
 * time; it is reproduced because it is what 0x5068..0x5070 does.
 */
int16_t omega_optchk(const struct OmegaSimulation *simulation, int16_t mask);

/* optset() -- recon/omega/optset.c, 0x5098: `if (on) optword |= bits; else
   optword &= ~bits;'.  The flag is the BYTE at fp@(11), so it is a BYTE
   argument in the source and any non-zero value sets. */
void omega_optset(struct OmegaSimulation *simulation, int16_t bits, int8_t on);

/*
 * optinit() -- recon/omega/optinit.c, 0x5034: the display options at BATTLE
 * START.  `optword = 0' with a direct `clrw' (0x5034), then optset(OPT_B5, 1)
 * and optset(OPT_B6, 1) through the setter (0x5038, 0x5046), then
 * `curtank = 0' with a direct `clrb' (0x5054).
 *
 * SO THE GAME'S OWN BATTLE START CLEARS OPT_NOGRAPH.  A headless host is the
 * original with that option turned ON by the player, which is what makes
 * tnkfire()'s sink correct; it is not what optinit() leaves behind.  Nothing
 * in the image reads OPT_B5 or OPT_B6, and they are set anyway.
 */
void omega_optinit(struct OmegaSimulation *simulation);

/*
 * vwtop() -- recon/omega/vwtop.c, 0x51F6, entry 76.
 * vwleft() -- recon/omega/vwleft.c, 0x51E0, entry 100.
 *
 * The tactical window's top row and left column: `max(currow - MAPVIEW / 2,
 * -3)' and `max(curcol - MAPVIEW / 2, -3)'.  Eight instructions each, and the
 * running value is pushed LAST (0x51EC, 0x5202) so it is max's FIRST
 * argument, with -3 pushed first and so second.
 *
 * currow and curcol are read `moveb / extw' -- SIGNED, commons.h's BYTE.  The
 * sign is INERT: every writer puts a square from 0..63 there.
 */
int16_t omega_vwtop(const struct OmegaSimulation *simulation);
int16_t omega_vwleft(const struct OmegaSimulation *simulation);

/*
 * inview() -- recon/omega/inview.c, 0x5134, 78 bytes.
 *
 * `row >= trow && row < trow + MAPVIEW && col >= lcol && col < lcol +
 * MAPVIEW', with `trow = vwtop()' and `lcol = vwleft()' CACHED IN THE FRAME
 * and called once each -- `linkw %fp,#-4', the answers at fp@(-2) and
 * fp@(-4), and the two `+ 9' halves reload the local instead of calling
 * again.  The row is argument one (fp@(8)); the declaration order is the call
 * order, top row first.
 */
int16_t omega_inview(const struct OmegaSimulation *simulation, int16_t row,
                     int16_t col);

/*
 * fldvis() -- recon/omega/fldvis.c, 0x542E.
 *
 * `!optchk(OPT_NOGRAPH) && inview(y, x)' -- the gate at 0x5436 tests the
 * option FIRST and branches past the inview call, so with graphics off
 * NOTHING IS EVER VISIBLE and every one of the game's eight callers does
 * nothing at all.  That is what makes a headless reconstruction coherent: it
 * is why both movers skip their animation and why tnkfire() (0x57C0) returns
 * at its own `optchk(1)' before it reaches anything, and it is the routine
 * tnkfire() consults at 0x5A70 before the blast glyph and the one sndfx()
 * answer anybody reads.
 */
int16_t omega_fldvis(const struct OmegaSimulation *simulation, int16_t y,
                     int16_t x);

/*
 * fldxy() -- recon/omega/fldxy.c, 0x5250: a square's pixel origin.
 *
 *   *px = AT(8)  + (x - vwleft()) * 8
 *   *py = AT(13) + (y - vwtop() + 1) * 8
 *
 * THE ROW GETS A +1 AND THE COLUMN DOES NOT.  `addqw #1,%d1' at 0x5274 is in
 * the row statement and there is no counterpart in the column statement at
 * 0x5258..0x5268.  So the answer is a square's LOWER edge vertically and its
 * LEFT edge horizontally, and a caller that wants the CENTRE writes
 * (y - 4, x + 4) -- which is exactly what tnkfire() does at 0x588E..0x589A,
 * and it puts the two 4s BACK THE OTHER WAY ROUND for the blast glyph,
 * `Tdraw(sy2 + 4, sx2 - 4, 4, 44)' at 0x5A7A..0x5A92.  recon/omega/tnkfire.c's
 * header is where that asymmetry is written down.
 *
 * The COLUMN statement is emitted first on both platforms, opposite to the
 * parameter order; fldrc (0x520C), its exact inverse, does NOT share that and
 * writes the row first, so it is fldxy's own and not a house convention.
 */
void omega_fldxy(const struct OmegaSimulation *simulation, int16_t y,
                 int16_t x, int16_t *py, int16_t *px);

/*
 * fldin() -- recon/omega/fldin.c, 0x5636, 46 bytes.
 *
 * `sy >= AT(13) && sy < AT(85) && sx >= AT(8) && sx < AT(80)' -- is a SCREEN
 * POINT inside the map pane.  It asks nothing about the simulation at all,
 * which is why it takes no state; the four constants are inline
 * (0x563A..0x5652) and the test order fixes the argument order as (y, x), the
 * same row-then-column order fldxy, inview and fldvis use.
 *
 * Its ONE caller in either image is the shot tracer -- 0x20D7A on the ST,
 * inside tnkfire -- which asks it once per interpolated step and does the
 * drawing only when it says yes.
 */
int16_t omega_fldin(int16_t sy, int16_t sx);

/*
 * THE CLIPPING RECTANGLE -- recon/omega/setclip.c, 0xA930, entry 285.
 *
 * The four pixel globals the blitter reads: A5 -9030 (top), -9032 (left),
 * -9026 (bottom) and -9028 (right) on the Macintosh.  They are a struct here
 * because a host, not a linker, owns them.
 */
typedef struct OmegaClipRect {
    int16_t top;
    int16_t left;
    int16_t bottom;
    int16_t right;
} OmegaClipRect;

/*
 * THE THREE SEAMS setclip() REACHES, AND THEY ARE THE RENDERING LAYER.
 *
 *   scalexy  0xE5E2, entry 260 (keyget.c)  -- the logical-to-pixel SCALER.
 *            coords.h's whole anchor scheme lives in it: below CO_SPAN a
 *            value is pixels, and above it, cells or half cells counted from
 *            the top/left, the bottom/right or the centre, at CELLPX or
 *            CELLPX_LOW per cell.  NOT RECONSTRUCTED.
 *   scrhigh  0x9B50, entry 280 -- the display height, 200 or 300 by the byte
 *            at A5 -8587.  NOT RECONSTRUCTED.
 *   scrwide  0x9B62, entry 288 -- the display width, 320 or 480 by the same
 *            byte.  NOT RECONSTRUCTED.
 *
 * What IS reconstructed is setclip()'s own arithmetic: the two clamps at
 * zero, the two clamps at the screen edge, and the degenerate-rectangle rule.
 */
typedef struct OmegaScreenSeams {
    void (*scalexy)(void *context, int16_t y, int16_t x, int16_t *py,
                    int16_t *px);
    int16_t (*scrhigh)(void *context);
    int16_t (*scrwide)(void *context);
    void *context;
} OmegaScreenSeams;

/*
 * setclip() -- 0xA930.  Scale both corners, trim the result to the screen,
 * and store an EMPTY rectangle as four zeroes rather than leaving it
 * inverted:
 *
 *   0xA934  scalexy(y1, x1, &cliptop, &cliplft)
 *   0xA94C  scalexy(y2, x2, &clipbot, &cliprgt)
 *   0xA964  if (cliptop < 0) cliptop = 0
 *   0xA96E  if (cliplft < 0) cliplft = 0
 *   0xA978  if (clipbot > scrhigh()) clipbot = scrhigh()
 *   0xA98A  if (cliprgt > scrwide()) cliprgt = scrwide()
 *   0xA99C  if (cliptop >= clipbot || cliplft >= cliprgt)
 *               cliptop = cliplft = clipbot = cliprgt = 0
 *
 * Note which way round the two pairs clamp: the NEAR corner is pulled up to
 * zero and the FAR corner down to the screen, and neither is clamped the
 * other way -- a rectangle wholly off the top is left with a negative bottom,
 * and the degenerate test is what turns it into four zeroes.  The test is
 * `>=' and not `>', so a rectangle ONE UNIT wide survives and a ZERO-width
 * one is emptied.  The store order in the image is right to left --
 * cliprgt, clipbot, cliplft, cliptop (0xA9B0..0xA9BC) -- which is the
 * assignment chain `cliptop = cliplft = clipbot = cliprgt = 0' exactly.
 *
 * HOST ADAPTATION: with no scaler installed there is nothing to scale, so the
 * call leaves the rectangle alone and does nothing.  The original always has
 * one.
 */
void omega_setclip(const OmegaScreenSeams *screen, OmegaClipRect *clip,
                   int16_t y1, int16_t x1, int16_t y2, int16_t x2);

/*
 * sndfx()'s effects -- recon/omega/sndfx.h.  A projectile's is
 * OMEGA_SFX_SHOT plus the weapon kind.
 */
enum {
    OMEGA_SFX_TURRET = 0,               /* the turret turning */
    OMEGA_SFX_TURN = 1,                 /* the hull turning */
    OMEGA_SFX_MOVE = 2,                 /* a step forward */
    OMEGA_SFX_CRASH = 3,                /* driving into an obstacle */
    OMEGA_SFX_BLAST = 4,                /* a hit */
    OMEGA_SFX_SHOT = 5,                 /* + the shell, gauss or plasma kind */
    OMEGA_SFX_BEAM = 8                  /* the beam weapon */
};

/* The dense switch's own bounds, the two words at 0x4ED8: 0 and 8. */
enum { OMEGA_SFX_FIRST = 0, OMEGA_SFX_LAST = 8 };

/*
 * runsim.h's two sound items.  sndfx() picks between them on simmode: the
 * simulation screen and the clearance evaluation put up different menus, and
 * EV_SOUND and DB_SOUND are the SAME item, which is why the test run's sound
 * goes through item 3 as well.
 */
enum {
    OMEGA_SN_SOUND = 7,                 /* runsim.h SN_SOUND */
    OMEGA_EV_SOUND = 3                  /* runsim.h EV_SOUND == DB_SOUND */
};

/*
 * sndfx() -- recon/omega/sndfx.c, 0x4EA4, entry 80.  PLAY ONE BATTLE SOUND
 * EFFECT, AND SAY WHETHER IT PLAYED.
 *
 *   0x4EA8  cmpiw #1,%a5@(-1750)       -- `simmode == SM_SIM', written as a
 *           compare straight on the global and not a load-and-test
 *   0x4EB0  moveq #3 / moveq #7        -- EV_SOUND or SN_SOUND
 *   0x4EC0  mnuqry(RS_MENU, item, MA_CHECK)  -- entry 346, the menu's own
 *           tick is where the sound flag lives, exactly as the single-step
 *           flag lives in the menu bar
 *   0x4ECA  moveq #0 / braw            -- sound off: return 0, A WORD
 *   0x4ED4  jsr %a5@(58)               -- the dense switch helper, entry 3,
 *           with the inline table at 0x4ED8: bounds 0 and 8, a default
 *           displacement of 0x142 to 0x501E and NINE case displacements
 *   0x501E  Error("no sound effect %d", n)  -- the default arm
 *   0x502E  moveq #-1,%d0              -- and then EVERY path returns -1
 *
 * THE NINE ARMS, read out of that table and resolved from each
 * displacement's OWN address -- so the effect numbers are read and not
 * correlated.  Each is a play_sound_effect() call on sndplay.c's four-word
 * entries (group, start offset, duration, channels) closed by SND_END:
 *
 *   0  TURRET  0x4FE0  (12, 0,  5, 1)            the turn notch, cut to 5
 *   1  TURN    0x4EF0  (12, 0,  0, 1)
 *   2  MOVE    0x4F10  (12, 0,  0, 2)            the same sample, two voices
 *   3  CRASH   0x5000  (10, 0,  0, 1)
 *   4  BLAST   0x4F30  (11, 0, 100, 1)
 *   5  SHOT+0  0x4F52  (12, 0, 0, 1) + (11, 75, 50, 1)   the only two-entry
 *   6  SHOT+1  0x4FA2  (13, 0,  0, 1)
 *   7  SHOT+2  0x4FC2  (14, 0,  0, 1)
 *   8  BEAM    0x4F82  ( 9, 0,  0, 3)
 *
 * and the bodies come out in the SOURCE order 1, 2, 4, 5, 8, 6, 7, 0, 3,
 * default, which is `recon/omega/sndfx.c''s own order statement for
 * statement.  The samples themselves are SOUND and are a seam: what is
 * reconstructed is the gate, the bound and the answer.
 *
 * THE ANSWER, AND IT IS THE WHOLE POINT OF THE ROUTINE:
 *
 *   0            sound is off -- and `return 0' is a WORD, `movew #0'
 *   (BYTE) -1    it played -- `moveq #-1' on the Macintosh and a byte
 *                `move.b #-1' on the ST, two spellings of the same answer,
 *                and the one caller that reads it tests it as a BYTE
 *
 * AND AN UNRECOGNISED NUMBER STILL ANSWERS "IT PLAYED".  The default arm
 * reports an error and falls into the same `moveq #-1', so sndfx(9) or
 * sndfx(255) plays nothing and says it did.  A reader would make the default
 * answer 0.
 *
 * WHO READS THE ANSWER: exactly one caller in either image, and it is not
 * reachable in a headless host.  See omega_sndfx()'s own note in
 * src/viewport.c.
 *
 * HOST ADAPTATION: with no menu seam installed the menu cannot be asked, so
 * the answer is 0, "sound is off" -- which is the right answer for a host
 * with no menus.  Error() is a seam throughout this directory and is omitted
 * here as everywhere; what is reconstructed is that the default arm plays
 * nothing and still returns -1.
 */
int8_t omega_sndfx(struct OmegaSimulation *simulation, int16_t n);

#endif

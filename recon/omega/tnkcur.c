/*
 * TNKCUR.C - cache the four registers of one cybertank in globals, at
 * 0x2031a.
 *
 * 96 bytes, one link a6,#0 frame, no locals, no tail gap, no branches at
 * all: four identical INVGet() calls whose results go straight to four
 * word globals.  The order in the object is register 23 -> 0x36f40,
 * 22 -> 0x36f36, 19 -> 0x36f38, 62 -> 0x36f42, exactly as committed
 * shwtank.c and drwtank.c record it, and exactly the order in which
 * drwtank()'s callers push them.  Nothing here contradicts either comment.
 *
 * The stores are move.w, so all four globals are WORD, which is how every
 * committed module declares them; no module defines them, they live in bss.
 * INVGet (0x2cdde) sign-extends a byte register into d0 and is declared
 * WORD by the seven committed modules that use it, so the assignments need
 * no cast and emit none.
 *
 * The argument is a tank index.  Five call sites push one word each and
 * clean up with addq #2,sp, so the parameter list is exactly one WORD:
 *   0x20f1e, 0x20ff8, 0x21118  -- the first instruction after link in the
 *            three routines at 0x20f16, 0x20ff0 and 0x21110 (the turn, its
 *            neighbour, and drwstep), each of which then works from the
 *            cached globals rather than calling INVGet again.
 *   0x21754  committed shwtank(), which forwards the four to drwtank().
 *   0x218a4  committed drwtnks(), inside its loop over the tank table.
 *
 * Proof of placement: the masked skeleton of these 48 words occurs exactly
 * once in the 0x30b90 text.  Stronger, all sixteen masked words are
 * external relocations and every one of them resolves from the object's own
 * symbol table to the address the image holds -- _INVGet to 0x2cdde four
 * times, _tnkrow 0x36f40, _tnkcol 0x36f36, _tnkhul 0x36f38, _tnkdir
 * 0x36f42 -- so all 96 bytes are accounted for, not merely masked.
 *
 * No string literals.  Flags: the baseline, unchanged.
 */
#include "portab.h"
#include "invget.h"
#include "tnkcur.h"
#include "tnkrec.h"

/*
 * This file's own bss (c068 -G), in the image's order: 0x36f36..0x36f44.
 * The run's other users (drwstep.c, drwtnks.c, shwtank.c,
 * mapdraw.c, drwblip.c, mapblnk.c, mapcell.c) keep EXTERN declarations.
 */
WORD tnkcol;			/* 0x36f36 -- register 22, the column */
WORD tnkhul;			/* 0x36f38 -- register 19, the hull glyph */
BYTE blink;			/* 0x36f3a -- the map flasher's phase */
LONG blinktm;			/* 0x36f3c -- next tick the flasher flips */
WORD tnkrow;			/* 0x36f40 -- register 23, the row */
WORD tnkdir;			/* 0x36f42 -- register 62, the facing 0..7 */

VOID tnkcur(tank)
WORD	tank;
{
	tnkrow = INVGet(tank, R_TANKY);
	tnkcol = INVGet(tank, R_TANKX);
	tnkhul = INVGet(tank, R_TANKDIR);
	tnkdir = INVGet(tank, R_DRAWDIR);
}

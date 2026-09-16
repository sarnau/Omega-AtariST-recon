/*
 * MOUHIDE.C - shutting the mouse down and hiding it behind a rectangle,
 * at 0x2b7ac.
 *
 * mouexit() undoes mouinit(): the IKBD mouse packet vector is put back where
 * it was, the cursor is lifted off the screen and the VBL slot the handler
 * was installed in is emptied again.  It is idempotent -- the flag it clears
 * on the way out is the same one it tests on the way in.
 *
 * mouhide() takes the rectangle something is about to draw into and lifts the
 * cursor only if the cursor overlaps it.  The cursor is 16 rows tall and its
 * saved x is rounded down to a word boundary, so it covers two words -- 32
 * pixels -- horizontally.  The odd-looking tail is the wrap: a cursor sitting
 * in the last word of a line has its right half drawn into the first word of
 * the next one, so a rectangle that starts inside the leftmost word overlaps
 * it after all.  Away from the count of one the cursor is not on screen and
 * mourest() is called for its own bookkeeping, without the counter dance.
 *
 * Flags: the baseline.  One word short of identical: 0x2b86c is
 * cmpi.w #15,d6 and c168 writes cmp #15,R6 -- see the report.
 */
#include "portab.h"

EXTERN VOID mourest();			/* 0x2b16c */
EXTERN WORD setvbl();			/* 0x2c290 */

EXTERN BYTE gmouok;				/* 0x3574a -- the mouse handler is installed */
EXTERN BYTE ismono;				/* 0x38f8a -- high-resolution monochrome screen */
EXTERN LONG *kbdvbas;			/* 0x3734c -- Kbdvbase(), whose [4] is kb_mousevec */
EXTERN LONG oldmvec;			/* 0x3735c -- the kb_mousevec we replaced */
EXTERN WORD mvsaved;				/* 0x3712e -- the VBL slot the handler went into */
EXTERN WORD gmdrawn;				/* 0x3733a -- cursor-on-screen nesting count */
EXTERN WORD gmhide;			/* 0x37016 -- draws to swallow before showing again */
EXTERN WORD gmsavey;				/* 0x37012 -- screen y the cursor was drawn at */
EXTERN WORD gmsavex;				/* 0x37358 -- screen x the cursor was drawn at */

VOID mouexit()
{
	if (!gmouok)
		return;
	kbdvbas[4] = oldmvec;
	mourest();
	setvbl(mvsaved);
	gmouok = FALSE;
}

VOID mouhide(y, x, y2, x2)
register WORD y;
register WORD x;
register WORD y2;
register WORD x2;
{
	WORD mx;

	if (gmdrawn != 1) {
		mourest();
		return;
	}
	gmhide++;
	if (gmsavey > y2)
		return;
	if (gmsavey + 15 < y)
		return;
	mx = gmsavex & -16;
	if (mx > x2 || mx + 31 < x) {
		if (mx < (ismono ? 640 : 320) - 16)
			return;
		if (x > 15)
			return;
	}
	mourest();
	gmhide--;
}

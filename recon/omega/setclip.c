/*
 * SETCLIP.C - the mouse VBL vector, and the clipping rectangle, at 0x2c290.
 *
 * setvbl() parks the slot number and the handler where the Supexec routine
 * svblvec() can find them and then runs it in supervisor mode.
 *
 * setclip() takes a rectangle in the logical coordinate system scalexy()
 * understands, converts both corners into pixels, and trims the result to the
 * screen.  An empty rectangle is stored as four zeroes rather than left
 * inverted, so the blitter's own test is a plain compare.
 *
 * Flags: the baseline set without -v -- the module has no relational used as a
 * value, and ct_bophard is not the row the original picked here.
 */
#include "portab.h"

EXTERN LONG trap14();			/* 0x00064 -- crunts1.s: XBIOS, trap #14 */
EXTERN WORD svblvec();			/* 0x2c22a -- the Supexec half of setvbl() */
EXTERN VOID scalexy();			/* 0x2be24 -- logical corner -> pixel corner */
EXTERN WORD scrhigh();			/* 0x2a01c -- screen height in pixels */
EXTERN WORD scrwide();			/* 0x2a038 -- screen width in pixels */

EXTERN WORD mvslot;				/* 0x3702a -- VBL slot svblvec() writes */
EXTERN LONG mvfunc;				/* 0x37020 -- handler svblvec() installs */

EXTERN WORD cliptop;			/* 0x39144 */
EXTERN WORD cliplft;			/* 0x38f86 */
EXTERN WORD clipbot;			/* 0x38f1e */
EXTERN WORD cliprgt;			/* 0x392a8 */

WORD setvbl(slot, fn)
WORD slot;
LONG fn;
{
	mvslot = slot;
	mvfunc = fn;
	return ((WORD) trap14(38, svblvec));
}

VOID setclip(y1, x1, y2, x2)
WORD y1;
WORD x1;
WORD y2;
WORD x2;
{
	scalexy(y1, x1, &cliptop, &cliplft);
	scalexy(y2, x2, &clipbot, &cliprgt);
	if (cliptop < 0)
		cliptop = 0;
	if (cliplft < 0)
		cliplft = 0;
	if (clipbot > scrhigh())
		clipbot = scrhigh();
	if (cliprgt > scrwide())
		cliprgt = scrwide();
	if (cliptop >= clipbot || cliplft >= cliprgt)
		cliptop = cliplft = clipbot = cliprgt = 0;
}

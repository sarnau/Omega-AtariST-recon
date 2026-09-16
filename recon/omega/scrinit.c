/*
 * SCRINIT.C - taking the screen away from TOS, at 0x28de0.
 *
 * The exact undo of screxit() at 0x28fe8, and its only caller is vidinit(),
 * which runs it once the stack has been driven below both screen pages.
 *
 * The four words built in the frame are a Line-A stub called through a
 * register: $A00A hides the VDI mouse, $A000 initialises Line-A and leaves
 * the font header table in a1, move.l a1,d0 returns it and rts comes back.
 * Nothing ever reads the result -- the call is here for the two side effects
 * -- but the assignment is in the source, and it is what puts the four-byte
 * local nearest the frame pointer with the stub below it.
 *
 * After that it is the setup screxit() reverses: cursor off, Getrez() into
 * scrrez with ismono and iscolor derived from it, Physbase() into scrdraw
 * with drawadr following it and scralt 32K below, scrshow set so drawing
 * lands on the visible page, and the sixteen Setcolor calls that swap
 * scrpal[] against the shifter -- leaving the array holding TOS's colours.
 * Medium resolution is pushed down to low with Setscreen(-1L, -1L, 0); both
 * pages are then wiped (32000 here, the 32767 of the teardown there), the
 * plane count and row pitch are set for the resolution that survived, the
 * clipping rectangle is opened to the whole screen and scrgem says the
 * screen is the game's.
 *
 * Flags: the GRP7 baseline plus -K, for the cmpi #16,d7 that closes the
 * palette loop -- the same row screxit.c needs for the same loop -- and
 * -@idxlong, because trap14 returns LONG here (Physbase is stored without an
 * ext.l) and a long-typed value assigned into a word array element has no
 * row in fe_assign.
 */
#include "portab.h"

EXTERN LONG trap14();			/* 0x00064 -- crunts1.s: XBIOS, trap #14 */
EXTERN VOID memset();			/* 0x308d4 */
EXTERN VOID scrfull();			/* 0x2c38e -- clip to the whole screen */

EXTERN LONG drawadr;			/* 0x3af80 -- where the next draw lands */
EXTERN LONG scrdraw;			/* 0x39270 -- the page being drawn into */
EXTERN LONG scralt;				/* 0x3afd4 -- the other page */
EXTERN WORD scrpal[];			/* 0x352c2 -- the sixteen swapped colours */
EXTERN BYTE scrgem;				/* 0x34abe -- the screen is TOS's */
EXTERN BYTE ismono;				/* 0x38f8a -- high-resolution monochrome */
EXTERN BYTE iscolor;			/* 0x392a6 -- low-resolution 4-plane */
EXTERN UWORD nplanes;			/* 0x3922c -- bitplanes per screen */
EXTERN UWORD linewds;			/* 0x390ce -- words per scan line */

/*
 * The screen layer's bss, 0x36fbc..0x37012, laid out here in the image's
 * order by c068 -G; vidinit.c through drwmove.c keep EXTERNs.  No module
 * names the 32 bytes at 0x36fc6, and no assembly reaches them either.
 */
BYTE scrshow;			/* 0x36fbc -- scrdraw is the shown page */
UWORD mask0;			/* 0x36fbe -- drwchar's plane masks, from plnmask */
UWORD mask1;			/* 0x36fc0 */
BYTE mask2;			/* 0x36fc2 */
BYTE mask3;			/* 0x36fc4 */
static BYTE bss36fc6[32];	/* no C name */
WORD curplan;			/* 0x36fe6 -- the plane being drawn into */
UWORD xorv0;			/* 0x36fe8 -- drwchar's plane inversions */
UWORD xorv1;			/* 0x36fea */
BYTE xorv2;			/* 0x36fec */
BYTE xorv3;			/* 0x36fee */
WORD scrrez;			/* 0x36ff0 -- Getrez() */
WORD stpal[16];			/* 0x36ff2 -- setpal's sixteen hardware words */

VOID scrinit()
{
	LONG	lafonts;
	WORD	linea[4];
	register WORD i;
	register LONG (*lainit)();

	curplan = 0;
	linea[0] = 0xa00a;
	linea[1] = 0xa000;
	linea[2] = 0x2009;
	linea[3] = 0x4e75;
	lainit = linea;
	lafonts = (*lainit)();
	trap14(21, 0);
	scrrez = trap14(4);
	ismono = (scrrez == 2);
	scrdraw = trap14(3);
	drawadr = scrdraw;
	scralt = scrdraw - 32768L;
	scrshow = -1;
	for (i = 0; i < 16; i++)
		scrpal[i] = trap14(7, i, scrpal[i]);
	iscolor = (ismono == 0);
	if (scrrez == 1)
		trap14(5, -1L, -1L, 0);
	memset(scrdraw, 32000, 0);
	memset(scralt, 32000, 0);
	if (ismono)
	{
		nplanes = 1;
		linewds = 40;
	}
	else
	{
		nplanes = 4;
		linewds = 80;
	}
	scrfull();
	scrgem = 0;
}

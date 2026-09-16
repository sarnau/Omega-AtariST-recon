/*
 * SCRDISS.C - the page-flip pair at 0x29e84.
 *
 * The game keeps two 32000-byte screens: scrdraw is whichever one the drawing
 * code writes into (drwaddr and everything below it start from it) and scralt
 * is the other one.  scrshow says whether scrdraw is also the page the shifter
 * is showing.  Startup takes Logbase() for scrdraw, puts scralt 32K below it
 * and sets scrshow TRUE, so drawing lands straight on the visible screen.
 *
 * setshow() is how the two change places.  Asking for a state that is already
 * in force does nothing; otherwise the two pointers are exchanged, which is
 * all a flip is -- the shifter is never touched here, only the bookkeeping of
 * which of the pair is being drawn into.
 *
 * scrdiss() reveals the page that is not on screen, a pixel at a time, by
 * handing the pair to dissolv() in whichever order puts the hidden one first.
 * With scrshow set the hidden page is scralt, and without it the hidden page
 * is scrdraw, so the two arms are the same call with the arguments swapped.
 * The mouse is lifted for the duration: dissolv() copies the raw screen and
 * would otherwise photograph the cursor into both pages.
 */
#include "portab.h"

EXTERN VOID mourest();			/* 0x2b16c */
EXTERN VOID moudraw();			/* 0x2b886 */
EXTERN VOID dissolv();			/* 0x2ab74 */

EXTERN LONG scrdraw;			/* 0x39270 -- the page being drawn into */
EXTERN LONG scralt;			/* 0x3afd4 -- the other page */
EXTERN BYTE scrshow;			/* 0x36fbc -- scrdraw is the shown page */

VOID scrdiss()
{
	mourest();
	if (scrshow)
		dissolv(scralt, scrdraw);
	else
		dissolv(scrdraw, scralt);
	moudraw();
}

VOID setshow(show)
BYTE show;
{
	LONG tmp;

	if (show)
		show = -1;
	if (show != scrshow)
	{
		tmp = scrdraw;
		scrdraw = scralt;
		scralt = tmp;
		scrshow = show;
	}
}

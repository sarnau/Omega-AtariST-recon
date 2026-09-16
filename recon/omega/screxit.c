/*
 * SCREXIT.C - putting the screen back, at 0x28fe8.
 *
 * The undo of the graphics setup at 0x28de0.  That routine took Getrez() into
 * scrrez, put Physbase() in scrdraw, set scralt 32K below it, wiped both pages
 * and swapped scrpal[] against the hardware with sixteen Setcolor calls --
 * leaving the array holding the colours TOS had and the shifter holding the
 * game's.  It finishes by clearing scrgem.
 *
 * screxit() runs the same swap in reverse.  The two pages are wiped first (with
 * 32767, not the 32000 the setup uses -- a byte past the screen either way),
 * then the identical Setcolor loop puts TOS's sixteen words back and leaves
 * the game's in scrpal[], so the pair can be run again.  Setscreen is handed
 * whichever of scrdraw and scralt is the higher: the setup placed scralt below
 * Physbase, so the higher of the two is the page TOS started on, whichever way
 * round the flipping in scrdiss.c has since left them.  scrgem then says the
 * screen is TOS's again.
 *
 * scrquit() is the guarded form, and the only caller: the shutdown sequence at
 * 0x15706 ends with it, and it does nothing if screxit() has already run.
 *
 * Flags: the baseline plus -K, for the cmpi #16,d7 that closes the loop --
 * an immediate against a register is compared with cmpi here, not cmp.
 */
#include "portab.h"
/*
 * xbios() is a WORD here: Setcolor's old colour is stored as a word, and
 * with osbind.h's LONG the loop compiles differently (as68 even rejects the
 * cast form).  XBIOS_WORD keeps osbind.h from declaring it LONG.
 */
#define XBIOS_WORD
EXTERN WORD xbios();			/* 0x00064 -- crunts1.s: trap #14 */
#include "osbind.h"
#include "string.h"


EXTERN LONG scrdraw;			/* 0x39270 -- the page being drawn into */
EXTERN LONG scralt;			/* 0x3afd4 -- the other page */
EXTERN WORD scrrez;			/* 0x36ff0 -- Getrez() from the setup */
EXTERN WORD scrpal[];			/* 0x352c2 -- the sixteen swapped colours */
EXTERN BYTE scrgem;			/* 0x34abe -- the screen is TOS's again */

VOID screxit()
{
	register WORD i;

	memset(scrdraw, 32767, 0);
	memset(scralt, 32767, 0);
	for (i = 0; i < 16; i++)
		scrpal[i] = Setcolor(i, scrpal[i]);
	if (scrdraw < scralt)
		Setscreen(scralt, scralt, scrrez);
	else
		Setscreen(scrdraw, scrdraw, scrrez);
	scrgem = -1;
}

VOID scrquit()
{
	if (!scrgem)
		screxit();
}

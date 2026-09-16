/*
 * MOUINIT.C - installing the mouse driver, at 0x2b6e8.
 *
 * mouinst() puts the pointer at (32, 32), sets the six button-state flags
 * mousvec() keeps to -1 and gmclick to 0, installs the default cursor, saves the IKBD mouse packet
 * vector from Kbdvbase() and replaces it with mousvec, and puts mouvbl into
 * a free VBL slot.  mouexit() in mouhide.c undoes each step.  mouinit()
 * installs once: gmouok is the flag mouexit() clears.
 */
#include "portab.h"

EXTERN LONG trap14();			/* 0x00064 -- crunts1.s: XBIOS, trap #14; Kbdvbase() is 34 */
EXTERN VOID moudef();			/* 0x2bb80 */
EXTERN WORD setvbl();			/* 0x2c290 -- -2: the first free slot */
EXTERN VOID mousvec();			/* 0x2b4a6 -- the IKBD packet handler */
EXTERN VOID mouvbl();			/* 0x2b64e -- the VBL cursor redraw */

EXTERN BYTE gmouok;			/* 0x3574a -- the handler is installed */
EXTERN BYTE gmrdown;			/* 0x37014 */
EXTERN WORD gmhide;			/* 0x37016 */
EXTERN BYTE gmclick;			/* 0x37018 */
EXTERN BYTE gmrdbl;			/* 0x3701a */
EXTERN BYTE gmldown;			/* 0x3701e */
EXTERN BYTE gmldbl;			/* 0x37024 */
EXTERN WORD gmousey;			/* 0x37028 */
EXTERN BYTE gmright;			/* 0x3712c */
EXTERN WORD mvsaved;			/* 0x3712e */
EXTERN BYTE gmleft;			/* 0x37338 */
EXTERN WORD gmdrawn;			/* 0x3733a */
EXTERN LONG *kbdvbas;			/* 0x3734c -- Kbdvbase(), [4] is kb_mousevec */
EXTERN LONG oldmvec;			/* 0x3735c -- the kb_mousevec replaced */
EXTERN WORD gmousex;			/* 0x3736a */

VOID mouinst()
{
	gmousey = 32;
	gmousex = 32;
	gmleft = gmright = gmrdown = gmldown = gmldbl = gmrdbl = (BYTE) -1;
	gmclick = 0;
	kbdvbas = (LONG *) trap14(34);
	oldmvec = kbdvbas[4];
	gmdrawn = 0;
	gmhide = 0;
	moudef(0L);
	kbdvbas[4] = (LONG) mousvec;
	mvsaved = setvbl(-2, mouvbl);
	gmouok = (BYTE) -1;
}

VOID mouinit()
{
	if (!gmouok)
		mouinst();
}

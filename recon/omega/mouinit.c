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
#include "kclick.h"
#include "mouinit.h"
#include "mouse.h"
#include "mousvec.h"
#include "mouvbl.h"
#include "osbind.h"
#include "setclip.h"

VOID mouinst()
{
	gmousey = 32;
	gmousex = 32;
	gmleft = gmright = gmrdown = gmldown = gmldbl = gmrdbl = (BYTE) -1;
	gmclick = 0;
	kbdvbas = (LONG *) Kbdvbase();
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

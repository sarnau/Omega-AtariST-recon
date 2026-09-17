#include "portab.h"
#include "menu.h"
#include "mnunew.h"

/*
 * The menu bar's bss, 0x36f44..0x36fa8, laid out here in the image's order
 * by c068 -G; mnuadd.c through mnusel.c read it through mnunew.h.
 *
 * The bar's count (0x36f44) and flags (0x36f45) are one two-byte record,
 * mnustat: the flags sit at an odd address, which c068 never gives a
 * definition of its own, and the eight modules that use them compile to the
 * same bytes as members.  The tree called them mnucnt and mnuflag.
 */

MNUSTAT mnustat;			/* 0x36f44 -- mnucnt, mnuflag */
MBAR	mnubtab[12];			/* 0x36f46 -- the live bar, twelve slots */
WORD	mnupend;			/* 0x36fa6 -- (menu << 8) + item, 0 if none */

VOID mnunew()
{
	mnustat.cnt = 0;
	mnustat.flag = 0;
}

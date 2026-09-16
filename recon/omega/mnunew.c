#include "portab.h"

typedef struct {
	BYTE	cnt;			/* menus on the bar */
	BYTE	flag;			/* 0x10: the bar is five units high */
} MNUSTAT;

/* One slot of the bar, eight bytes; see mnuadd.c, where mb_menu is a MENU *. */
typedef struct {
	LONG	mb_menu;			/* 0  the descriptor */
	WORD	mb_xpos;			/* 4  quarter-characters from the left */
	WORD	mb_wide;			/* 6  quarter-characters wide */
} MBAR;

/*
 * The menu bar's bss, 0x36f44..0x36fa8, laid out here in the image's order
 * by c068 -G; mnuadd.c through mnusel.c keep EXTERNs.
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

#include "portab.h"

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
 * mnuflag sits at the odd address 0x36f45, inside the two bytes mnucnt is
 * given: c068 rounds every definition to a word, so C cannot place it and
 * it stays an EXTERN (unresolved) here.
 */
EXTERN BYTE	mnuflag;		/* 0x36f45 -- bar-wide flag bits */

BYTE	mnucnt;				/* 0x36f44 -- menus in the bar */
MBAR	mnubtab[12];			/* 0x36f46 -- the live bar, twelve slots */
WORD	mnupend;			/* 0x36fa6 -- (menu << 8) + item, 0 if none */

VOID mnunew()
{
	mnucnt = 0;
	mnuflag = 0;
}

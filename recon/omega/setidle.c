/*
 * SETIDLE.C - install the menu loop's idle hook, at 0x23054.
 *
 * One 16-byte function between the rts at 0x23052 and the frame at
 * 0x23064: link a6,#0 / move.l 8(a6),idlefn / unlk / rts.  Its .data is
 * the four zero bytes at 0x3398a, which are exactly the gap between the
 * menu module's last literal ("Invalid menu num (%d)", 0x33974, ending at
 * 0x33989) and the next module's first one ("Invalid menu item num (%d)",
 * 0x3398e).  c068 emits a module's initialized globals before any of its
 * string literals, so a long sitting *after* a module's strings cannot
 * belong to that module -- it has to open the data of the module linked
 * next, and the module linked next is this one.  That also settles the
 * declaration: an uninitialized global becomes a .comm and lands in bss,
 * so the "= 0" is what puts the pointer in .data.
 *
 * Nobody calls it.  Its address occurs nowhere in text or data as a
 * 32-bit word, there is no jsr and no bsr to it, so it is dead code kept
 * for the sake of the hook, and idlefn stays 0 for the whole run.
 *
 * idlefn is read in one place, the guard at 0x22d52:
 *
 *	if (idlefn)
 *		(*idlefn)();
 *
 * which the menu module calls from its two polling loops -- at 0x22670,
 * right after mouclik() reports no button in the menu-bar tracker, and at
 * 0x22f38, right after Tmouse() in the item picker.  So this is the
 * background callback run once per idle pass while a menu is up.
 *
 * "VOID (*)()" cannot be written: portab.h makes VOID empty, so the
 * declarator loses its type and c068 rejects it.  dirscan.c and
 * doprint.c write WORD (*)() for the same reason.
 */
#include "portab.h"
#include "setidle.h"

WORD (*idlefn)() = 0;			/* VOID (*)() is not accepted here */

VOID setidle(func)
WORD (*func)();
{
	idlefn = func;
}

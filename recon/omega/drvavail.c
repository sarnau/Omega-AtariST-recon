/*
 * DRVAVAIL.C - is a drive there, at 0x2e650.
 *
 * Drvmap() reports drive B as present on a single-drive machine, because TOS
 * fakes it by asking the user to swap disks.  So drive 1 is checked again
 * against the system's own count of attached floppies at 0x4a6, which lives in
 * protected memory and has to be read through Supexec -- that is all the first
 * function is for.
 *
 * Flags: the newer-cluster set, as fsrepl.c.
 */
#include "portab.h"

EXTERN LONG trap13();			/* 0x00054 -- crunts1.s: BIOS, trap #13 */
EXTERN LONG trap14();			/* 0x00064 -- crunts1.s: XBIOS, trap #14 */

#define NFLOPS	(*(WORD *)0x4a6)	/* how many floppies TOS found */

EXTERN WORD nflops;			/* 0x38e68 -- defined in snddo.c's bss */

VOID get_nflops()
{
	nflops = NFLOPS;
}

WORD drive_is_available(drive)
WORD drive;
{
	LONG map;

	map = trap13(10);
	if (drive == 1) {
		trap14(38, get_nflops);
		if (nflops < 2)
			map = 0;
	}
	return ((map & (1L << drive)) ? (BYTE) -1 : 0);
}

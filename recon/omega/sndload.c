/*
 * SNDLOAD.C - bringing in the combat sound effects, at 0x283aa.
 *
 * Seven digitised effects, each read into a file group of its own, in the
 * order groups 9 through 15 are numbered.  The counterpart at 0x20024
 * releases the same seven groups when the simulation is torn down, and the
 * player at 0x2f15e names them by those numbers.
 *
 * Nothing here needs a frame: link a6,#0, seven calls, unlk.  The first
 * argument is the file-search mode handed down to the drive walker and is
 * zero in every call, so each one opens with a plain clr.w.
 *
 * DATA.  The file's .data opens with the title sequence's tables, 50 bytes at
 * 0x34a20 in front of the seven names: splanim.c's five wave tables and four
 * phase counters, then splchar.c's splicon.  Every module after this one
 * that could hold them (credits.c, splanim.c, splchar.c) has its own .data
 * later in the image, so the tables are this file's -- sndload, credits,
 * splanim, splchar and splash read like one title-sequence file whose
 * globals stand at its head.  The users keep EXTERNs.
 */
#include "portab.h"
#include "fileact.h"
#include "grpmem.h"
#include "sndload.h"
#include "splanim.h"

BYTE wavea[NPHASEC + WAVE_LEAD] = {	/* 0x34a20 */
	SPL_BLUELAMP + 2, SPL_BLUELAMP + 2, SPL_BLUELAMP + 2, SPL_BLUELAMP + 2,
	SPL_BLUELAMP + 1, SPL_BLUELAMP, SPL_BLUELAMP + 1, SPL_BLUELAMP + 2,
	SPL_BLUELAMP + 2, SPL_BLUELAMP + 2
};
BYTE waveb[NPHASEA] = {			/* 0x34a2a */
	SPL_CROSSES + 4, SPL_CROSSES + 3, SPL_CROSSES + 2, SPL_CROSSES + 1,
	SPL_CROSSES, SPL_BLANK, SPL_CROSSES, SPL_CROSSES + 1,
	SPL_CROSSES + 2, SPL_CROSSES + 3
};
BYTE wavec[NPHASED >> PH_QUARTER] = {	/* 0x34a34 */
	SPL_BUTTON, SPL_BUTTON + 1, SPL_BUTTON + 2, SPL_BUTTON + 1
};
BYTE waved[NPHASED >> PH_HALF] = {	/* 0x34a38 */
	SPL_DOTS + 4, SPL_DOTS, SPL_DOTS + 1, SPL_DOTS + 2,
	SPL_DOTS + 3, SPL_DOTS + 2, SPL_DOTS + 1, SPL_DOTS
};
BYTE wavee[NPHASEB] = {			/* 0x34a40 */
	SPL_WHITE, SPL_WHITE + 1, SPL_WHITE + 2, SPL_WHITE + 3,
	SPL_WHITE + 2, SPL_WHITE + 1, SPL_WHITE, SPL_WHITEEND
};

WORD phasea = 0;			/* 0x34a48 */
WORD phaseb = 0;			/* 0x34a4a */
WORD phasec = 0;			/* 0x34a4c */
WORD phased = 0;			/* 0x34a4e */

WORD splicon = 0;			/* 0x34a50 -- splchar.c's last icon */

VOID sndload()
{
	grpload(DISK_SYSTEM, "termina.ibm", SG_TERMINAL);
	grpload(DISK_SYSTEM, "collide.ibm", SG_COLLIDE);
	grpload(DISK_SYSTEM, "expl_2.ibm", SG_EXPLODE);
	grpload(DISK_SYSTEM, "engine.ibm", SG_ENGINE);
	grpload(DISK_SYSTEM, "laser1.ibm", SG_LASER1);
	grpload(DISK_SYSTEM, "laser2.ibm", SG_LASER2);
	grpload(DISK_SYSTEM, "win_loop.ibm", SG_WINLOOP);
}

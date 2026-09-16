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
#include "grpmem.h"
#include "sndload.h"

BYTE wavea[10] = {			/* 0x34a20 */
	0x15, 0x15, 0x15, 0x15, 0x14, 0x13, 0x14, 0x15, 0x15, 0x15
};
BYTE waveb[10] = {			/* 0x34a2a */
	0x20, 0x1f, 0x1e, 0x1d, 0x1c, 0x21, 0x1c, 0x1d, 0x1e, 0x1f
};
BYTE wavec[4] = {			/* 0x34a34 */
	0x37, 0x38, 0x39, 0x38
};
BYTE waved[8] = {			/* 0x34a38 */
	0x3e, 0x3a, 0x3b, 0x3c, 0x3d, 0x3c, 0x3b, 0x3a
};
BYTE wavee[8] = {			/* 0x34a40 */
	0x44, 0x45, 0x46, 0x47, 0x46, 0x45, 0x44, 0x4f
};

WORD phasea = 0;			/* 0x34a48 */
WORD phaseb = 0;			/* 0x34a4a */
WORD phasec = 0;			/* 0x34a4c */
WORD phased = 0;			/* 0x34a4e */

WORD splicon = 0;			/* 0x34a50 -- splchar.c's last icon */

VOID sndload()
{
	grpload(0, "termina.ibm", 9);
	grpload(0, "collide.ibm", 10);
	grpload(0, "expl_2.ibm", 11);
	grpload(0, "engine.ibm", 12);
	grpload(0, "laser1.ibm", 13);
	grpload(0, "laser2.ibm", 14);
	grpload(0, "win_loop.ibm", 15);
}

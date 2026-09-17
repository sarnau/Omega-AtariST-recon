/*
 * STATUS.H - the 48-byte simulation status record at 0x392aa.
 *
 * commons.c defines it as simstat; rdstat.c reads it whole and wrtstat.c
 * writes it.  simkey and simflip are named from their use, not from any
 * string: 0x1afe6 hands simkey to 0x19bcc and 0x1c6e2 flips simflip once per
 * pass.  delrow/delcol are reset together (batlset.c, 0x18ed8, 0x1c740) and
 * hold how far the view still has to scroll.
 */
#ifndef STATUS_H
#define STATUS_H

#define STALL_MAX	5120	/* passes without action that end a battle */

struct sstat {
	WORD	stalltm;		/* +0  passes since anything happened;
					   bumped once a pass at 0x1c4a2 */
	WORD	tmlive[3];		/* +2  live tanks per side: [0] in no team,
					   [1] and [2] in team 1 and team 2 */
	WORD	numlive;		/* +8  live tanks in all */
	WORD	delrow;			/* +10 how far the view has to scroll */
	WORD	delcol;			/* +12 */
	BYTE	simkey;			/* +14 the key IF KEY tests */
	BYTE	simflip;		/* +15 odd pass, only the quick run */
	BYTE	posrow[16];		/* +16 chosen starting row; 64 or more
					   means "no square" */
	BYTE	poscol[16];		/* +32 */
};

#endif

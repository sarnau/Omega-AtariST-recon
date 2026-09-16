/*
 * STATUS.H - the 48-byte simulation status record at 0x392aa.
 *
 * commons.c defines its fields and commons.h calls the whole simstat;
 * rdstat.c reads it whole and wrtstat.c writes it.  ss_stop and ss_tick are named from their use, not from any
 * string: 0x1afe6 hands ss_stop to 0x19bcc and 0x1c6e2 flips ss_tick once
 * per pass.  ss_st1/ss_st2 are reset together (batlset.c, 0x18ed8, 0x1c740),
 * and what they hold is not established.
 */
#ifndef STATUS_H
#define STATUS_H

struct sstat {
	WORD	ss_turn;		/* 0x392aa, bumped once a pass at 0x1c4a2 */
	WORD	ss_free;		/* 0x392ac, tanks in no team */
	WORD	ss_team[2];		/* 0x392ae, tanks in team 1 and team 2 */
	WORD	ss_live;		/* 0x392b2 */
	WORD	ss_st1;			/* 0x392b4 */
	WORD	ss_st2;			/* 0x392b6 */
	BYTE	ss_stop;		/* 0x392b8 */
	BYTE	ss_tick;		/* 0x392b9 */
	BYTE	ss_row[16];		/* 0x392ba, 64 or more means "no square" */
	BYTE	ss_col[16];		/* 0x392ca */
};

#endif

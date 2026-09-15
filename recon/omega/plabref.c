/*
 * PLABREF.C - the AI parser's label reference, at 0x06fc0..0x07158 (408
 * bytes), and its one literal "%d" at 0x311fc.
 *
 *   0x06fc0  plabref  408  a command, system-variable or number token as a
 *                          label: create it if need be, emit its two-byte
 *                          offset (flag 0x40 or 0x80, biased by 4000); an
 *                          undefined label's slot gets the p-code position
 *
 * A FILE ENDS HERE.  "%d" is the last literal of a pool whose users run up
 * from 0x6064, and in the image it stands BEFORE pargs.c's switch table at
 * 0x31200.  c068 emits a table where it is defined and pools literals to the
 * end of the file, so one file would put the table first: plabref closes
 * the file below and pargs.c's file starts after it.
 *
 * NAMES.  COINED, all provisional until their defining modules land: plabref
 * and the parser helpers ptokstr 0x6a68, ptoktxt 0x6ba4, pemit 0x6bec,
 * pchkprm 0x6d4a, pxypair 0x6e06, pcon64 0x6e60, pvarnum 0x6e90, pcond
 * 0x6ed8, pasgvar 0x6f7c, pifthen 0x765c, and pcount 0x36750, perrcod
 * 0x36760, pcend 0x390ae, pcbase 0x3afec.  preserr 0x722 is ptokinp.c's.
 *
 * FLAGS: c068 -s -B; c168 the base without -E, plus -M -Q -K -Y -@relmask
 * -@relzbop -X; as68 -D -c.
 */
#include "portab.h"

EXTERN VOID preserr();		/* 0x00722 */
EXTERN BYTE *ptokstr();			/* 0x06a68 */
EXTERN BYTE *ptoktxt();			/* 0x06ba4 */
EXTERN VOID pemit();			/* 0x06bec */
EXTERN WORD pchkprm();			/* 0x06d4a */
EXTERN WORD pxypair();			/* 0x06e06 */
EXTERN WORD pcon64();			/* 0x06e60 */
EXTERN WORD pvarnum();			/* 0x06e90 */
EXTERN WORD pcond();			/* 0x06ed8 */
EXTERN WORD pasgvar();			/* 0x06f7c */
EXTERN WORD pifthen();			/* 0x0765c */
EXTERN WORD plabeladd();		/* 0x2d0b2 */
EXTERN WORD pchklab();			/* 0x2d14c */
EXTERN WORD pisvlab();			/* 0x2d21a */
EXTERN WORD strlen();			/* 0x2fd64 */
EXTERN WORD sprintf();			/* 0x300e4 */

EXTERN WORD pcount;			/* 0x36750 */
EXTERN WORD perrcod;			/* 0x36760 */
EXTERN BYTE *pcend;			/* 0x390ae */
EXTERN WORD varofs[];			/* 0x3914a */
EXTERN BYTE *pcbase;			/* 0x3afec */

WORD plabref(tok, flag)
WORD tok;
BYTE flag;
{
	WORD val;
	WORD hi;
	BYTE buf[4];

	if ((tok & 0xff00) == 0 || (tok & 0xff00) == 0x2000)
		tok = 0x8000 + pchklab(tok & 0xff);
	if ((tok & 0xff00) == 0xb000) {
		if (tok & 0x80) {
			buf[0] = tok & 0x7f;
			buf[1] = 0;
		} else
			sprintf(buf, "%d", tok & 0x7f);
		if ((val = pisvlab(buf)) < 0)
			val = plabeladd(buf, 1);
		tok = val | 0x8000;
	}
	if ((tok & 0xff00) == 0x8000) {
		val = varofs[tok & 0xff];
		if (flag) {
			if (val < 0 || val >= 4000)
				hi = 0x40;
			else
				hi = 0x80;
		} else
			hi = 0;
		if (val >= 4000)
			val -= 4000;
		pemit((val >> 8) | hi);
		pemit(val & 0xff);
		val = varofs[tok & 0xff];
		if (val < 0 || val >= 4000)
			varofs[tok & 0xff] = (WORD) (pcend - pcbase) + pcount - 2 + 4000;
		return ((BYTE) -1);
	}
	return (0);
}


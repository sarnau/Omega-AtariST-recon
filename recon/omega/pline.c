/*
 * PLINE.C - the AI parser's statement compiler, at 0x07d22..0x07e88 (358
 * bytes).  No literals, no tables.
 *
 *   0x07d22  pstmt    358  one tokenized line: a label (0x40xx) goes to
 *                          pdeflab, error 11 if anything follows it; INCLUDE
 *                          (89) to pinclud; an empty line is nothing; else
 *                          pstep over the tokens until it reports the end (0:
 *                          the statement code into pcode[0], pcode copied to
 *                          dst, its length returned) or a failure (-1:
 *                          *dst and pcount zeroed, 0 returned)
 *
 * Called from 0x91c.
 *
 * NAMES.  Adopted: psyndat 0x3674a, ptokcnt 0x3674e, psynofs 0x3675c, pstep
 * 0x77c2 (pstep.c), pcount 0x36750, pcode 0x36752 (plabref.c, ptokstr.c).
 * COINED, provisional: pstmt; synbuf 0x39138 and synidx 0x3913c, the loaded
 * syntax bytes and offsets that psyndat and psynofs are reset to.
 *
 * SHAPES.  `pcount = (*dst = (BYTE) 0 & 255) & 255' is move.b #0,d0 /
 * movea.l dst,a0 / and.w #255,d0 / move.b d0,(a0) / and.w #255,d0 at
 * 0x7e06: the mask after the destination's address needs -@mdefer's store
 * row for a byte destination, the NEW -@mdefb.  The switch chain at 0x7e54
 * is cmp #0 before cmp #-1: c068 -U.
 *
 * FILE.  Needs -Y (for -@mdefer) and no -W: under -W the loop test
 * while ((BYTE) -1) at 0x7e7c gains an ext.w.  plabfix.c below needs -W and
 * no -Y; btlscr.c above needs -W and -E, and -E breaks this file.  The one
 * source form found that survives -W is `while ((BYTE) -1 != 0)'.
 *
 * FLAGS: c068 -s -Z -U; c168 the base without -E, plus -K -Y -@ymdefer
 * -@mdefer -@mdefb; as68 -j -k -q -r -m -g -c (-c needed; -j -r -m -g inert).
 */
#include "portab.h"

EXTERN VOID preserr();			/* 0x00722 -- ptokinp.c's */
EXTERN WORD pstep();			/* 0x077c2 -- pstep.c */
EXTERN VOID pinclud();			/* 0x07a6e -- plabfix.c */
EXTERN VOID pdeflab();			/* 0x07b96 -- plabfix.c */
EXTERN VOID memmove_src2dest();		/* 0x30894 */
EXTERN VOID memset();			/* 0x308d4 -- memset(p, n, c) */

EXTERN UBYTE *psyndat;			/* 0x3674a -- the syntax bytes */
EXTERN WORD ptokcnt;			/* 0x3674e -- tokens taken on this line */
EXTERN WORD pcount;			/* 0x36750 */
EXTERN BYTE pcode[];			/* 0x36752 -- the statement's p-code */
EXTERN WORD *psynofs;			/* 0x3675c -- entry offsets into psyndat */
EXTERN UBYTE *synbuf;			/* 0x39138 -- COINED */
EXTERN WORD *synidx;			/* 0x3913c -- COINED */

WORD pstmt(tok, dst)
WORD *tok;
BYTE *dst;
{
	WORD res, code, len, idx, nidx;

	if ((*tok & 0xff00) == 0x4000) {
		pdeflab(tok);
		if (tok[1])
			preserr(11, 0, 0L);
		return (0);
	}
	if (*tok == 89) {
		pinclud(tok);
		return (0);
	}
	if (*tok == 0)
		return (0);
	psyndat = synbuf;
	psynofs = synidx;
	memset(pcode, 7, 0);
	pcount = 1;
	idx = nidx = res = ptokcnt = 0;
	while ((BYTE) -1) {
		nidx = pstep(idx, tok, &res, &code, &len);
		switch (res) {
		case -1:
			pcount = (*dst = (BYTE) 0 & 255) & 255;
			return (0);
		case 0:
			pcode[0] = code;
			memmove_src2dest(pcode, dst, pcount);
			return (pcount);
		}
		tok += len;
		ptokcnt += len;
		idx = nidx;
	}
}

/*
 * PTOKSTR.C - the AI parser's operand helpers, at 0x06a68..0x06fc0 (1368 bytes), and
 * their four literals at 0x311e6..0x311fb.
 *
 *   0x06a68  ptokstr  316  a token as text: a command word, or 'name' /
 *                          'label' / 'var' / a number into tokbuf
 *   0x06ba4  ptoktxt   72  the text of *p, or of p[-1] when *p is zero
 *   0x06bec  pemit    350  one operand byte into pcode[pcount++]: a user
 *                          variable (numbered on first use, 32 at most), a
 *                          system register (varword index + 176) or a number
 *   0x06d4a  pchkprm  188  check an operand token against a range; the
 *                          error (7 not a value, 9 out of range) goes to
 *                          perrcod and is returned
 *   0x06e06  pxypair   90  two operands below 64 (from 0x7386, 0x7596)
 *   0x06e60  pcon64    48  ?ad: one operand below 64
 *   0x06e90  pvarnum   72  below 101, and the next token not word 1 or 2
 *   0x06ed8  pcond    164  a comparison word (3..8) as its p-code 0..5
 *   0x06f7c  pasgvar   68  a user variable or a one-letter label
 *
 * All but pxypair are reached from the parameter-type switch at 0x7264
 * (?ad is its case 0xad, read from the bytes; pvarnum 0xb0, pasgvar 0xb1
 * and pcond 0xb3 are Ghidra's reading).  They return (BYTE) -1 when the
 * operand was emitted and 0 when it was not.
 *
 * NAMES.  The nine functions and pcount/perrcod are plabref.c's and
 * pargs.c's.  COINED here, provisional: pcode 0x36752, tokbuf 0x36762,
 * varmap 0x3af0e.  numlbl 0x392da is rdsym.c's; this parser counts its user
 * variables in it.
 *
 * FILE.  Built together with omega/plabref.c (0x6fc0) under the union of
 * both command lines the two are byte-identical for 1776 bytes, and the
 * literal pools agree: these four, then plabref's "%d" at 0x311fc.
 *
 * FLAGS: c068 -s -j -c -U; c168 the base plus -@idxstore -K -M -@asgext
 * -@asgvidx -W -1 -@retcast -@relcasg -@relpchr -@relzbop; as68 -j -k -q
 * -r -m -g -x.  -@asgvidx, -@retcast, -@relcasg and -@relpchr are NEW; c068
 * -U landed with pstep.c, whose agent found the same three chains independently.
 */
#include "portab.h"

EXTERN WORD sprintf();			/* 0x300e4 */
EXTERN WORD memchr();			/* 0x308fe -- (p, n, c): an index */
EXTERN WORD pisvlab();			/* 0x2d21a */
EXTERN WORD plabeladd();		/* 0x2d0b2 */
EXTERN VOID preserr();			/* 0x00722 */

EXTERN BYTE *cmdtab[];			/* 0x35a3c, the 172 command words */
EXTERN BYTE varword[];			/* 0x35d54 -- system register -> cmdtab index */
EXTERN BYTE *symtab;			/* 0x390a4 -- the symbol table */
EXTERN BYTE numlbl;			/* 0x392da */
EXTERN BYTE varmap[];			/* 0x3af0e -- label -> user variable, < 0 unused */

/*
 * This file's own bss (c068 -G), in the image's order: 0x3674a..0x36770.
 */
UBYTE *psyndat;			/* 0x3674a -- pline.c's name */
WORD ptokcnt;			/* 0x3674e */
WORD pcount;			/* 0x36750 */
BYTE pcode[10];			/* 0x36752 */
WORD *psynofs;			/* 0x3675c */
WORD perrcod;			/* 0x36760 */
BYTE tokbuf[14];		/* 0x36762 */

BYTE *
ptokstr(tok)
UWORD tok;
{
	if (tok < 171)
		return (cmdtab[tok]);
	tokbuf[0] = 0;
	switch (tok & 0xff00) {
	case 0x2000:
		sprintf(tokbuf, "'%s'", cmdtab[tok & 255]);
		break;
	case 0x4000:
		sprintf(tokbuf, "'%s'", (LONG) (tok & 255) * 14 + symtab);
		break;
	case 0x8000:
		sprintf(tokbuf, "'%s'", (LONG) (tok & 255) * 14 + symtab);
		break;
	case 0xb000:
		sprintf(tokbuf, "%d", tok & 255);
		break;
	default:
		break;
	}
	return (tokbuf);
}

BYTE *
ptoktxt(p)
UWORD *p;
{
	if (*p)
		return (ptokstr(*p));
	else {
		p--;
		if (*p)
			return (ptokstr(*p));
		else
			return (0L);
	}
}

VOID
pemit(tok)
UWORD tok;
{
	WORD lbl;
	UWORD idx;
	BYTE code;
	BYTE name[2];

	idx = tok & 255;
	if ((tok & 0xff00) == 0xb000 && (tok & 128)) {
		name[0] = tok & 127;
		name[1] = 0;
		if ((lbl = pisvlab(name)) < 0)
			lbl = plabeladd(name, 1);
		tok = lbl | 0x8000;
		idx = lbl;
	}
	if ((tok & 0xff00) == 0x8000) {
		if (varmap[idx] < 0) {
			if ((varmap[idx] = numlbl++) >= 32)
				preserr(3, (BYTE) -1, (LONG) idx * 14 + symtab);
		}
		code = varmap[idx] | 128;
	} else if ((tok & 0xff00) == 0x2000)
		code = memchr(varword, 59, idx) + 176;
	else
		code = idx;
	pcode[pcount++] = code;
}

WORD
pchkprm(tok, max)
UWORD tok;
UWORD max;
{
	BYTE name[2];
	BYTE err;

	if ((tok & 0xff00) == 0xb000 && (tok & 128)) {
		name[0] = tok & 127;
		name[1] = 0;
		if (pisvlab(name) < 0)
			plabeladd(name, 1);
		return (0);
	}
	err = 0;
	if ((tok & 0xff00) != 0x2000 && (tok & 0xff00) != 0x8000 && (tok & 0xff00) != 0xb000)
		err = 7;
	else if ((tok & 0xff00) == 0xb000 && (tok & 255) >= max)
		err = 9;
	return ((BYTE) (perrcod = err));
}

BYTE
pxypair(p)
UWORD *p;
{
	if (!pchkprm(p[0], 64) && !pchkprm(p[1], 64)) {
		pemit(p[0]);
		pemit(p[1]);
		return ((BYTE) -1);
	}
	return (0);
}

BYTE
pcon64(tok)
UWORD tok;
{
	if (!pchkprm(tok, 64)) {
		pemit(tok);
		return ((BYTE) -1);
	}
	return (0);
}

BYTE
pvarnum(tok, p)
UWORD tok;
UWORD *p;
{
	if (!pchkprm(tok, 101) && p[1] != 1 && p[1] != 2) {
		pemit(tok);
		return ((BYTE) -1);
	}
	return (0);
}

BYTE
pcond(tok)
UWORD tok;
{
	WORD op;

	if ((tok & 0xff00) != 0)
		return (0);
	switch (tok & 255) {
	case 6:
		op = 0;
		break;
	case 5:
		op = 1;
		break;
	case 3:
		op = 2;
		break;
	case 7:
		op = 3;
		break;
	case 8:
		op = 4;
		break;
	case 4:
		op = 5;
		break;
	default:
		return (0);
	}
	pemit(op);
	return ((BYTE) -1);
}

BYTE
pasgvar(tok)
UWORD tok;
{
	if ((tok & 0xff00) == 0x8000 || ((tok & 0xff00) == 0xb000 && (tok & 128))) {
		pemit(tok);
		return ((BYTE) -1);
	}
	return (0);
}

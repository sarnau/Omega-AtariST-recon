/*
 * PARGS.C - the AI parser's argument and token matching, at 0x07158..0x0750a
 * (946 bytes), and pmatch's searched switch table at 0x31200.
 *
 *   0x07158  pcon8    48  an 8-bit constant argument
 *   0x07188  pvar     46  a variable argument
 *   0x071b6  pkey    128  a one-character key token
 *   0x07236  pisarg   46  is the byte an argument type, 0xac..0xb4
 *   0x07264  parg    210  dispatch on the argument type
 *   0x07336  pmatch  468  match a token against the byte the syntax expects
 *
 * The file start is not pinned: plabref.c's literal proves a file ends at
 * 0x07158 at the latest, but none of these functions has a literal of its
 * own to place it.  The flags are plabref.c's; nothing conflicts.
 *
 * NAMES.  All COINED and provisional; see plabref.c.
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
EXTERN WORD plabref();			/* 0x06fc0 */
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

WORD pcon8(tok)
WORD tok;
{
	if (!pchkprm(tok, 8)) {
		pemit(tok);
		return ((BYTE) -1);
	}
	return (0);
}

WORD pvar(tok)
WORD tok;
{
	if (!pchkprm(tok, 0)) {
		pemit(tok);
		return ((BYTE) -1);
	}
	return (0);
}

WORD pkey(tok)
WORD tok;
{
	BYTE *p;

	if ((tok & 0xff00) == 0xb000 && (tok & 0x80)) {
		pemit(tok & 0xff);
		return ((BYTE) -1);
	} else if ((UWORD) tok < 171) {
		if (strlen(p = ptokstr(tok)) == 1) {
			pemit(*p & 0xff);
			return ((BYTE) -1);
		}
	}
	return (0);
}

BOOLEAN pisarg(c)
BYTE c;
{
	return ((c & 0xff) >= 172 && (c & 0xff) < 181);
}

WORD parg(tok, kind, tl)
WORD tok;
BYTE kind;
WORD *tl;
{
	switch (kind & 0xff) {
	case 0xb2:
		return (pvar(tok));
	case 0xaf:
		return (plabref(tok, 0));
	case 0xb1:
		return (pasgvar(tok));
	case 0xb3:
		return (pcond(tok));
	case 0xac:
		return (pcon8(tok));
	case 0xb0:
		return (pvarnum(tok, tl));
	case 0xad:
		return (pcon64(tok));
	case 0xb4:
		return (pkey(tok));
	}
}

WORD pmatch(tl, tk, a, b)
WORD *tl;
BYTE *tk;
WORD *a;
WORD *b;
{
	*a = *b = 1;
	if (*tl == (*tk & 0xff))
		return ((BYTE) -1);
	switch (*tk & 0xff) {
	case 0xed:
		*b = 0;
		return ((BYTE) -1);
	case 0xec:
		if (pxypair(tl)) {
			*b = 2;
			return ((BYTE) -1);
		}
		if (perrcod)
			preserr(perrcod, 0, 0L);
		else
			preserr(6, 0, 0L);
		return (0);
	case 0xb5:
		if (*tl != 0x98 || (*b = pifthen(tl)) == 0) {
			preserr(4, 0, ptoktxt(tl));
			perrcod = 1;
			return (0);
		} else
			return (*b);
	case 0xab:
		if (*tl != (tk[1] & 0xff))
			*b = 0;
		*a = 2;
		return ((BYTE) -1);
	case 0xfa:
		if (*tl != (tk[1] & 0xff)) {
			*b = 0;
			*a = 3;
		} else
			*a = 2;
		return ((BYTE) -1);
	case 0xac:
	case 0xad:
	case 0xaf:
	case 0xb0:
	case 0xb1:
	case 0xb2:
	case 0xb4:
		if (parg(*tl, *tk & 0xff, tl))
			return ((BYTE) -1);
		else {
			preserr(perrcod ? perrcod : 6, 0, 0L);
			return (0);
		}
	default:
		perrcod = 0;
		return (0);
	}
}

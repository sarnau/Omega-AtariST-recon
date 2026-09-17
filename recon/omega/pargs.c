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
#include "commons.h"
#include "btxres.h"
#include "pargs.h"
#include "pchklab.h"
#include "pisvlab.h"
#include "plabela.h"
#include "plabref.h"
#include "prserr.h"
#include "pstep.h"
#include "ptokstr.h"
#include "stdio.h"
#include "string.h"
#include "tokens.h"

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

	if ((tok & 0xff00) == TC_VALUE && (tok & 0x80)) {
		pemit(tok & 0xff);
		return ((BYTE) -1);
	} else if ((UWORD) tok < NTOKEN) {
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
	return ((c & 0xff) >= SY_CONST8 && (c & 0xff) < SY_THENLAB);
}

WORD parg(tok, kind, tl)
WORD tok;
BYTE kind;
WORD *tl;
{
	switch (kind & 0xff) {
	case SY_VAR:
		return (pvar(tok));
	case SY_LABEL:
		return (plabref(tok, 0));
	case SY_ASSIGN:
		return (pasgvar(tok));
	case SY_COND:
		return (pcond(tok));
	case SY_CONST8:
		return (pcon8(tok));
	case SY_VARNUM:
		return (pvarnum(tok, tl));
	case SY_CONST64:
		return (pcon64(tok));
	case SY_KEY:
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
	case SY_END:
		*b = 0;
		return ((BYTE) -1);
	case SY_XYPAIR:
		if (pxypair(tl)) {
			*b = 2;
			return ((BYTE) -1);
		}
		if (perrcod)
			preserr(perrcod, 0, 0L);
		else
			preserr(ER_BADLINE, 0, 0L);
		return (0);
	case SY_THENLAB:
		if (*tl != W_THEN || (*b = pifthen(tl)) == 0) {
			preserr(ER_NOCOMPUTE, 0, ptoktxt(tl));
			perrcod = 1;
			return (0);
		} else
			return (*b);
	case SY_OPTIONAL:
		if (*tl != (tk[1] & 0xff))
			*b = 0;
		*a = 2;
		return ((BYTE) -1);
	case SY_OPTSKIP:
		if (*tl != (tk[1] & 0xff)) {
			*b = 0;
			*a = 3;
		} else
			*a = 2;
		return ((BYTE) -1);
	case SY_CONST8:
	case SY_CONST64:
	case SY_LABEL:
	case SY_VARNUM:
	case SY_ASSIGN:
	case SY_VAR:
	case SY_KEY:
		if (parg(*tl, *tk & 0xff, tl))
			return ((BYTE) -1);
		else {
			preserr(perrcod ? perrcod : ER_BADLINE, 0, 0L);
			return (0);
		}
	default:
		perrcod = 0;
		return (0);
	}
}

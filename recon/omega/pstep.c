/*
 * PSTEP.C - the AI parser's syntax-table walk for one command, at
 * 0x0750a..0x07a6e (1380 bytes).  No literals, no tables.
 *
 *   0x0750a  psynfnd  338  find the syntax alternative that fits the token
 *   0x0765c  pifthen  226  the branch after an IF: BRANCH TO, GOTO, GOSUB/DO
 *   0x0773e  pseq     132  match a token run against a syntax sequence
 *   0x077c2  pstep    474  one step of a line: find, classify, report errors
 *   0x0799c  ptokfn   210  a command/label/key token as an 8-character name
 *
 * Every function has exactly one caller: psynfnd is called from pstep
 * (0x77d2), pseq from pstep (0x78e2), pifthen from pargs.c (0x73e2), pstep
 * from 0x7df0 and ptokfn from 0x7afe, both in the uncommitted run
 * 0x07a6e..0x07e88 above.
 *
 * WHAT IT DOES.  psynofs[] indexes the syntax byte table psyndat: entry i
 * runs from psynofs[i] to psynofs[i + 1] in two-byte pairs.  psynfnd walks
 * them: 0xEC is an x,y pair (pxypair), 0xED an optional end, 0xEE a p-code
 * sequence, anything else a literal token or an argument type (pisarg,
 * parg); it returns the pair's second byte, 0xEE itself, or 0xEB when
 * nothing fits.  pstep reports 0xEB through preserr (2 at the start of a
 * line with the label, else perrcod or 4), and for 0xEE runs pseq over the
 * rest and reports where it stopped (4, or 6 at the end of the line).
 *
 * NAMES.  Adopted from committed sources: preserr 0x722 (ptokinp.c),
 * ptoktxt 0x6ba4, pxypair 0x6e06, plabref 0x6fc0, pifthen 0x765c, perrcod
 * 0x36760 (plabref.c), pisarg 0x7236, parg 0x7264, pmatch 0x7336 (pargs.c),
 * gCurLbl 0x39efe (ptokinp.c; pvarset.c spells the same address
 * gCurLineLabelStr), cmdtab 0x35a3c, symtab 0x390a4, memmove_src2dest
 * 0x30894, fs_replace_filename 0x2e5c4.  COINED, provisional: psynfnd,
 * pseq, pstep, ptokfn; psyndat 0x3674a (the syntax bytes), ptokcnt 0x3674e
 * (tokens already taken on this line), psynofs 0x3675c (the per-entry
 * offsets).
 *
 * FLAGS: c068 -s -j -Z -U; c168 the base without -E, plus -Y -P -@globscl
 * -@globadd -W -J -@globz -@asgind -@ymdefer -@mdefer; as68 -x -c.
 * -U (c068), -@globz, -@asgind and -@mdefer are NEW.
 */
#include "portab.h"

EXTERN VOID preserr();			/* 0x00722 -- ptokinp.c's */
EXTERN BYTE *ptoktxt();			/* 0x06ba4 */
EXTERN WORD pxypair();			/* 0x06e06 */
EXTERN WORD plabref();			/* 0x06fc0 -- plabref.c */
EXTERN BOOLEAN pisarg();		/* 0x07236 -- pargs.c */
EXTERN WORD parg();			/* 0x07264 -- pargs.c */
EXTERN WORD pmatch();			/* 0x07336 -- pargs.c */
EXTERN VOID fs_replace_filename();	/* 0x2e5c4 */
EXTERN VOID memmove_src2dest();		/* 0x30894 */

EXTERN BYTE *cmdtab[];			/* 0x35a3c, the 172 command words */
EXTERN UBYTE *psyndat;			/* 0x3674a -- the syntax bytes */
EXTERN WORD ptokcnt;			/* 0x3674e -- tokens taken on this line */
EXTERN WORD *psynofs;			/* 0x3675c -- entry offsets into psyndat */
EXTERN WORD perrcod;			/* 0x36760 */
EXTERN BYTE *symtab;			/* 0x390a4 -- the symbol table */
EXTERN BYTE gCurLbl[];			/* 0x39efe -- ptokinp.c's */

WORD psynfnd(idx, toks, offp)
WORD idx;
WORD *toks;
WORD *offp;
{
	WORD len;
	WORD off;
	UBYTE *p;

	off = *(psynofs + idx);
	len = *(psynofs + idx + 1) - off;
	while (len > 0) {
		len -= 2;
		*offp = off;
		p = psyndat + off;
		switch (*p & 0xFF) {
		case 0xED:
			return (p[1] & 0xFF);
		case 0xEE:
			return (*p & 0xFF);
		case 0xEC:
			if (pxypair(toks))
				return (p[1] & 0xFF);
			else
				off += 2;
			break;
		default:
			if ((*p & 0xFF) != *toks) {
				if (pisarg(*p & 0xFF)) {
					if (parg(*toks, *p & 0xFF, toks))
						return (p[1] & 0xFF);
					else
						off += 2;
				} else
					off += 2;
			} else
				return (p[1] & 0xFF);
		}
	}
	return (0xEB);
}

WORD pifthen(toks)
WORD *toks;
{
	toks++;
	if (*toks == 0x25) {
		if (toks[1] == 0x99) {
			if (plabref(toks[2], 0))
				return (4);
			else
				return (0);
		} else
			return (0);
	} else if (*toks == 0x55) {
		if (plabref(toks[1], 0))
			return (3);
		else
			return (0);
	} else if (*toks == 0x54 || *toks == 0x3E) {
		if (plabref(toks[1], (BYTE) -1))
			return (3);
		else
			return (0);
	} else {
		if (plabref(*toks, 0))
			return (2);
		else
			return (0);
	}
}

WORD pseq(toks, off, len)
WORD *toks;
WORD off;
WORD len;
{
	UBYTE *p;
	WORD n;
	WORD k;
	WORD cnt;

	cnt = 0;
	while (len > 0) {
		p = psyndat + off;
		if (pmatch(toks, p, &n, &k)) {
			off += n;
			len -= n;
			toks += k;
			cnt += k;
		} else
			return (cnt + 1);
	}
	if (*toks != 0)
		return (cnt + 1);
	return (0);
}

WORD pstep(idx, toks, stat, code, kind)
WORD idx;
WORD *toks;
WORD *stat;
WORD *code;
WORD *kind;
{
	WORD off;
	WORD len;
	WORD tok;

	tok = psynfnd(idx, toks, &off);
	switch (*(psyndat + off) & 0xFF) {
	case 0xEC:
		*kind = 2;
		break;
	case 0xED:
		*kind = 0;
		break;
	default:
		*kind = 1;
		break;
	}
	*code = 0;
	switch (tok) {
	case 0xEB:
		if (!ptokcnt)
			preserr(2, 0, ptoktxt(toks), gCurLbl);
		else if (perrcod)
			preserr(perrcod, 0, 0L);
		else
			preserr(4, 0, ptoktxt(toks));
		*stat = -1;
		return (-1);
	case 0xEE:
		len = *(psynofs + idx + 1) - off - 2;
		if (!(idx = pseq(toks, off + 2, len))) {
			*stat = 0;
			*code = *(psyndat + off + 1) & 0xFF;
		} else {
			toks += idx - 1;
			if (!perrcod) {
				if (*toks)
					preserr(4, 0, ptoktxt(toks));
				else
					preserr(6, 0, 0L);
			}
			*stat = -1;
		}
		return (-1);
	default:
		*stat = 1;
		return (tok);
	}
}

VOID ptokfn(name, tok)
BYTE *name;
UWORD tok;
{
	BYTE buf[9];

	buf[0] = 0;
	switch (tok & 0xFF00) {
	case 0:
	case 0x2000:
		memmove_src2dest(cmdtab[tok & 0xFF], buf, 8);
		break;
	case 0x4000:
	case 0x8000:
		memmove_src2dest((tok & 0xFF) * 14L + symtab, buf, 8);
		break;
	case 0xB000:
		if (tok & 0x80) {
			buf[0] = tok & 0x7F;
			buf[1] = 0;
		}
	}
	buf[8] = 0;
	fs_replace_filename(name, buf);
}

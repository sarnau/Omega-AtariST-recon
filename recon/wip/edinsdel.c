/*
 * UNFINISHED -- held in wip/, not in the Makefile and not counted.
 *
 * 0x100a8..0x10852, twelve functions: wrtsrc, EdInsChr, EdInsStr, edins,
 * delchr, eddelc, delrgn, copyrgn, edrow (DEAD), edlines, edempty, edchar.
 * The text reaches the exact target size, 1962 bytes, and the 54 bytes of
 * .data are byte-identical, but 526 masked mismatches remain in 23 hunks.
 *
 * Every hunk is a code SHAPE the current c168 cannot emit; none is a
 * semantic difference, and a sweep of all 86 named flags plus the letters
 * found nothing for any of them:
 *
 *   1. `&buf[512]' is folded into the lea; the original leas the frame slot
 *      and adds 512 to the copy.
 *   2. sub.l An,Dn is never selected (3 sites), including `lea _edbufs,a0 /
 *      sub.l a0,d0' for the extern array.
 *   3. A LONG2I on the left of a relational, or on the right of a `-', is
 *      stripped; -@relltoi guards only the RELOP-on-the-right case.
 *   4. A ?: with constant arms pushes the constants; the original
 *      materialises into d0 first (2 sites).
 *   5. *(edcur - 1) is decremented in the address register, not in d0.
 *   6. The widened `len' in `edcur + len' lands in d1, not d3.
 *   7. A BYTE assignment's value is reloaded instead of kept in d0.
 *   8. The mark in `(WORD)(edend - edbase) - mk_pos' is folded into the
 *      sub.w rather than loaded into d1 first.
 *
 * Two findings from this range are already committed: 0x104fe is delrgn,
 * from its own "Invalid mark %d to delrgn", and edrow 0x10808 is dead --
 * no absolute longword and no bsr in the whole image reaches it.
 *
 * FLAGS as reconstructed: c068 -s -c, as68 -j -k -q -r -m -g, optimize
 * -r -x -a, c168 base plus -@leaidx -@bopidx -@memarra -@idxreg -@relltoi
 * -1 -J.  -@idxreg is load-bearing in an unexpected way: -@memarra alone
 * miscompiles `edbase + edbufp->eb_mk[n].mk_pos' into an ext.l on an
 * address register, which as68 rejects -- a c168 bug of the family
 * edbswap.c fixed, and worth fixing rather than working around.
 */
#include "portab.h"

struct edmark {
	WORD mk_pos;
	WORD mk_line;
};

struct edbuf {
	BYTE *eb_text;			/* +0 */
	WORD eb_size;			/* +4 capacity */
	struct edmark eb_mk[6];		/* +6 mark 1 is the length, 2 the point */
};

EXTERN VOID edmove();			/* 0x10c5e */
EXTERN WORD edgoto();			/* 0x10b9c */
EXTERN VOID edsel();			/* 0x10ac2 */
EXTERN WORD edmkpos();			/* 0x1102c */
EXTERN VOID edmkswp();			/* 0x1107a */
EXTERN VOID edadjmk();			/* 0x12340 */
EXTERN WORD ednlcnt();			/* 0x12430 */
EXTERN VOID eddirty();			/* 0x12616 */
EXTERN VOID Error();			/* 0x15be4 */
EXTERN BOOLEAN strigt();		/* 0x2f58e */
EXTERN WORD Fwrite();			/* 0x2f7e8 */
EXTERN WORD strlen();			/* 0x2fd64 */
EXTERN VOID memmove_src2dest();		/* 0x30894 */

EXTERN struct edbuf *edbufp;		/* 0x36b24 */
EXTERN struct edbuf edbufs[];		/* 0x36b28 */
EXTERN WORD edline;			/* 0x36ba0 */
EXTERN BYTE *edcur;			/* 0x36ba2 */
EXTERN BYTE *edbase;			/* 0x36ba6 */
EXTERN BYTE *edend;			/* 0x36bae */

BOOLEAN wrtsrc(fh)
WORD fh;
{
	BYTE buf[514];
	BYTE *p;
	BYTE *q;

	p = buf;
	q = edbase;
	while ((BYTE) -1) {
		if (*q == '\n') {
			if (q < edend && q[1] == 1) {
				*p++ = ' ';
				q += 2;
			} else {
				*p++ = '\r';
				*p++ = '\n';
			}
			q++;
		} else
			*p++ = *q++;
		if (p >= &buf[512] || q >= edend) {
			if (Fwrite(fh, buf, (WORD) (p - buf)) != (WORD) (p - buf))
				return 0;
			p = buf;
			if (q >= edend)
				return ((BYTE) -1);
		}
	}
}

BOOLEAN EdInsChr(c)
BYTE c;
{
	if ((WORD) (edend - edbase) >= edbufp->eb_size)
		return 0;
	edadjmk(1, c == '\n' ? 1 : 0);
	memmove_src2dest(edcur, edcur + 1L, (WORD) (edend - edcur));
	*edcur++ = c;
	edend++;
	if (c == '\n')
		edline++;
	eddirty(c == '\n');
	return ((BYTE) -1);
}

BOOLEAN EdInsStr(s)
BYTE *s;
{
	WORD len;
	WORD nl;

	len = strlen(s);
	if ((WORD) (edend - edbase) + len > edbufp->eb_size)
		return 0;
	nl = ednlcnt(s, len);
	edadjmk(len, nl);
	memmove_src2dest(edcur, edcur + len, (WORD) (edend - edcur));
	memmove_src2dest(s, edcur, len);
	edcur += len;
	edend += len;
	edline += nl;
	eddirty(nl);
	return ((BYTE) -1);
}

VOID edins(s)
BYTE *s;
{
	WORD lo;
	WORD hi;
	WORD mid;

	lo = 0;
	hi = edlines();
	while (lo < hi) {
		mid = (lo + hi) >> 1;
		edgoto(mid);
		if (strigt(edcur, s))
			hi = mid;
		else
			lo = mid + 1;
	}
	edgoto(lo);
	EdInsStr(s);
	EdInsChr('\n');
}

BOOLEAN delchr()
{
	BYTE nl;

	nl = *edcur == '\n';
	eddirty(nl);
	edadjmk(-1, nl ? -1 : 0);
	memmove_src2dest(edcur + 1L, edcur, (WORD) (edend - edcur) - 1);
	edend--;
	return nl;
}

BOOLEAN eddelc()
{
	BYTE r;

	if (edcur >= edend)
		return 0;
	if (*edcur == 1) {
		if (edcur > edbase && *(edcur - 1) == 1)
			edmove(-1);
		if (edcur > edbase && *(edcur - 1) == '\n')
			edmove(-1);
	}
	r = delchr();
	while (r && edcur < edend && *edcur == 1)
		delchr();
	return ((BYTE) -1);
}

VOID delrgn(n)
WORD n;
{
	WORD len;
	WORD nl;

	if (n == 1 && edcur == edbase) {
		edcur = edend = edbase;
		edline = 0;
		for (len = 0; len < 6; len++) {
			edbufp->eb_mk[len].mk_pos = 0;
			edbufp->eb_mk[len].mk_line = 0;
		}
		eddirty(1);
	} else if (n < 0 || n >= 6)
		Error("Invalid mark %d to delrgn", n);
	else {
		if (edmkpos(n) < 0)
			edmkswp(n);
		len = edbufp->eb_mk[n].mk_pos - (WORD) (edcur - edbase);
		nl = ednlcnt(edcur, len);
		memmove_src2dest(edbase + edbufp->eb_mk[n].mk_pos, edcur,
			(WORD) (edend - edbase) - edbufp->eb_mk[n].mk_pos);
		edadjmk(-len, -nl);
		edend -= len;
		eddirty(nl);
	}
}

BOOLEAN copyrgn(n, b)
WORD n;
WORD b;
{
	WORD len;
	WORD nl;
	WORD old;
	BYTE *src;
	BYTE swp;
	BYTE ok;

	if (n < 0 || n >= 6) {
		Error("Invalid mark %d to copyrgn", n);
		return 0;
	}
	swp = edmkpos(n) < 0;
	if (swp)
		edmkswp(n);
	src = edcur;
	len = edbufp->eb_mk[n].mk_pos - (WORD) (edcur - edbase);
	nl = ednlcnt(edcur, len);
	old = edbufp - edbufs;
	edsel(b);
	if ((WORD) (edend - edbase) + len > edbufp->eb_size)
		ok = 0;
	else {
		edadjmk(len, nl);
		memmove_src2dest(edcur, edcur + len, (WORD) (edend - edcur));
		memmove_src2dest(src, edcur, len);
		edcur += len;
		edend += len;
		edline += nl;
		ok = (BYTE) -1;
	}
	eddirty(nl);
	edsel(old);
	if (swp)
		edmkswp(n);
	return ok;
}

WORD edrow()
{
	return edline;
}

WORD edlines()
{
	return edbufp->eb_mk[1].mk_line;
}

WORD edempty()
{
	return edbufp->eb_mk[1].mk_pos;
}

BYTE edchar()
{
	return *edcur;
}

/*
 * EDINSDEL.C - the text editor's insert, delete and region copy, and the
 * source writer, at 0x100a8..0x10852 (1962 bytes).
 *
 * Twelve link a6 frames, no tail gap, and 54 bytes of .data at 0x32378 --
 * "Invalid mark %d to delrgn", "Invalid mark %d to copyrgn" -- between
 * editscr.c's "Invalid window %d" and edsel.c's "Goto invalid line %d/%d".
 *
 *   0x100a8  wrtsrc    252  write the buffer to a file, \n -> \r\n, 512 a go
 *   0x101a4  EdInsChr  186  insert one character at the point
 *   0x1025e  EdInsStr  216  insert a string at the point
 *   0x10336  edins     134  insert a line in sorted position (binary search)
 *   0x103bc  delchr    126  delete the character at the point
 *   0x1043a  eddelc    196  delete a character, soft-wrap markers and all
 *   0x104fe  delrgn    384  delete from the point to mark n
 *   0x1067e  copyrgn   394  copy the point..mark n region into buffer b
 *   0x10808  edrow      14  the point's line (DEAD: nothing reaches it)
 *   0x10816  edlines    22  the buffer's line count (mark 1's line)
 *   0x1082c  edempty    22  the buffer's length (mark 1's position)
 *   0x10842  edchar     16  the character at the point
 *
 * WRTSRC is passed as a function pointer (pea at 0x9a1e) and called from
 * wrtdsn.c; a '\n' followed by the \001 soft-wrap marker is written as a
 * space and the markers skipped.  EDINSCHR/EDINSSTR refuse (FALSE) when the
 * buffer is full, else shift the tail up with memmove_src2dest, adjust the
 * marks (edmkadj) and the line count, and flag the window dirty.  EDDELC
 * backs up over a \001\001 or \n\001 pair before deleting, then keeps
 * deleting while a newline was removed and a marker follows.  DELRGN(1)
 * with the point at the buffer's start empties it and zeroes all six marks;
 * otherwise it swaps point and mark if the mark lies behind (edmkpos <
 * 0 / edmkswp) and closes the gap.  COPYRGN selects buffer b, inserts the
 * region if it fits, and reselects the original buffer.
 *
 * NAMES.  delrgn and copyrgn are the binary's own ("Invalid mark %d to ...").
 * wrtsrc, EdInsChr, EdInsStr, edins, eddelc, edlines, edempty, edchar and
 * the externs are committed spellings (wrtdsn.c, edcursor.c, butenter.c,
 * catclik.c, edmarks.c, eddrwln.c, edwin.c, ...).  COINED: delchr 0x103bc,
 * eddelc's private helper (its only two calls are 0x104c0 and 0x104cc in
 * eddelc), and edrow 0x10808 (no jsr, pea or longword reaches it).
 *
 * BYTE-IDENTICAL: 1962 bytes of text, 0 masked and 0 strong mismatches, 54
 * bytes of .data identical.  The module and eleven of its functions match
 * at exactly one address, their own; edrow (14 bytes) also matches 0x2d0a4.
 *
 * FLAGS: c068 -s -c; as68 -j -k -q -r -m -g; optimize -r -x -a; c168 the
 * region's base plus -1 -7 -J -P -Q -V -@leaidx -@bopidx -@memarra -@idxreg
 * -@relltoi -@subsym -@scrcnst -@asgext -@asgcc and four new ones, -@memneg
 * -@subauto -@keepltoi -@rightsu.  Every one is load-bearing (drop-one);
 * without -@idxreg as68 rejects the ext.l c168 then puts on an address
 * register for `edbufp->eb_mk[n].mk_pos'.
 *
 * C168 needed these changes, all inert unless asked for (352 objects of the
 * tree byte-identical before and after; memneg, subauto and keepltoi stay
 * inert even forced on for every module):
 *   -@memneg   -@memarra's member-array test took `edcur[-1]' (a negative
 *              constant) and `&buf[512]' under -V (a frame address): the
 *              original computes both in a data register -- move.l _edcur,
 *              d0 / subq.l #1,d0 / movea.l d0,a0 at 0x10472, and lea buf,a0
 *              / move.l a0,d1 / add.l #512,d1 at 0x10132.
 *   -@subauto  -@subsym's lea/sub.l a0,d0 for a FRAME array's address:
 *              `(WORD) (p - buf)' at 0x10152 and 0x1016e.
 *   -@keepltoi -@relltoi's rule on a relational's left and a subtract's
 *              right: `(WORD) (edend - edbase) >= edbufp->eb_size' is cmp.w
 *              at 0x101ba, `mk_pos - (WORD) (edcur - edbase)' sub.w at
 *              0x105da and 0x106f8.
 *   -@rightsu  -@rightvh only for an element load under a computed
 *              subscript off a pointer value: `(WORD) (edend - edbase) -
 *              edbufp->eb_mk[n].mk_pos' at 0x105f6 and `edbase + ...mk_pos'
 *              at 0x10620 load the element into d1 first, without -@scridx's
 *              d3.
 *   -@asgext   (changed) no longer drops the operand widening when the byte
 *              assigned is a relational's value: `eddirty(nl = *edcur ==
 *              '\n')' keeps both ext.w's at 0x103c8/0x103d8.
 *
 * BOUNDARIES.  editscr.c (below) and edsel.c (above) each build byte-
 * identical under the union of their flags with this file's, and all three
 * under one union, once -@ccbconst joins -W (editscr.c needs -W, which alone
 * widens wrtsrc's `while ((BYTE) -1)' here).  No flag conflict either side,
 * so this is weak evidence only; the literal pool starting at 0x32378 is
 * what puts a file start at 0x100a8.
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
EXTERN VOID edmkadj();			/* 0x12340 */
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
	edmkadj(1, c == '\n' ? 1 : 0);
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
	edmkadj(len, nl);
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

	eddirty(nl = *edcur == '\n');
	edmkadj(-1, nl ? -1 : 0);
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
		if (edcur > edbase && edcur[-1] == 1)
			edmove(-1);
		if (edcur > edbase && edcur[-1] == '\n')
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
		edmkadj(-len, -nl);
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
	if (swp = edmkpos(n) < 0)
		edmkswp(n);
	src = edcur;
	len = edbufp->eb_mk[n].mk_pos - (WORD) (edcur - edbase);
	nl = ednlcnt(edcur, len);
	old = edbufp - edbufs;
	edsel(b);
	if ((WORD) (edend - edbase) + len > edbufp->eb_size)
		ok = 0;
	else {
		edmkadj(len, nl);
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

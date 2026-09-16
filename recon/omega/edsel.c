/*
 * EDSEL.C - the text editor's buffer selection, point motion
 * and line/column arithmetic, at 0x10852..0x10d1e (1228 bytes).
 *
 * Eight link a6 frames, no tail gap, and 24 bytes of .data at 0x323ae --
 * "Goto invalid line %d/%d" -- between copyrgn's "Invalid mark %d to
 * copyrgn" (0x32392, copyrgn is 0x1067e, below this range) and edmark's
 * "Invalid mark %d for MtoP" (0x323c6, edmark is 0x10fc6, above it).
 *
 *   0x10852  edcopy   418  copy the logical line out, n characters max
 *   0x109f4  edcol    110  the point's display column
 *   0x10a62  edtopln   22  the window's top line (mark 3)
 *   0x10a78  edselon   32  is a selection showing?
 *   0x10a98  edbufno   42  which edit buffer is current, -1 if none
 *   0x10ac2  edsel    218  make buffer n current
 *   0x10b9c  edgoto   194  move the point to the start of line n
 *   0x10c5e  edmove   192  move the point by n characters
 *
 * EDCOPY is the editor's "read this field out".  It copies from the point to
 * the next newline, at most n bytes, NUL-terminating; a line that was soft-
 * wrapped -- the re-wrap writes '\n' and two \001 bytes, so the byte after
 * the newline is 1 -- is followed across the break: ednextl() past the
 * newline, edmove(2) past the two markers, the newline becomes a space, it
 * calls itself on the rest, and edbol() steps back.  Afterwards every tab (9)
 * and every soft-wrap marker (1) in the copy is turned into a run of spaces
 * out to the next 4-column stop, memmove_src2dest() opening each one by
 * duplicating the space it just wrote.  It returns whether the whole line
 * fitted.  Its callers -- idinfo.c's edcopy(usrrec.ur_name, 8), imprint.c's
 * edcopy(line, 19), retscan.c's edcopy(pass, 8), tnkpane.c's edcopy(buf, 79)
 * -- all discard that flag.
 *
 * EDCOL walks from the start of the line to the point, expanding tabs to 4,
 * and is edwin.c's EdGetSPos column.  EDGOTO jumps to a line: out of range it
 * reports "Goto invalid line %d/%d", then picks the nearest of the three
 * saved points (mark 0 = start, mark 1 = end, the point itself) before
 * walking with ednextl()/edbol().  EDSEL points edbufp at edbufs[n], rebuilds
 * edbase/edcur/edline/edend from the buffer's marks 1 and 2, and re-finds the
 * window showing buffer n; the previous buffer's point is saved in its mark 2
 * first.  EDMOVE steps the point n characters either way, clamping at edbase
 * and edend, keeping edline right with edwin.c's ednlcnt(), and returning
 * FALSE if it had to clamp.
 *
 * NAMES.  edcopy, edsel, edgoto, edmove are committed spellings (idinfo.c,
 * imprint.c, retscan.c, tnkpane.c, filesel.c, fsdisk.c, fsstep.c, logdlg.c,
 * edbswap.c, fspane.c); edcol is edwin.c's.  struct edbuf/edmark/edwin, the
 * field names and edbufp/edbufs/edline/edcur/edbase/edwin/edend/edwins are
 * copied verbatim from committed edbswap.c, edwin.c and edcursor.c.
 * COINED: edtopln 0x10a62, edselon 0x10a78, edbufno 0x10a98.  All three
 * are live: edtopln is called from 0xee02, 0xfabc, EdDisplay, EdScroll and
 * EdShowPnt; edselon from 0x925c, 0x92d8, 0x9366, eddelsl and the 0x11b18
 * region; edbufno from 0x97e and 0x7a72, both as a truth value.
 *
 * edmove is BYTE here (moveb -1(a6),d0 and no ext.w under -1); committed
 * edmarks.c declares it BOOLEAN, which costs its callers nothing.
 *
 * BYTE-IDENTICAL: 1228 bytes of text, 0 masked and 0 strong mismatches, and
 * 24 bytes of data identical to the image.  The module and each of its
 * eight functions match at exactly one address in the text, their own.
 *
 * FLAGS: c068 -s -c; as68 -j -k -q -r -m -g; optimize -r -x -a; c168 the
 * region's base plus -1 -7 -@leaidx -@bopidx -P -@leftmd -@scridx -@memarra
 * -@ptrbase -@adrleft -@idxstore and three new ones, -@scrcnst -@globadd
 * -@subsym.  Every one is load-bearing (drop-one), as are -p -v -i -b -k -C
 * -B -E -F -H of the base; -y -z -h -q -G -S -O -R -I are inert here.
 *
 * C168 needed four changes, all inert unless asked for (344 corpus objects
 * byte-identical before and after):
 *   -@scrcnst  -P's word-to-long scratch row took a constant right operand:
 *              move #1,d3 / ext.l d3 / sub.l d3,d1 for `edend - 1'.  That
 *              shape occurs nowhere in OMEGA.PRG.
 *   -@globadd  *(p + i + k) off an extern pointer is added up in d0 and
 *              moved to a0, not indexed: `*(edcur + len + 1)' at 0x108cc.
 *   -@subsym   ct_bopsym's lea for a long subtract: `lea _edbufs,a0 /
 *              sub.l a0,d0' at 0x10aaa; sub.l #sym occurs nowhere.
 *   -@idxstore with -@ptrbase folds a pointer variable's element as a store
 *              destination, as -@ptrbase already did for ct_asgsrc and
 *              ct_clridx: `dst[len] = ' '' at 0x10904.
 *
 * BOUNDARY with edmarks.c at 0x10d1e: a two-way flag conflict.  -@scridx,
 * which this file needs (edsel's d3 at 0x10b10/0x10b40), breaks edmark() at
 * 0x10fd8; -@rightvh, which edmarks.c needs, breaks edsel's
 * `edbufp = &edbufs[n]' at 0x10ada.  So a file starts at 0x10d1e.  -P is
 * not a conflict: edmarks.c builds clean under -P once -@scrcnst is on.
 * Below, 0x100a8..0x10852 is unfinished in wip/edinsdel.c, so no conflict
 * test there is conclusive; its hunks 2 and 6 are the -@subsym and
 * -P/-@scrcnst shapes solved here.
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

struct edwin {
	WORD ew_0;		/* +0 the edit buffer shown */
	WORD ew_top;		/* +2 */
	WORD ew_left;		/* +4 */
	WORD ew_rows;		/* +6 */
	WORD ew_cols;		/* +8 */
	WORD ew_row;		/* +10 cursor row */
	WORD ew_col;		/* +12 cursor column */
	WORD ew_14;		/* +14 the line flagged by ew_18 */
	BYTE ew_sel;		/* +16 selection shown */
	BYTE ew_17;		/* +17 redraw the whole window */
	BYTE ew_18;		/* +18 redraw line ew_14 */
	BYTE ew_curon;		/* +19 cursor block drawn */
	BYTE ew_blink;		/* +20 cursor blinking */
};

BYTE edmove();				/* 0x10c5e -- defined below */

EXTERN BOOLEAN ednextl();		/* 0x10d1e */
EXTERN BOOLEAN edbol();			/* 0x10daa */
EXTERN VOID edlnbeg();			/* 0x10e28 -- back to the line's start */
EXTERN VOID edsetmk();			/* 0x10f62 -- save the point in marker n */
EXTERN VOID edmark();			/* 0x10fc6 -- restore the point from marker n */
EXTERN WORD ednlcnt();			/* 0x12430 -- newlines in (s, n) */
EXTERN VOID Error();			/* 0x15be4 */
EXTERN WORD min();			/* 0x30840 */
EXTERN VOID memmove_src2dest();		/* 0x30894 */
EXTERN WORD memchr();			/* 0x308fe */

EXTERN struct edbuf *edbufp;		/* 0x36b24 -- the current edit buffer */
EXTERN struct edbuf edbufs[];		/* 0x36b28 -- the edit buffers */
EXTERN WORD edline;			/* 0x36ba0 -- the point's line number */
EXTERN BYTE *edcur;			/* 0x36ba2 -- the point */
EXTERN BYTE *edbase;			/* 0x36ba6 -- start of the current text */
EXTERN struct edwin *edwin;		/* 0x36baa -- the current text window */
EXTERN BYTE *edend;			/* 0x36bae -- end of the current text */
EXTERN struct edwin edwins[];		/* 0x36bb4 -- the two text windows */

BYTE edcopy(dst, n)
BYTE *dst;
WORD n;
{
	WORD len;
	WORD cnt;
	WORD col;
	BYTE *p;
	BYTE ok;

	len = memchr(edcur, (WORD) (edend - edcur), 10);
	cnt = min(n, len);
	memmove_src2dest(edcur, dst, cnt);
	if (len <= n && edcur + len < edend - 1 && *(edcur + len + 1) == 1) {
		if (len < n) {
			ednextl();
			edmove(2);
			dst[len] = ' ';
			ok = edcopy(dst + len + 1, n - len - 1);
			edbol();
		} else
			ok = 0;
	} else {
		ok = len <= n;
		dst[cnt] = 0;
	}
	for (p = dst, col = 0; col < cnt; col++, p++)
		if (*p == 9 || *p == 1) {
			*p = ' ';
			for (col++; col % 4 != 0; col++, p++)
				memmove_src2dest(p, p + 1, n - col - 1);
			col--;
		}
	return ok;
}

WORD edcol()
{
	WORD col;
	BYTE *p;

	p = edcur;
	edlnbeg();
	for (col = 0; edcur < p; col++, edcur++)
		if (*edcur == 9 || *edcur == 1)
			col += 4 - col % 4 - 1;
	return col;
}

WORD edtopln()
{
	return edbufp->eb_mk[3].mk_line;
}

WORD edselon()
{
	return edwin && edwin->ew_sel;
}

WORD edbufno()
{
	return edbufp ? (WORD) (edbufp - edbufs) : -1;
}

VOID edsel(n)
WORD n;
{
	WORD i;

	if (edbufp)
		edsetmk(2);
	edbufp = &edbufs[n];
	edbase = edbufp->eb_text;
	edcur = edbase + edbufp->eb_mk[2].mk_pos;
	edline = edbufp->eb_mk[2].mk_line;
	edend = edbase + edbufp->eb_mk[1].mk_pos;
	for (i = 0, edwin = 0L; i < 2; i++)
		if (edwins[i].ew_0 == n)
			edwin = &edwins[i];
}

VOID edgoto(line)
WORD line;
{
	if (line < 0 || line > edbufp->eb_mk[1].mk_line)
		Error("Goto invalid line %d/%d", line,
			edbufp->eb_mk[1].mk_line);
	if (line < (edline >> 1))
		edmark(0);
	else if (line > ((edbufp->eb_mk[1].mk_line + edline) >> 1))
		edmark(1);
	edlnbeg();
	while (edline < line)
		if (!ednextl()) {
			edlnbeg();
			break;
		}
	while (edline > line && edbol())
		;
}

BYTE edmove(n)
WORD n;
{
	BYTE ok;

	ok = (BYTE) -1;
	if (n > 0) {
		if (edcur + n > edend) {
			n = edend - edcur;
			ok = 0;
		}
		edline += ednlcnt(edcur, n);
		edcur += n;
	} else if (n < 0) {
		if (edcur + n < edbase) {
			n = edbase - edcur;
			ok = 0;
		}
		edcur += n;
		edline -= ednlcnt(edcur, -n);
	}
	return ok;
}

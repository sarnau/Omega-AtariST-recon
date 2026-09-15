/*
 * EDMARKS.C - the text editor's line movement, string search and marker registers, at
 * 0x10d1e..0x110d2 (948 bytes).  Ten link a6 frames, no tail gap, and 78
 * bytes of .data at 0x323c6 -- the three "Invalid mark %d for ..." strings,
 * directly after edgoto's "Goto invalid line %d/%d" and directly before
 * EdDisplay's "No window in EdDisplay" at 0x32414.
 *
 *   0x10d1e  ednextl    84  step the point past the next newline
 *   0x10d72  ednextp    56  step to the next line that is not a wrap continuation
 *   0x10daa  edbol     126  step back to the start of the previous line
 *   0x10e28  edlnbeg    52  back up to the start of the current line
 *   0x10e5c  edsrch    106  search forward for the string s
 *   0x10ec6  edsrchc   156  search forward for one character, either case
 *   0x10f62  edsetmk   100  point -> marker n
 *   0x10fc6  edmark    102  marker n -> point
 *   0x1102c  edmkpos    78  the distance from the point to marker n
 *   0x1107a  edmkswp    88  exchange the point and marker n
 *
 * THE MARKERS are the six (position, line) pairs at edbufp->eb_mk, the same
 * record committed edwin.c and edbswap.c describe: mark 1 is the text's
 * length, 2 the saved point, 3 the window's top line.  edsetmk() takes 2..5
 * -- mark 1 is the length and nothing may overwrite it -- while edmark() and
 * edmkpos() take 0..5.  edmkpos(1) is therefore "characters left after the
 * point", which is how ednextp() and the program lister at 0x95c6 test for
 * the end of the text.
 *
 * CHARACTER 1 IS THE WRAP CONTINUATION MARKER.  The paragraph re-wrap at
 * 0x11848 breaks a line by inserting '\n' and then two \001 bytes, each four
 * columns wide (edbswap.c's wordwid counts them like a tab), and walks back
 * over them with edbol().  ednextl() moves one *physical* line; ednextp()
 * keeps going while the new line starts with \001, so it moves one *logical*
 * line.
 *
 * EDBOL uses strrchr_offset(), which answers with a NEGATIVE offset or with
 * -n when the character does not occur, so `n <= edbase - edcur' is "no
 * newline before the point": the point goes to the start of the text and the
 * answer is FALSE.  Otherwise it steps back over the newline and edlnbeg()
 * finds the real start of the line it landed in.
 *
 * EDSRCH is the Search command's engine ("Search For:" at 0x322e4, reached
 * through the wrapper at 0xeeaa).  edsrchc() jumps the point to the next
 * upper- or lower-case occurrence of the first character, counting the
 * newlines it passes with ednlcnt() so edline stays right, and restores mark
 * 1 -- the end of the text -- when there is none left.  edsrch() then asks
 * prefixmatch() whether the whole string stands there, and steps one
 * character on if not.
 *
 * NAMES.  ednextl, edbol, edlnbeg, edsetmk, edmark and edmkpos are the
 * spellings committed edwin.c, fspane.c and imprint.c use for these
 * addresses, and struct edmark/edbuf, edbufp, edline, edcur, edbase and edend
 * are committed edwin.c's and edbswap.c's.  strfindchar, strrchr_offset and
 * prefixmatch are the defining modules' spellings (strfind.c, mem.c,
 * parse.c); Alcyon keeps eight characters including the underscore, so they
 * link as _strfind, _strrchr and _prefixm.  COINED: ednextp 0x10d72, edsrch
 * 0x10e5c, edsrchc 0x10ec6, edmkswp 0x1107a.
 *
 * THE THREE ERROR STRINGS ARE CROSSED IN THE ORIGINAL.  edsetmk, which
 * copies the point into the mark, reports "Invalid mark %d for MtoP", and
 * edmark, which copies the mark into the point, reports "... for PtoM".
 * The bytes leave no doubt which does which (edwin.c's edscrln saves the
 * point with edsetmk(2) and restores it with edmark(2)), so the committed
 * names are right and the original's two messages are swapped.  Kept.
 *
 * BYTE-IDENTICAL: 948 bytes of text, 0 masked and 0 strong mismatches, and 78
 * bytes of data identical to the image.  Each function alone, and the module,
 * matches exactly once in the text.
 *
 * FLAGS: the base plus -1, -@relltoi, -@memarra, -@idxstore, -@idxreg and the
 * new -@rightvh, with c068 -c.  -1 keeps edbol's char return its own width;
 * -@relltoi keeps the `w >= (WORD)(p - q)' word compares in edbol and
 * edsrchc; -@memarra with -@idxstore and -@idxreg give the marker record its
 * `lea 6(a0),a0' base and the folded 0(a0,d1.w)/2(a0,d1.w) element.
 * -@rightvh is the binop half of -@right with no condition on the left
 * operand: edmark's `edbase + mk_pos' and edmkpos's `(WORD)(edbase - edcur) +
 * mk_pos' both evaluate the marker first, and -@right cannot reach the second
 * (its left operand is not addressable) while it does reach -- and wrongly
 * reorders -- the relationals in edbol and edsrchc.
 */
#include "portab.h"

struct edmark {
	WORD mk_pos;
	WORD mk_line;
};

struct edbuf {
	BYTE eb_0[6];
	struct edmark eb_mk[6];		/* +6 */
};

EXTERN WORD edchar();			/* 0x10842 */
EXTERN BOOLEAN edmove();		/* 0x10c5e */
EXTERN VOID edlnbeg();			/* 0x10e28 */
EXTERN WORD ednlcnt();			/* 0x12430 */
EXTERN VOID Error();			/* 0x15be4 */
EXTERN WORD strfindchar();		/* 0x2e45e */
EXTERN WORD tolower();			/* 0x2f46e */
EXTERN WORD toupper();			/* 0x2f494 */
EXTERN WORD strlen();			/* 0x2fd64 */
EXTERN WORD prefixmatch();		/* 0x2feae */
EXTERN WORD memchr();			/* 0x308fe */
EXTERN WORD strrchr_offset();		/* 0x30956 */

EXTERN struct edbuf *edbufp;		/* 0x36b24 */
EXTERN WORD edline;			/* 0x36ba0 */
EXTERN BYTE *edcur;			/* 0x36ba2 */
EXTERN BYTE *edbase;			/* 0x36ba6 */
EXTERN BYTE *edend;			/* 0x36bae */

BOOLEAN ednextl()
{
	edcur += memchr(edcur, (WORD) (edend - edcur), 10);
	if (edcur < edend) {
		edcur++;
		edline++;
		return ((BYTE) -1);
	}
	return (0);
}

BOOLEAN ednextp()
{
	do {
		if (!ednextl())
			return (0);
	} while (edmkpos(1) > 0 && (BYTE) edchar() == 1);
	return ((BYTE) -1);
}

BYTE edbol()
{
	WORD n;
	BYTE r;

	n = strrchr_offset(edcur - 1, (WORD) (edcur - edbase), 10);
	if (n <= (WORD) (edbase - edcur)) {
		edcur = edbase;
		edline = 0;
		r = 0;
	} else {
		edcur += n - 1;
		edline--;
		r = (BYTE) -1;
	}
	edlnbeg();
	return (r);
}

VOID edlnbeg()
{
	edcur += strrchr_offset(edcur - 1, (WORD) (edcur - edbase), 10);
}

BOOLEAN edsrch(s)
BYTE *s;
{
	BYTE c;

	c = *s;
	while (edsrchc(c)) {
		if (strlen(s) <= (WORD) (edend - edcur) && prefixmatch(s, edcur))
			return ((BYTE) -1);
		edmove(1);
	}
	return (0);
}

BOOLEAN edsrchc(c)
BYTE c;
{
	WORD n;

	n = strfindchar(edcur, (WORD) (edend - edcur), toupper(c), tolower(c));
	if (n < (WORD) (edend - edcur)) {
		edline += ednlcnt(edcur, n);
		edcur += n;
		return ((BYTE) -1);
	}
	edmark(1);
	return (0);
}

VOID edsetmk(n)
WORD n;
{
	if (n > 1 && n < 6) {
		edbufp->eb_mk[n].mk_pos = edcur - edbase;
		edbufp->eb_mk[n].mk_line = edline;
	} else
		Error("Invalid mark %d for MtoP", n);
}

VOID edmark(n)
WORD n;
{
	if (n >= 0 && n < 6) {
		edcur = edbase + edbufp->eb_mk[n].mk_pos;
		edline = edbufp->eb_mk[n].mk_line;
	} else
		Error("Invalid mark %d for PtoM", n);
}

WORD edmkpos(n)
WORD n;
{
	if (n >= 0 && n < 6)
		return ((WORD) (edbase - edcur) + edbufp->eb_mk[n].mk_pos);
	else
		Error("Invalid mark %d for MChk", n);
}

VOID edmkswp(n)
WORD n;
{
	WORD pos;
	WORD line;

	pos = edcur - edbase;
	line = edline;
	edmark(n);
	edbufp->eb_mk[n].mk_pos = pos;
	edbufp->eb_mk[n].mk_line = line;
}

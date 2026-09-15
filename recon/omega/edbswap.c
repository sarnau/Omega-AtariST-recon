/*
 * EDBSWAP.C - the text editor's word measure, buffer swap and pane swap,
 * at 0x12a46..0x12d0e.
 *
 * Three link a6 frames and no tail gap, 712 bytes, and 36 bytes of .data at
 * 0x324da -- "EdBuffSwap: Len longer than buffer" -- directly after
 * edcursor.c's filename filter set at 0x324c8.
 *
 *   0x12a46  wordwid     122  columns the word at p takes, tabs to 4
 *   0x12ac0  EdBuffSwap  442  swap (or copy) one text record into another
 *   0x12c7a  paneswp     148  swap the two ID-disk edit panes
 *
 * WORDWID counts up to the next space, newline or the end of the text.  Its
 * tab test reads *edcur, the point, and not *p: a bug in the original, kept.
 * Its one caller is the paragraph re-wrap at 0x11848 (jsr at 0x118b8), which
 * asks whether the word after a line break still fits in 34 columns.
 *
 * EDBUFFSWAP(swap, a, b) works on the 30-byte edit buffers edbufs[] --
 * text pointer, capacity, and edwin.c's six (position, line) marks from +6;
 * mark 1 is the text's length, mark 2 the point that edsetmk()/edmark() save
 * and restore.  The longer of the two texts must fit both buffers, or it
 * reports the error and beeps.  cpyswap() moves the text and then the 24
 * bytes of marks; afterwards edend is rebuilt from the current buffer.  Any
 * window showing b, or a when swapping, is flagged for a full redraw.
 *
 * PANESWP flips edpane between 2 and 3, gives the new pane dialog item 4
 * or 5 accordingly and selects its text window.
 *
 * NAMES.  EdBuffSwap is the binary's own string.  paneswp is committed
 * idinfo.c's spelling; edbufp, struct edbuf/edmark and mk_pos are committed
 * edwin.c's, struct edwin edcursor.c's and edwin.c's (ew_17, the full-redraw
 * flag).  COINED: wordwid, eb_text, eb_size (edwin.c has eb_0[6] there),
 * edbufs 0x36b28, edcur 0x36ba2, edbase 0x36ba6, edend 0x36bae, edwins
 * 0x36bb4.
 *
 * BYTE-IDENTICAL: 712 bytes of text, 0 masked and 0 strong mismatches, and
 * 36 bytes of data identical to the image.  Each function alone, and the
 * module, matches once in the text.
 *
 * FLAGS: the base plus -Q -W -@memarra -@idxreg -@idxstore -@right -@scridx
 * -@leftmd.  c168 needed four changes: under -@memarra a field of a member
 * array's element, `edbufs[a].eb_mk[1].mk_pos', loaded as a value or used
 * as an operand clobbered its index (move #6,d0 over the subscript); it now
 * leas the member array and compares in place; `&t[i].m' off an extern
 * array now pushes as pea 6(a0,d0.w); and the new -@leftmd keeps wordwid's
 * `4 - n % 4' evaluating its constant first under -q/-@right.
 *
 * BOUNDARY.  edcursor.c below cannot share a command line with EdBuffSwap or
 * paneswp: its -J breaks EdBuffSwap, and paneswp's -W breaks edcursor.  So
 * a file starts at 0x12a46 or at 0x12ac0.  wordwid concatenates cleanly
 * either way and has no literal to place it; it stays here, with the other
 * text-buffer code, until something decides it.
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

EXTERN VOID DLItem();			/* 0xd890 */
EXTERN VOID edsel();			/* 0x10ac2 */
EXTERN VOID edsetmk();			/* 0x10f62 -- save the point in marker n */
EXTERN VOID edmark();			/* 0x10fc6 -- restore the point from marker n */
EXTERN VOID edblink();			/* 0x11670 */
EXTERN VOID Error();			/* 0x15be4 */
EXTERN VOID cpyswap();			/* 0x2cee4 */
EXTERN VOID beep();			/* 0x2cfac */

EXTERN struct edbuf *edbufp;		/* 0x36b24 -- the current edit buffer */
EXTERN struct edbuf edbufs[];		/* 0x36b28 -- the edit buffers */
EXTERN BYTE *edcur;			/* 0x36ba2 -- the point */
EXTERN BYTE *edbase;			/* 0x36ba6 -- start of the current text */
EXTERN BYTE *edend;			/* 0x36bae -- end of the current text */
EXTERN struct edwin edwins[];		/* 0x36bb4 -- the two text windows */
EXTERN WORD edpane;			/* 0x36bea -- the text window in use, 2 or 3 */

WORD
wordwid(p)
BYTE *p;
{
	WORD n;

	for (n = 0; p < edend && *p != ' ' && *p != '\n'; p++) {
		if (*edcur == 9 || *edcur == 1)
			n += 4 - n % 4 - 1;
		n++;
	}
	return n;
}

VOID
EdBuffSwap(swap, a, b)
BYTE swap;
WORD a, b;
{
	WORD len;

	edsetmk(2);
	for (len = 0; len < 2; len++)
		if (edwins[len].ew_0 == a && swap || edwins[len].ew_0 == b)
			edwins[len].ew_17 = (BYTE) -1;
	if (edbufs[a].eb_mk[1].mk_pos < edbufs[b].eb_mk[1].mk_pos)
		len = edbufs[b].eb_mk[1].mk_pos;
	else
		len = edbufs[a].eb_mk[1].mk_pos;
	if (len > edbufs[a].eb_size || len > edbufs[b].eb_size) {
		Error("EdBuffSwap: Len longer than buffer");
		beep();
		return;
	}
	cpyswap(edbufs[a].eb_text, edbufs[b].eb_text, len, swap);
	cpyswap(edbufs[a].eb_mk, edbufs[b].eb_mk, 24, swap);
	edend = edbase + edbufp->eb_mk[1].mk_pos;
	edmark(2);
}

VOID
paneswp()
{
	edblink(0);
	edpane = 5 - edpane;
	DLItem(edpane == 2 ? 4 : 5, 40, 8046, 8012);
	DLItem(edpane == 2 ? 5 : 4, 40, 8046, 8064);
	edsel(edpane);
	edblink((BYTE) -1);
}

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
#include "coords.h"
#include "cpyswap.h"
#include "dialog.h"
#include "dlgpoll.h"
#include "dlgtone.h"
#include "dupmode.h"
#include "edbswap.h"
#include "editor.h"
#include "edmarks.h"
#include "edsel.h"
#include "edshow.h"
#include "logdlg.h"
#include "prntat.h"

WORD
wordwid(p)
BYTE *p;
{
	WORD n;

	for (n = 0; p < edend && *p != ' ' && *p != '\n'; p++) {
		if (*edcur == 9 || *edcur == ED_WRAP)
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

	edsetmk(MK_POINT);
	for (len = 0; len < 2; len++)
		if (edwins[len].ew_0 == a && swap || edwins[len].ew_0 == b)
			edwins[len].ew_17 = (BYTE) -1;
	if (edbufs[a].eb_mk[MK_END].mk_pos < edbufs[b].eb_mk[MK_END].mk_pos)
		len = edbufs[b].eb_mk[MK_END].mk_pos;
	else
		len = edbufs[a].eb_mk[MK_END].mk_pos;
	if (len > edbufs[a].eb_size || len > edbufs[b].eb_size) {
		Error("EdBuffSwap: Len longer than buffer");
		beep();
		return;
	}
	cpyswap(edbufs[a].eb_text, edbufs[b].eb_text, len, swap);
	cpyswap(edbufs[a].eb_mk, edbufs[b].eb_mk, sizeof(edbufs[a].eb_mk),
	    swap);
	edend = edbase + edbufp->eb_mk[MK_END].mk_pos;
	edmark(MK_POINT);
}

VOID
paneswp()
{
	edblink(0);
	edpane = EB_ALTFIELD + EB_FIELD - edpane;
	DLItem(edpane == EB_ALTFIELD ? LG_EDIT : LG_PASS, DA_POS,
	    AT(46), AT(12));
	DLItem(edpane == EB_ALTFIELD ? LG_PASS : LG_EDIT, DA_POS,
	    AT(46), AT(64));
	edsel(edpane);
	edblink((BYTE) -1);
}

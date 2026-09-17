/*
 * DLGPOLL.C - the dialog loop's poll and the item-list accessors, at
 * 0x0d5aa..0x0d9f6 (1100 bytes), with the literal "DLItem index %d/%d invalid" at 0x320ca.
 *
 *   0x0d5aa  dlgpoll  522  one pass: draw, hit-test the mouse (message 2),
 *                          on a click highlight/press (3/4); set the pointer
 *                          (the item's di_cursor, else PTR_ITEM, or PTR_IDLE
 *                          off every item); then offer a key (message 5)
 *   0x0d7b4  dlghit   182  hit-test only, set the pointer tile; no callers
 *   0x0d86a  dlgend    38  message 6 to every item, then dlglive = 0
 *   0x0d890  DLItem   118  message to one item, range-checked
 *   0x0d906  dlgeach   88  message to items first..last
 *   0x0d95e  DLGet    152  tags 16..22 read di_flag bit tag-16, 36 di_w
 *
 * dlghit 0x0d7b4 is DEAD: no absolute long, bsr, pc-relative jsr, pea or lea
 * in the image reaches it.
 *
 * NAMES.  dlgend, DLItem, dlgeach and DLGet are the committed callers'.
 * COINED: dlgpoll, dlghit.  ndlg, dlglive, dlgbase and the dlgitem fields
 * are dlglist.c's and dlgradio.c's.
 *
 * BOUNDARY with dupmode.c at 0x0d9f6: no flag conflict, and the two
 * concatenate byte-identically -- but the image has this file's string at
 * 0x320ca before dupmode's dupexts table, while one file would put the table
 * first.  So a file most likely ends here.
 *
 * -@GLOBSCL is new: dlgbase[i].di_proc is added up in a data register and
 * moved to a0 (move.l _dlgbase,d0 / ... / asl.w #5,d1 / ext.l d1 / add.l
 * d1,d0 / movea.l d0,a0); c168 indexed with the pointer as a long index
 * register, d(An,A1.l), a form found nowhere in the image.  Only a scale
 * canon made for pointer arithmetic qualifies -- butpick.c's and butenter.c's
 * written-out `butdata + i * 4' is indexed in the original.  Forced on for
 * every committed module, it changes none.
 *
 * FLAGS: c068 -s; c168 base + -W -4 -@globscl -@andneg;
 * as68 -j -k -q -r -m -g -c; optimize -r -x -a.  -@globscl is new.
 */
#include "portab.h"
#include "commons.h"
#include "cprot.h"
#include "dialog.h"
#include "dlgbtn.h"
#include "dlglist.h"
#include "dlgpoll.h"
#include "mouse.h"
#include "msinput.h"
#include "prntat.h"
#include "scrdiss.h"
#include "tmouse.h"

WORD dlgpoll()
{
	struct dlgitem *p;
	WORD	i;
	WORD	y;
	WORD	x;
	WORD	k;

	setshow((BYTE) -1);
	dlgdraw(0);
	k = getmous(7, &y, &x);
	for (i = 0, p = dlgbase;
	     i < ndlg && !(*p->di_proc)(p, DM_HIT, y, x); i++, p++)
		;
	if (k) {
		if (i < ndlg) {
			if ((*p->di_proc)(p, DM_PRESS, y, x)) {
				(*p->di_proc)(p, DM_RUN, y, x);
				if (p->di_flag & (DF_EXIT | DF_CLOSE)) {
					if (p->di_flag & DF_CLOSE)
						dlgend();
					return (i);
				}
				p->di_flag &= ~DF_DRAWN;
			}
		} else
			Bell();
	}
	if (i < ndlg) {
		if (p->di_cursor)
			k = p->di_cursor;
		else
			k = PTR_ITEM;
	} else
		k = PTR_IDLE;
	if (k >= 0)
		Tmouse(TG_ALWAYS, k);
	else
		moudef(0L);
	if (kbstat()) {
		k = kbget();
		for (i = 0, p = dlgbase;
		     i < ndlg && !(*p->di_proc)(p, DM_KEY, k); i++, p++)
			;
		if (i < ndlg) {
			(*p->di_proc)(p, DM_RUN, -1);
			if (p->di_flag & (DF_EXIT | DF_CLOSE)) {
				if (p->di_flag & DF_CLOSE)
					dlgend();
				return (i);
			}
		} else
			Bell();
	}
	return (-1);
}

WORD dlghit()
{
	struct dlgitem *p;
	WORD	y;
	WORD	x;
	WORD	i;
	WORD	k;

	mspos(&y, &x);
	for (i = 0, p = dlgbase;
	     i < ndlg && !(*p->di_proc)(p, DM_HIT, y, x); i++, p++)
		;
	if (i < ndlg) {
		if (p->di_cursor)
			k = p->di_cursor;
		else
			k = PTR_ITEM;
	} else {
		k = PTR_IDLE;
		i = -1;
	}
	if (k >= 0)
		Tmouse(TG_ALWAYS, k);
	else
		moudef(0L);
	return (i);
}

VOID dlgend()
{
	dlgeach(0, ndlg - 1, DM_END);
	dlglive = 0;
}

VOID DLItem(idx, a, b, c)
WORD idx;
WORD a;
WORD b;
WORD c;
{
	if (!dlglive) {
		return;
	}
	if (idx < 0 || idx >= ndlg) {
		Error("DLItem index %d/%d invalid", idx, ndlg);
		return;
	}
	(*(dlgbase + idx)->di_proc)(dlgbase + idx, a, b, c);
}

VOID dlgeach(first, last, a, b, c)
WORD first;
WORD last;
WORD a;
WORD b;
WORD c;
{
	if (dlglive)
		for (; first <= last; first++)
			(*(dlgbase + first)->di_proc)(dlgbase + first, a, b, c);
}

BOOLEAN DLGet(idx, tag)
WORD idx;
WORD tag;
{
	switch (tag) {
	case DS_DISABLED:
	case DS_HIDDEN:
	case DS_ON:
	case DS_HILITE:
	case DS_EXIT:
	case DS_CLOSE:
	case DS_ALT:
		return (((dlgbase + idx)->di_flag & (1 << (tag - DS_BASE)))
		    ? (BYTE) -1 : 0);
	case DA_W:
		return ((dlgbase + idx)->di_w);
	}
	return (0);
}

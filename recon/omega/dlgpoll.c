/*
 * DLGPOLL.C - the dialog loop's poll and the item-list accessors, at
 * 0x0d5aa..0x0d9f6 (1100 bytes), with the literal "DLItem index %d/%d invalid" at 0x320ca.
 *
 *   0x0d5aa  dlgpoll  522  one pass: draw, hit-test the mouse (message 2),
 *                          on a click highlight/press (3/4); set the pointer
 *                          tile from di_20; then offer a key (message 5)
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

EXTERN VOID dlgdraw();			/* 0xd4b4 */
EXTERN VOID Error();			/* 0x15be4 */
EXTERN VOID Tmouse();			/* 0x17970 */
EXTERN WORD getmous();			/* 0x1c96c */
EXTERN VOID mspos();			/* 0x1c9a6 */
EXTERN WORD kbstat();			/* 0x1c9cc */
EXTERN WORD kbget();			/* 0x1c9da */
EXTERN VOID setshow();			/* 0x29eca */
EXTERN VOID moudef();			/* 0x2bb80 */
EXTERN VOID Bell();			/* 0x2c1b2 */

struct dlgitem {
	WORD	(*di_proc)();		/* +0 the item's type procedure */
	WORD	(*di_call)();		/* +4 */
	WORD	*di_var;		/* +8 */
	BYTE	*di_text;		/* +12 */
	WORD	di_y;			/* +16 */
	WORD	di_x;			/* +18 */
	WORD	di_20;			/* +20 the pointer tile over the item */
	WORD	di_h;			/* +22 */
	WORD	di_w;			/* +24 */
	WORD	di_img;			/* +26 */
	BYTE	di_flag;		/* +28 */
	BYTE	di_pad[3];
};

EXTERN WORD ndlg;			/* 0x36a82 */
EXTERN BYTE dlglive;			/* 0x36a84 */
EXTERN struct dlgitem *dlgbase;		/* 0x390d6 */

VOID dlgend();
VOID dlgeach();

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
	for (i = 0, p = dlgbase; i < ndlg && !(*p->di_proc)(p, 2, y, x); i++, p++)
		;
	if (k) {
		if (i < ndlg) {
			if ((*p->di_proc)(p, 3, y, x)) {
				(*p->di_proc)(p, 4, y, x);
				if (p->di_flag & 0x30) {
					if (p->di_flag & 0x20)
						dlgend();
					return (i);
				}
				p->di_flag &= ~0x80;
			}
		} else
			Bell();
	}
	if (i < ndlg) {
		if (p->di_20)
			k = p->di_20;
		else
			k = 1;
	} else
		k = 2;
	if (k >= 0)
		Tmouse(0, k);
	else
		moudef(0L);
	if (kbstat()) {
		k = kbget();
		for (i = 0, p = dlgbase; i < ndlg && !(*p->di_proc)(p, 5, k); i++, p++)
			;
		if (i < ndlg) {
			(*p->di_proc)(p, 4, -1);
			if (p->di_flag & 0x30) {
				if (p->di_flag & 0x20)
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
	for (i = 0, p = dlgbase; i < ndlg && !(*p->di_proc)(p, 2, y, x); i++, p++)
		;
	if (i < ndlg) {
		if (p->di_20)
			k = p->di_20;
		else
			k = 1;
	} else {
		k = 2;
		i = -1;
	}
	if (k >= 0)
		Tmouse(0, k);
	else
		moudef(0L);
	return (i);
}

VOID dlgend()
{
	dlgeach(0, ndlg - 1, 6);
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
	case 16:
	case 17:
	case 18:
	case 19:
	case 20:
	case 21:
	case 22:
		return (((dlgbase + idx)->di_flag & (1 << (tag - 16))) ? (BYTE) -1 : 0);
	case 36:
		return ((dlgbase + idx)->di_w);
	}
	return (0);
}

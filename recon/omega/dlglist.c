/*
 * DLGLIST.C - the dialog item list: two item-type procedures, set-up and teardown, and the
 * builder, drawer and loop every screen calls, at 0x0d046..0x0d5aa (1380
 * bytes), and 110 bytes of .data at 0x3205c: "To many dialog items", then
 * dlgadd's -T jump table (44 words, 0x32072).
 *
 *   0x0d046  txtitem  172  type 6: a text label, prntat(y, x, colour, text, h)
 *   0x0d0f2  kbditem  118  type 7: hands key message 5 to its callback
 *   0x0d168  dlginit   30  at start-up (0x2c588)
 *   0x0d186  dlgterm    8  empty, at shutdown (0x2c802)
 *   0x0d18e  dlgstart  52  dlgnew, mark the list live and drawn, reset items
 *   0x0d1c2  dlgnew    40
 *   0x0d1ea  dlgadd   714
 *   0x0d4b4  dlgdraw  124
 *   0x0d530  dlgrun   122
 *
 * dlgadd's tags: 1..8 open a new item of type dlgtype[tag - 1] (8 takes the
 * procedure itself), 16..22 set di_flag bit tag - 16, 24..27 and 30 clear
 * bit tag - 16 -- which is bit 8 and up, so they clear nothing; DLItem's own
 * clear at 0xc30c subtracts 24 -- and 32..42 store one field each.
 *
 * The switch in dlgadd is a dense -T jump table, so the frameless fragments
 * fnscan reports at 0x0d228..0x0d4b4 are its case bodies.  `default: ;' after
 * `case 0: return;' puts the table's default at the switch's own bra.
 *
 * NAMES.  dlgnew, dlgadd, dlgdraw and dlgrun are the committed callers'.
 * COINED: txtitem, kbditem, dlginit, dlgterm (the grpinit/grpterm pattern at
 * the same start-up and shutdown sites), dlgstart, dlgitems
 * 0x36782 (24 items of 32 bytes, ending exactly at 0x36a82), ndlg, dlglive,
 * dlgdrwn.  dlgtype, dlgbase, btntime and the dlgitem fields are dlgbtn.c's
 * and dlgradio.c's; dlgpoll 0xd5aa is its defining module's name.
 *
 * -@EQOPNR is new: every `c |= 1 << (w - k)' and `c &= ~(1 << (w - k))' on a
 * char member in the image -- eight sites -- has the count in d0 under the
 * value in d1; -U's char op= row put it in d2.  It extends -@rightnr's
 * free-CR rule to that row.
 *
 * FLAGS: c068 -s -j -T -L; as68 -j -k -q -r -m -g -x -D; c168 the base plus
 * -Q -@bconst -7 -@ccbconst -U -M and the new -@eqopnr.
 */
#include "portab.h"
#include "commons.h"
#include "dialog.h"
#include "dlgbtn.h"
#include "dlglist.h"
#include "dlgpoll.h"
#include "dlgproc.h"
#include "prntat.h"
#include "string.h"
#include "txtprnt.h"

WORD txtitem(item, msg, y, x)
struct dlgitem *item;
WORD msg;
WORD y;
WORD x;
{
	switch (msg) {
	case DM_DRAW:
		item->di_flag |= DF_DRAWN;
		if (item->di_flag & DF_HIDDEN)
			return (0);
		prntat(item->di_y, item->di_x,
		    item->di_color ? item->di_color : TX_INVERSE,
		       item->di_text, item->di_h);
		break;
	default:
		return (dlgproc(item, msg, y, x));
	}
	return (0);
}

WORD kbditem(item, msg, y, x)
struct dlgitem *item;
WORD msg;
WORD y;
WORD x;
{
	if (msg == DM_KEY && item->di_call
	    && !(item->di_flag & (DF_DISABLED | DF_HIDDEN))) {
		return ((*item->di_call)((WORD) (item - dlgbase), y));
	} else if (msg == DM_RUN)
		return (0);
	return (dlgproc(item, msg, y, x));
}

VOID dlginit()
{
	dlglive = dlgdrwn = 0;
	btntime = 0L;
}

VOID dlgterm()
{
}

VOID dlgstart()
{
	dlgnew();
	dlglive = dlgdrwn = (BYTE) -1;
	dlgeach(0, ndlg - 1, DM_INIT);
}

VOID dlgnew()
{
	dlgbase = dlgitems;
	ndlg = 0;
	dlglive = (BYTE) -1;
	dlgdrwn = 0;
}

VOID dlgadd(tag)
WORD tag;
{
	struct dlgitem *item;
	WORD *ap;

	ap = &tag;
	item = dlgbase + ndlg - 1;
	while ((BYTE) -1) {
		switch (tag = *ap++) {
		case DI_BUTTON:
		case DI_RADIOGRP:
		case DI_RADIO:
		case DI_CHECK:
		case DI_AREA:
		case DI_TEXT:
		case DI_KEY:
		case DI_PROC:
			if (ndlg >= NDLGITEM) {
				Error("To many dialog items");
				return;
			}
			ndlg++;
			item++;
			memset(item, sizeof(struct dlgitem), 0);
			if (tag == DI_PROC)
				item->di_proc = *((LONG *) ap)++;
			else {
				item->di_proc = dlgtype[tag - 1];
				if (tag == DI_RADIOGRP)
					item->di_h = *ap++;
				else if (tag == DI_KEY)
					item->di_call = *((LONG *) ap)++;
				else {
					item->di_y = *ap++;
					item->di_x = *ap++;
					if (tag == DI_AREA) {
						item->di_h = *ap++;
						item->di_w = *ap++;
					} else
						item->di_text = *((LONG *) ap)++;
				}
			}
			break;
		case DS_DISABLED:
		case DS_HIDDEN:
		case DS_ON:
		case DS_HILITE:
		case DS_EXIT:
		case DS_CLOSE:
		case DS_ALT:
			item->di_flag |= 1 << (tag - DS_BASE);
			break;
		case DC_DISABLED:
		case DC_HIDDEN:
		case DC_ON:
		case DC_HILITE:
		case DC_ALT:
			item->di_flag &= ~(1 << (tag - DS_BASE));
			break;
		case DA_KEY:
			item->di_29 = *ap++;
			break;
		case DA_KEY2:
			item->di_30 = *ap++;
			break;
		case DA_CALL:
			item->di_call = *((LONG *) ap)++;
			break;
		case DA_VAR:
			item->di_var = *((LONG *) ap)++;
			break;
		case DA_W:
			item->di_w = *ap++;
			break;
		case DA_IMG:
			item->di_img = *ap++;
			break;
		case DA_COLOR:
			item->di_color = *ap++;
			break;
		case DA_TEXT:
			item->di_text = *((LONG *) ap)++;
			break;
		case DA_POS:
			item->di_y = *ap++;
			item->di_x = *ap++;
			break;
		case DA_CURSOR:
			item->di_cursor = *ap++;
			break;
		case DA_H:
			item->di_h = *ap++;
			break;
		case DA_END:
			return;
		default:
			;
		}
	}
}

VOID dlgdraw(all)
BYTE all;
{
	struct dlgitem *item;
	WORD i;

	if (!dlgdrwn) {
		dlgeach(0, ndlg - 1, DM_INIT);
		dlgdrwn = (BYTE) -1;
	}
	for (i = 0, item = dlgbase; i < ndlg; i++, item++)
		if (all || !(item->di_flag & DF_DRAWN))
			(*item->di_proc)(item, DM_DRAW);
}

WORD dlgrun(arg, idle)
LONG arg;
WORD (*idle)();
{
	WORD r;

	if (!dlglive)
		dlgstart(arg);
	else if (!dlgdrwn) {
		dlgeach(0, ndlg - 1, DM_INIT);
		dlgdrwn = (BYTE) -1;
	}
	while ((BYTE) -1) {
		if ((r = dlgpoll()) >= 0)
			return (r);
		if (idle && (r = (*idle)()) >= 0)
			return (r);
	}
}

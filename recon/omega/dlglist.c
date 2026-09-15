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

EXTERN WORD dlgproc();			/* 0xc124 */
EXTERN VOID dlgeach();			/* 0xd906 */
EXTERN WORD dlgpoll();			/* 0xd5aa */
EXTERN VOID prntat();			/* 0x15ba8 */
EXTERN VOID Error();			/* 0x15be4 */
EXTERN VOID memset();			/* 0x308d4 */

struct dlgitem {
	WORD	(*di_proc)();		/* +0 */
	WORD	(*di_call)();		/* +4 */
	LONG	di_var;			/* +8 */
	BYTE	*di_text;		/* +12 */
	WORD	di_y;			/* +16 */
	WORD	di_x;			/* +18 */
	WORD	di_20;			/* +20 */
	WORD	di_h;			/* +22 */
	WORD	di_w;			/* +24 */
	WORD	di_img;			/* +26 */
	BYTE	di_flag;		/* +28 */
	BYTE	di_29;			/* +29 */
	BYTE	di_30;			/* +30 */
	BYTE	di_color;		/* +31 */
};

EXTERN LONG (*dlgtype[])();		/* 0x31fa6 */
EXTERN struct dlgitem dlgitems[];	/* 0x36782 */
EXTERN WORD ndlg;			/* 0x36a82 */
EXTERN BYTE dlglive;			/* 0x36a84 */
EXTERN LONG btntime;			/* 0x36a86 */
EXTERN BYTE dlgdrwn;			/* 0x36a8a */
EXTERN struct dlgitem *dlgbase;		/* 0x390d6 */

WORD txtitem(item, msg, y, x)
struct dlgitem *item;
WORD msg;
WORD y;
WORD x;
{
	switch (msg) {
	case 1:
		item->di_flag |= 0x80;
		if (item->di_flag & 2)
			return (0);
		prntat(item->di_y, item->di_x, item->di_color ? item->di_color : -2,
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
	if (msg == 5 && item->di_call && !(item->di_flag & 3)) {
		return ((*item->di_call)((WORD) (item - dlgbase), y));
	} else if (msg == 4)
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
	dlgeach(0, ndlg - 1, 0);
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
		case 1:
		case 2:
		case 3:
		case 4:
		case 5:
		case 6:
		case 7:
		case 8:
			if (ndlg >= 24) {
				Error("To many dialog items");
				return;
			}
			ndlg++;
			item++;
			memset(item, 32, 0);
			if (tag == 8)
				item->di_proc = *((LONG *) ap)++;
			else {
				item->di_proc = dlgtype[tag - 1];
				if (tag == 2)
					item->di_h = *ap++;
				else if (tag == 7)
					item->di_call = *((LONG *) ap)++;
				else {
					item->di_y = *ap++;
					item->di_x = *ap++;
					if (tag == 5) {
						item->di_h = *ap++;
						item->di_w = *ap++;
					} else
						item->di_text = *((LONG *) ap)++;
				}
			}
			break;
		case 16:
		case 17:
		case 18:
		case 19:
		case 20:
		case 21:
		case 22:
			item->di_flag |= 1 << (tag - 16);
			break;
		case 24:
		case 25:
		case 26:
		case 27:
		case 30:
			item->di_flag &= ~(1 << (tag - 16));
			break;
		case 32:
			item->di_29 = *ap++;
			break;
		case 33:
			item->di_30 = *ap++;
			break;
		case 34:
			item->di_call = *((LONG *) ap)++;
			break;
		case 35:
			item->di_var = *((LONG *) ap)++;
			break;
		case 36:
			item->di_w = *ap++;
			break;
		case 37:
			item->di_img = *ap++;
			break;
		case 38:
			item->di_color = *ap++;
			break;
		case 39:
			item->di_text = *((LONG *) ap)++;
			break;
		case 40:
			item->di_y = *ap++;
			item->di_x = *ap++;
			break;
		case 41:
			item->di_20 = *ap++;
			break;
		case 42:
			item->di_h = *ap++;
			break;
		case 0:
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
		dlgeach(0, ndlg - 1, 0);
		dlgdrwn = (BYTE) -1;
	}
	for (i = 0, item = dlgbase; i < ndlg; i++, item++)
		if (all || !(item->di_flag & 0x80))
			(*item->di_proc)(item, 1);
}

WORD dlgrun(arg, idle)
LONG arg;
WORD (*idle)();
{
	WORD r;

	if (!dlglive)
		dlgstart(arg);
	else if (!dlgdrwn) {
		dlgeach(0, ndlg - 1, 0);
		dlgdrwn = (BYTE) -1;
	}
	while ((BYTE) -1) {
		if ((r = dlgpoll()) >= 0)
			return (r);
		if (idle && (r = (*idle)()) >= 0)
			return (r);
	}
}

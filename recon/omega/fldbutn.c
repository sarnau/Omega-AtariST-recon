/*
 * FLDBUTN.C - the Select and Category buttons of the sim setup screen, at
 * 0x25676, and the helper that files a chosen name into its field.
 *
 * Two functions, 218 + 282 bytes, two link a6 frames and no tail gap,
 * between simclik.c (0x25320) and deltank.c (0x2586a).
 *
 * fldbutn() is the handler simset() hangs on dialog items 7 and 8 (the
 * dlgadd at 0x24d8a/0x24dae); simclik() fires it as simbutn(7) at 0x25448.
 * Item 7 is the action button: with the catalog pane current (curlist 6)
 * it takes the file the selector points at, strips it to a base name and
 * files it into the current field; with the Other Tanks list current
 * (curlist 12) it deletes the highlighted tank -- deltank(cursel + 1), the
 * call deltank.c's comment places at 0x256da.  Item 8 steps the current
 * field 9 -> 10 -> 11 -> 9.
 *
 * setname() is the name allocator deltank.c's comment refers to (0x25798
 * is inside it); its only caller is fldbutn() at 0x256c0, so it is this
 * file's private helper.  Field 9 is the primary tank, tanknam[0]; field 10
 * takes the first empty roster slot from 1 on, grows numtank, resizes the
 * scroll bar with tkslmax()'s formula written out for the slot, and scrolls
 * the list if the new name landed below the window; field 11 is the
 * battlefield name.  i = 15 ends the loop.
 *
 * Flags: -M (the ?: tests its condition with a tst of its own, as in
 * tkslmax.c), -K (++fld > 11 is cmpi #11,d0) and -Q (the ?: result is built
 * in d0 and then pushed); as68 -c keeps the switch branches that cross a case
 * label word-sized.  -q is inert here.
 */
#include "portab.h"
#include "commons.h"
#include "deltank.h"
#include "dialog.h"
#include "dlgpoll.h"
#include "fixmenu.h"
#include "fldbutn.h"
#include "path.h"
#include "setcat.h"
#include "simdraw.h"
#include "simset.h"
#include "string.h"
#include "tnkpane.h"

VOID fldbutn(code)
WORD code;
{
	BYTE	path[80];
	BYTE	name[14];
	WORD	fld;

	switch (code) {
	case SS_SELECT:
		switch (curlist) {
		case SS_FILES:
			if (fsenter(code)) {
				fsgetnm(path);
				getname(path, name);
				setname(curfld, name);
				simdraw(curfld);
			}
			break;
		case SS_TANKS:
			deltank(cursel + 1);
			simdraw(SS_OTHERS);
			break;
		}
		break;
	case SS_CATEGORY:
		fld = curfld;
		if (++fld > SS_FIELD)
			fld = SS_PRIMARY;
		setcat(fld);
		break;
	}
	fixmenu();
}

VOID setname(fld, name)
WORD fld;
BYTE *name;
{
	WORD	i;

	switch (fld) {
	case SS_PRIMARY:
		if (simcpu.tanknam[0][0] == 0)
			simcpu.numtank++;
		strcpy(simcpu.tanknam[0], name);
		break;
	case SS_OTHERS:
		for (i = 1; i < NTANK; i++)
			if (simcpu.tanknam[i][0] == 0) {
				strcpy(simcpu.tanknam[i], name);
				simcpu.numtank++;
				DLItem(SS_SCROLL, DA_W,
				    i - SS_NROWS > 0 ? i - SS_NROWS + 1 : 1);
				if (i > othtop + SS_NROWS)
					DLItem(SS_SCROLL, DA_VALUE,
					    i - SS_NROWS);
				i = NTANK;
			}
		break;
	case SS_FIELD:
		strcpy(simcpu.fldname, name);
		break;
	}
}

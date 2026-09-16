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

EXTERN BOOLEAN fsenter();		/* 0x14e22 */
EXTERN VOID fsgetnm();			/* 0x14e8a */
EXTERN VOID getname();			/* 0x2ef2e -- base name of a path */
EXTERN VOID simdraw();			/* 0x25022 -- repaint one field of this screen */
EXTERN VOID deltank();			/* 0x2586a */
EXTERN VOID setcat();			/* 0x2596e */
EXTERN VOID fixmenu();			/* 0x25d52 */
EXTERN VOID DLItem();			/* 0xd890 */
EXTERN VOID strcpy();			/* 0x2fd3e */

EXTERN BYTE numtank;			/* 0x38f90, entries in the roster */
EXTERN BYTE tanknam[][9];		/* 0x38f94, the roster, [0] the primary */
EXTERN BYTE fldname[];			/* 0x3902a -- the battlefield's name */
EXTERN WORD curfld;			/* 0x36fb6, 9..11 */
EXTERN WORD othtop;			/* 0x36fb8, first Other Tanks row shown */
EXTERN WORD curlist;			/* 0x390c6 */
EXTERN WORD cursel;			/* 0x390c8 */

VOID setname();

VOID fldbutn(code)
WORD code;
{
	BYTE	path[80];
	BYTE	name[14];
	WORD	fld;

	switch (code) {
	case 7:
		switch (curlist) {
		case 6:
			if (fsenter(code)) {
				fsgetnm(path);
				getname(path, name);
				setname(curfld, name);
				simdraw(curfld);
			}
			break;
		case 12:
			deltank(cursel + 1);
			simdraw(10);
			break;
		}
		break;
	case 8:
		fld = curfld;
		if (++fld > 11)
			fld = 9;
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
	case 9:
		if (tanknam[0][0] == 0)
			numtank++;
		strcpy(tanknam[0], name);
		break;
	case 10:
		for (i = 1; i < 15; i++)
			if (tanknam[i][0] == 0) {
				strcpy(tanknam[i], name);
				numtank++;
				DLItem(13, 36, i - 5 > 0 ? i - 5 + 1 : 1);
				if (i > othtop + 5)
					DLItem(13, 32, i - 5);
				i = 15;
			}
		break;
	case 11:
		strcpy(fldname, name);
		break;
	}
}

/*
 * SIMDRAW.C - repaint one variable field of the simulation setup screen,
 * at 0x25022.
 *
 * One function, 556 bytes, one link a6 frame and no tail gap.  The screen is
 * the "simulat" resource group loaded at 0x24b40, the one whose four panels
 * are titled "Employee", "Primary Tank", "Other Tanks" and "Battlefield".
 * Its fields are numbered, the number lives in 0x36fb6, and the three that
 * hold a name the player can change are 9, 10 and 11.  The builder paints
 * them with for (i = 9; i <= 11; i++) simdraw(i) at 0x24eba; the scroller at
 * 0x2524e calls simdraw(10) when it moves the window, and the two arms at
 * 0x256ce and 0x256f0 repaint after an edit.
 *
 * Each field is the same shape: an empty one is labelled "<None>" centred in
 * the panel, a filled one gets its old text erased with fillrec and the name
 * written at the left.  Field 10 is the scrolling five-line list of the other
 * tanks, and when that list is the one the dialog has focus on -- curlist 12
 * -- and the highlighted line is inside the window, the line is inverted with
 * a colour 129 bar.  The three "<None>" are three separate literals, at
 * 0x34966, 0x3496e and 0x34976, which is what fixes the order of the arms.
 *
 * The switch has no default: 0x25230 is the default arm and it is a bare
 * branch to the rts.
 *
 * Flags: the baseline without -q.  -q would evaluate 8057 + i * 4 right
 * operand first, and the original loads the constant into d0 first.
 */
#include "portab.h"

EXTERN VOID prntat();			/* 0x15ba8 -- printf at a logical position */
EXTERN VOID ctrtext();			/* 0x23a5e -- the same, centred in a width */
EXTERN VOID fillrec();			/* 0x29626 */
EXTERN VOID hilite();			/* 0x23a28 -- invert one list line */

EXTERN BYTE tanknam[][9];		/* 0x38f94 -- the roster; [0] is the primary */
EXTERN BYTE othname[][9];		/* 0x38f9d -- the other tanks' names */
EXTERN BYTE fldname;			/* 0x3902a -- the battlefield's name */
EXTERN WORD othtop;			/* 0x36fb8 -- first name shown in field 10 */
EXTERN WORD curlist;			/* 0x390c6 */
EXTERN WORD cursel;			/* 0x390c8 */

VOID simdraw(n)
WORD n;
{
	WORD	i;

	switch (n) {
	case 9:
		if (tanknam[0][0] == 0)
			ctrtext(8040, 8008, 60, 16, "<None>");
		else {
			fillrec(8040, 8016, 8044, 8068, 1);
			prntat(8040, 8016, 16, tanknam[0]);
		}
		break;
	case 10:
		if (othname[0][0] == 0) {
			fillrec(8057, 8006, 8077, 8070, 1);
			ctrtext(8057, 8008, 60, 16, "<None>");
		} else {
			for (i = 0; i < 5; i++) {
				fillrec(8057 + i * 4, 8006, 8057 + i * 4 + 4, 8070, 1);
				prntat(8057 + i * 4, 8016, 16, othname[i + othtop]);
			}
			if (curlist == 12 && cursel >= othtop && cursel < othtop + 5)
				hilite(8057 + (cursel - othtop) * 4, 8010, 52);
		}
		break;
	case 11:
		if (fldname == 0L)
			ctrtext(8090, 8008, 60, 16, "<None>");
		else {
			fillrec(8090, 8008, 8094, 8068, 1);
			prntat(8090, 8016, 16, &fldname);
		}
		break;
	}
}

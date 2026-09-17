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
 * operand first, and the original loads the constant into d0 first.  -9
 * folds the list's +9, (&tanknam[1])[i + othtop], into the lea.
 */
#include "portab.h"
#include "commons.h"
#include "colours.h"
#include "coords.h"
#include "ctrtext.h"
#include "dialog.h"
#include "fillrec.h"
#include "hilite.h"
#include "prntat.h"
#include "simdraw.h"
#include "simset.h"

VOID simdraw(n)
WORD n;
{
	WORD	i;

	switch (n) {
	case SS_PRIMARY:
		if (simcpu.tanknam[0][0] == 0)
			ctrtext(AT(40), AT(8), 60, INK_TEXT, "<None>");
		else {
			fillrec(AT(40), AT(16), AT(44), AT(68), CLR_WHITE);
			prntat(AT(40), AT(16), INK_TEXT, simcpu.tanknam[0]);
		}
		break;
	case SS_OTHERS:
		if (simcpu.tanknam[1][0] == 0) {
			fillrec(AT(57), AT(6), AT(77), AT(70), CLR_WHITE);
			ctrtext(AT(57), AT(8), 60, INK_TEXT, "<None>");
		} else {
			for (i = 0; i < SS_NROWS; i++) {
				fillrec(AT(57) + i * CHR, AT(6),
				    AT(57) + i * CHR + CHR, AT(70), CLR_WHITE);
				prntat(AT(57) + i * CHR, AT(16), INK_TEXT,
				    (&simcpu.tanknam[1])[i + othtop]);
			}
			if (curlist == SS_TANKS && cursel >= othtop
			    && cursel < othtop + SS_NROWS)
				hilite(AT(57) + (cursel - othtop) * CHR,
				    AT(10),
				    52);
		}
		break;
	case SS_FIELD:
		if (simcpu.fldname[0] == 0L)
			ctrtext(AT(90), AT(8), 60, INK_TEXT, "<None>");
		else {
			fillrec(AT(90), AT(8), AT(94), AT(68), CLR_WHITE);
			prntat(AT(90), AT(16), INK_TEXT, simcpu.fldname);
		}
		break;
	}
}

/*
 * CATCLIK.C - a click in the scrolling list pane, at 0x1493e..0x14b5e.
 *
 * One link a6 frame, 544 bytes, no tail gap.  No .data.
 *
 * The list pane's click procedure, which tnkpane hands to dlgadd.  It turns
 * the click into a line number; a click below the last line beeps, a click
 * on the line already selected opens it, and any other click selects that
 * line and then follows the pointer until the next click, scrolling a line
 * at a time when the pointer leaves the pane -- nine ticks between steps
 * going up, twelve going down -- and keeping the scroll bar in step.
 *
 * NAMES.  catclik is committed simclik.c's, which calls it at 0x25652.
 * fsscrl 0x144ee is COINED and provisional.  The pane origin globals are
 * committed tnkpane.c's fsx and fsy -- this agent had called them fspanx
 * and fspany -- and tnkpane.c's own reference to this function, first
 * spelled fsclik, now follows simclik.c too.
 *
 * SOURCE FORMS PINNED BY A BYTE.  The break is braced (beq over bra) and the
 * loop is `while ((BYTE) -1)', tested with move.b #-1 / bne.
 *
 * BYTE-IDENTICAL: 544 bytes, 0 masked and 0 strong mismatches.  The masked
 * skeleton occurs once in the text.
 *
 * FLAGS: the base plus c068 -c (the BYTE local at -9) and c168 -@relvh.
 * A COMPILER BUG, fixed on the -@relvh path.  `fstop + y < edlines()' --
 * a compare against a bare call -- put the call's result in d0, then
 * computed the left side into d0 as well and emitted cmp.w d0,d0: wrong
 * code.  The fix moves the result to d1 first, as the original does at
 * 0x14a86.  It changes only output that was that miscompile; all 329
 * committed objects compared before and after, none differ.  The same
 * shape occurs once more, at 0xed78, in code not yet reconstructed.
 */
#include "portab.h"

EXTERN VOID DLItem();			/* 0xd890 -- "DLItem index %d/%d invalid" */
EXTERN WORD edlines();			/* 0x10816 -- lines in the current buffer */
EXTERN VOID fsscrl();			/* 0x144ee -- scroll the pane by n lines */
EXTERN VOID fspick();			/* 0x14786 -- select line n */
EXTERN VOID fsopen();			/* 0x147f0 -- open the selected line */
EXTERN LONG timrd();			/* 0x2b094 */
EXTERN BYTE mouclik();			/* 0x2ba7e -- position, TRUE on a click */
EXTERN VOID unscale();			/* 0x2c002 -- pixels to logical units */
EXTERN VOID beep();			/* 0x2cfac */

EXTERN WORD fscur;			/* 0x36bee -- selected line */
EXTERN WORD fstop;			/* 0x36bf0 -- first line shown */
EXTERN WORD fsitem;			/* 0x36bf2 -- the pane's base dialog item */
EXTERN WORD fsx;			/* 0x36bf4 -- pane left */
EXTERN WORD fsy;			/* 0x36bf6 -- pane top */
EXTERN WORD fsrows;			/* 0x36cd2 -- rows visible */

VOID catclik(item, y, x)
WORD item;
WORD y;
WORD x;
{
	LONG	time;
	WORD	otop;
	WORD	ntop;
	BYTE	done;

	unscale(fsy, fsx, y, x, &y, &x);
	y = fstop + (y >> 2);
	if (y < edlines()) {
		if (fscur == y)
			fsopen(item);
		else {
			done = 0;
			time = timrd();
			while ((BYTE) -1) {
				fspick(y);
				if (done) {
					break;
				}
				done = mouclik(&y, &x);
				unscale(fsy, fsx, y, x, &y, &x);
				y = y >> 2;
				if (y < 0) {
					if (fstop > 0) {
						while (time > timrd())
							;
						time += 9;
						otop = fstop;
						fsscrl(item, -1);
						ntop = fstop;
						fstop = otop;
						DLItem(fsitem + 2, 32, ntop);
					}
					y = 0;
				} else {
					if (fstop + y >= edlines())
						y = edlines() - fstop - 1;
					if (y >= fsrows) {
						if (fstop < edlines() - fsrows) {
							while (time > timrd())
								;
							time += 12;
							otop = fstop;
							fsscrl(item, 1);
							ntop = fstop;
							fstop = otop;
							DLItem(fsitem + 2, 32, ntop);
						}
						y = fsrows - 1;
					}
				}
				y = fstop + y;
			}
		}
	} else
		beep();
}

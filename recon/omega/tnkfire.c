/*
 * DRWSHOT.C - fire a shot from a cybertank at a battlefield square and
 * animate it across the tactical viewport, at 0x20b44.
 *
 * One function, 858 bytes, one link a6 frame and no tail gap.  It is the
 * module the committed mapcell.c names: the "Bad Shot from %d,%d to %d,%d"
 * literal at 0x338e0 is referenced from here and nowhere else, and this is
 * its only call site.
 *
 * The shot is drawn on the 9x9 tactical viewport, never on the 64x64 map:
 * the clip rectangle set on entry is (8013, 8008) to (8085, 8080), which is
 * the viewport's origin and that origin plus nine squares of eight units.
 * fldxy() (0x20518) gives a square's pixel corner, and it adds one to the
 * row before scaling, so the y it returns is the square's *lower* edge --
 * which is why the centre of a square is (y - 4, x + 4) and why the glyph
 * and the repaint at the end put the 4s back the other way round.
 *
 * The flow:
 *   - optchk(1) is the "no animation" option; the whole routine is skipped.
 *   - the firing square comes from the tank's own registers 23 (row) and 22
 *     (column) through INVGet, the same pair tnkcur() caches.
 *   - flddir() (0x20a52) turns the two squares into a compass direction
 *     0..7 and returns -1 when they do not line up -- that is the only way
 *     the error can fire, and the message prints both squares in the order
 *     the argument list has them.
 *   - tnkrot() (0x20f16) walks the turret round to that direction; it is
 *     the routine drwstep.c already describes, the one that ends
 *     INVSet(tank, 62, dir).
 *   - the muzzle is half a square along the heading: the two delta tables
 *     are fldstep's compass steps multiplied by four, the viewport's half
 *     square.  They stand at 0x3385c (column) and 0x3386c (row), in that
 *     order, so the source declares the column table first exactly as
 *     fldstep.c does.
 *   - kind 3 is the beam weapon: one straight line drawn by 0x1d9c8, a
 *     sound, and half a second of delay, and only when one end or the other
 *     is on screen.  Every other kind is a travelling projectile: the number
 *     of steps is half the longer of the two pixel spans, and each step
 *     interpolates with the usual rounding term, paints the sprite on the
 *     hidden page, flips, waits out whatever is left of two ticks, and
 *     repaints the four squares the sprite covered.
 *   - the target square takes glyph 44 either way, and if the sound effect
 *     did not play there is a delay in its place -- the sound is the timing.
 *
 * Names coined here, none of them attested by a string:
 *   0x20b44  tnkfire   this function
 *   0x20a52  flddir   two squares -> compass direction, -1 if not aligned
 *   0x209c2  drwshot   draw one frame of the projectile
 *   0x20ac2  fldrdp   repaint the four squares round a pixel point
 *   0x20984  fldin    is a pixel point inside the tactical viewport
 *   0x20080  sndfx     play a sound effect, 0 if sound is off
 *   0x1d9c8  drwline   draw a line between two scaled points
 *   0x20f16  tnkrot   walk a tank's facing round to a direction
 * scrclip (0x2c2ba) is mapdraw.c's name and is kept.
 *
 * Where the module really ends: the two delta tables sit at 0x3385c and
 * 0x3386c, sixteen bytes apart, and the string is at 0x338e0 -- a hundred
 * bytes further on than a file holding only this function would put it.
 * Those hundred bytes are the char *[4] table at 0x3387c, noenter at
 * 0x3388c, fldstep's four tables at 0x338a0, and "no sound effect %d" at
 * 0x338cc.  Alcyon emits a file's initialised statics first and its string
 * literals after them, so the real source file holds sndfx (0x20080, whose
 * literal comes first), this function, and fldstep (0x21a3c), among others:
 * the battlefield engine is one large file, not one file per function.
 * The two delta tables are therefore defined in sndfx.c with the rest of
 * that file's tables, and declared EXTERN here.
 *
 * Flags: the baseline, plus -M, -W, -@right and three that are new.  -M is
 * the tst.w d0 after the store in `if ((dir = flddir(...)) >= 0)': an
 * ordered comparison reloads rather than trusting the store's own flags.
 * -W is the ext.w on setshow((BYTE) -1), the same use as mnurun and
 * teamsel.  -@right puts the interpolation ahead of the sy1 it is added to.
 * The three new ones are -@eqopidx, -@bopvhl and -@rightnr; see the report.
 */
#include "portab.h"

EXTERN WORD optchk();			/* 0x202ac */
EXTERN VOID setclip();			/* 0x2c2ba */
EXTERN WORD INVGet();			/* 0x2cdde */
EXTERN WORD flddir();			/* 0x20a52 */
EXTERN VOID tnkrot();			/* 0x20f16 */
EXTERN VOID Error();			/* 0x15be4 */
EXTERN VOID fldxy();			/* 0x20518 */
EXTERN VOID scrcopy();			/* 0x29e16 */
EXTERN WORD inview();			/* 0x203b4 */
EXTERN VOID drwline();			/* 0x1d9c8 */
EXTERN WORD sndfx();			/* 0x20080 */
EXTERN VOID delay();			/* 0x2095a */
EXTERN VOID scrflip();			/* 0x29d6c */
EXTERN WORD abs();			/* 0x3080a */
EXTERN WORD max();			/* 0x30824 */
EXTERN LONG timrd();			/* 0x2b094 */
EXTERN WORD fldin();			/* 0x20984 */
EXTERN VOID setshow();			/* 0x29eca */
EXTERN VOID drwshot();			/* 0x209c2 */
EXTERN VOID fldrdp();			/* 0x20ac2 */
EXTERN WORD fldvis();			/* 0x20730 */
EXTERN VOID Tdraw();			/* 0x17208 */
EXTERN VOID fldrdw();			/* 0x207d2 */
EXTERN VOID scrfull();			/* 0x2c38e */

EXTERN WORD shtdcol[];			/* 0x3385c -- defined in sndfx.c */
EXTERN WORD shtdrow[];			/* 0x3386c -- defined in sndfx.c */

VOID tnkfire(tank, row, col, kind)
WORD	tank;
WORD	row;
WORD	col;
WORD	kind;
{
	LONG	t;
	WORD	frow;
	WORD	fcol;
	WORD	dy;
	WORD	dx;
	WORD	d;
	WORD	dir;
	WORD	y;
	WORD	x;
	WORD	i;
	WORD	n;
	WORD	sy1;
	WORD	sx1;
	WORD	sy2;
	WORD	sx2;

	if (optchk(1) != 0) {
		return;
	}
	setclip(8013, 8008, 8085, 8080);
	frow = INVGet(tank, 23);
	fcol = INVGet(tank, 22);
	if ((dir = flddir(frow, fcol, row, col)) >= 0)
		tnkrot(tank, dir);
	else {
		Error("Bad Shot from %d,%d to %d,%d", frow, fcol, row, col);
		return;
	}
	fldxy(frow, fcol, &sy1, &sx1);
	fldxy(row, col, &sy2, &sx2);
	sy1 -= 4;
	sy2 -= 4;
	sx1 += 4;
	sx2 += 4;
	sy1 += shtdrow[dir];
	sx1 += shtdcol[dir];
	dy = sy2 - sy1;
	dx = sx2 - sx1;
	scrcopy();
	if (kind == 3) {
		if (inview(frow, fcol) || inview(row, col)) {
			drwline(sy1, sx1, sy2, sx2, 1);
			sndfx(8);
			delay(40L);
			scrflip();
		}
	} else {
		d = max(abs(dy), abs(dx));
		n = d / 2;
		t = timrd();
		for (i = 0; i < n; i++) {
			y = sy1 + (i * dy + (n >> 1)) / n;
			x = sx1 + (i * dx + (n >> 1)) / n;
			if (fldin(y, x)) {
				if (i == 0)
					sndfx(5 + kind);
				setshow(0);
				drwshot(y, x, kind, i);
				scrflip();
				delay(2L + t - timrd());
				t = timrd();
				scrcopy();
				fldrdp(y + 4, x - 4);
			}
			setshow((BYTE) -1);
		}
		scrflip();
	}
	if (fldvis(row, col)) {
		Tdraw(sy2 + 4, sx2 - 4, 4, 44);
		if (!sndfx(4))
			delay(32L);
		fldrdw(row, col, 2);
	}
	scrfull();
}

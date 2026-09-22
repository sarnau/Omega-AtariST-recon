/*
 * STATDRW.C - the battle-status panel's redraw step, at 0x6024.
 *
 * One 1550-byte function with a link a6 frame and no string that names it.
 * Seven jsr sites call it, 0x4fc6, 0x51d2, 0x5720, 0x57c4, 0x5834, 0x5990 and
 * 0x5a28 (the longwords at 0x4694, 0x4802 and 0x18c0e are operand bytes, not
 * references); simval.c calls it the panel's redraw step.  Every item
 * compares the value it would draw with lastval[n] (0x38f04) and redraws only
 * on a change: the tank's name and number in the panel title (lastval[6]),
 * six bar gauges read through gaugreg (registers 18,17,25,24,4,28 -- fuel and
 * five damage readings by the IBM port's register table, a cross-check only),
 * the battle count and number, register 40, the live tank count, the two
 * direction lamps (registers 19 and 1, 0 shown as 8), the lamps for
 * registers 59 and 60, a lamp lit when the tank carries the Listener
 * (tr_spcl[4]) and some tank's register 59 names it in its low nibble, and
 * the radar blip at simval(1),simval(2).  In simmode 3 the panel is the
 * register page and varshow(0) draws it instead.
 *
 * COINED (all provisional): statdrw 0x6024; drwlamp 0x5d80 (a lamp cell,
 * fillrec at a table position, colour second); scnblip 0x5e1a (fillrec at a
 * clamped dx,dy -- drwblip is mapblnk.c's name for 0x21f94); drwgaug 0x5f24
 * (a two-part fillrec bar, full scale 100 when the third argument is
 * nonzero and 70 when it is zero, i.e. for gauge 0); gaugreg 0x3104c.
 *
 * `(lastval + 1)[i]' under -9 is what folds to lea 0x38f05 with a zero
 * displacement; `lastval[i + 1]' adds the one to the index instead.
 *
 * Flags: the group baseline without c168 -q, plus -Q -@leaidx -9 -@vextcc
 * and the new -@reldefh (private c168 patch): `lastval[i] != (v = INVGet())'
 * loads the byte unwidened, spills it long across the call, delivers the
 * result in d1, restores d0, stores v and only then widens -- 0x60d4,
 * 0x6226, 0x641a and 0x6482, the only four such sites in the image.
 */
#include "portab.h"
#include "commons.h"
#include "coords.h"
#include "dialog.h"
#include "invget.h"
#include "pnltitl.h"
#include "prntat.h"
#include "runsim.h"
#include "setbatl.h"
#include "simval.h"
#include "statdrw.h"
#include "tnkrec.h"
#include "txtprnt.h"
#include "varshow.h"

/*
 * The battle and win counters have two digits: 100 or more battles show
 * as a placeholder, the battle number is shown modulo CNT_TWODIG.
 */
#define CNT_TWODIG	100

VOID statdrw()
{
	WORD i;
	WORD v;
	WORD w;
	WORD t;

	if (lastval[LV_TANK] != curtank) {
		lastval[LV_TANK] = curtank;
		pnltitl(AT_FAR(-11), AT(8), 72, "%s-%d", simcpu.tanknam[curtank], curtank + 1);
	}
	if (simmode == SM_TEST) {
		varshow(0);
		return;
	}
	for (i = 0; i < NGAUGE; i++)
		if (lastval[i] != (v = INVGet(curtank, gaugreg[i]))) {
			lastval[i] = v;
			drwgaug(AT(15) + i * 6 + (i ? 2 : 0), v, i);
		}
	i++;
	if (lastval[i] != batltot) {
		lastval[i] = batltot;
		prntat(AT_FAR(-33), AT_FAR(-24), TX_INVERSE,
		    batltot >= CNT_TWODIG ? "\030\031" : "%2d", batltot);
	}
	v = batlcur % CNT_TWODIG;
	i++;
	if (lastval[i] != v) {
		lastval[i] = v;
		prntat(AT_FAR(-26), AT_FAR(-24), TX_INVERSE, "%2d", v);
	}
	i++;
	if (lastval[i] != (v = INVGet(curtank, R_WINS))) {
		lastval[i] = v;
		prntat(AT_FAR(-19), AT_FAR(-24), TX_INVERSE,
		    v >= CNT_TWODIG ? "--" : "%2d",
		    v);
	}
	v = simval(0);
	i++;
	if (lastval[i] != v) {
		lastval[i] = v;
		prntat(AT_FAR(-12), AT_FAR(-24), TX_INVERSE, "%2d", v);
	}
	v = INVGet(curtank, R_TANKDIR);
	if (!v)
		v = DIR_COUNT;
	w = INVGet(curtank, R_SCANDIR);
	if (!w)
		w = DIR_COUNT;
	i++;
	if (lastval[i] != v || (lastval + 1)[i] != w) {
		drwlamp(lastval[i], 0);
		drwlamp((lastval + 1)[i], 0);
		if (w == v)
			drwlamp(w, 10);
		else {
			drwlamp(v, 2);
			drwlamp(w, 6);
		}
		lastval[i] = v;
		(lastval + 1)[i] = w;
	}
	i++;
	i++;
	if (lastval[i] != (v = INVGet(curtank, R_SCANLOCK))) {
		lastval[i] = v;
		drwlamp(-1, v ? 5 : 0);
	}
	i++;
	if (lastval[i] != (v = INVGet(curtank, R_SHIELDUP))) {
		lastval[i] = v;
		drwlamp(-2, v ? 5 : 0);
	}
	v = 0;
	if (tnkptr[curtank]->tr_spcl[SI_LISTENER])
		for (t = 0; t < simcpu.numtank; t++)
			if ((w = INVGet(t, R_SCANLOCK))
			    && (w & FT_WHO) == curtank) {
				v = 1;
				break;
			}
	i++;
	if (lastval[i] != v) {
		lastval[i] = v;
		drwlamp(-3, v ? 5 : 0);
	}
	v = simval(1);
	w = simval(2);
	i++;
	if (lastval[i] != v || (lastval + 1)[i] != w) {
		scnblip(lastval[i], (lastval + 1)[i], 0);
		scnblip(v, w, 1);
		lastval[i] = v;
		(lastval + 1)[i] = w;
	}
}

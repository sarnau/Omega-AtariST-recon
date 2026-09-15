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

EXTERN VOID drwlamp();			/* 0x05d80 */
EXTERN VOID scnblip();			/* 0x05e1a */
EXTERN VOID drwgaug();			/* 0x05f24 */
EXTERN VOID varshow();			/* 0x0b342 */
EXTERN VOID prntat();			/* 0x15ba8 */
EXTERN WORD simval();			/* 0x1c8e6 */
EXTERN VOID pnltitl();			/* 0x2389e */
EXTERN WORD INVGet();			/* 0x2cdde */

struct tnkrec {
	BYTE	tr_pad0[9];		/* 0 */
	BYTE	tr_part[5];		/* 9 */
	BYTE	tr_spcl[9];		/* 14 -- one flag per special item */
	BYTE	tr_pad23[9];		/* 23 */
	LONG	tr_pc;			/* 32 */
	LONG	tr_seg[8];		/* 36 */
	BYTE	tr_pad[2];		/* 68 */
	BYTE	tr_reg[98];		/* 70 */
	BYTE	tr_mem[2];		/* 168 */
};

EXTERN BYTE gaugreg[];			/* 0x3104c -- the six gauges' registers */
EXTERN BYTE lastval[];			/* 0x38f04 */
EXTERN BYTE numtank;			/* 0x38f90 */
EXTERN BYTE tanknam[][9];		/* 0x38f94 */
EXTERN BYTE curtank;			/* 0x390da */
EXTERN WORD batlcur;			/* 0x39134 */
EXTERN WORD batltot;			/* 0x39140 */
EXTERN struct tnkrec *tnkptr[];		/* 0x39230 */
EXTERN WORD simmode;			/* 0x3927a */

VOID statdrw()
{
	WORD i;
	WORD v;
	WORD w;
	WORD t;

	if (lastval[6] != curtank) {
		lastval[6] = curtank;
		pnltitl(9989, 8008, 72, "%s-%d", tanknam[curtank], curtank + 1);
	}
	if (simmode == 3) {
		varshow(0);
		return;
	}
	for (i = 0; i < 6; i++)
		if (lastval[i] != (v = INVGet(curtank, gaugreg[i]))) {
			lastval[i] = v;
			drwgaug(8015 + i * 6 + (i ? 2 : 0), v, i);
		}
	i++;
	if (lastval[i] != batltot) {
		lastval[i] = batltot;
		prntat(9967, 9976, -2, batltot >= 100 ? "\030\031" : "%2d", batltot);
	}
	v = batlcur % 100;
	i++;
	if (lastval[i] != v) {
		lastval[i] = v;
		prntat(9974, 9976, -2, "%2d", v);
	}
	i++;
	if (lastval[i] != (v = INVGet(curtank, 40))) {
		lastval[i] = v;
		prntat(9981, 9976, -2, v >= 100 ? "--" : "%2d", v);
	}
	v = simval(0);
	i++;
	if (lastval[i] != v) {
		lastval[i] = v;
		prntat(9988, 9976, -2, "%2d", v);
	}
	v = INVGet(curtank, 19);
	if (!v)
		v = 8;
	w = INVGet(curtank, 1);
	if (!w)
		w = 8;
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
	if (lastval[i] != (v = INVGet(curtank, 59))) {
		lastval[i] = v;
		drwlamp(-1, v ? 5 : 0);
	}
	i++;
	if (lastval[i] != (v = INVGet(curtank, 60))) {
		lastval[i] = v;
		drwlamp(-2, v ? 5 : 0);
	}
	v = 0;
	if (tnkptr[curtank]->tr_spcl[4])
		for (t = 0; t < numtank; t++)
			if ((w = INVGet(t, 59)) && (w & 15) == curtank) {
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
